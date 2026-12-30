#!/system/bin/sh
# ==============================================================================
#  SOVR Hardware Control & LED - Late Service (v4.0 Quantum)
# ==============================================================================
MODDIR=${0%/*}

# Keep kernel sysfs nodes root-writable only (0644); KernelSU WebUI runs as root
for led in /sys/class/leds/hrm_*; do
    [ -f "$led/brightness" ] && chmod 0644 "$led/brightness" 2>/dev/null
    [ -f "$led/max_brightness" ] && chmod 0644 "$led/max_brightness" 2>/dev/null
done

for torch in /sys/class/leds/*torch* /sys/class/leds/*sec1*; do
    [ -f "$torch/brightness" ] && chmod 0644 "$torch/brightness" 2>/dev/null
done

WL_NODE="/sys/module/wakeup/parameters/blocked_wakelocks"
if [ -f "$WL_NODE" ]; then
    chmod 0644 "$WL_NODE" 2>/dev/null
    if [ -f "$MODDIR/wakelocks.conf" ]; then
        CLEAN_WL=$(tr -cd 'a-zA-Z0-9_.,:\-\[\] ' < "$MODDIR/wakelocks.conf")
        printf '%s' "$CLEAN_WL" > "$WL_NODE" 2>/dev/null
    fi
fi

# Restore saved rear RGB LED state (R G B integers in 0..255)
if [ -f "$MODDIR/led.conf" ]; then
    read -r R G B < "$MODDIR/led.conf"
    case "$R $G $B" in
        [0-9]*" "[0-9]*" "[0-9]*)
            RGB_OK=1
            for c in "$R" "$G" "$B"; do
                [ "$c" -ge 0 ] 2>/dev/null && [ "$c" -le 255 ] 2>/dev/null || RGB_OK=0
            done
            if [ "$RGB_OK" -eq 1 ]; then
                [ -f /sys/class/leds/hrm_red/brightness ] && printf '%s' "$R" > /sys/class/leds/hrm_red/brightness 2>/dev/null
                [ -f /sys/class/leds/hrm_green/brightness ] && printf '%s' "$G" > /sys/class/leds/hrm_green/brightness 2>/dev/null
                [ -f /sys/class/leds/hrm_blue/brightness ] && printf '%s' "$B" > /sys/class/leds/hrm_blue/brightness 2>/dev/null
            fi
            ;;
    esac
fi

# Wait for Android boot completion & bpfloader/vendor init before tuning & locks
i=0
while [ "$i" -lt 60 ] && [ "$(getprop sys.boot_completed)" != "1" ]; do
    sleep 1
    i=$((i + 1))
done
sleep 3

# Restore SOVR MM & VM writeback tunables after One UI 6 init.memory.rc
[ -w /proc/sys/vm/compaction_proactiveness ] && printf '20' > /proc/sys/vm/compaction_proactiveness 2>/dev/null
[ -w /proc/sys/vm/watermark_boost_factor ] && printf '15000' > /proc/sys/vm/watermark_boost_factor 2>/dev/null
[ -w /proc/sys/vm/stat_interval ] && printf '15' > /proc/sys/vm/stat_interval 2>/dev/null
[ -w /proc/sys/vm/dirty_writeback_centisecs ] && printf '1500' > /proc/sys/vm/dirty_writeback_centisecs 2>/dev/null
[ -w /proc/sys/vm/dirty_expire_centisecs ] && printf '1000' > /proc/sys/vm/dirty_expire_centisecs 2>/dev/null

# Exynos 9820 Tri-Cluster Topology & Timer Migration (steer bg away from M4 6-7)
[ -w /dev/cpuset/dexopt/cpus ] && printf '0-5' > /dev/cpuset/dexopt/cpus 2>/dev/null
[ -w /dev/cpuset/midground/cpus ] && printf '0-5' > /dev/cpuset/midground/cpus 2>/dev/null
[ -w /proc/sys/kernel/timer_migration ] && printf '0' > /proc/sys/kernel/timer_migration 2>/dev/null

# Dynamic IRQ Affinity Pinning (keep M4 Big cores 6-7 clear of housekeeping IRQs)
pin_irq() {
    pattern="$1"
    cpus="$2"
    grep -iE "$pattern" /proc/interrupts 2>/dev/null | while IFS=: read -r irq _rest; do
        irq=$(printf '%s' "$irq" | tr -d ' \t')
        case "$irq" in
            ''|*[!0-9]*) continue ;;
        esac
        [ -w "/proc/irq/$irq/smp_affinity_list" ] && printf '%s' "$cpus" > "/proc/irq/$irq/smp_affinity_list" 2>/dev/null
    done
}

pin_irq "dhdpcie|ufshcd|ufs-srpmb" "0-3"
pin_irq "18500000\.mali|19030000\.decon_f|19050000\.decon_t|sec_ts" "0-5"

# KSPP / Lynis / Post-Boot Security Locks (applied LAST, 1-way where applicable)
[ -w /proc/sys/net/core/bpf_jit_kallsyms ] && printf '0' > /proc/sys/net/core/bpf_jit_kallsyms 2>/dev/null
[ -w /proc/sys/net/ipv4/conf/all/send_redirects ] && printf '0' > /proc/sys/net/ipv4/conf/all/send_redirects 2>/dev/null
[ -w /proc/sys/net/ipv4/conf/default/send_redirects ] && printf '0' > /proc/sys/net/ipv4/conf/default/send_redirects 2>/dev/null
# Keep kernel.unprivileged_bpf_disabled=0 on Linux 4.14 (lacks CAP_BPF): Android 14
# NetworkStack and netd (libnetd_updatable) require bpf(BPF_OBJ_GET) without
# CAP_SYS_ADMIN; SELinux Enforcing already blocks BPF access for unprivileged apps.
[ -w /proc/sys/kernel/modules_disabled ] && printf '1' > /proc/sys/kernel/modules_disabled 2>/dev/null
