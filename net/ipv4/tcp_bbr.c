/* Bottleneck Bandwidth and RTT (BBR) congestion control - BBRv3
 *
 * BBRv3 congestion control computes the sending rate based on the delivery
 * rate (throughput) estimated from ACKs, bounded by explicit inflight_hi /
 * inflight_lo and bw_lo model parameters that respond to queueing delay and
 * packet loss (>2% loss threshold with beta=0.7 applied at most once per
 * loss round).
 *
 * Adapted cleanly for Linux 4.14 LTS (SOVR Kernel v4.0 Quantum - Exynos 9820)
 * without altering include/net/tcp.h rate_sample ABI.
 */
#include <linux/module.h>
#include <net/tcp.h>
#include <linux/inet_diag.h>
#include <linux/inet.h>
#include <linux/random.h>
#include <linux/win_minmax.h>

#define BBR_SCALE 8	/* scaling factor for fractions in BBR (e.g. gains) */
#define BBR_UNIT (1 << BBR_SCALE)

#define BW_SCALE 24
#define BW_UNIT (1 << BW_SCALE)

/* BBR has the following modes for deciding how fast to send: */
enum bbr_mode {
	BBR_STARTUP,	/* ramp up sending rate rapidly to fill pipe */
	BBR_DRAIN,	/* drain any queue created during startup */
	BBR_PROBE_BW,	/* discover, share bw: pace around estimated bw */
	BBR_PROBE_RTT,	/* cut inflight to 0.5*BDP to probe min_rtt */
};

/* How does the incoming ACK stream relate to our bandwidth probing? */
enum bbr_ack_phase {
	BBR_ACKS_INIT,		  /* not probing; not getting probe feedback */
	BBR_ACKS_REFILLING,	  /* sending at est. bw to fill pipe */
	BBR_ACKS_PROBE_STARTING,  /* inflight rising to probe bw */
	BBR_ACKS_PROBE_FEEDBACK,  /* getting feedback from bw probing */
	BBR_ACKS_PROBE_STOPPING,  /* stopped probing; still getting feedback */
};

/* BBRv3 PROBE_BW sub-states matching bbr_pacing_gain[] indices */
enum bbr_pacing_gain_phase {
	BBR_BW_PROBE_UP		= 0,  /* push up inflight to probe for bw/vol */
	BBR_BW_PROBE_DOWN	= 1,  /* drain excess inflight from probing */
	BBR_BW_PROBE_CRUISE	= 2,  /* indices 2..6: cruise w/ headroom */
	BBR_BW_PROBE_REFILL	= 7,  /* refill the pipe to 100% before UP */
};

/* BBRv3 congestion control block (exactly 128 bytes = ICSK_CA_PRIV_SIZE) */
struct bbr {
	u32	min_rtt_us;		/* min RTT in min_rtt_win_sec window */
	u32	min_rtt_stamp;		/* timestamp of min_rtt_us */
	u32	probe_rtt_done_stamp;	/* end time for BBR_PROBE_RTT mode */
	struct minmax bw;		/* max recent delivery rate (pkts/us << 24) */
	u32	rtt_cnt;		/* count of packet-timed rounds elapsed */
	u32	next_rtt_delivered;	/* tp->delivered at end of round */
	u32	prior_cwnd;		/* prior cwnd upon entering loss recovery */
	u64	cycle_mstamp;		/* time of this cycle phase start */
	u32	mode:3,			/* current bbr_mode in state machine */
		prev_ca_state:3,	/* CA state on previous ACK */
		packet_conservation:1,	/* use packet conservation? */
		round_start:1,		/* start of packet-timed tx->ack round? */
		idle_restart:1,		/* restarting after idle? */
		probe_rtt_round_done:1,	/* a BBR_PROBE_RTT round done? */
		cycle_idx:3,		/* current index in pacing_gain cycle */
		has_seen_rtt:1,		/* have we seen an RTT sample yet? */
		lt_is_sampling:1,	/* taking long-term ("LT") samples now? */
		lt_rtt_cnt:7,		/* round trips in long-term interval */
		lt_use_bw:1,		/* use lt_bw as our bw estimate? */
		loss_in_round:1,	/* packet loss seen in current round? */
		loss_in_round_high:1,	/* >=2% non-PROBE_UP loss in loss round? */
		loss_in_cycle:1,	/* >=2% loss seen in PROBE_UP cycle? */
		loss_round_start:1,	/* start of a loss round? */
		full_bw_reached:1,	/* reached full bw in Startup? */
		full_bw_cnt:2,		/* rounds without large bw gains */
		unused_a:2;
	u32	pacing_gain:10,		/* current gain for setting pacing rate */
		cwnd_gain:10,		/* current gain for setting cwnd */
		full_loss_cnt:4,	/* high-loss events in current round */
		bw_probe_up_rounds:5,	/* loss-free rounds elapsed in PROBE_UP */
		ack_phase:3;		/* bbr_ack_phase */
	u32	lt_bw;			/* LT est delivery rate (pkts/us << 24) */
	u32	lt_last_delivered;	/* LT intvl start: tp->delivered */
	u32	lt_last_stamp;		/* LT intvl start: tp->delivered_mstamp */
	u32	lt_last_lost;		/* LT intvl start: tp->lost */
	u32	full_bw;		/* recent bw, to estimate if pipe is full */
	u32	loss_round_delivered;	/* tp->delivered at end of loss round */

	/* For tracking Wi-Fi 6 / cellular ACK aggregation: */
	u64	ack_epoch_mstamp;	/* start of ACK sampling epoch */
	u16	extra_acked[2];		/* max excess data ACKed in epoch */
	u32	ack_epoch_acked:20,	/* packets (S)ACKed in sampling epoch */
		extra_acked_win_rtts:5,	/* age of extra_acked, in round trips */
		extra_acked_win_idx:1,	/* current index in extra_acked array */
		unused_b:6;

	/* BBRv3 explicit model bounds (lo/hi) for loss/queue control: */
	u32	bw_lo;			/* lower bound on sending bw */
	u32	bw_latest;		/* max bw sample in current loss round */
	u32	inflight_lo;		/* lower bound on inflight (pkts) */
	u32	inflight_hi;		/* upper bound on inflight (pkts) */
	u32	inflight_latest;	/* max delivered in current loss round */
	u32	bw_probe_up_cnt;	/* cwnd growth counter for PROBE_UP */
};

