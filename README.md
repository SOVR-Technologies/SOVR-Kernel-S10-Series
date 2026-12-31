<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/sovr_kernel_dark.png">
    <source media="(prefers-color-scheme: light)" srcset="assets/sovr_kernel_light.png">
    <img alt="SOVR Kernel v4.0 Quantum" src="assets/sovr_kernel_light.png" width="100%">
  </picture>
</p>

# SOVR Kernel v4.0 "Quantum" — Samsung Galaxy S10 Series (Exynos 9820)

[![Linux Kernel](https://img.shields.io/badge/Linux-4.14.357-blue.svg)](https://kernel.org/)
[![OpenELA](https://img.shields.io/badge/OpenELA-Extended%20LTS-brightgreen.svg)](https://openela.org/)
[![SoC](https://img.shields.io/badge/SoC-Exynos%209820-red.svg)](https://www.samsung.com/semiconductor/minisite/exynos/products/mobileprocessor/exynos-9-series-9820/)
[![Compiler](https://img.shields.io/badge/Compiler-Clang%2023.1.5%20%2B%20ThinLTO%20--lto--O3-blueviolet.svg)](https://github.com/Neutron-Toolchains)
[![Release](https://img.shields.io/badge/Release-v4.0%20Quantum-success.svg)](https://github.com/SOVR-Technologies/SOVR-Kernel-S10-Series/releases/tag/v4.0)
[![License](https://img.shields.io/badge/License-GPL--2.0-yellow.svg)](https://www.gnu.org/licenses/old-licenses/gpl-2.0.html)
[![Sponsor](https://img.shields.io/badge/Sponsor-GitHub%20Sponsors-ea4aaa.svg?logo=githubsponsors&logoColor=white)](https://github.com/sponsors/ruuiii-tk)

**SOVR Kernel v4.0 "Quantum"** is a hardened, zero-telemetry custom kernel for the **Samsung Galaxy S10+ (`beyond2lte` / Exynos 9820)**, built on top of **OpenELA Extended LTS (`4.14.357`)** and Samsung OSRC sources, compiled with **Neutron / ClangBuiltLinux Clang 23.1.5 + ThinLTO (`--lto-O3`) + LLD**. Engineered around the SOVR Axioms: **Zero OEM Parasitism**, **Memory & Silicon Hardening**, **Post-Quantum Cryptographic Hygiene**, and **Energy Determinism**.

---

## 📱 Device & ROM Compatibility

| Target | Model / ROM | Status | Notes |
| :--- | :--- | :---: | :--- |
| **Galaxy S10+** | `beyond2lte` (`SM-G975F`) — **One UI 6 / 6.1.1 (Android 14)** | **Verified** | Primary development device, live-audited over **37+ hours** on **Apricity ROM** (building on a 7+ day v3.4 baseline) |
| **Galaxy S10 / S10e / S10 5G** | `beyond1lte` / `beyond0lte` / `beyondx` | **Not built yet** | `main` currently ships `beyond2lte` defconfig only |
| **Stock One UI 4.1 / One UI 7–8.5 ports** | Android 12 / Android 15–16 One UI | **Planned (`v4.0.x`)** | Upcoming compatibility validation within the v4.0 series |
| **AOSP / LineageOS (21/22/23)** | Custom AOSP ROMs | **Planned (`v4.0.x`)** | Requires dedicated `blk-crypto` / `dm-default-key` & `binderfs` defconfig on the `los-23.2` branch |

> [!IMPORTANT]
> - **Verified hardware on One UI 6 (Apricity ROM):** Wi-Fi 6 (`bcmdhd`), **TCP BBRv3 + FQ**, Bluetooth, Cirrus Logic `CS47L93` Hi-Fi DAC & speaker/jack audio, USB-C audio, rear `MAX86915` RGB optical LED, camera subsystem, ultrasonic fingerprint, fast charging, deep sleep (**99.3%** M4 residency, `1,576` clean suspend/resume cycles), **SELinux Enforcing**, **SCrypto 2.4 FIPS approved mode**, `KernelSU-Next` + `SuSFS` + `NoMount`, `TTL`/`HL` targets, proactive compaction, and post-boot `modules_disabled=1`.
> - **Always create a full backup of your `boot` partition in TWRP/OrangeFox before flashing.**

---

## 📦 Kernel Variants (`v4.0 "Quantum"`)

| Feature | 🛡️ KSU Variant (`OneUI6`) | 🔒 Stock Clean (`OneUI6-NoKSU`) |
| :--- | :---: | :---: |
| **Package** | `SOVR-Kernel-v4.0-Quantum-OneUI6-beyond2lte.zip` | `SOVR-Kernel-v4.0-Quantum-OneUI6-NoKSU-beyond2lte.zip` |
| **Target Audience** | Root power users, stealth modules, post-boot hardening & WebUI | Banking apps, Play Integrity purists, non-root setups |
| **KernelSU-Next / Stealth** | **v3.4.2** (manual hooks, zero kprobes) + **SuSFS v1.5.5** (non-RKP, 0-log) + **NoMount v24** (built-in) + **`sovr_led` v4.0 Quantum** (`versionCode=400`) | Completely compiled out (`CONFIG_KSU=n`, `CONFIG_NOMOUNT=n`, `0` `ksu_module` files) |
| **Kernel Fingerprint** | `4.14.357-OpenELA+ELTS-SOVR-4.0-Quantum-KSU` | `4.14.357-OpenELA+ELTS-SOVR-4.0-Quantum-NoKSU` |
| **SELinux & FIPS** | Enforcing + SCrypto 2.4 FIPS Approved | Enforcing + SCrypto 2.4 FIPS Approved |

---

## 🆕 Incremental Changelog (`v3.3 → v3.4 → v4.0 "Quantum"`)

### What's New in `v4.0 "Quantum"`
* **Audited TCP BBRv3 + `fq` Pacing:** Fixed the latent 40-byte `icsk_ca_priv` buffer-size mismatch in `include/net/inet_connection_sock.h` (`88 B → 128 B` matching `ICSK_CA_PRIV_SIZE`) and implemented an audited Linux 4.14 **BBRv3** state machine (`2.77×` startup pacing, `0.91×` gentle drain in `PROBE_BW`, `0.5× BDP` `PROBE_RTT` with unified `10 s` `min_rtt` window, `>=2%` loss threshold with `beta=0.7` applied at most once per loss round, upward `inflight_hi` recovery during loss-free `PROBE_UP` rounds, and `15%` headroom across cruising phases). Live-verified over **281 MB RX / 24 MB TX** with **0 errors, 0 drops, and 0 `Connection reset`**.
* **Post-Quantum & KSPP Cryptographic Hygiene:** Enabled **`CONFIG_CRYPTO_SHA3=y`** (NIST FIPS 202 Keccak `sha3-224/256/384/512`, sponge primitive underlying ML-KEM/ML-DSA) and **`CONFIG_CRYPTO_AES_TI=y`** (`aes-fixed-time` cache-timing-resistant AES); disabled `CONFIG_PPP_MPPE=n` to **completely purge legacy RC4 (`CONFIG_CRYPTO_ARC4=n`)** — complementing hardware **AES-256-XTS** (`Exynos FMP`), **BLAKE2s + ChaCha20** CSPRNG, WireGuard 256-bit PSK support, and Android 14 BoringSSL **ML-KEM (`X25519MLKEM768`)** in userspace.
* **KSPP Kernel Hardening & Post-Boot Module Lockdown:** Enabled `CONFIG_LDISC_AUTOLOAD=n`, `CONFIG_BT_HS=n`, `CONFIG_POSIX_MQUEUE=n`, `CONFIG_DEBUG_CREDENTIALS=y`, `CONFIG_DEBUG_NOTIFIERS=y`, and `CONFIG_PANIC_ON_OOPS=y`. In `sovr_led` v4.0 `service.sh` (applied after `sys.boot_completed=1`), enforced permanent 1-way **`kernel.modules_disabled=1`** (`0` `.ko` modules), `net.core.bpf_jit_kallsyms=0`, and `net.ipv4.conf.{all,default}.send_redirects=0` (keeping `unprivileged_bpf_disabled=0` on 4.14 as required by Android 14 `netd`/`NetworkStack`, while SELinux `Enforcing` blocks unprivileged apps).
* **Compiler & Linker (`--lto-O3` + Selective `-O3`):** Enabled LLD ThinLTO backend optimization **`--lto-O3`** (without `--icf=all` to protect FIPS boundary sentinels) and selective **`-O3`** on hot non-FIPS compression/compute paths (`lib/zstd`, `fs/erofs`, `net/wireguard`, `lib/xxhash.o`, `mm/zsmalloc.o`, alongside `lib/lz4`).
* **Exynos 9820 Tri-Cluster Silicon Topology & IRQ Pinning:** Steered background `midground`/`dexopt` cpusets off high-leakage Exynos M4 Big cores (`cpu6-7`), disabled `kernel.timer_migration=0`, relaxed VM writeback/stat intervals (`vm.stat_interval=15`, `dirty_writeback_centisecs=1500`, `dirty_expire_centisecs=1000`), and dynamically pinned routable GIC IRQs (`dhdpcie`/`ufshcd`/`ufs-srpmb` → `0-3`; `mali`/`decon` → `0-5`). Measured result: **21× reduction in M4 `cpu6` WFI time**, **99.3% M4 deep sleep**, and **0 IRQs** on `cpu6-7`.
* **Mali-G76 MP12 C-Level DVFS Override:** Overrode bootloader DTB governor values directly in `drivers/gpu/arm/exynos/backend/gpexbe_devicetree.c` (`highspeed_clock=433000`, `highspeed_load=85`, `highspeed_delay=1`, upper-tier `down_staycount` `9/5/5 → 2/2/1`) and disabled `CONFIG_MALI_EXYNOS_CL_BOOST=n` (`CONFIG_GPU_TRACEPOINTS=y` retained as required by Mali `bv_r32p1`). Measured result: **99.4% idle floor residency at `156 MHz`**, cutting stuck `650–702 MHz` time by **>99.9%**.
* **Broadcom Wi-Fi (`bcmdhd_101_16`), Empty-Slot microSD & 0-Log SuSFS:** Disabled continuous background `logdump_ecntr_enable` / `logdump_rtt_enable`, stripped Samsung Wi-Fi debug/BigData compile flags (`DHD_KERNEL_SCHED_DEBUG`, `DHD_TRACE_WAKE_LOCK`, `DHD_ENABLE_BIGDATA_LOGGING`, `BIGDATA_SOFTAP`, `TPUT_DEBUG_DUMP`, `RTT_DEBUG`, `DHD_PKTDUMP_ROAM`, reduced `CUSTOM_MULTIPLE_PKTLOG_BUF` `4 → 1`), trimmed wakelock timeouts (`MAX_TX_TIMEOUT` `500 → 200 ms`, `DHD_PACKET_TIMEOUT_MS` `100 → 50 ms`), cut empty-slot `mmc0_detect` wakelocks **5×** (`500 → 100 ms` in `_mmc_detect_change` & `mmc_rescan`, measured `102.4 ms/event`), and guarded the final 4 `susfs_prctl.c` `pr_info` calls under `CONFIG_KSU_SUSFS_ENABLE_LOG` for **0** SuSFS dmesg traces.

<details>
<summary><strong>Previous Release Milestones (v3.4 &amp; v3.3 Foundation)</strong></summary>

* **`v3.4`:** Integrated **SuSFS v1.5.5** (non-RKP) + **NoMount v24** (KSU variant); backported `pidfd_open()`, `MADV_COLD`, `MADV_PAGEOUT`, `process_madvise()`, and **Proactive Compaction** (`20` + `watermark_boost_factor=15000`); added `NULL` `memcg` guard and disabled `CONFIG_JUMP_LABEL` under 4.14 ThinLTO+KASLR; backported **18 OpenELA `5.4.303–305`** security/stability fixes; added IPv4 `TTL` / IPv6 `HL` targets; purged **Samsung Knox NCM** and `NET_SUPPORT_DROPDUMP`; removed legacy `CFQ`/`BFQ`, `PROFILING`, `COREDUMP`, and residual OEM debug/snapshot loggers; silenced `qbt2000` timer spam and all-zero `dhd_pcie` DAR dumps; hardened `sovr_led` WebUI & permissions.
* **`v3.3`:** Established **OpenELA 4.14.357 ELTS** + Clang 23.1.5 + ThinLTO base, **Exynos HIU** deadlock fix, **TEO** cpuidle governor, `TASK_IDLE` TrustZone decoupling, **MGLRU + PSI + THP (`madvise`)**, **ZRAM ZSTD 1.5.2**, UFS 2.1 `blk-mq`/`mq-deadline`, Cirrus Logic **CS47L93** 0 dBFS / HPM / warm-reboot fix + USB-C DSD, **MAX86915** rear RGB LED driver, **WireGuard**, and **KernelSU-Next v3.4.2**.

</details>

---

## 🚀 Complete Architecture & Features

### 🛡️ Root, Stealth & Virtual Path Redirection (KSU Variant)
* **KernelSU-Next v3.4.2 (Manual Hooks):** Zero kprobes, zero Kbuild version warnings, clean allowlist/SELinux integration.
* **SuSFS v1.5.5 (Non-RKP, 0-Log):** Full mount/path/kstat/map/overlayfs hiding, uname/cmdline spoofing, `/proc/kallsyms` symbol hiding for `ksu_`/`susfs_`/`ksud`, and complete kernel log silence (`CONFIG_KSU_SUSFS_ENABLE_LOG=n`, including all `susfs_prctl.c` paths).
* **NoMount v24 (Built-in):** Integrated native VFS path redirection subsystem (`CONFIG_NOMOUNT=y`) under `fs/nomount/`. Completely compiled out in the `NoKSU` variant.

### 🔋 Exynos 9820 Stability, Silicon Topology & Energy Determinism
* **Tri-Cluster Topology & Dynamic IRQ Pinning (`sovr_led` v4.0):** Steers background workloads off leaky Exynos M4 Big cores (`midground=0-5`, `timer_migration=0`) and pins routable GIC interrupts (`dhdpcie`/`ufshcd`/`ufs-srpmb` → `0-3`, `mali`/`decon` → `0-5`) — **21× less M4 WFI** and **99.3% M4 deep sleep**.
* **Mali-G76 MP12 Interactive DVFS Tuning:** C-level DT override in `gpexbe_devicetree.c` (`433000 / 85 / 1`, `down_staycount 2/2/1`) + `CONFIG_MALI_EXYNOS_CL_BOOST=n` — **99.4%** residency at `156 MHz`.
* **Exynos HIU Deadlock Fix & Devfreq/QoS Fixes:** Bounded polling loops with safe timeouts and deferred CPD re-enable in `exynos-hiu.c`; unbound `MIF`/`INT` devfreq from `CPU0`; fixed cross-cluster frequency limit leakage in `exynos-ufc.c`.
* **TEO `cpuidle` Governor & `schedutil` Tuning:** Backported upstream Linux **TEO** governor (`HZ=300`) with unified tri-cluster rate limits (`policy0/4`: `500/4000 µs`, `policy6`: `1000/3000 µs`).
* **`TASK_IDLE` TrustZone Decoupling & Wakelock Control:** Moved sleeping `tzdev` threads to `TASK_IDLE` (-11 phantom loadavg), trimmed empty-slot `mmc0_detect` wakelocks **5×** (`100 ms`), reduced `bcmdhd` TX/RX wakelock timeouts, and exposed root-only `/sys/module/wakeup/parameters/blocked_wakelocks` (`0644`).

### 🧠 Memory, Storage & Filesystems
* **Modern Syscall & Reclaim Backports:** `pidfd_open()`/`pidfd_get_pid()`, `MADV_COLD`, `MADV_PAGEOUT`, `process_madvise()` (native + compat), and **Proactive Compaction** (`vm.compaction_proactiveness=20`, `watermark_boost_factor=15000`, `vm.stat_interval=15`, `dirty_writeback_centisecs=1500`, `dirty_expire_centisecs=1000`), plus defensive `NULL` `memcg` guard.
* **MGLRU + PSI + THP (`madvise`):** Multi-Gen LRU (`min_ttl_ms=5000`), PSI, and `madvise` Transparent Huge Pages for ART, Chromium/WebView, and Scudo.
* **ZRAM ZSTD (`-O3`) & Zero Swap Readahead:** ZRAM **ZSTD (v1.5.2)** and `zsmalloc` compiled with selective `-O3` (~5.74× measured compression), `page_cluster = 0`, `QUEUE_FLAG_IO_STAT` disabled on `zram0`.
* **UFS 2.1 `blk-mq` & F2FS/EROFS:** Flash-tuned `mq-deadline` (`read_expire=100 ms`, `write_expire=1000 ms`, `writes_starved=4`), `CONFIG_BLK_WBT_MQ=y`, F2FS `DEFAULT_DISCARD_GRANULARITY=16` (64 KB), **EROFS** (`-O3`, LZ4 + per-CPU kthreads), and **OverlayFS**.
* **ARM64 Silicon Acceleration:** `ARM64_HW_AFDBM`, 100% inline `ARM64_LSE_ATOMICS`, optimized `copy_page.S`, hardware **CRC32/CRC32C**, AES-CE, SHA1/SHA2-CE, GHASH-CE, and ChaCha20-NEON.

### 🎵 Hi-Fi Audio, Hardware & Log Hygiene
* **Cirrus Logic CS47L93 (Madera) Hi-Fi DAC:** 0 dBFS digital ceiling, DAC High Performance Mode (`0408: 4041`), and warm-reboot SPI recovery fix.
* **USB-C External DAC Native DSD:** Backported UAC2 `dsd_raw` detection and modern USB-C DAC quirks.
* **MAX86915 Rear RGB Optical LED & `sovr_led` v4.0 Quantum:** Sysfs RGB control (`/sys/class/leds/hrm_{red,green,blue}`), boot POST optical signature, and hardened **KernelSU WebUI** (`sovr_led` v4.0 Quantum, `root:root` `0755`/`0644`, input sanitization, persistence, topology/IRQ tuning, and post-boot security locks).
* **Driver & Wi-Fi Hygiene:** Disabled `bcmdhd` `logdump_ecntr_enable` / `logdump_rtt_enable` and Samsung BigData/debug flags; silenced `qbt2000_work_func_debug` timer spam and benign all-zero `dhd_pcie` DAR dumps.

### 🌐 Networking & OEM Telemetry Purge
* **Audited TCP BBRv3 + FQ Pacing:** Default **BBRv3** with fixed 128-byte `icsk_ca_priv`, Fair Queuing (`fq`), `tcp_fastopen=3`, `tcp_slow_start_after_idle=0`, **SYN Cookies**, `tcp_rfc1337=1`, and `send_redirects=0`.
* **TTL / HL Targets & WireGuard (`-O3`):** `CONFIG_IP_NF_TARGET_TTL=y`, `CONFIG_IP6_NF_TARGET_HL=y`, and built-in **WireGuard** compiled with `-O3` (supports 256-bit `PresharedKey` for post-quantum hybrid VPN tunnels).
* **Knox NCM & Dropdump Purged:** Disabled and stubbed out `CONFIG_KNOX_NCM` and removed `CONFIG_NET_SUPPORT_DROPDUMP`.

### 🛡️ Security Hardening, Post-Quantum Hygiene & CVE Backports
* **Compiler & Linker Hardening:** **Clang 23.1.5 + ThinLTO (`--lto-O3`) + `ld.lld -O3 --gc-sections`** (`-march=armv8.2-a+crypto+crc+rcpc+dotprod+fp16 -mtune=exynos-m4`), `-ftrivial-auto-var-init=zero`, `-fzero-call-used-regs=used-gpr`, selective `-O3` (`lz4`, `zstd`, `erofs`, `wireguard`, `xxhash`, `zsmalloc`), and **`CONFIG_TRIM_UNUSED_KSYMS=y`** (`CONFIG_JUMP_LABEL=n` and no `--icf=all` to guarantee deterministic static-key checks and intact Samsung FIPS boundaries).
* **Post-Quantum & Cryptographic Stack:** **`CONFIG_CRYPTO_SHA3=y`** (NIST FIPS 202 Keccak `sha3-224/256/384/512`), **`CONFIG_CRYPTO_AES_TI=y`** (`aes-fixed-time`), **BLAKE2s + ChaCha20** CSPRNG, hardware **AES-256-XTS** (`Exynos FMP`), **`CONFIG_CRYPTO_ARC4=n`** (`CONFIG_PPP_MPPE=n`), complementing Android 14 BoringSSL **`X25519MLKEM768` / `MLKEM768` / `MLKEM1024`** in userspace.
* **KSPP Memory, Execution & Lockdown Mitigations:** `INIT_ON_ALLOC_DEFAULT_ON`, `SHUFFLE_PAGE_ALLOCATOR`, `SLAB_FREELIST_RANDOM`, `SLAB_FREELIST_HARDENED`, `RANDOMIZE_KSTACK_OFFSET_DEFAULT`, `HARDENED_USERCOPY`, `FORTIFY_SOURCE`, `CC_STACKPROTECTOR_STRONG`, `REFCOUNT_FULL`, `VMAP_STACK`, `DEBUG_WX`, `DEBUG_CREDENTIALS`, `DEBUG_NOTIFIERS`, `PANIC_ON_OOPS`, `STRICT_KERNEL_RWX`, `UNMAP_KERNEL_AT_EL0` (KPTI), `ARM64_PAN`, `ARM64_UAO`, `bpf_jit_harden=2`, `bpf_jit_kallsyms=0`, and late-boot 1-way **`kernel.modules_disabled=1`** (`0` `.ko` modules).
* **Attack Surface Reduction:** Disabled `LDISC_AUTOLOAD`, `BT_HS`, `POSIX_MQUEUE`, `/dev/mem`, `AUDITSYSCALL` (retaining `AUDIT` for SELinux AVC), `KPROBES`, `UPROBES`, `BPF_EVENTS`, `MAGIC_SYSRQ`, `NF_TABLES`, `USERFAULTFD`, `USER_NS`, `PROFILING`, `COREDUMP`, and residual OEM debug/hot-path snapshot loggers while preserving `SEC_DEBUG_LAST_KMSG` and `pstore`.
* **Post-EOL & Vendor CVE Backports (on top of OpenELA 4.14.357 ELTS):**
  * **OpenELA `5.4.303–305` Backports (18 fixes):** Networking, netfilter, xfrm, Bluetooth, mm, proc, ext4, and f2fs.
  * **ARM Mali-G76 (`bv_r32p1`):** `CVE-2022-38181`, `CVE-2022-36449` (Project Zero #2327), `CVE-2023-26083`, `CVE-2023-4211`, `CVE-2023-6241`.
  * **Linux Core / USB / HID / Net:** `CVE-2024-36971`, `CVE-2024-50302`, `CVE-2024-53104`, `CVE-2024-53150`, `CVE-2024-53197`, `CVE-2025-38352`, `CVE-2025-38617`.
  * **Samsung `tzdev`:** Enforced `dma_buf->size` PFN bounds in `ion_fd2phys_v1.c` and overflow-safe `kcalloc()` in `tz_mem.c`.

---

## 📥 Installation Guide

### Prerequisites
1. Unlocked Bootloader (Knox `0x1`).
2. Custom Recovery (**TWRP** or **OrangeFox**).
3. **Recommended:** Back up your current `boot` partition in Recovery before flashing.

### Recovery Installation (TWRP / OrangeFox)
1. Download the ZIP matching your preference from [GitHub Releases (`v4.0`)](https://github.com/SOVR-Technologies/SOVR-Kernel-S10-Series/releases/tag/v4.0) and verify its `SHA-256` checksum:
   * **With KernelSU-Next + SuSFS + NoMount:** `SOVR-Kernel-v4.0-Quantum-OneUI6-beyond2lte.zip`
   * **Without KernelSU (Stock Clean):** `SOVR-Kernel-v4.0-Quantum-OneUI6-NoKSU-beyond2lte.zip`
2. Reboot into Recovery (`Volume Up + Bixby + Power` while connected via USB).
3. Go to **Install** → select the downloaded ZIP → **Swipe to confirm flash**.
   AnyKernel3 unpacks your existing `boot.img`, injects the SOVR `Image` while preserving your One UI 6 ramdisk, and flashes it back.
4. Reboot to System.

---

## 🔨 Building From Source

### Toolchain Setup
SOVR Kernel v4.0 "Quantum" builds with **Neutron / ClangBuiltLinux Clang 23.1.5** (`~/toolchains/neutron-latest`) and GNU AArch64 binutils (`aarch64-linux-gnu-`):

```bash
git clone https://github.com/SOVR-Technologies/SOVR-Kernel-S10-Series.git -b main
cd SOVR-Kernel-S10-Series
```

### Build Commands
```bash
# Generate .config for Galaxy S10+ (beyond2lte)
./build.sh config

# Compile Image and package AnyKernel3 ZIP automatically
JOBS=$(nproc) ./build.sh
```

---

## 🤝 Credits & Acknowledgements

* **Linux Kernel & OpenELA Project** — Upstream `4.14.y` / `5.4.y` Extended LTS base & backports.
* **Samsung Electronics** — Exynos 9820 OSRC kernel sources.
* **osm0sis** — **AnyKernel3** deployment framework.
* **KernelSU-Next Team** — Modern kernel-based Android root solution.
* **simonpunk** — **SuSFS** root/mount hiding framework.
* **maxsteeel** — **NoMount** built-in VFS path redirection subsystem.
* **Neutron Toolchains / ClangBuiltLinux** — LLVM/Clang compiler suite.
* **Apricity ROM Team** — Galaxy S10 One UI 6.1.1 port ecosystem.

---

## 📄 License & Source Compliance

Licensed under the **GNU General Public License v2.0 (GPL-2.0)** in accordance with Linux Kernel licensing requirements. Full commit history and build configurations are publicly auditable at [SOVR-Kernel-S10-Series](https://github.com/SOVR-Technologies/SOVR-Kernel-S10-Series).

**Crafted with precision by [SOVR Technologies](https://github.com/SOVR-Technologies).**
