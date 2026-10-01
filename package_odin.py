#!/usr/bin/env python3
import os
import struct
import subprocess
import shutil

KERNEL_DIR = "/home/rui/kernel_s10"
STOCK_BOOT = os.path.join(KERNEL_DIR, "stock_boot/boot.img")
NEW_IMAGE = os.path.join(KERNEL_DIR, "arch/arm64/boot/Image")
WORK_DIR = os.path.join(KERNEL_DIR, "out/odin_build")
OUT_WINDOWS_DIR = "/mnt/d/Kernels/SOVR S10/out"
TAR_NAME = "SOVR-Kernel-v1.2-beyond2lte.tar"

def main():
    print("=== Empaquetando SOVR Kernel para Odin (.tar) ===")
    if not os.path.isfile(NEW_IMAGE):
        print(f"[-] Error: Kernel Image no encontrado en {NEW_IMAGE}")
        return False
    if not os.path.isfile(STOCK_BOOT):
        print(f"[-] Error: Stock boot.img no encontrado en {STOCK_BOOT}")
        return False

    os.makedirs(WORK_DIR, exist_ok=True)
    os.makedirs(OUT_WINDOWS_DIR, exist_ok=True)

    with open(NEW_IMAGE, "rb") as f:
        kernel_data = f.read()
    kernel_size = len(kernel_data)
    print(f"[+] Nuevo Kernel Image size: {kernel_size} bytes ({kernel_size / (1024*1024):.2f} MB)")

    with open(STOCK_BOOT, "rb") as f:
        stock_data = bytearray(f.read())

    # Update kernel_size in Android Boot Header (offset 8, 4 bytes uint32 little-endian)
    stock_data[8:12] = struct.pack("<I", kernel_size)

    # Kernel starts at page_size (offset 2048)
    PAGE_SIZE = 2048
    end_offset = PAGE_SIZE + kernel_size
    stock_data[PAGE_SIZE:end_offset] = kernel_data

    # Zero out any leftover bytes between end_offset and previous kernel end
    zero_pad_end = PAGE_SIZE + max(kernel_size, 45053964)
    for i in range(end_offset, min(len(stock_data), zero_pad_end)):
        stock_data[i] = 0

    new_boot_path = os.path.join(WORK_DIR, "boot.img")
    with open(new_boot_path, "wb") as f:
        f.write(stock_data)
    print(f"[+] Nuevo boot.img generado ({len(stock_data)} bytes)")

    # Compress with lz4 -B6 --content-size
    print("[*] Comprimiendo boot.img a boot.img.lz4 (formato Samsung Odin)...")
    lz4_path = os.path.join(WORK_DIR, "boot.img.lz4")
    if os.path.exists(lz4_path):
        os.remove(lz4_path)

    cmd = f"lz4 -B6 --content-size -f '{new_boot_path}' '{lz4_path}'"
    res = subprocess.run(["bash", "-c", cmd])
    if res.returncode != 0:
        print("[-] Error comprimiendo con lz4")
        return False
    print(f"[+] boot.img.lz4 generado ({os.path.getsize(lz4_path) / (1024*1024):.2f} MB)")

    # Create TAR file
    tar_out_wsl = os.path.join(OUT_WINDOWS_DIR, TAR_NAME)
    if os.path.exists(tar_out_wsl):
        os.remove(tar_out_wsl)

    print(f"[*] Creando tar flasheable para Odin: {tar_out_wsl}...")
    tar_cmd = f"cd '{WORK_DIR}' && tar -H ustar -cf '{tar_out_wsl}' boot.img.lz4"
    res = subprocess.run(["bash", "-c", tar_cmd])
    if res.returncode != 0:
        print("[-] Error creando tar")
        return False

    size_mb = os.path.getsize(tar_out_wsl) / (1024 * 1024)
    print(f"[V] ¡TAR ODIN GENERADO CON ÉXITO! ({size_mb:.2f} MB)")
    print(f"    Ruta en Windows: D:\\Kernels\\SOVR S10\\out\\{TAR_NAME}")
    return True

if __name__ == "__main__":
    main()
