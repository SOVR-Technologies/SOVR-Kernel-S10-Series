#!/usr/bin/env python3
import os
import sys
import shutil
import zipfile
import subprocess
import glob
import argparse

KERNEL_DIR = "/home/rui/kernel_s10"
AK3_DIR = os.path.join(KERNEL_DIR, "anykernel3")
IMAGE_SRC = os.path.join(KERNEL_DIR, "arch/arm64/boot/Image")
OUT_WINDOWS_DIR = "/mnt/d/Kernels/SOVR S10/out"

BANNER_TEXT = r"""==========================================
    _____ _____  _    _ _____  
   / ____/ __ \ | |  | |  __ \ 
  | (___| |  | || |  | |  _  / 
   \___ \| |__| |\ \_/ /| | \ \ 
  |_____/ \____/  \___/ |_|  \_\
==========================================
         S O V R   K E R N E L
    Samsung Galaxy S10 Series (Exynos 9820)
       Base: 4.14.357-OpenELA ELTS (v4.0 Quantum)
==========================================
"""

def generate_anykernel_sh(variant="oneui6"):
    if variant == "lineageos":
        kernel_str = "SOVR Kernel v4.0 Quantum (LineageOS / AOSP) - Galaxy S10 Series"
        ksu_block = ""
        cmdline_block = "# Preserving LineageOS native cmdline"
    elif variant == "oneui6-noksu":
        kernel_str = "SOVR Kernel v4.0 Quantum (OneUI 6 / No-KSU) - Galaxy S10 Series"
        ksu_block = ""
        cmdline_block = """# Preserving One UI 6 native cmdline
if [ -f "$ramdisk/fstab.exynos9820" ] && [ ! -f "$ramdisk/fstab.default" ]; then
    cp -f "$ramdisk/fstab.exynos9820" "$ramdisk/fstab.default";
fi;"""
    else: # oneui6 (default)
        kernel_str = "SOVR Kernel v4.0 Quantum (OneUI 6 / Android 14) - Galaxy S10 Series"
        ksu_block = """
if [ -d "/data/adb/modules" ]; then
    ui_print "  • Instalando módulo SOVR LED Notifier v2 en KernelSU...";
    mkdir -p /data/adb/modules/sovr_led;
    cp -rf $home/ksu_module/* /data/adb/modules/sovr_led/;
    chown -R 0:0 /data/adb/modules/sovr_led 2>/dev/null;
    chmod 755 /data/adb/modules/sovr_led /data/adb/modules/sovr_led/webroot /data/adb/modules/sovr_led/service.sh 2>/dev/null;
    chmod 644 /data/adb/modules/sovr_led/module.prop /data/adb/modules/sovr_led/webroot/index.html 2>/dev/null;
    [ -d /data/adb/modules/sovr_led/scripts ] && chmod 755 /data/adb/modules/sovr_led/scripts /data/adb/modules/sovr_led/scripts/*.sh 2>/dev/null;
    for f in config.json led.state profile.state wakelocks.conf led.conf; do
        [ -f "/data/adb/modules/sovr_led/$f" ] && chmod 644 "/data/adb/modules/sovr_led/$f" 2>/dev/null;
    done;
fi;
"""
        cmdline_block = """# Preserving One UI 6 native cmdline
if [ -f "$ramdisk/fstab.exynos9820" ] && [ ! -f "$ramdisk/fstab.default" ]; then
    cp -f "$ramdisk/fstab.exynos9820" "$ramdisk/fstab.default";
fi;"""

    return f"""# AnyKernel3 Ramdisk Mod Script
# SOVR Kernel for Samsung Galaxy S10 Series (beyond0lte/1lte/2lte / exynos9820)

## AnyKernel setup
# begin properties
properties() {{ '
kernel.string={kernel_str}
do.devicecheck=1
do.modules=0
do.systemless=1
do.cleanup=1
do.cleanuponabort=0
device.name1=beyond2lte
device.name2=beyond2
device.name3=beyond1lte
device.name4=beyond1
device.name5=beyond0lte
device.name6=beyond0
device.name7=SM-G975F
device.name8=SM-G973F
device.name9=SM-G970F
supported.versions=
supported.patchlevels=
'; }} # end properties

# shell variables
block=/dev/block/by-name/boot;
is_slot_device=0;
ramdisk_compression=auto;
customdd="bs=1048576";

## AnyKernel methods (DO NOT CHANGE)
. tools/ak3-core.sh;

ui_print " ";
ui_print "  • Optimizando almacenamiento (/data)...";
$bin/busybox fstrim -v /data 2>/dev/null;

## Boot install
ui_print "  • Desempaquetando boot.img existente...";
split_boot;

{cmdline_block}

ui_print "  • Inyectando SOVR Kernel Image...";
flash_boot;
{ksu_block}
ui_print "  • ¡Instalación de SOVR Kernel v4.0 Quantum completada!";
## end boot install
"""

