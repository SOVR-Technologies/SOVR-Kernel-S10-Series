#!/usr/bin/env python3
import os
import shutil
import zipfile
import subprocess
import glob

KERNEL_DIR = "/home/rui/kernel_s10"
AK3_DIR = os.path.join(KERNEL_DIR, "anykernel3")
IMAGE_SRC = os.path.join(KERNEL_DIR, "arch/arm64/boot/Image")
ZIP_OUT_NAME = "SOVR-Kernel-v1.3-beyond2lte.zip"
OUT_WINDOWS_DIR = "/mnt/d/Kernels/SOVR S10/out"

BANNER_TEXT = """==========================================
    _____ _____  _    _ _____  
   / ____/ __ \ | |  | |  __ \ 
  | (___| |  | || |  | | |__) |
   \___ \| |  | || |  | |  _  / 
   ____) | |__| |\ \_/ /| | \ \ 
  |_____/ \____/  \___/ |_|  \_\
==========================================
         S O V R   K E R N E L
    Samsung Galaxy S10+ (Exynos 9820)
       Base: 4.14.113 Stock Clean
==========================================
"""

ANYKERNEL_SH = """# AnyKernel3 Ramdisk Mod Script
# SOVR Kernel for Samsung Galaxy S10+ (beyond2lte / exynos9820)

## AnyKernel setup
# begin properties
properties() { '
kernel.string=SOVR Kernel v1.3 - Galaxy S10+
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
'; } # end properties

# shell variables
block=/dev/block/by-name/boot;
is_slot_device=0;
ramdisk_compression=none;

## AnyKernel methods (DO NOT CHANGE)
. tools/ak3-core.sh;

ui_print " ";
ui_print "  • Optimizando almacenamiento (/data)...";
$bin/busybox fstrim -v /data 2>/dev/null;

## Boot install
ui_print "  • Desempaquetando boot.img existente...";
split_boot;

# Hardware & fstab suffix fixes for One UI 5/6 and modern Android init
patch_cmdline "androidboot.fstab_suffix" "androidboot.fstab_suffix=exynos9820";
patch_cmdline "androidboot.hardware" "androidboot.hardware=exynos9820";

if [ -f "$ramdisk/fstab.exynos9820" ] && [ ! -f "$ramdisk/fstab.default" ]; then
    cp -f "$ramdisk/fstab.exynos9820" "$ramdisk/fstab.default";
fi;

ui_print "  • Inyectando SOVR Kernel Image...";
flash_boot;

if [ -d "/data/adb/modules" ]; then
    ui_print "  • Instalando módulo SOVR LED Notifier en KernelSU...";
    mkdir -p /data/adb/modules/sovr_led;
    cp -rf $home/ksu_module/* /data/adb/modules/sovr_led/;
    chmod 755 /data/adb/modules/sovr_led/*.sh 2>/dev/null;
fi;

ui_print "  • Instalación completada con éxito.";
## end boot install
"""

def main():
    print("=== Empaquetando SOVR Kernel con AnyKernel3 ===")
    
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
        f.write(ANYKERNEL_SH)

    # Clean unused files
    for clean_item in [".git", "README.md", "version", "modules"]:
        p = os.path.join(AK3_DIR, clean_item)
        if os.path.isdir(p):
            shutil.rmtree(p)
        elif os.path.isfile(p):
            os.remove(p)

    # Create ZIP archive
    zip_path_wsl = os.path.join(OUT_WINDOWS_DIR, ZIP_OUT_NAME)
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
    print(f"    Ruta en Windows: D:\\Kernels\\SOVR S10\\out\\{ZIP_OUT_NAME}")
    return True

if __name__ == "__main__":
    main()