#define CYCLE_LEN	8	/* number of phases in a pacing gain cycle */

/* Window length of bw filter (in rounds): */
static const int bbr_bw_rtts = CYCLE_LEN + 2;
/* Window length of min_rtt filter and PROBE_RTT entry (in sec, kept unified): */
static const u32 bbr_min_rtt_win_sec = 10;
/* Minimum time (in ms) spent at probe_rtt_cwnd in BBR_PROBE_RTT mode: */
static const u32 bbr_probe_rtt_mode_ms = 200;
/* BBRv3: Cut cwnd to 0.5 * BDP in PROBE_RTT (floored at bbr_cwnd_min_target): */
static const int bbr_probe_rtt_cwnd_gain = BBR_UNIT / 2;
/* Skip TSO below the following bandwidth (bits/sec): */
static const int bbr_min_tso_rate = 1200000;

/* Pace at ~1% below estimated bw, on average, to reduce queue at bottleneck. */
static const int bbr_pacing_margin_percent = 1;

/* BBRv3 Startup pacing gain (2.77x) and drain gain (~0.35x): */
static const int bbr_high_gain  = BBR_UNIT * 277 / 100 + 1;
static const int bbr_drain_gain = BBR_UNIT * 1000 / 2885;
/* Cwnd gain for bound on inflight (2.0x BDP): */
static const int bbr_cwnd_gain  = BBR_UNIT * 2;

/* BBRv3 pacing_gain values for the PROBE_BW gain cycle: */
static const int bbr_pacing_gain[] = {
	BBR_UNIT * 5 / 4,	/* 0: BBR_BW_PROBE_UP: probe for more bw */
	BBR_UNIT * 91 / 100,	/* 1: BBR_BW_PROBE_DOWN: gentle 0.91x drain */
	BBR_UNIT,		/* 2: BBR_BW_PROBE_CRUISE */
	BBR_UNIT,		/* 3: BBR_BW_PROBE_CRUISE */
	BBR_UNIT,		/* 4: BBR_BW_PROBE_CRUISE */
	BBR_UNIT,		/* 5: BBR_BW_PROBE_CRUISE */
	BBR_UNIT,		/* 6: BBR_BW_PROBE_CRUISE */
	BBR_UNIT		/* 7: BBR_BW_PROBE_REFILL */
};

/* Randomize starting gain cycling phase over N phases (avoids PROBE_DOWN): */
static const u32 bbr_cycle_rand = 7;

/* Try to keep at least this many packets in flight, if things go smoothly. */
static const u32 bbr_cwnd_min_target = 4;

/* To estimate if BBR_STARTUP mode has filled pipe: */
static const u32 bbr_full_bw_thresh = BBR_UNIT * 5 / 4;
static const u32 bbr_full_bw_cnt = 3;

/* BBRv3 explicit loss parameters: */
static const u32 bbr_loss_thresh = BBR_UNIT * 2 / 100;       /* 2% loss */
static const u32 bbr_beta = BBR_UNIT * 70 / 100;             /* beta = 0.7 */
static const u32 bbr_inflight_headroom = BBR_UNIT * 15 / 100;/* 15% headroom */
static const u32 bbr_full_loss_cnt = 6;

/* Long-term policer detection parameters: */
static const u32 bbr_lt_intvl_min_rtts = 4;
static const u32 bbr_lt_loss_thresh = 50;
static const u32 bbr_lt_bw_ratio = BBR_UNIT / 8;
static const u32 bbr_lt_bw_diff = 4000 / 8;
static const u32 bbr_lt_bw_max_rtts = 48;

/* Wi-Fi 6 / cellular ACK aggregation tracking parameters: */
static const int bbr_extra_acked_gain = BBR_UNIT;
static const u32 bbr_extra_acked_win_rtts = 5;
static const u32 bbr_ack_epoch_acked_reset_thresh = 1U << 20;
static const u32 bbr_extra_acked_max_us = 100 * 1000;

static void bbr_check_probe_rtt_done(struct sock *sk);

static bool bbr_full_bw_reached(const struct sock *sk)
{
	const struct bbr *bbr = inet_csk_ca(sk);

	return bbr->full_bw_reached;
}

static u32 bbr_max_bw(const struct sock *sk)
{
	struct bbr *bbr = inet_csk_ca(sk);

	return minmax_get(&bbr->bw);
}

static u32 bbr_bw(const struct sock *sk)
{
	struct bbr *bbr = inet_csk_ca(sk);
	u32 bw = bbr->lt_use_bw ? bbr->lt_bw : bbr_max_bw(sk);

	if (bbr->bw_lo != ~0U)
		bw = min(bw, bbr->bw_lo);
	return bw;
}

static u16 bbr_extra_acked(const struct sock *sk)
{
	struct bbr *bbr = inet_csk_ca(sk);

	return max(bbr->extra_acked[0], bbr->extra_acked[1]);
}

static u32 bbr_bw_sample(const struct rate_sample *rs)
{
	u64 bw;

	if (rs->delivered <= 0 || rs->interval_us <= 0)
		return 0;

	bw = (u64)rs->delivered * BW_UNIT;
	do_div(bw, rs->interval_us);
	return min_t(u64, bw, U32_MAX);
}

static u64 bbr_rate_bytes_per_sec(struct sock *sk, u64 rate, int gain)
{
	unsigned int mss = tcp_sk(sk)->mss_cache;

	mss = tcp_mss_to_mtu(sk, mss);
	rate *= mss;
	rate *= gain;
	rate >>= BBR_SCALE;
	rate = (rate * (USEC_PER_SEC / 100)) >> BW_SCALE;
	return rate * (100 - bbr_pacing_margin_percent);
}

static unsigned long bbr_bw_to_pacing_rate(struct sock *sk, u32 bw, int gain)
{
	u64 rate = bw;

	rate = bbr_rate_bytes_per_sec(sk, rate, gain);
	rate = min_t(u64, rate, sk->sk_max_pacing_rate);
	return rate;
}

static void bbr_init_pacing_rate_from_rtt(struct sock *sk)
{
	struct tcp_sock *tp = tcp_sk(sk);
	struct bbr *bbr = inet_csk_ca(sk);
	u64 bw;
	u32 rtt_us;

	if (tp->srtt_us) {
		rtt_us = max(tp->srtt_us >> 3, 1U);
		bbr->has_seen_rtt = 1;
	} else {
		rtt_us = USEC_PER_MSEC;
	}
	bw = (u64)tp->snd_cwnd * BW_UNIT;
	do_div(bw, rtt_us);
	sk->sk_pacing_rate = bbr_bw_to_pacing_rate(sk, min_t(u64, bw, U32_MAX),
						   bbr_high_gain);
}

