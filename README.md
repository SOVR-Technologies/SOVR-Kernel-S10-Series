<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/sovr_kernel_dark.png">
    <source media="(prefers-color-scheme: light)" srcset="assets/sovr_kernel_light.png">
    <img alt="SOVR Kernel" src="assets/sovr_kernel_light.png" width="100%">
  </picture>
</p>

# SOVR Kernel — Samsung Galaxy S10 Series (Exynos 9820)

[![Linux Kernel](https://img.shields.io/badge/Linux-4.14.357-blue.svg)](https://kernel.org/)
[![OpenELA](https://img.shields.io/badge/OpenELA-Extended%20LTS-brightgreen.svg)](https://openela.org/)
[![SoC](https://img.shields.io/badge/SoC-Exynos%209820-red.svg)](https://www.samsung.com/semiconductor/minisite/exynos/products/mobileprocessor/exynos-9-series-9820/)
[![Compiler](https://img.shields.io/badge/Compiler-Clang%2023.1.5%20%2B%20ThinLTO-blueviolet.svg)](https://github.com/Neutron-Toolchains)
[![Release](https://img.shields.io/badge/Release-v3.4-success.svg)](https://github.com/SOVR-Technologies/SOVR-Kernel-S10-Series/releases)
[![License](https://img.shields.io/badge/License-GPL--2.0-yellow.svg)](https://www.gnu.org/licenses/old-licenses/gpl-2.0.html)
[![Sponsor](https://img.shields.io/badge/Sponsor-GitHub%20Sponsors-ea4aaa.svg?logo=githubsponsors&logoColor=white)](https://github.com/sponsors/ruuiii-tk)

**SOVR Kernel** is a hardened, zero-telemetry custom kernel for the **Samsung Galaxy S10+ (`beyond2lte` / Exynos 9820)**, built on top of **OpenELA Extended LTS (`4.14.357`)** and Samsung OSRC sources, compiled with **Neutron / ClangBuiltLinux Clang 23.1.5 + ThinLTO + LLD**. Engineered around the SOVR Axioms: **Zero OEM Parasitism**, **Memory & Silicon Hardening**, and **Energy Determinism**.

---

## 📱 Device & ROM Compatibility

| Target | Model / ROM | Status | Notes |
| :--- | :--- | :---: | :--- |
| **Galaxy S10+** | `beyond2lte` (`SM-G975F`) — **One UI 6 / 6.1.1 (Android 14)** | **Verified** | Primary development device, live-tested on **Apricity ROM** |
| **Galaxy S10 / S10e / S10 5G** | `beyond1lte` / `beyond0lte` / `beyondx` | **Not built yet** | `main` currently ships `beyond2lte` defconfig only |
| **Stock One UI 4.1 / One UI 7+ ports** | Android 12 / Android 15–16 One UI | **Planned (v3.4.x)** | Upcoming compatibility work within the v3.4 series |
| **AOSP / LineageOS (21/22/23)** | Custom AOSP ROMs | **Planned (v3.4.x)** | Requires `blk-crypto` / `dm-default-key` & `binderfs` (upcoming in the v3.4 series on a dedicated LineageOS branch) |

> [!IMPORTANT]
> - **Verified hardware on One UI 6 (Apricity ROM):** Wi-Fi 6, Bluetooth, Cirrus Logic `CS47L93` Hi-Fi DAC & speaker/jack audio, USB-C audio, rear `MAX86915` RGB optical LED, camera subsystem, ultrasonic fingerprint, fast charging, deep sleep, SELinux `Enforcing`, `KernelSU-Next` + `SuSFS` + `NoMount`, `TTL`/`HL` targets, and proactive compaction.
> - **Always create a full backup of your `boot` partition in TWRP/OrangeFox before flashing.**

---

## 📦 Kernel Variants (v3.4)

| Feature | 🛡️ KSU Variant (`OneUI6`) | 🔒 Stock Clean (`OneUI6-NoKSU`) |
| :--- | :---: | :---: |
| **Package** | `SOVR-Kernel-v3.4-OneUI6-beyond2lte.zip` | `SOVR-Kernel-v3.4-OneUI6-NoKSU-beyond2lte.zip` |
| **Target Audience** | Root power users, stealth modules, embedded WebUI | Banking apps, Play Integrity purists, non-root setups |
| **KernelSU-Next / Stealth** | v3.4.2 (manual hooks, zero kprobes) + **SuSFS v1.5.5** (non-RKP) + **NoMount v24** (built-in) + hardened `sovr_led` WebUI | Completely compiled out (`CONFIG_KSU=n`, `CONFIG_NOMOUNT=n`) |
| **Kernel Fingerprint** | `4.14.357-OpenELA+ELTS-SOVR-3.4-KSU` | `4.14.357-OpenELA+ELTS-SOVR-3.4-NoKSU` |
| **SELinux Mode** | Enforcing | Enforcing |

---

## 🚀 Key Features & Architecture (v3.4)

### 🛡️ Root, Stealth & Virtual Path Redirection (KSU Variant)
* **KernelSU-Next v3.4.2 (Manual Hooks):** Zero kprobes, zero Kbuild version warnings, clean allowlist/SELinux integration.
* **SuSFS v1.5.5 (Non-RKP):** Full mount/path/kstat/map/overlayfs hiding, uname/cmdline spoofing, `/proc/kallsyms` symbol hiding for `ksu_`/`susfs_`/`ksud`, and quieted kernel logging (`CONFIG_KSU_SUSFS_ENABLE_LOG=n`).
* **NoMount v24 (Built-in):** Integrated native VFS path redirection subsystem (`CONFIG_NOMOUNT=y`) under `fs/nomount/`. Completely compiled out in the `NoKSU` variant.

### 🔋 Exynos 9820 Stability, Scheduling & Energy Determinism
* **Exynos HIU Deadlock Fix:** Bounded polling loops with safe timeouts and deferred Cluster Power Down (CPD) re-enable in `drivers/soc/samsung/exynos-hiu.c`, eliminating `sugov:6` and `pm_suspend` hangs under thermal/DVFS pressure.
* **Devfreq & QoS Fixes:** Unbound `MIF`/`INT` `simpleinteractive` devfreq kthreads and timers from `CPU0` so bus scaling never stalls under heavy core-0 load, and fixed cross-cluster frequency limit leakage in `exynos-ufc.c`.
* **TEO `cpuidle` Governor:** Backported upstream Linux **Timer Events Oriented (TEO)** governor as default (`HZ=300`) for deeper C-state residency and lower wakeup latency across the tri-cluster topology (`4x A55 + 2x A75 + 2x M4`).
* **Tri-Cluster `schedutil` Tuning:** Unified rate limits across Samsung `freqvar` updates (`policy0` A55: `500/4000 µs`, `policy4` A75: `500/4000 µs`, `policy6` M4: `1000/3000 µs`).
* **`TASK_IDLE` TrustZone Decoupling:** Backported `wait_event_idle` and moved sleeping `tzdev` kthreads from `TASK_UNINTERRUPTIBLE` (`D`) to `TASK_IDLE`, eliminating ~11 phantom loadavg units.
* **In-Kernel Wakelock Blocker:** Dynamic root-only sysfs blocker at `/sys/module/wakeup/parameters/blocked_wakelocks` (`0644`) to curb abusive background wakeups.

### 🧠 Memory, Storage & Filesystems
* **Modern Syscall & Reclaim Backports:** Backported `pidfd_open()`/`pidfd_get_pid()`, `MADV_COLD`, `MADV_PAGEOUT`, `process_madvise()` (native + compat), and **Proactive Compaction** (`vm.compaction_proactiveness=20`) paired with **`watermark_boost_factor=15000`** (restored automatically after One UI 6 `init.memory.rc`), plus a defensive `NULL` `memcg` guard in `mem_cgroup_get_nr_swap_pages()`.
* **MGLRU + PSI + THP (`madvise`):** Enabled **Multi-Gen LRU** (`CONFIG_LRU_GEN=y`, `CONFIG_LRU_GEN_ENABLED=y`), **PSI**, and **Transparent Huge Pages in `madvise` mode** (`CONFIG_TRANSPARENT_HUGEPAGE_MADVISE=y`, with 3-arg `try_to_unmap` MGLRU compatibility) so ART, Chromium/WebView, and Scudo get lower TLB pressure without bloating small processes.
* **ZRAM ZSTD & Zero Swap Readahead:** Defaulted ZRAM to **ZSTD (v1.5.2)** with `ZRAM_ENTROPY`, `ZRAM_WRITEBACK`, `page_cluster = 0`, and `QUEUE_FLAG_IO_STAT` disabled on `zram0`.
* **UFS 2.1 `blk-mq` & F2FS Tuning:** Enforced `blk-mq` with flash-tuned `mq-deadline` (`read_expire=100 ms`, `write_expire=1000 ms`, `writes_starved=4`), `CONFIG_BLK_WBT_MQ=y`, removed legacy `CFQ`/`BFQ` schedulers, F2FS `DEFAULT_DISCARD_GRANULARITY=16` (64 KB), native **EROFS** (LZ4 + per-CPU kthreads), and **OverlayFS**.
* **ARM64 Silicon Acceleration:** Enabled `ARM64_HW_AFDBM`, `ARM64_LSE_ATOMICS`, optimized `arch/arm64/lib/copy_page.S`, hardware **CRC32/CRC32C** (`crc32-arm64-ce`), AES-CE, SHA1/SHA2-CE, GHASH-CE, and ChaCha20-NEON.

### 🎵 Hi-Fi Audio, Hardware & Log Hygiene
* **Cirrus Logic CS47L93 (Madera) Hi-Fi DAC:** Enforced 0 dBFS digital ceiling (prevents DAC clipping at max volume), DAC High Performance Mode (`0408: 4041`), and upstream 2–3 ms reset timing with retry/DCVDD recovery to prevent `0xffff` SPI probe failures after warm TWRP reboots.
* **USB-C External DAC Native DSD:** Backported UAC2 `dsd_raw` (`UAC2_FORMAT_TYPE_I_RAW_DATA`) detection and vendor quirks for modern USB-C Hi-Fi DACs.
* **MAX86915 Rear RGB Optical LED & Hardened WebUI:** Sysfs interface (`/sys/class/leds/hrm_red`, `hrm_green`, `hrm_blue`), boot POST optical signature, and hardened **KernelSU WebUI** (`sovr_led` v3.4) with input sanitization, `root:root` `0755`/`0644` permissions, boot persistence for RGB LED color and wakelock lists, and live telemetry rows.
* **Driver Noise Cleanup:** Silenced periodic 10.9 s `qbt2000_work_func_debug` fingerprint timer spam and downgraded benign all-zero `dhd_pcie` DAR register dumps to `DHD_INFO`.

### 🌐 Networking & OEM Telemetry Purge
* **Google BBR + FQ Pacing:** Defaulted TCP congestion control to **BBR** with Fair Queuing (`fq`) pacing, `tcp_fastopen=3`, `tcp_slow_start_after_idle=0`, Wi-Fi 6 socket buffer tuning, **SYN Cookies**, and `tcp_rfc1337=1`.
* **TTL / HL Targets & WireGuard:** Enabled `CONFIG_IP_NF_TARGET_TTL=y` (IPv4) and `CONFIG_IP6_NF_TARGET_HL=y` (IPv6) for tethering/hotspot flexibility alongside built-in **WireGuard**.
* **Knox NCM & Dropdump Purged:** Disabled and stubbed out `CONFIG_KNOX_NCM` conntrack telemetry hooks and removed `CONFIG_NET_SUPPORT_DROPDUMP`.

### 🛡️ Security Hardening, Cleanup & Vulnerability Patches
* **Compiler & Linker Hardening:** Compiled with **Clang 23.1.5 + ThinLTO + `ld.lld`** (`-march=armv8.2-a+crypto+crc+rcpc+dotprod+fp16 -mtune=exynos-m4`), `-ftrivial-auto-var-init=zero`, `-fzero-call-used-regs=used-gpr`, and **`CONFIG_TRIM_UNUSED_KSYMS=y`** (`CONFIG_JUMP_LABEL` intentionally disabled under 4.14 ThinLTO+KASLR to guarantee deterministic static-key checks and FIPS integrity).
* **Memory & Execution Mitigations:** `CONFIG_INIT_ON_ALLOC_DEFAULT_ON=y`, `CONFIG_SHUFFLE_PAGE_ALLOCATOR=y`, `CONFIG_SLAB_FREELIST_RANDOM=y`, `CONFIG_SLAB_FREELIST_HARDENED=y`, `CONFIG_RANDOMIZE_KSTACK_OFFSET_DEFAULT=y`, `CONFIG_HARDENED_USERCOPY=y`, `CONFIG_FORTIFY_SOURCE=y`, `CONFIG_CC_STACKPROTECTOR_STRONG=y`, `CONFIG_REFCOUNT_FULL=y`, `CONFIG_VMAP_STACK=y`, `CONFIG_DEBUG_WX=y`, `CONFIG_STRICT_KERNEL_RWX=y`, `CONFIG_UNMAP_KERNEL_AT_EL0=y` (KPTI), and **`bpf_jit_harden=2`**.
* **Attack Surface & Debug Reduction:** Disabled `/dev/mem`, `CONFIG_AUDITSYSCALL=n` (keeping `CONFIG_AUDIT=y` for SELinux AVC logs), `CONFIG_KPROBES=n`, `CONFIG_UPROBES=n`, `CONFIG_UPROBE_EVENTS=n`, `CONFIG_BPF_EVENTS=n`, `CONFIG_MAGIC_SYSRQ=n`, `CONFIG_NF_TABLES=n`, `CONFIG_USERFAULTFD=n`, `CONFIG_USER_NS=n`, `CONFIG_PROFILING=n`, `CONFIG_COREDUMP=n`, and residual OEM debug/unit-test/hot-path snapshot loggers (`ION_DEBUG_EVENT_RECORD`, `VISION_UNITTEST`, `NTFS_DEBUG`, `USB_DEBUG_DETAILED_LOG`, `MCPS_DEBUG`, `MMC_DW_DEBUG`, `CCIC_MAX77705_DEBUG`, `ARM_EXYNOS_DEVFREQ_DEBUG`, `DMABUF_TRACE`, `TRACING_EVENTS_GPIO`, `EXYNOS_DEBUG_TEST`, `EXYNOS_BCM_DBG_AUTO`, `EXYNOS_NPU_DEBUG_SRAM_DUMP`, `EXYNOS_NPU_DRAM_FW_LOG_BUF`, `SCSI_UFS_FMP_DUMP`, `SEC_DEBUG_SYSRQ_KMSG`, `DEBUG_SNAPSHOT_{BINDER,HRTIMER,REGULATOR,CLK,I2C,SPI}`) while retaining `CONFIG_SEC_DEBUG_LAST_KMSG=y` and `pstore`. Also fixed upstream Samsung `#ifdef` bugs in `drivers/samsung/debug/sec_debug.c` and `lib/debug-snapshot-log.c` (`thermal_log_idx`), achieving zero Kconfig warnings.
* **Post-EOL & Vendor CVE Backports (on top of OpenELA 4.14.357 ELTS):**
  * **OpenELA `5.4.303–305` Backports (18 fixes):** Networking, netfilter, xfrm, Bluetooth, mm, proc, ext4, and f2fs security and stability fixes.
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
1. Download the ZIP matching your preference and verify its `SHA-256` checksum:
   * **With KernelSU-Next + SuSFS + NoMount:** `SOVR-Kernel-v3.4-OneUI6-beyond2lte.zip`
   * **Without KernelSU (Stock Clean):** `SOVR-Kernel-v3.4-OneUI6-NoKSU-beyond2lte.zip`
2. Reboot into Recovery (`Volume Up + Bixby + Power` while connected via USB).
3. Go to **Install** → select the downloaded ZIP → **Swipe to confirm flash**.
   AnyKernel3 unpacks your existing `boot.img`, injects the SOVR `Image` while preserving your One UI 6 ramdisk, and flashes it back.
4. Reboot to System.

---

## 🔨 Building From Source

### Toolchain Setup
SOVR Kernel v3.4 builds with **Neutron / ClangBuiltLinux Clang 23.1.5** (`~/toolchains/neutron-latest`) and GNU AArch64 binutils (`aarch64-linux-gnu-`):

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
