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

BANNER_TEXT = """==========================================
    _____ _____  _    _ _____  
   / ____/ __ \ | |  | |  __ \ 
  | (___| |  | || |  | |  _  / 
   ____) | |__| |\ \_/ /| | \ \ 
  |_____/ \____/  \___/ |_|  \_\
==========================================
         S O V R   K E R N E L
    Samsung Galaxy S10+ (Exynos 9820)
       Base: 4.14.357-openela LTS
==========================================
"""

def generate_anykernel_sh(variant="oneui"):
    if variant == "lineageos":
        kernel_str = "SOVR Kernel v3.1 (LineageOS / AOSP) - Galaxy S10+"
        ksu_block = ""
        cmdline_block = "# Preserving LineageOS native cmdline"
    elif variant == "oneui6-noksu":
        kernel_str = "SOVR Kernel v3.1 (OneUI 6 / No-KSU) - Galaxy S10+"
        ksu_block = ""
        cmdline_block = """# Preserving One UI 6 native cmdline
if [ -f "$ramdisk/fstab.exynos9820" ] && [ ! -f "$ramdisk/fstab.default" ]; then
    cp -f "$ramdisk/fstab.exynos9820" "$ramdisk/fstab.default";
fi;"""
    elif variant == "oneui6":
        kernel_str = "SOVR Kernel v3.1 (OneUI 6 / Android 14) - Galaxy S10+"
        ksu_block = """
if [ -d "/data/adb/modules" ]; then
    ui_print "  • Instalando módulo SOVR LED Notifier en KernelSU...";
    mkdir -p /data/adb/modules/sovr_led;
    cp -rf $home/ksu_module/* /data/adb/modules/sovr_led/;
    chmod 755 /data/adb/modules/sovr_led/*.sh 2>/dev/null;
fi;
"""
        cmdline_block = """# Preserving One UI 6 native cmdline
if [ -f "$ramdisk/fstab.exynos9820" ] && [ ! -f "$ramdisk/fstab.default" ]; then
    cp -f "$ramdisk/fstab.exynos9820" "$ramdisk/fstab.default";
fi;"""
    else:
        kernel_str = "SOVR Kernel v3.1 (OneUI + KSU 3.4.2) - Galaxy S10+"
        ksu_block = """
if [ -d "/data/adb/modules" ]; then
    ui_print "  • Instalando módulo SOVR LED Notifier en KernelSU...";
    mkdir -p /data/adb/modules/sovr_led;
    cp -rf $home/ksu_module/* /data/adb/modules/sovr_led/;
    chmod 755 /data/adb/modules/sovr_led/*.sh 2>/dev/null;
fi;
"""
        cmdline_block = """# Hardware & fstab suffix fixes for One UI
patch_cmdline "androidboot.fstab_suffix" "androidboot.fstab_suffix=exynos9820";
patch_cmdline "androidboot.hardware" "androidboot.hardware=exynos9820";

if [ -f "$ramdisk/fstab.exynos9820" ] && [ ! -f "$ramdisk/fstab.default" ]; then
    cp -f "$ramdisk/fstab.exynos9820" "$ramdisk/fstab.default";
fi;"""

    return f"""# AnyKernel3 Ramdisk Mod Script
# SOVR Kernel for Samsung Galaxy S10+ (beyond2lte / exynos9820)

## AnyKernel setup
# begin properties
properties() {{ '
kernel.string={kernel_str}
do.devicecheck=0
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
device.name7=beyondx
device.name8=SM-G975F
device.name9=SM-G973F
device.name10=SM-G970F
supported.versions=
supported.patchlevels=
'; }} # end properties

# shell variables
block=/dev/block/by-name/boot;
is_slot_device=0;
ramdisk_compression=auto;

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
ui_print "  • ¡Instalación completada con éxito!";
## end boot install
"""

def main():
    parser = argparse.ArgumentParser(description="Empaquetador AnyKernel3 para SOVR Kernel")
    parser.add_argument("--variant", choices=["oneui", "oneui6", "oneui6-noksu", "lineageos", "auto"], default="auto",
                        help="Variante de kernel: oneui, oneui6, oneui6-noksu, lineageos o auto")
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
        elif "OneUI6" in cfg_data or "CONFIG_UH=y" in cfg_data:
            variant = "oneui6"
        elif "LineageOS" in cfg_data:
            variant = "lineageos"
        else:
            variant = "oneui" 
            
    if variant == "lineageos":
        zip_name = "SOVR-Kernel-v3.1-LineageOS-beyond2lte.zip"
        print("=== Empaquetando SOVR Kernel v3.1 para LineageOS / AOSP (Sin KSU) ===")
    elif variant == "oneui6-noksu":
        zip_name = "SOVR-Kernel-v3.1-OneUI6-NoKSU-beyond2lte.zip"
        print("=== Empaquetando SOVR Kernel v3.1 para One UI 6 (Sin KSU - Stock Clean) ===")
    elif variant == "oneui6":
        zip_name = "SOVR-Kernel-v3.1-OneUI6-beyond2lte.zip"
        print("=== Empaquetando SOVR Kernel v3.1 para One UI 6 (Con KSU Next v3.4.2) ===")
    else:
        zip_name = "SOVR-Kernel-v3.1-OneUI-beyond2lte.zip"
        print("=== Empaquetando SOVR Kernel v3.1 para One UI 4 (Con KSU Next v3.4.2) ===")
    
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

    # If LineageOS or Non-KSU, do not include ksu_module in ZIP
    if variant in ["lineageos", "oneui6-noksu"]:
        ksu_mod = os.path.join(AK3_DIR, "ksu_module")
        if os.path.exists(ksu_mod):
            shutil.rmtree(ksu_mod)

    # Create ZIP archive
    zip_path_wsl = os.path.join(OUT_WINDOWS_DIR, zip_name)
    print(f"[*] Creando archivo zip flasheable: {zip_path_wsl}...")
    
    if os.path.exists(zip_path_wsl):
        os.remove(zip_path_wsl)

    cmd = f"cd '{AK3_DIR}' && zip -r9 '{zip_path_wsl}' * -x '*.git*'"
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