static void bbr_set_pacing_rate(struct sock *sk, u32 bw, int gain)
{
	struct tcp_sock *tp = tcp_sk(sk);
	struct bbr *bbr = inet_csk_ca(sk);
	unsigned long rate = bbr_bw_to_pacing_rate(sk, bw, gain);

	if (unlikely(!bbr->has_seen_rtt && tp->srtt_us))
		bbr_init_pacing_rate_from_rtt(sk);
	if (bbr_full_bw_reached(sk) || rate > sk->sk_pacing_rate)
		sk->sk_pacing_rate = rate;
}

static u32 bbr_min_tso_segs(struct sock *sk)
{
	return sk->sk_pacing_rate < (bbr_min_tso_rate >> 3) ? 1 : 2;
}

static u32 bbr_tso_segs_goal(struct sock *sk)
{
	struct tcp_sock *tp = tcp_sk(sk);
	u32 segs, bytes;

	if (!tp->mss_cache)
		return 1;
	bytes = min_t(u32, sk->sk_pacing_rate >> 10,
		      GSO_MAX_SIZE - 1 - MAX_TCP_HEADER);
	segs = max_t(u32, bytes / tp->mss_cache, bbr_min_tso_segs(sk));

	return min(segs, 0x7FU);
}

static void bbr_save_cwnd(struct sock *sk)
{
	struct tcp_sock *tp = tcp_sk(sk);
	struct bbr *bbr = inet_csk_ca(sk);

	if (bbr->prev_ca_state < TCP_CA_Recovery && bbr->mode != BBR_PROBE_RTT)
		bbr->prior_cwnd = tp->snd_cwnd;
	else
		bbr->prior_cwnd = max(bbr->prior_cwnd, tp->snd_cwnd);
}

static void bbr_cwnd_event(struct sock *sk, enum tcp_ca_event event)
{
	struct tcp_sock *tp = tcp_sk(sk);
	struct bbr *bbr = inet_csk_ca(sk);

	if (event == CA_EVENT_TX_START && tp->app_limited) {
		bbr->idle_restart = 1;
		bbr->ack_epoch_mstamp = tp->tcp_mstamp;
		bbr->ack_epoch_acked = 0;
		if (bbr->mode == BBR_PROBE_BW)
			bbr_set_pacing_rate(sk, bbr_bw(sk), BBR_UNIT);
		else if (bbr->mode == BBR_PROBE_RTT)
			bbr_check_probe_rtt_done(sk);
	}
}

static u32 bbr_bdp(struct sock *sk, u32 bw, int gain)
{
	struct bbr *bbr = inet_csk_ca(sk);
	u64 w;

	if (unlikely(bbr->min_rtt_us == ~0U))
		return TCP_INIT_CWND;

	w = (u64)bw * bbr->min_rtt_us;
	if (unlikely(w > (~0ULL >> 10)))
		w = (w >> BBR_SCALE) * gain;
	else
		w = (w * gain) >> BBR_SCALE;

	return (u32)min_t(u64, (w + BW_UNIT - 1) >> BW_SCALE, U32_MAX - 1);
}

static u32 bbr_quantization_budget(struct sock *sk, u32 cwnd)
{
	struct bbr *bbr = inet_csk_ca(sk);

	cwnd += 3 * bbr_tso_segs_goal(sk);
	cwnd = (cwnd + 1) & ~1U;
	if (bbr->mode == BBR_PROBE_BW && bbr->cycle_idx == BBR_BW_PROBE_UP)
		cwnd += 2;

	return cwnd;
}

static u32 bbr_inflight(struct sock *sk, u32 bw, int gain)
{
	u32 inflight;

	inflight = bbr_bdp(sk, bw, gain);
	inflight = bbr_quantization_budget(sk, inflight);

	return inflight;
}

static u32 bbr_packets_in_net_at_edt(struct sock *sk, u32 inflight_now)
{
	return inflight_now;
}

static u32 bbr_ack_aggregation_cwnd(struct sock *sk)
{
	u32 max_aggr_cwnd, aggr_cwnd = 0;

	if (bbr_extra_acked_gain && bbr_full_bw_reached(sk)) {
		max_aggr_cwnd = ((u64)bbr_bw(sk) * bbr_extra_acked_max_us)
				>> BW_SCALE;
		aggr_cwnd = (bbr_extra_acked_gain * bbr_extra_acked(sk))
			    >> BBR_SCALE;
		aggr_cwnd = min(aggr_cwnd, max_aggr_cwnd);
	}

	return aggr_cwnd;
}

/* BBRv3: Apply 15% headroom across CRUISE (2..6) and PROBE_RTT;
 * release headroom during PROBE_UP (0), PROBE_DOWN (1), and REFILL (7).
 */
static u32 bbr_bound_cwnd_for_inflight_model(struct sock *sk, u32 cwnd)
{
	struct bbr *bbr = inet_csk_ca(sk);
	u32 cap = ~0U;

	if (bbr->mode == BBR_PROBE_BW &&
	    (bbr->cycle_idx == BBR_BW_PROBE_UP ||
	     bbr->cycle_idx == BBR_BW_PROBE_DOWN ||
	     bbr->cycle_idx == BBR_BW_PROBE_REFILL)) {
		cap = bbr->inflight_hi;
	} else if (bbr->mode == BBR_PROBE_RTT ||
		   (bbr->mode == BBR_PROBE_BW &&
		    bbr->cycle_idx >= BBR_BW_PROBE_CRUISE &&
		    bbr->cycle_idx < BBR_BW_PROBE_REFILL)) {
		if (bbr->inflight_hi != ~0U) {
			u32 headroom = ((u64)bbr->inflight_hi *
					bbr_inflight_headroom) >> BBR_SCALE;
			cap = max_t(u32,
				    bbr->inflight_hi > headroom ?
					bbr->inflight_hi - headroom : 0,
				    bbr_cwnd_min_target);
		}
	} else {
		cap = bbr->inflight_hi;
	}
	cap = min(cap, bbr->inflight_lo);
	cap = max_t(u32, cap, bbr_cwnd_min_target);
	return min(cwnd, cap);
}

