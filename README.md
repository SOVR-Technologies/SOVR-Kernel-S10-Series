# SOVR Kernel — Samsung Galaxy S10 Series

[![Linux Kernel](https://img.shields.io/badge/Linux-4.14.357-blue.svg)](https://kernel.org/)
[![OpenELA](https://img.shields.io/badge/OpenELA-Extended%20LTS-brightgreen.svg)](https://openela.org/)
[![SoC](https://img.shields.io/badge/SoC-Exynos%209820-red.svg)](https://www.samsung.com/semiconductor/minisite/exynos/products/mobileprocessor/exynos-9-series-9820/)
[![Compiler](https://img.shields.io/badge/Compiler-Neutron%20Clang%2024.0.0git-blueviolet.svg)](https://github.com/Neutron-Toolchains)
[![Release](https://img.shields.io/badge/Release-v3.2-success.svg)](https://github.com/SOVR-Technologies/SOVR-Kernel-S10-Series/releases)
[![License](https://img.shields.io/badge/License-GPL--2.0-yellow.svg)](https://www.gnu.org/licenses/old-licenses/gpl-2.0.html)

**SOVR Kernel** is a flagship custom kernel for the **Samsung Galaxy S10 family** (Exynos 9820), built on top of the latest **OpenELA Extended LTS (4.14.357)** upstream and compiled with the bleeding-edge **Neutron Clang 24** toolchain. Engineered following the SOVR Axioms: Zero OEM Parasitism, Memory Hardening, and Energy Determinism.

---

## 📱 Device Support Status

- **Samsung Galaxy S10+** (\eyond2lte\ / \SM-G975F\): **Fully Supported & Verified** (Primary development and live-tested device).
- **Samsung Galaxy S10** (\eyond1lte\ / \SM-G973F\): Target ready (Build configurations prepared).
- **Samsung Galaxy S10e** (\eyond0lte\ / \SM-G970F\): Target ready (Build configurations prepared).
- **Samsung Galaxy S10 5G** (\eyondx\ / \SM-G977B\): Target ready (Build configurations prepared).

> **Universal AnyKernel3 Delivery:** The AnyKernel3 installer automatically identifies your device model at flash time and patches the appropriate Device Tree Overlay (\dtbo.img\) and kernel Image without modifying your existing ramdisk.

---

## ⚠️ Compatibility & Operating System Status

> [!IMPORTANT]
> **Tested & Verified Environment:**
> - **Primary Target:** Tested and validated on **One UI 6.1.1** (Android 14 port ROMs, such as **Apricity ROM**) on the Galaxy S10+ (\eyond2lte\).
> - **System Features Verified:** Wi-Fi 6, Bluetooth 5.0, rear MAX86915 optical sensor & LED driver, Cirrus Logic Madera Hi-Fi DAC, haptic motor (CS40L2X), camera subsystem (BSS_V02 / triple sensor array), fast charging, ultrasonic fingerprint (QBT2000), deep sleep, and KernelSU WebUI integration.
>
> **Notice for Other ROMs (Stock One UI 4 / AOSP):**
> - The codebase incorporates universal filesystem support (native EROFS, OverlayFS, FMP/Knox crypto alignments, and clean hypervisor hooks).
> - While designed for broad architectural compatibility across Samsung stock One UI 4 (Android 12) and AOSP custom ROMs (LineageOS 21/22), builds under v3.2 have been extensively tuned and tested on modern One UI 6.1.1 ports.
> - Usage on stock One UI 4 or AOSP is **experimental and subject to testing**. **Always create a full TWRP/OrangeFox backup of your \oot\ and \dtbo\ partitions prior to flashing.**

---

## 📦 Kernel Variants: KSU vs. Non-KSU

| Feature | 🛡️ KSU Variant (v3.2 Released) | 🔒 Non-KSU Variant (Planned) |
| :--- | :---: | :---: |
| **Target Audience** | Root power users, module developers, WebUI dashboard | Banking apps, Play Integrity purists, MDM enterprise |
| **KernelSU-Next** | v3.4.2 (Code 33355) with manual hooks & embedded WebUI | Completely disabled (\CONFIG_KSU=n\) |
| **Kernel Fingerprint** | \4.14.357-OpenELA+ELTS-SOVR-3.2-KSU\ | \4.14.357-OpenELA+ELTS-SOVR-3.2-NoKSU\ |
| **Root Detection Surface** | Minimal (no dynamic tracepoints, \CONFIG_KPROBES=n\) | Zero (unmodified stock-like security boundaries) |
| **SELinux Mode** | Enforcing | Enforcing |

---

## 🚀 Key Features & Architectural Enhancements (v3.2)

### 🔋 Energy Determinism & True Deep Sleep
* **TASK_IDLE TrustZone Decoupling:** Backported \wait_event_idle\ and \wait_event_idle_timeout\ from upstream Linux. Patched Samsung TrustZone daemon kthreads (\	zdev\), shifting persistent sleeping threads out of \TASK_UNINTERRUPTIBLE\ (\D\) into \TASK_IDLE\. This permanently eliminates **~11 phantom load units** from \/proc/loadavg\ and allows CPU clusters to enter uninhibited C-states without scheduler jitter.
* **In-Kernel Wakelock Blocker:** Dynamic, sysfs-controlled wakelock blocker located at \/sys/module/wakeup/parameters/blocked_wakelocks\. Eliminates persistent battery drains caused by abusive system wakeups (\wlan_rx_wake\, \wlan_ctrl_wake\, \wlan_wake\, \NETLINK\, \sensorhub_wake_lock\).
* **Optimized Thermal Headroom:** Maintained cool idle thermals at ambient temperatures with rapid thermal dissipation.

### 🧠 Advanced Memory Subsystem (MGLRU)
* **Multi-Gen LRU (MGLRU):** Enabled \CONFIG_LRU_GEN=y\ and \CONFIG_LRU_GEN_ENABLED=y\. Generational page tracking replaces legacy dual-list LRU algorithms, drastically lowering \kswapd\ CPU utilization and mitigating UI stutter under extreme memory pressure.
* **Mali GPU 2MB Hugepages:** Enabled \CONFIG_MALI_2MB_ALLOC=y\ for high-throughput graphics memory allocation, slashing TLB misses during heavy 3D rendering and UI compositing.
* **Zero Swap Read-Ahead Latency:** Set \page_cluster = 0\ in \mm/swap.c\, fine-tuning swap I/O specifically for compressed ZRAM ZSTD. Eliminates unnecessary read-ahead amplification on compressed in-memory swap.
* **Multi-Queue Storage Architecture:** Enforced \CONFIG_SCSI_MQ_DEFAULT=y\ and \CONFIG_DM_MQ_DEFAULT=y\ with the \mq-deadline\ I/O scheduler.
* **Balanced I/O Read-Ahead:** Restored 128 KB storage read-ahead across block devices.

### 🛡️ Security Hardening & Root Stealth
* **Neutron Clang 24 Compiler Hardening:** Integrated \-ftrivial-auto-var-init=zero\ (automatic zero-initialization of all stack variables) and \-fzero-call-used-regs=used-gpr\ (zeroing registers upon function return to dismantle ROP gadgets).
* **Tracepoint Stealth:** Completely stripped \CONFIG_KPROBES\ to eliminate the primary dynamic binary hooking and root-detection attack surface exploited by enterprise banking/anti-cheat detectors.
* **Unprivileged BPF & Dmesg Hardening:** Restricted unprivileged eBPF (\CONFIG_BPF_UNPRIV_DEFAULT_OFF=y\) and secured kernel logging (\CONFIG_SECURITY_DMESG_RESTRICT=y\).
* **OEM Debloating:** Eliminated hot-path debugging overhead (\CONFIG_SCHED_DEBUG\, \CONFIG_DEBUG_ATOMIC_SLEEP\, Samsung storage loggers).

### 🌐 Cyber-Dark WebUI Dashboard
* **KernelSU Embedded WebUI:** Built-in responsive HTML5/JS control panel accessible directly from KernelSU Manager under the \sovr_led\ module.
* **Features:** Live kernel telemetry, one-touch rear RGB LED animation triggers, brightness control, and wakelock blocker status monitoring.

### ⚡ Cutting-Edge Toolchain: Neutron Clang 24
* **LLVM 24.0.0git Compiler:** Compiled with the latest **Neutron Clang 24** (glibc-patched, 2026 snapshot) featuring polyhedral loop optimizations, dead code elimination, and modern vectorization.
* **Full LLVM Binutils:** Uses LLVM Integrated Assembler (\LLVM_IAS=1\), \llvm-ar\, \llvm-nm\, \llvm-objdump\, and \llvm-strip\ paired with GNU \objcopy\ for clean ARM64 ELF relocations.
* **CPU Microarchitecture Tuning:** Targeted \-mcpu=exynos-m4+crypto\ and \rmv8.2-a\ scheduling for the 8nm tri-cluster layout (2x M4 Cheetah @ 2.73 GHz + 2x Cortex-A75 @ 2.31 GHz + 4x Cortex-A55 @ 1.95 GHz).
* **Purge of 12 Obsolete CPU Erratas:** Cleaned out redundant silicon errata workarounds for Cortex-A55, A75, and M4 steppings not applicable to the Exynos 9820.
* **Timer Overhead Reduction:** Disabled \ARM_ARCH_TIMER_OOL_WORKAROUND\ to avoid costly software trapping on system timer reads.

### 🌐 High-Performance Networking
* **BBR Congestion Control & FQ Pacing:** In-kernel Google BBR TCP algorithm paired with Fair Queuing (\q\) pacing for optimal packet flow and lower ping.
* **Hardware eBPF JIT:** Active hardware packet filtering and system tracing.
* **WireGuard In-Kernel:** Ultra-fast VPN tunneling directly in kernel space.

### 💡 Hardware Subsystems & Hi-Fi Audio
* **MAX86915 Rear RGB Optical Driver:** Sysfs interface (\/sys/class/leds/hrm_red\, \hrm_green\, \hrm_blue\) with analog PWM current control for the rear heart-rate sensor LED array.
* **POST Hardware Boot Signature:** Hardware self-test optical animation during kernel boot initialization.
* **Madera Audio Hi-Fi DAC:** Clamped digital audio ceiling at 128 (0 dBFS) on Cirrus Logic hardware, preventing DAC clipping and distortion at maximum volume.

---

## 📥 Installation Guide

### Prerequisites
1. Unlocked Bootloader (Knox 0x1).
2. Custom Recovery installed (**TWRP** or **OrangeFox**).
3. **Mandatory:** Create a full backup of your current \oot\ and \dtbo\ partitions in recovery before proceeding.

### Recovery Installation (TWRP / OrangeFox)
1. Download the ZIP matching your preference:
   * **KernelSU Root:** \SOVR-Kernel-v3.2-OneUI6-beyond2lte.zip\
2. Boot into Recovery mode (\Volume Up + Bixby + Power\ while connected to USB or PC).
3. In Recovery, navigate to **Install** and select the downloaded ZIP.
4. **Swipe to confirm flash**. AnyKernel3 will automatically patch your kernel and DTBO while retaining your existing ramdisk.
5. Wipe Dalvik/ART Cache (optional, recommended).
6. Reboot to System.

---

## 🔨 Building From Source

### Toolchain Setup
SOVR Kernel v3.2 requires Neutron Clang 24 and GNU AArch64 binutils:

\\\ash
# Clone the repository
git clone https://github.com/SOVR-Technologies/SOVR-Kernel-S10-Series.git -b main
cd SOVR-Kernel-S10-Series

# Ensure Neutron Clang is installed in your toolchain path (e.g. ~/toolchains/neutron-latest)
export PATH=~/toolchains/neutron-latest/bin:
\\\

### Build Commands
\\\ash
# Generate config for Galaxy S10+
./build.sh config

# Build kernel Image
./build.sh build

# Package into AnyKernel3 zip
./build.sh package
\\\

---

## 📜 Version History

<details>
<summary><b>Click to expand Changelog (v1.0 ➔ v3.2)</b></summary>

### v3.2 (Current)
* **Multi-Gen LRU (MGLRU):** Enabled generational page reclamation (\CONFIG_LRU_GEN=y\, \CONFIG_LRU_GEN_ENABLED=y\) for reduced swap overhead and smoother UI multitasking.
* **Energy Determinism (TASK_IDLE):** Backported \wait_event_idle\ and converted TrustZone \	zdev\ kthreads to \TASK_IDLE\, dropping phantom loadavg by ~11 points.
* **In-Kernel Wakelock Blocker:** Dynamic sysfs control to suppress abusive background wakelocks (\wlan_rx_wake\, \NETLINK\, etc.).
* **Mali Hugepages:** Enabled \CONFIG_MALI_2MB_ALLOC=y\ for enhanced GPU TLB efficiency.
* **Multi-Queue & Zero Swap Latency:** Defaulted SCSI/DM to multi-queue (\mq-deadline\) and set \page_cluster = 0\ for instantaneous ZRAM decompression.
* **Security & Stealth Hardening:** Added \-ftrivial-auto-var-init=zero\ and \-fzero-call-used-regs=used-gpr\; stripped \CONFIG_KPROBES\ to hide from dynamic root checkers.
* **Cyber-Dark WebUI:** Embedded HTML5/JS control panel in KernelSU Manager for LED controls, telemetry, and wakelock monitoring.
* **Repository Sanitation:** Vendored KernelSU-Next directly into the tree, removed submodule dependencies, and purged build objects from tracking.

### v3.1
* **Neutron Clang 24.0.0git:** Upgraded compiler toolchain with full LLVM integrated binutils (\llvm-ar\, \llvm-nm\, \llvm-objdump\, \llvm-strip\).
* **Microarchitecture Tuning:** Targeted \-mcpu=exynos-m4+crypto\ pipeline optimizations.
* **Purged 12 CPU Erratas:** Removed obsolete Cortex-A55, A75, and M4 errata workarounds and disabled \ARM_ARCH_TIMER_OOL_WORKAROUND\.
* **Optimized Thermal Headroom:** Maintained 29°C–33°C cold idle thermals.

### v3.0
* **One UI 6.1.1 Port Support:** Kernel stability adjustments for Android 14 ports (Apricity ROM).
* **KernelSU-Next v3.4.2:** Upgraded to code 33355 with manual hooks.
* **Filesystem Enhancements:** Integrated EROFS with LZ4 decompression and OverlayFS.
* **Scheduler & Memory Tuning:** Tuned tri-cluster EAS and enabled ZSTD compression on ZRAM.
* **Rear Optical LED Subsystem:** Sysfs interface and boot POST signature.

### v2.2
* **Initial Architecture Split:** Dedicated profiles for One UI 4 and LineageOS.
* **ZRAM ZSTD:** Defaulted swap algorithm to ZSTD.
* **Display Sync Stabilization:** Resolved DSC slice synchronization issues.

### v2.0 – v2.1
* **OpenELA LTS 4.14.357:** Upgraded to upstream OpenELA Extended LTS tree.
* **Hi-Fi DAC Fix:** Enforced 0 dBFS ceiling in Madera audio driver.
* **UFS Multi-Queue:** Activated \lk-mq\ for storage subsystem.

### v1.0 – v1.3
* Initial public release with Proton Clang 13, AnyKernel3 packaging, WireGuard, and BBR.
</details>

---

## 🤝 Credits & Acknowledgements

* **Linux Kernel & OpenELA Project** — For the upstream 4.14.y LTS source.
* **Samsung Electronics** — For the base Exynos 9820 kernel sources.
* **LineageOS Team (\linux4\, \Ivan_Meler\)** — For Exynos 9820 AOSP hardware enablement.
* **osm0sis** — For the ubiquitous **AnyKernel3** deployment template.
* **KernelSU-Next Team** — For the modern Android root solution.
* **Neutron Toolchains** — For the LLVM Clang compiler suite.
* **Apricity ROM Team** — For the Galaxy S10 One UI 6.1.1 port ecosystem.

---

## 📄 License & Source Compliance

This project is licensed under the terms of the **GNU General Public License version 2 (GPL-2.0)** in accordance with the Linux Kernel license requirements. Full source code is publicly accessible at [GitHub](https://github.com/SOVR-Technologies/SOVR-Kernel-S10-Series).

**Crafted with precision by [SOVR Technologies](https://github.com/SOVR-Technologies).**
