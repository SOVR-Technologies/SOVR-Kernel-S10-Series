# SOVR Kernel — Samsung Galaxy S10 Series

[![Linux Kernel](https://img.shields.io/badge/Linux-4.14.357-blue.svg)](https://kernel.org/)
[![OpenELA](https://img.shields.io/badge/OpenELA-Extended%20LTS-brightgreen.svg)](https://openela.org/)
[![SoC](https://img.shields.io/badge/SoC-Exynos%209820-red.svg)](https://www.samsung.com/semiconductor/minisite/exynos/products/mobileprocessor/exynos-9-series-9820/)
[![Compiler](https://img.shields.io/badge/Compiler-Neutron%20Clang%2024.0.0git-blueviolet.svg)](https://github.com/Neutron-Toolchains)
[![Release](https://img.shields.io/badge/Release-v3.1-success.svg)](https://github.com/SOVR-Technologies/SOVR-Kernel-S10-Series/releases)
[![License](https://img.shields.io/badge/License-GPL--2.0-yellow.svg)](https://www.gnu.org/licenses/old-licenses/gpl-2.0.html)

**SOVR Kernel** is a flagship custom kernel for the **Samsung Galaxy S10 family** (Exynos 9820), built on top of the latest **OpenELA Extended LTS (4.14.357)** upstream and compiled with the bleeding-edge **Neutron Clang 24** toolchain. Engineered for optimal performance, smooth frame pacing, low latency, and low thermals (29°C–33°C cold idle).

---

## 📱 Supported Devices

**SOVR Kernel** features unified packaging and device tree overlay detection for the entire Exynos 9820 line:
- **Samsung Galaxy S10e** (`beyond0lte` / `SM-G970F`)
- **Samsung Galaxy S10** (`beyond1lte` / `SM-G973F`)
- **Samsung Galaxy S10+** (`beyond2lte` / `SM-G975F`)
- **Samsung Galaxy S10 5G** (`beyondx` / `SM-G977B`)

> **Universal AnyKernel3 Delivery:** The AnyKernel3 installer automatically identifies your device model at flash time and patches the appropriate Device Tree Overlay (`dtbo.img`) and kernel Image without modifying your existing ramdisk.

---

## ⚠️ Compatibility & Operating System Status

> [!IMPORTANT]
> **Tested & Verified Environment:**
> - **Primary Target:** Tested and validated on **One UI 6.1.1** (Android 14 port ROMs, such as **Apricity ROM**) on the Galaxy S10+ (`beyond2lte`).
> - **System Features Verified:** Wi-Fi 6, Bluetooth 5.0, rear MAX86915 optical sensor & LED driver, Cirrus Logic Madera Hi-Fi DAC, haptic motor (CS40L2X), camera subsystem (BSS_V02 / triple sensor array), fast charging, and deep sleep.
>
> **Notice for Other ROMs (Stock One UI 4 / AOSP):**
> - The codebase incorporates universal filesystem support (native EROFS, OverlayFS, FMP/Knox crypto alignments, and clean hypervisor hooks).
> - While designed for broad architectural compatibility across Samsung stock One UI 4 (Android 12) and AOSP custom ROMs (LineageOS 21/22/23.2), builds under v3.1 have been extensively tuned and tested on modern One UI 6.1.1 ports.
> - Usage on stock One UI 4 or AOSP is **experimental and subject to testing**. **Always create a full TWRP/OrangeFox backup of your `boot` and `dtbo` partitions prior to flashing.**

---

## 📦 Kernel Variants: KSU vs. Non-KSU

To satisfy both power users and integrity-focused daily drivers, SOVR Kernel v3.1 provides two distinct flavors:

| Feature | 🛡️ KSU Variant | 🔒 Non-KSU Variant |
| :--- | :---: | :---: |
| **Target Audience** | Root power users, module developers | Banking apps, Play Integrity purists, MDM enterprise |
| **KernelSU-Next** | v3.4.2 (Code 33355) with manual hooks | Completely disabled (`CONFIG_KSU=n`) |
| **Kernel Fingerprint** | `4.14.357-OpenELA+ELTS-SOVR-3.1-KSU` | `4.14.357-OpenELA+ELTS-SOVR-3.1-NoKSU` |
| **Root Detection Surface** | Minimal (clean manual hooks, no tracepoint noise) | Zero (unmodified stock-like security boundaries) |
| **SELinux Mode** | Enforcing | Enforcing |

---

## 🚀 Key Features & Architectural Enhancements

### ⚡ Cutting-Edge Toolchain: Neutron Clang 24
* **LLVM 24.0.0git Compiler:** Compiled with the latest **Neutron Clang 24** (glibc-patched, 2026 snapshot) featuring advanced polyhedral loop optimizations, dead code elimination, and modern vectorization.
* **Full LLVM Binutils:** Uses LLVM Integrated Assembler (`LLVM_IAS=1`), `llvm-ar`, `llvm-nm`, `llvm-objdump`, and `llvm-strip` paired with GNU `objcopy` for clean ARM64 ELF relocations.
* **CPU Microarchitecture Tuning:** Targeted `-mcpu=exynos-m4+crypto` and `armv8.2-a` scheduling for the 8nm tri-cluster layout (2x M4 Cheetah @ 2.73 GHz + 2x Cortex-A75 @ 2.31 GHz + 4x Cortex-A55 @ 1.95 GHz).
* **Purge of 12 Obsolete CPU Erratas:** Cleaned out redundant silicon errata workarounds for Cortex-A55, A75, and M4 steppings not applicable to the Exynos 9820, eliminating unnecessary pipeline barriers and branch stalls.
* **Timer Overhead Reduction:** Disabled `ARM_ARCH_TIMER_OOL_WORKAROUND` to avoid costly software trapping on system timer reads.

### ❄️ Low-Temperature Operation & Power Efficiency
* **Cold Idle Thermals:** Average cold idle temperature sits at **29°C – 33°C** at ambient room temperature.
* **Idling Frequencies:** Efficient downclocking at idle — Mid cores rest at 507 MHz, Big cores at 520 MHz.
* **Energy-Aware Scheduling (EAS):** Tuned `schedutil` governor with an ultra-responsive 500us ramp-up window on touch input, dropping back to minimum energy states immediately upon touch release.
* **Telemetry Wakelock Liposuction:** Pruned invasive Samsung telemetry and logging wakelocks, providing clean deep sleep while keeping FCM/APNs push notifications instant.

### 🗄️ Storage & Modern Filesystems
* **Native EROFS Backport:** Backported modern Enhanced Read-Only File System with upstream LZ4 pcluster decompression for fast app loading on modern Android 14/15/16 system partitions.
* **OverlayFS Integration:** Built-in OverlayFS driver for modular rootless changes and dynamic system mounts.
* **ZRAM with ZSTD Compression:** 2.5 GB swap partition powered by **ZSTD** compression active by default (`lzo lz4 deflate [zstd]`), achieving higher compression ratios and lower decompression latencies than legacy LZO.
* **UFS 2.1 Multi-Queue (`blk-mq`):** Upstream block multi-queue layer with `mq-deadline` for consistent flash I/O throughput.

### 🌐 High-Speed Networking & Security
* **TCP BBR:** Google BBR congestion control algorithm active by default, boosting throughput and minimizing packet loss latency over Wi-Fi 6 and 4G/LTE.
* **Wi-Fi 6 (802.11ax) Stability:** Synchronized Broadcom `bcmdhd` driver configuration with Target Wake Time (TWT) support.
* **Hardware eBPF JIT:** `net.core.bpf_jit_enable = 1` active for hardware packet filtering and system tracing.
* **WireGuard In-Kernel:** Ultra-fast VPN tunneling directly in kernel space.

### 💡 Hardware Custom Subsystems & Hi-Fi Audio
* **MAX86915 Rear RGB Optical Driver:** Custom kernel sysfs interface (`/sys/class/leds/hrm_red`, `hrm_green`, `hrm_blue`) with analog PWM current control for the rear heart-rate sensor LED array.
* **POST Hardware Boot Signature:** Hardware self-test optical animation during kernel boot initialization.
* **Madera Audio Hi-Fi DAC:** Clamped digital audio ceiling at 128 (0 dBFS) on Cirrus Logic hardware, preventing DAC clipping and distortion at maximum volume.

---

## 📥 Installation Guide

### Prerequisites
1. Unlocked Bootloader (Knox 0x1).
2. Custom Recovery installed (**TWRP** or **OrangeFox**).
3. **Mandatory:** Create a full backup of your current `boot` and `dtbo` partitions in recovery before proceeding.

### Recovery Installation (TWRP / OrangeFox)
1. Download the ZIP matching your preference:
   * **KernelSU Root:** `SOVR-Kernel-v3.1-OneUI6-beyond2lte.zip`
   * **Clean / Non-Root:** `SOVR-Kernel-v3.1-OneUI6-NoKSU-beyond2lte.zip`
2. Boot into Recovery mode (`Volume Up + Bixby + Power` while connected to USB or PC).
3. In Recovery, navigate to **Install** and select the downloaded ZIP.
4. **Swipe to confirm flash**. AnyKernel3 will automatically patch your kernel and DTBO while retaining your existing ramdisk.
5. Wipe Dalvik/ART Cache (optional, recommended).
6. Reboot to System.

---

## 🔨 Building From Source

### Toolchain Setup
SOVR Kernel v3.1 requires Neutron Clang 24 (or modern Clang with LLVM integrated assembler) and GNU AArch64 binutils:

```bash
# Clone the repository
git clone https://github.com/SOVR-Technologies/SOVR-Kernel-S10-Series.git -b main
cd SOVR-Kernel-S10-Series

# Ensure Neutron Clang is installed in your toolchain path (e.g. ~/toolchains/neutron-latest)
export PATH=~/toolchains/neutron-latest/bin:$PATH
```

### Build Commands
```bash
# Clean previous builds
make mrproper

# Build KSU variant
./build.sh all

# Or build manually using the defconfig
make ARCH=arm64 CC=clang beyond2lte_defconfig
make ARCH=arm64 CC=clang -j$(nproc)
```

---

## 📜 Version History

<details>
<summary><b>Click to expand Changelog (v1.0 ➔ v3.1)</b></summary>

### v3.1 (Current)
* **Neutron Clang 24.0.0git:** Upgraded compiler toolchain with full LLVM integrated binutils (`llvm-ar`, `llvm-nm`, `llvm-objdump`, `llvm-strip`).
* **Microarchitecture Tuning:** Targeted `-mcpu=exynos-m4+crypto` pipeline optimizations.
* **Purged 12 CPU Erratas:** Removed obsolete Cortex-A55, A75, and M4 errata workarounds and disabled `ARM_ARCH_TIMER_OOL_WORKAROUND`.
* **Distinct KSU & Non-KSU Builds:** Clean localversion strings (`-OpenELA+ELTS-SOVR-3.1-KSU` / `-OpenELA+ELTS-SOVR-3.1-NoKSU`).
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
* **UFS Multi-Queue:** Activated `blk-mq` for storage subsystem.

### v1.0 – v1.3
* Initial public release with Proton Clang 13, AnyKernel3 packaging, WireGuard, and BBR.
</details>

---

## 🤝 Credits & Acknowledgements

* **Linux Kernel & OpenELA Project** — For the upstream 4.14.y LTS source.
* **Samsung Electronics** — For the base Exynos 9820 kernel sources.
* **LineageOS Team (`linux4`, `Ivan_Meler`)** — For Exynos 9820 AOSP hardware enablement.
* **osm0sis** — For the ubiquitous **AnyKernel3** deployment template.
* **KernelSU-Next Team** — For the modern Android root solution.
* **Neutron Toolchains** — For the LLVM Clang compiler suite.
* **Apricity ROM Team** — For the Galaxy S10 One UI 6.1.1 port ecosystem.

---

## 📄 License & Source Compliance

This project is licensed under the terms of the **GNU General Public License version 2 (GPL-2.0)** in accordance with the Linux Kernel license requirements. Full source code is publicly accessible at [GitHub](https://github.com/SOVR-Technologies/SOVR-Kernel-S10-Series).

**Crafted with precision by [SOVR Technologies](https://github.com/SOVR-Technologies).**