/* BBRv3: Probe RTT cwnd is 0.5 * BDP bounded by bbr_cwnd_min_target */
static u32 bbr_probe_rtt_cwnd(struct sock *sk)
{
	if (bbr_probe_rtt_cwnd_gain == 0)
		return bbr_cwnd_min_target;
	return max_t(u32, bbr_cwnd_min_target,
		     bbr_bdp(sk, bbr_max_bw(sk), bbr_probe_rtt_cwnd_gain));
}

static bool bbr_set_cwnd_to_recover_or_restore(
	struct sock *sk, const struct rate_sample *rs, u32 acked, u32 *new_cwnd)
{
	struct tcp_sock *tp = tcp_sk(sk);
	struct bbr *bbr = inet_csk_ca(sk);
	u8 prev_state = bbr->prev_ca_state, state = inet_csk(sk)->icsk_ca_state;
	u32 cwnd = tp->snd_cwnd;

	if (rs->losses > 0)
		cwnd = max_t(s32, cwnd - rs->losses, 1);

	if (state == TCP_CA_Recovery && prev_state != TCP_CA_Recovery) {
		bbr->packet_conservation = 1;
		bbr->next_rtt_delivered = tp->delivered;
		cwnd = tcp_packets_in_flight(tp) + acked;
	} else if (prev_state >= TCP_CA_Recovery && state < TCP_CA_Recovery) {
		cwnd = max(cwnd, bbr->prior_cwnd);
		bbr->packet_conservation = 0;
	}
	bbr->prev_ca_state = state;

	if (bbr->packet_conservation) {
		*new_cwnd = max(cwnd, tcp_packets_in_flight(tp) + acked);
		return true;
	}
	*new_cwnd = cwnd;
	return false;
}

static void bbr_set_cwnd(struct sock *sk, const struct rate_sample *rs,
			 u32 acked, u32 bw, int gain)
{
	struct tcp_sock *tp = tcp_sk(sk);
	struct bbr *bbr = inet_csk_ca(sk);
	u32 cwnd = tp->snd_cwnd, target_cwnd = 0;

	if (!acked)
		goto done;

	if (bbr_set_cwnd_to_recover_or_restore(sk, rs, acked, &cwnd))
		goto done;

	target_cwnd = bbr_bdp(sk, bw, gain);
	target_cwnd += bbr_ack_aggregation_cwnd(sk);
	target_cwnd = bbr_quantization_budget(sk, target_cwnd);

	if (bbr_full_bw_reached(sk))
		cwnd = min(cwnd + acked, target_cwnd);
	else if (cwnd < target_cwnd || tp->delivered < TCP_INIT_CWND)
		cwnd = cwnd + acked;

	cwnd = bbr_bound_cwnd_for_inflight_model(sk, cwnd);
	cwnd = max(cwnd, bbr_cwnd_min_target);

done:
	tp->snd_cwnd = min(cwnd, tp->snd_cwnd_clamp);
	if (bbr->mode == BBR_PROBE_RTT)
		tp->snd_cwnd = min(tp->snd_cwnd, bbr_probe_rtt_cwnd(sk));
}

static void bbr_update_latest_delivery_signals(struct sock *sk,
					       const struct rate_sample *rs)
{
	struct tcp_sock *tp = tcp_sk(sk);
	struct bbr *bbr = inet_csk_ca(sk);
	u32 bw;

	bbr->loss_round_start = 0;
	if (rs->delivered <= 0 || rs->interval_us <= 0)
		return;

	bw = bbr_bw_sample(rs);
	if (bw > bbr->bw_latest)
		bbr->bw_latest = bw;
	if ((u32)rs->delivered > bbr->inflight_latest)
		bbr->inflight_latest = (u32)rs->delivered;

	if (!before(rs->prior_delivered, bbr->loss_round_delivered)) {
		bbr->loss_round_delivered = tp->delivered;
		bbr->loss_round_start = 1;
	}
}

/* BBRv3: Flag high-loss (>=2%) events; defer beta=0.7 decrease to loss round end */
static void bbr_note_loss(struct sock *sk, const struct rate_sample *rs)
{
	struct bbr *bbr = inet_csk_ca(sk);
	u32 denom;
	bool is_high_loss;

	if (rs->losses <= 0)
		return;

	bbr->loss_in_round = 1;
	denom = max_t(u32, rs->prior_in_flight, rs->acked_sacked + rs->losses);
	is_high_loss = denom > 0 &&
		(u64)rs->losses * BBR_UNIT >= (u64)denom * bbr_loss_thresh;
	if (!is_high_loss)
		return;

	bbr->full_loss_cnt = min_t(u32, bbr->full_loss_cnt + 1, 15);
	if (bbr->mode == BBR_PROBE_BW && bbr->cycle_idx == BBR_BW_PROBE_UP) {
		bbr->loss_in_cycle = 1;
		bbr->inflight_hi = max_t(u32,
			bbr_inflight(sk, bbr_max_bw(sk), BBR_UNIT),
			rs->prior_in_flight);
	} else {
		bbr->loss_in_round_high = 1;
	}
}

/* BBRv3: Allow inflight_hi to grow upward during loss-free PROBE_UP rounds */
static void bbr_adapt_upper_bounds(struct sock *sk)
{
	struct bbr *bbr = inet_csk_ca(sk);
	u32 growth, max_target;

	if (bbr->mode != BBR_PROBE_BW || bbr->cycle_idx != BBR_BW_PROBE_UP ||
	    !bbr->round_start || bbr->loss_in_round || bbr->loss_in_cycle)
		return;

	bbr->bw_probe_up_rounds = min_t(u32, bbr->bw_probe_up_rounds + 1, 31);
	bbr->bw_probe_up_cnt = max_t(u32, bbr->bw_probe_up_rounds, 1U);
	if (bbr->inflight_hi == ~0U)
		return;

	growth = max_t(u32, bbr->inflight_hi >> 2, 2U);
	max_target = bbr_inflight(sk, bbr_max_bw(sk), bbr_cwnd_gain);
	if (bbr->inflight_hi > ~0U - growth)
		bbr->inflight_hi = ~0U;
	else
		bbr->inflight_hi += growth;
	if (bbr->inflight_hi >= max_target)
		bbr->inflight_hi = ~0U;
}

