# SOVR Kernel — Samsung Galaxy S10 Series

[![Linux Kernel](https://img.shields.io/badge/Linux-4.14.357-blue.svg)](https://kernel.org/)
[![OpenELA](https://img.shields.io/badge/OpenELA-Extended%20LTS-brightgreen.svg)](https://openela.org/)
[![SoC](https://img.shields.io/badge/SoC-Exynos%209820-red.svg)](https://www.samsung.com/semiconductor/minisite/exynos/products/mobileprocessor/exynos-9-series-9820/)
[![Compiler](https://img.shields.io/badge/Compiler-Proton%20Clang%2013-blueviolet.svg)](https://github.com/kdrag0n/proton-clang)
[![Release](https://img.shields.io/badge/Release-v2.2-success.svg)](https://github.com/SOVR-Technologies/SOVR-Kernel-S10-Series/releases)
[![License](https://img.shields.io/badge/License-GPL--2.0-yellow.svg)](https://www.gnu.org/licenses/old-licenses/gpl-2.0.html)

**SOVR Kernel** is a high-performance, low-latency, and battery-efficient custom kernel for the **Samsung Galaxy S10 family** (Exynos 9820), built on top of the latest **OpenELA Extended LTS (4.14.357)** upstream and tuned to squeeze 100% of the hardware potential.

---

## 📱 Supported Devices

| Codename | Model | Commercial Name | Display | Rear LEDs (HRM) | Fingerprint |
| :--- | :--- | :--- | :--- | :---: | :--- |
| **`beyond0lte`** | SM-G970F / DS / N | Samsung Galaxy S10e | Flat 1080x2280 | ❌ | Side Capacitive |
| **`beyond1lte`** | SM-G973F / DS / N | Samsung Galaxy S10 | Edge 1440x3040 | ✔️ | Ultrasonic In-Display |
| **`beyond2lte`** | SM-G975F / DS / N | Samsung Galaxy S10+ | Edge 1440x3040 | ✔️ | Ultrasonic In-Display |
| **`beyondx`** | SM-G977B / N | Samsung Galaxy S10 5G | Edge 1440x3040 | ✔️ | Ultrasonic In-Display |

> **Universal AnyKernel3 Delivery:** A single flashable ZIP automatically detects the device model and dynamically patches the corresponding Device Tree Overlay (`dtbo.img`).

---

## ⚡ Two Dedicated Architecture Variants

Because Samsung Stock firmware and AOSP custom ROMs rely on fundamentally incompatible encryption and hypervisor stacks, SOVR Kernel is delivered in two purpose-built variants:

```
SOVR Kernel v2.2
 ├── 🟢 One UI 4 Variant (Stock / One UI Ports)
 │    ├── Samsung Knox Flash Memory Protector (FMP) & SDP Hardware Crypto
 │    ├── Samsung Knox EL2 Hypervisor Context (CONFIG_UH=y)
 │    ├── Integrated KernelSU-Next v3.4.2 (Code 33355) with Manual Hooks
 │    └── Standard ext4 / f2fs Partition Stack
 │
 └── 🔵 LineageOS / AOSP Variant (AOSP Android 14 / 15 / 16)
      ├── Google Upstream Metadata Encryption (CONFIG_DM_DEFAULT_KEY=y, fscrypt)
      ├── Modern EROFS Filesystem Driver with Upstream LZ4 Decompression
      ├── Blkio / Block Cgroup Controller (CONFIG_BLK_CGROUP=y)
      └── Clean EL2 Hypervisor Removal (Prevents TIMA_RKP_VMM_PANIC)
```

---

## 🚀 Key Features & Superpowers

### 🧠 Memory & Storage Engine
* **ZRAM with ZSTD:** 2.5 GB swap partition configured with native **ZSTD** compression algorithm active by default (`lzo lz4 deflate [zstd]`), offering maximum compression ratio with near-zero decompression latency.
* **UFS 2.1 Multi-Queue (`blk-mq`):** Upstream block multi-queue layer with `mq-deadline` and tuned `cfq` schedulers for low-latency concurrent flash I/O.
* **EROFS Backport:** Native support for Enhanced Read-Only Filesystems with modern LZ4 algorithms used in latest Android 14/15/16 system partitions.

### ⚡ CPU & GPU Performance
* **Tuned Energy-Aware Scheduling (EAS):**
  * 2x **Exynos M4 Cheetah** Cores @ up to 2.73 GHz (High-demand / UI thread boost)
  * 2x **Cortex-A75** Cores @ up to 2.31 GHz (Sustained multi-threaded compute)
  * 4x **Cortex-A55** Cores @ up to 1.95 GHz (Efficiency & background tasks)
* **Touch Latency Boost:** 500us governor ramp-up for immediate UI responsiveness.
* **Mali-G76 MP12:** Interactive GPU governor tuned for sustained gaming framerates with optimized thermal headroom.

### 🌐 Networking & Security
* **Hardware eBPF JIT:** `net.core.bpf_jit_enable = 1` active for wire-speed network packet filtering, ad-blocking, and telemetry dropping.
* **TCP BBR:** Google BBR congestion control algorithm enabled for lower network latency on Wi-Fi and 4G/LTE.
* **WireGuard:** Native in-kernel VPN acceleration.
* **SLUB Freelist Hardening:** Freelist randomization and integrity checks to prevent heap exploitation.

### 💡 SOVR Hardware Signature & Audio
* **Rear RGB LED Hardware Driver:** Full userspace sysfs interface for the rear MAX86915 optical sensor array (`/sys/class/leds/hrm_red`, `hrm_green`, `hrm_blue`) with independent PWM analog current control.
* **POST Boot Signature:** Hardware self-test animation upon boot (fade-in RGB transition followed by dual white status pulse).
* **Cirrus Logic / Madera Hi-Fi DAC:** Enforced 0 dBFS (128) digital ceiling to eliminate DAC clipping and audio distortion at maximum volume.

---

## 📥 Installation

### Requirements
1. Unlocked Bootloader (Knox 0x1).
2. Custom Recovery installed (**TWRP**, **OrangeFox**, or **LineageOS Recovery**).
3. Back up your existing `boot` partition before flashing.

### Flashing via Recovery
1. Download the appropriate ZIP for your ROM:
   * **One UI 4 / Stock ROMs:** `SOVR-Kernel-v2.2-OneUI-beyond2lte.zip`
   * **LineageOS / PixelOS / AOSP:** `SOVR-Kernel-v2.2-LineageOS-beyond2lte.zip`
2. Reboot into Recovery (`Volume Up + Bixby + Power` while connected to USB).
3. In Recovery, select **Install** -> choose the `.zip` file -> **Swipe to Flash**.
4. Reboot into System. AnyKernel3 will preserve your ramdisk and patch the kernel seamlessly.

---

## 📜 Changelog

<details>
<summary><b>View Version History (v1.0 ➔ v2.2)</b></summary>

### v2.2 (Current)
* **Architecture Split:** Dedicated builds for One UI 4 (Knox FMP) and LineageOS 23.2 (dm-default-key, EROFS).
* **ZRAM ZSTD:** Native ZSTD compression algorithm active by default on 2.5 GB swap.
* **EROFS Driver:** Upgraded EROFS filesystem driver with modern LZ4 pcluster decompression.
* **KernelSU-Next v3.4.2:** Code 33355 with Samsung Knox SDP/FMP bypass and manual hooks.
* **Display Sync:** DSI / DSC slice synchronization stabilization.
* **UTS Release Fix:** Strict 64-character limit adherence for Android 16 userspace compatibility.

### v2.1
* **Madera Audio Fix:** Digital ceiling clamped at 128 (0 dBFS) preventing clipping at maximum headphone volume.
* **Binder Leak Fix:** Fixed `free_async_space` leak preventing `-ENOSPC` freezes under heavy multitasking.
* **SSP Debloat:** Reduced sensorhub debug spam when `SSP_DBG=0`.

### v2.0
* **OpenELA 4.14.357:** Upgraded to final OpenELA Extended LTS stable tree.
* **UFS Multi-Queue:** Switched block layer to multi-queue deadline scheduler.
* **Smart Wakelock Blocker:** Blocked unnecessary Samsung telemetry wakelocks without affecting push notifications.

### v1.3
* **Rear RGB LED POST Animation:** Implemented kernel boot POST sequence.
* **KernelSU Module Integration:** Added auto-deployment of SOVR notification services.

### v1.2
* **MAX86915 RGB Driver:** Introduced sysfs control for red, green, and blue rear LEDs.
* **Audio Gain Boost:** Balanced analog headphone amplifier output.

### v1.1
* **Touch Boost Tuning:** 500us ramp-up on `schedutil` for zero-lag touch response.
* **TCP BBR & WireGuard:** Network stack optimization.

### v1.0
* **Initial Release:** Proton Clang 13.0.0 toolchain, Odin `.tar` and AnyKernel3 `.zip` packaging.
</details>

---

## 🤝 Credits & Acknowledgements

* **Linux Kernel & OpenELA Project** — For the upstream 4.14.y LTS source.
* **Samsung Electronics** — For the base Exynos 9820 kernel sources.
* **LineageOS Team (`linux4`, `Ivan_Meler`)** — For AOSP Exynos 9820 hardware enablement.
* **osm0sis** — For the invaluable **AnyKernel3** deployment template.
* **KernelSU-Next Team** — For next-generation Android root framework.
* **kdrag0n** — For Proton Clang toolchain and optimization concepts.

---

**Crafted with precision by [SOVR Technologies](https://github.com/SOVR-Technologies).**