def main():
    parser = argparse.ArgumentParser(description="Empaquetador AnyKernel3 para SOVR Kernel")
    parser.add_argument("--variant", choices=["oneui6", "oneui6-noksu", "lineageos", "auto"], default="auto",
                        help="Variante de kernel: oneui6, oneui6-noksu, lineageos o auto")
    args = parser.parse_args()

    variant = args.variant
    if not variant or variant == "auto":
        cfg_file = os.path.join(KERNEL_DIR, ".config")
        if not os.path.isfile(cfg_file):
            cfg_file = os.path.join(KERNEL_DIR, "arch/arm64/configs/exynos9820-beyond2lte_defconfig")
        with open(cfg_file) as f:
            cfg_data = f.read()
        if "NoKSU" in cfg_data or "# CONFIG_KSU is not set" in cfg_data:
            variant = "oneui6-noksu"
        elif "LineageOS" in cfg_data:
            variant = "lineageos"
        else:
            variant = "oneui6" 
            
    if variant == "lineageos":
        zip_name = "SOVR-Kernel-v4.0-Quantum-LineageOS-beyond2lte.zip"
        print("=== Empaquetando SOVR Kernel v4.0 Quantum para LineageOS / AOSP (Sin KSU) ===")
    elif variant == "oneui6-noksu":
        zip_name = "SOVR-Kernel-v4.0-Quantum-OneUI6-NoKSU-beyond2lte.zip"
        print("=== Empaquetando SOVR Kernel v4.0 Quantum para One UI 6 (Sin KSU - Stock Clean) ===")
    else:
        zip_name = "SOVR-Kernel-v4.0-Quantum-OneUI6-beyond2lte.zip"
        print("=== Empaquetando SOVR Kernel v4.0 Quantum para One UI 6 (Con KSU Next v3.4.2 + SuSFS v1.5.5) ===")
    
    if not os.path.isfile(IMAGE_SRC):
        print(f"[-] Error: No se encontró el binario del kernel en {IMAGE_SRC}")
        return False
        
    os.makedirs(AK3_DIR, exist_ok=True)
    os.makedirs(OUT_WINDOWS_DIR, exist_ok=True)

    # Copy Image
    print("[*] Copiando Image a AnyKernel3...")
    shutil.copy2(IMAGE_SRC, os.path.join(AK3_DIR, "Image"))

    # Write banner and anykernel.sh
    print("[*] Configurando banner y anykernel.sh...")
    with open(os.path.join(AK3_DIR, "banner"), "w", encoding="utf-8") as f:
        f.write(BANNER_TEXT)
        
    with open(os.path.join(AK3_DIR, "anykernel.sh"), "w", encoding="utf-8") as f:
        f.write(generate_anykernel_sh(variant))

    # Clean unused files
    for clean_item in [".git", "README.md", "version", "modules"]:
        p = os.path.join(AK3_DIR, clean_item)
        if os.path.isdir(p):
            shutil.rmtree(p)
        elif os.path.isfile(p):
            os.remove(p)

    # Exclude ksu_module for LineageOS or Non-KSU variants without deleting it from disk
    exclude_args = "-x '*.git*'"
    if variant in ["lineageos", "oneui6-noksu"]:
        exclude_args += " -x 'ksu_module*'"

    # Create ZIP archive
    zip_path_wsl = os.path.join(OUT_WINDOWS_DIR, zip_name)
    print(f"[*] Creando archivo zip flasheable: {zip_path_wsl}...")
    
    if os.path.exists(zip_path_wsl):
        os.remove(zip_path_wsl)

    cmd = f"cd '{AK3_DIR}' && zip -r9 '{zip_path_wsl}' * {exclude_args}"
    res = subprocess.run(["bash", "-c", cmd])
    if res.returncode != 0:
        print("[-] Error creando el archivo zip")
        return False

    size_mb = os.path.getsize(zip_path_wsl) / (1024 * 1024)
    print(f"[V] ¡ZIP GENERADO CON ÉXITO! ({size_mb:.2f} MB)")
    print(f"    Ruta en Windows: D:\\Kernels\\SOVR S10\\out\\{zip_name}")
    return True

if __name__ == "__main__":
    main()