/* BBRv3: Apply multiplicative decrease (beta = 0.7) at most once per loss round */
static void bbr_advance_loss_round(struct sock *sk)
{
	struct tcp_sock *tp = tcp_sk(sk);
	struct bbr *bbr = inet_csk_ca(sk);

	if (!bbr->loss_round_start)
		return;

	if (bbr->loss_in_round_high) {
		u32 max_bw = bbr_max_bw(sk);
		u32 inflight_base = max(tp->snd_cwnd, bbr->inflight_latest);

		if (max_bw > 0) {
			u32 bw_floor = max_t(u32, bbr->bw_latest, 1U);

			if (bbr->bw_lo == ~0U)
				bbr->bw_lo = max_bw;
			bbr->bw_lo = max_t(u32,
				((u64)bbr->bw_lo * bbr_beta) >> BBR_SCALE,
				bw_floor);
		}
		if (bbr->inflight_lo == ~0U)
			bbr->inflight_lo = max_t(u32, inflight_base,
						 bbr_cwnd_min_target);
		bbr->inflight_lo = max_t(u32,
			((u64)bbr->inflight_lo * bbr_beta) >> BBR_SCALE,
			max_t(u32, bbr->inflight_latest, bbr_cwnd_min_target));
	}

	bbr->bw_latest = 0;
	bbr->inflight_latest = 0;
	bbr->loss_in_round = 0;
	bbr->loss_in_round_high = 0;
	bbr->full_loss_cnt = 0;
}

static bool bbr_is_next_cycle_phase(struct sock *sk,
				    const struct rate_sample *rs)
{
	struct tcp_sock *tp = tcp_sk(sk);
	struct bbr *bbr = inet_csk_ca(sk);
	bool is_full_length =
		tcp_stamp_us_delta(tp->delivered_mstamp, bbr->cycle_mstamp) >
		bbr->min_rtt_us;
	u32 inflight, bw;

	if (bbr->pacing_gain == BBR_UNIT)
		return is_full_length;

	inflight = bbr_packets_in_net_at_edt(sk, rs->prior_in_flight);
	bw = bbr_max_bw(sk);

	if (bbr->pacing_gain > BBR_UNIT) {
		/* PROBE_UP: exit immediately on high loss, else wait >=1 round */
		if (bbr->loss_in_cycle)
			return true;
		if (!is_full_length)
			return false;
		if (bbr->inflight_hi != ~0U &&
		    bbr->bw_probe_up_rounds >= 1 &&
		    inflight >= bbr->inflight_hi)
			return true;
		return rs->losses ||
			inflight >= bbr_inflight(sk, bw, bbr->pacing_gain);
	}

	/* BBR_BW_PROBE_DOWN: drain until inflight <= 1.0 * BDP */
	return is_full_length ||
		inflight <= bbr_inflight(sk, bw, BBR_UNIT);
}

static void bbr_advance_cycle_phase(struct sock *sk)
{
	struct tcp_sock *tp = tcp_sk(sk);
	struct bbr *bbr = inet_csk_ca(sk);

	bbr->cycle_idx = (bbr->cycle_idx + 1) & (CYCLE_LEN - 1);
	bbr->cycle_mstamp = tp->delivered_mstamp;
	if (bbr->cycle_idx == BBR_BW_PROBE_UP) {
		/* Reset lower bounds and probe state when entering PROBE_UP */
		bbr->bw_lo = ~0U;
		bbr->inflight_lo = ~0U;
		bbr->loss_in_cycle = 0;
		bbr->bw_probe_up_rounds = 0;
		bbr->bw_probe_up_cnt = ~0U;
		bbr->ack_phase = BBR_ACKS_PROBE_STARTING;
	} else if (bbr->cycle_idx == BBR_BW_PROBE_DOWN) {
		bbr->ack_phase = BBR_ACKS_PROBE_STOPPING;
	} else if (bbr->cycle_idx == BBR_BW_PROBE_REFILL) {
		bbr->ack_phase = BBR_ACKS_REFILLING;
	} else {
		bbr->ack_phase = BBR_ACKS_INIT;
	}
}

static void bbr_update_cycle_phase(struct sock *sk,
				   const struct rate_sample *rs)
{
	struct bbr *bbr = inet_csk_ca(sk);

	if (bbr->mode == BBR_PROBE_BW && bbr_is_next_cycle_phase(sk, rs))
		bbr_advance_cycle_phase(sk);
}

static void bbr_reset_startup_mode(struct sock *sk)
{
	struct bbr *bbr = inet_csk_ca(sk);

	bbr->mode = BBR_STARTUP;
	bbr->ack_phase = BBR_ACKS_INIT;
}

static void bbr_reset_probe_bw_mode(struct sock *sk)
{
	struct bbr *bbr = inet_csk_ca(sk);

	bbr->mode = BBR_PROBE_BW;
	bbr->cycle_idx = CYCLE_LEN - 1 - prandom_u32_max(bbr_cycle_rand);
	bbr_advance_cycle_phase(sk);
}

static void bbr_reset_mode(struct sock *sk)
{
	if (!bbr_full_bw_reached(sk))
		bbr_reset_startup_mode(sk);
	else
		bbr_reset_probe_bw_mode(sk);
}

static void bbr_reset_lt_bw_sampling_interval(struct sock *sk)
{
	struct tcp_sock *tp = tcp_sk(sk);
	struct bbr *bbr = inet_csk_ca(sk);

	bbr->lt_last_stamp = div_u64(tp->delivered_mstamp, USEC_PER_MSEC);
	bbr->lt_last_delivered = tp->delivered;
	bbr->lt_last_lost = tp->lost;
	bbr->lt_rtt_cnt = 0;
}

static void bbr_reset_lt_bw_sampling(struct sock *sk)
{
	struct bbr *bbr = inet_csk_ca(sk);

	bbr->lt_bw = 0;
	bbr->lt_use_bw = 0;
	bbr->lt_is_sampling = false;
	bbr_reset_lt_bw_sampling_interval(sk);
}

static void bbr_lt_bw_interval_done(struct sock *sk, u32 bw)
{
	struct bbr *bbr = inet_csk_ca(sk);
	u32 diff;

	if (bbr->lt_bw) {
		diff = abs(bw - bbr->lt_bw);
		if ((diff * BBR_UNIT <= bbr_lt_bw_ratio * bbr->lt_bw) ||
		    (bbr_rate_bytes_per_sec(sk, diff, BBR_UNIT) <=
		     bbr_lt_bw_diff)) {
			bbr->lt_bw = (bw + bbr->lt_bw) >> 1;
			bbr->lt_use_bw = 1;
			bbr->pacing_gain = BBR_UNIT;
			bbr->lt_rtt_cnt = 0;
			return;
		}
	}
	bbr->lt_bw = bw;
	bbr_reset_lt_bw_sampling_interval(sk);
}

static void bbr_lt_bw_sampling(struct sock *sk, const struct rate_sample *rs)
{
	struct tcp_sock *tp = tcp_sk(sk);
	struct bbr *bbr = inet_csk_ca(sk);
	u32 lost, delivered;
	u64 bw;
	u32 t;

	if (bbr->lt_use_bw) {
		if (bbr->mode == BBR_PROBE_BW && bbr->round_start &&
		    ++bbr->lt_rtt_cnt >= bbr_lt_bw_max_rtts) {
			bbr_reset_lt_bw_sampling(sk);
			bbr_reset_probe_bw_mode(sk);
		}
		return;
	}

	if (!bbr->lt_is_sampling) {
		if (!rs->losses)
			return;
		bbr_reset_lt_bw_sampling_interval(sk);
		bbr->lt_is_sampling = true;
	}

	if (rs->is_app_limited) {
		bbr_reset_lt_bw_sampling(sk);
		return;
	}

	if (bbr->round_start)
		bbr->lt_rtt_cnt++;
	if (bbr->lt_rtt_cnt < bbr_lt_intvl_min_rtts)
		return;
	if (bbr->lt_rtt_cnt > 4 * bbr_lt_intvl_min_rtts) {
		bbr_reset_lt_bw_sampling(sk);
		return;
	}

	if (!rs->losses)
		return;

	lost = tp->lost - bbr->lt_last_lost;
	delivered = tp->delivered - bbr->lt_last_delivered;
	if (!delivered || (lost << BBR_SCALE) < bbr_lt_loss_thresh * delivered)
		return;

	t = div_u64(tp->delivered_mstamp, USEC_PER_MSEC) - bbr->lt_last_stamp;
	if ((s32)t < 1)
		return;
	if (t >= ~0U / USEC_PER_MSEC) {
		bbr_reset_lt_bw_sampling(sk);
		return;
	}
	t *= USEC_PER_MSEC;
	bw = (u64)delivered * BW_UNIT;
	do_div(bw, t);
	bbr_lt_bw_interval_done(sk, min_t(u64, bw, U32_MAX));
}

static void bbr_update_bw(struct sock *sk, const struct rate_sample *rs)
{
	struct tcp_sock *tp = tcp_sk(sk);
	struct bbr *bbr = inet_csk_ca(sk);
	u32 bw;

	bbr->round_start = 0;
	if (rs->delivered < 0 || rs->interval_us <= 0)
		return;

	if (!before(rs->prior_delivered, bbr->next_rtt_delivered)) {
		bbr->next_rtt_delivered = tp->delivered;
		bbr->rtt_cnt++;
		bbr->round_start = 1;
		bbr->packet_conservation = 0;
	}

	bbr_lt_bw_sampling(sk, rs);

	bw = bbr_bw_sample(rs);
	if (!rs->is_app_limited || bw >= bbr_max_bw(sk))
		minmax_running_max(&bbr->bw, bbr_bw_rtts, bbr->rtt_cnt, bw);
}

static void bbr_update_ack_aggregation(struct sock *sk,
				       const struct rate_sample *rs)
{
	u32 epoch_us, expected_acked, extra_acked;
	struct bbr *bbr = inet_csk_ca(sk);
	struct tcp_sock *tp = tcp_sk(sk);

	if (!bbr_extra_acked_gain || rs->acked_sacked <= 0 ||
	    rs->delivered < 0 || rs->interval_us <= 0)
		return;

	if (bbr->round_start) {
		bbr->extra_acked_win_rtts = min_t(u32, 0x1FU,
						  bbr->extra_acked_win_rtts + 1);
		if (bbr->extra_acked_win_rtts >= bbr_extra_acked_win_rtts) {
			bbr->extra_acked_win_rtts = 0;
			bbr->extra_acked_win_idx = bbr->extra_acked_win_idx ?
						   0 : 1;
			bbr->extra_acked[bbr->extra_acked_win_idx] = 0;
		}
	}

	epoch_us = tcp_stamp_us_delta(tp->delivered_mstamp,
				      bbr->ack_epoch_mstamp);
	expected_acked = ((u64)bbr_bw(sk) * epoch_us) >> BW_SCALE;

	if (bbr->ack_epoch_acked <= expected_acked ||
	    (bbr->ack_epoch_acked + rs->acked_sacked >=
	     bbr_ack_epoch_acked_reset_thresh)) {
		bbr->ack_epoch_acked = 0;
		bbr->ack_epoch_mstamp = tp->delivered_mstamp;
		expected_acked = 0;
	}

	bbr->ack_epoch_acked = min_t(u32, 0xFFFFF,
				     bbr->ack_epoch_acked + rs->acked_sacked);
	extra_acked = bbr->ack_epoch_acked - expected_acked;
	extra_acked = min(extra_acked, tp->snd_cwnd);
	if (extra_acked > bbr->extra_acked[bbr->extra_acked_win_idx])
		bbr->extra_acked[bbr->extra_acked_win_idx] = extra_acked;
}

static void bbr_check_full_bw_reached(struct sock *sk,
				      const struct rate_sample *rs)
{
	struct bbr *bbr = inet_csk_ca(sk);
	u32 bw_thresh, denom;

	/* BBRv3: Exit STARTUP early if sustained >=2% packet loss occurs */
	denom = max_t(u32, rs->prior_in_flight, rs->acked_sacked + rs->losses);
	if (bbr->mode == BBR_STARTUP &&
	    !bbr_full_bw_reached(sk) &&
	    bbr->full_loss_cnt >= bbr_full_loss_cnt &&
	    rs->losses > 0 && denom > 0 &&
	    (u64)rs->losses * BBR_UNIT >= (u64)denom * bbr_loss_thresh) {
		bbr->full_bw_reached = 1;
		bbr->inflight_hi = max_t(u32,
			bbr_bdp(sk, bbr_max_bw(sk), bbr_cwnd_gain),
			rs->prior_in_flight);
		return;
	}

	if (bbr_full_bw_reached(sk) || !bbr->round_start || rs->is_app_limited)
		return;

	bw_thresh = (u64)bbr->full_bw * bbr_full_bw_thresh >> BBR_SCALE;
	if (bbr_max_bw(sk) >= bw_thresh) {
		bbr->full_bw = bbr_max_bw(sk);
		bbr->full_bw_cnt = 0;
		return;
	}
	++bbr->full_bw_cnt;
	bbr->full_bw_reached = bbr->full_bw_cnt >= bbr_full_bw_cnt;
}

static void bbr_check_drain(struct sock *sk, const struct rate_sample *rs)
{
	struct bbr *bbr = inet_csk_ca(sk);

	if (bbr->mode == BBR_STARTUP && bbr_full_bw_reached(sk)) {
		bbr->mode = BBR_DRAIN;
		tcp_sk(sk)->snd_ssthresh =
				bbr_inflight(sk, bbr_max_bw(sk), BBR_UNIT);
	}
	if (bbr->mode == BBR_DRAIN &&
	    bbr_packets_in_net_at_edt(sk, tcp_packets_in_flight(tcp_sk(sk))) <=
	    bbr_inflight(sk, bbr_max_bw(sk), BBR_UNIT))
		bbr_reset_probe_bw_mode(sk);
}

static void bbr_check_probe_rtt_done(struct sock *sk)
{
	struct tcp_sock *tp = tcp_sk(sk);
	struct bbr *bbr = inet_csk_ca(sk);

	if (!(bbr->probe_rtt_done_stamp &&
	      after(tcp_jiffies32, bbr->probe_rtt_done_stamp)))
		return;

	bbr->min_rtt_stamp = tcp_jiffies32;
	tp->snd_cwnd = max(tp->snd_cwnd, bbr->prior_cwnd);
	bbr_reset_mode(sk);
}

/* Unified 10-second min_rtt filter & PROBE_RTT window (no 5s/10s mismatch) */
static void bbr_update_min_rtt(struct sock *sk, const struct rate_sample *rs)
{
	struct tcp_sock *tp = tcp_sk(sk);
	struct bbr *bbr = inet_csk_ca(sk);
	bool filter_expired;

	filter_expired = after(tcp_jiffies32,
			       bbr->min_rtt_stamp + bbr_min_rtt_win_sec * HZ);
	if (rs->rtt_us >= 0 &&
	    (rs->rtt_us <= bbr->min_rtt_us || filter_expired)) {
		bbr->min_rtt_us = rs->rtt_us;
		bbr->min_rtt_stamp = tcp_jiffies32;
	}

	if (bbr_probe_rtt_mode_ms > 0 && filter_expired &&
	    !bbr->idle_restart && bbr->mode != BBR_PROBE_RTT) {
		bbr->mode = BBR_PROBE_RTT;
		bbr_save_cwnd(sk);
		bbr->probe_rtt_done_stamp = 0;
	}

	if (bbr->mode == BBR_PROBE_RTT) {
		tp->app_limited =
			(tp->delivered + tcp_packets_in_flight(tp)) ? : 1;
		if (!bbr->probe_rtt_done_stamp &&
		    tcp_packets_in_flight(tp) <= bbr_probe_rtt_cwnd(sk)) {
			bbr->probe_rtt_done_stamp = tcp_jiffies32 +
				msecs_to_jiffies(bbr_probe_rtt_mode_ms);
			bbr->probe_rtt_round_done = 0;
			bbr->next_rtt_delivered = tp->delivered;
		} else if (bbr->probe_rtt_done_stamp) {
			if (bbr->round_start)
				bbr->probe_rtt_round_done = 1;
			if (bbr->probe_rtt_round_done)
				bbr_check_probe_rtt_done(sk);
		}
	}
	if (rs->delivered > 0)
		bbr->idle_restart = 0;
}

static void bbr_update_gains(struct sock *sk)
{
	struct bbr *bbr = inet_csk_ca(sk);

	switch (bbr->mode) {
	case BBR_STARTUP:
		bbr->pacing_gain = bbr_high_gain;
		bbr->cwnd_gain	 = bbr_high_gain;
		break;
	case BBR_DRAIN:
		bbr->pacing_gain = bbr_drain_gain;
		bbr->cwnd_gain	 = bbr_high_gain;
		break;
	case BBR_PROBE_BW:
		bbr->pacing_gain = bbr->lt_use_bw ?
			BBR_UNIT : bbr_pacing_gain[bbr->cycle_idx];
		bbr->cwnd_gain	 = bbr_cwnd_gain;
		break;
	case BBR_PROBE_RTT:
		bbr->pacing_gain = BBR_UNIT;
		bbr->cwnd_gain	 = BBR_UNIT;
		break;
	default:
		WARN_ONCE(1, "BBR bad mode: %u\n", bbr->mode);
		break;
	}
}

static void bbr_update_model(struct sock *sk, const struct rate_sample *rs)
{
	bbr_update_latest_delivery_signals(sk, rs);
	bbr_update_bw(sk, rs);
	bbr_update_ack_aggregation(sk, rs);
	bbr_note_loss(sk, rs);
	bbr_adapt_upper_bounds(sk);
	bbr_update_cycle_phase(sk, rs);
	bbr_check_full_bw_reached(sk, rs);
	bbr_check_drain(sk, rs);
	bbr_update_min_rtt(sk, rs);
	bbr_advance_loss_round(sk);
	bbr_update_gains(sk);
}

static void bbr_main(struct sock *sk, const struct rate_sample *rs)
{
	struct bbr *bbr = inet_csk_ca(sk);
	u32 bw;

	bbr_update_model(sk, rs);

	bw = bbr_bw(sk);
	bbr_set_pacing_rate(sk, bw, bbr->pacing_gain);
	bbr_set_cwnd(sk, rs, rs->acked_sacked, bw, bbr->cwnd_gain);
}

static void bbr_reset_congestion_bounds(struct sock *sk)
{
	struct bbr *bbr = inet_csk_ca(sk);

	bbr->bw_lo = ~0U;
	bbr->bw_latest = 0;
	bbr->inflight_lo = ~0U;
	bbr->inflight_hi = ~0U;
	bbr->inflight_latest = 0;
	bbr->bw_probe_up_cnt = ~0U;
	bbr->bw_probe_up_rounds = 0;
}

static void bbr_init(struct sock *sk)
{
	struct tcp_sock *tp = tcp_sk(sk);
	struct bbr *bbr = inet_csk_ca(sk);

	bbr->prior_cwnd = 0;
	tp->snd_ssthresh = TCP_INFINITE_SSTHRESH;
	bbr->rtt_cnt = 0;
	bbr->next_rtt_delivered = 0;
	bbr->loss_round_delivered = tp->delivered;
	bbr->prev_ca_state = TCP_CA_Open;
	bbr->packet_conservation = 0;

	bbr->probe_rtt_done_stamp = 0;
	bbr->probe_rtt_round_done = 0;
	bbr->min_rtt_us = tcp_min_rtt(tp);
	bbr->min_rtt_stamp = tcp_jiffies32;

	minmax_reset(&bbr->bw, bbr->rtt_cnt, 0);

	bbr->has_seen_rtt = 0;
	bbr_init_pacing_rate_from_rtt(sk);

	bbr->round_start = 0;
	bbr->idle_restart = 0;
	bbr->full_bw_reached = 0;
	bbr->full_bw = 0;
	bbr->full_bw_cnt = 0;
	bbr->full_loss_cnt = 0;
	bbr->loss_in_round = 0;
	bbr->loss_in_round_high = 0;
	bbr->loss_in_cycle = 0;
	bbr->loss_round_start = 0;
	bbr->cycle_mstamp = 0;
	bbr->cycle_idx = 0;
	bbr->unused_a = 0;
	bbr->unused_b = 0;
	bbr_reset_lt_bw_sampling(sk);
	bbr_reset_startup_mode(sk);
	bbr_reset_congestion_bounds(sk);

	bbr->ack_epoch_mstamp = tp->tcp_mstamp;
	bbr->ack_epoch_acked = 0;
	bbr->extra_acked_win_rtts = 0;
	bbr->extra_acked_win_idx = 0;
	bbr->extra_acked[0] = 0;
	bbr->extra_acked[1] = 0;

	cmpxchg(&sk->sk_pacing_status, SK_PACING_NONE, SK_PACING_NEEDED);
}

static u32 bbr_sndbuf_expand(struct sock *sk)
{
	return 3;
}

static u32 bbr_undo_cwnd(struct sock *sk)
{
	struct bbr *bbr = inet_csk_ca(sk);

	bbr->full_bw = 0;
	bbr->full_bw_cnt = 0;
	bbr->loss_in_cycle = 0;
	bbr->loss_in_round_high = 0;
	bbr_reset_lt_bw_sampling(sk);
	bbr->inflight_hi = ~0U;
	bbr->inflight_lo = ~0U;
	bbr->bw_lo = ~0U;
	return tcp_sk(sk)->snd_cwnd;
}

static u32 bbr_ssthresh(struct sock *sk)
{
	bbr_save_cwnd(sk);
	return tcp_sk(sk)->snd_ssthresh;
}

static size_t bbr_get_info(struct sock *sk, u32 ext, int *attr,
			   union tcp_cc_info *info)
{
	if (ext & (1 << (INET_DIAG_BBRINFO - 1)) ||
	    ext & (1 << (INET_DIAG_VEGASINFO - 1))) {
		struct tcp_sock *tp = tcp_sk(sk);
		struct bbr *bbr = inet_csk_ca(sk);
		u64 bw = bbr_bw(sk);

		bw = bw * tp->mss_cache * USEC_PER_SEC >> BW_SCALE;
		memset(&info->bbr, 0, sizeof(info->bbr));
		info->bbr.bbr_bw_lo		= (u32)bw;
		info->bbr.bbr_bw_hi		= (u32)(bw >> 32);
		info->bbr.bbr_min_rtt		= bbr->min_rtt_us;
		info->bbr.bbr_pacing_gain	= bbr->pacing_gain;
		info->bbr.bbr_cwnd_gain		= bbr->cwnd_gain;
		*attr = INET_DIAG_BBRINFO;
		return sizeof(info->bbr);
	}
	return 0;
}

static void bbr_set_state(struct sock *sk, u8 new_state)
{
	struct bbr *bbr = inet_csk_ca(sk);

	if (new_state == TCP_CA_Loss) {
		struct rate_sample rs = { .losses = 1 };

		bbr->prev_ca_state = TCP_CA_Loss;
		bbr->full_bw = 0;
		bbr->round_start = 1;
		bbr->loss_in_round = 1;
		bbr->loss_in_round_high = 1;
		bbr_lt_bw_sampling(sk, &rs);
	}
}

static struct tcp_congestion_ops tcp_bbr_cong_ops __read_mostly = {
	.flags		= TCP_CONG_NON_RESTRICTED,
	.name		= "bbr",
	.owner		= THIS_MODULE,
	.init		= bbr_init,
	.cong_control	= bbr_main,
	.cwnd_event	= bbr_cwnd_event,
	.ssthresh	= bbr_ssthresh,
	.tso_segs_goal	= bbr_tso_segs_goal,
	.get_info	= bbr_get_info,
	.undo_cwnd	= bbr_undo_cwnd,
	.set_state	= bbr_set_state,
	.sndbuf_expand	= bbr_sndbuf_expand,
};

static int __init bbr_register(void)
{
	BUILD_BUG_ON(sizeof(struct bbr) > ICSK_CA_PRIV_SIZE);
	BUILD_BUG_ON(sizeof(struct bbr) >
		     sizeof(((struct inet_connection_sock *)0)->icsk_ca_priv));
	return tcp_register_congestion_control(&tcp_bbr_cong_ops);
}

static void __exit bbr_unregister(void)
{
	tcp_unregister_congestion_control(&tcp_bbr_cong_ops);
}

module_init(bbr_register);
module_exit(bbr_unregister);

MODULE_AUTHOR("Van Jacobson <vanj@google.com>");
MODULE_AUTHOR("Neal Cardwell <ncardwell@google.com>");
MODULE_AUTHOR("Yuchung Cheng <ycheng@google.com>");
MODULE_AUTHOR("Soheil Hassas Yeganeh <soheil@google.com>");
MODULE_LICENSE("Dual BSD/GPL");
MODULE_DESCRIPTION("TCP BBRv3 (Bottleneck Bandwidth and RTT)");
MODULE_VERSION("3");
