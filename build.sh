#!/usr/bin/env bash
# ==============================================================================
#  SOVR Kernel Build Script - Samsung Galaxy S10+ (Exynos 9820 / beyond2lte)
# ==============================================================================

set -eo pipefail

START_TIME=$(date +%s)
KERNEL_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "${KERNEL_ROOT}"
TOOLCHAIN="/home/rui/toolchains/neutron-latest"
OUT_DIR="${KERNEL_ROOT}/out"
WINDOWS_OUT="/mnt/d/Kernels/SOVR S10/out"

# Kernel & Target Information
export ARCH=arm64
export SUBARCH=arm64
export PLATFORM_VERSION=12
export ANDROID_MAJOR_VERSION=s
export KBUILD_BUILD_USER="ruuiii"
export KBUILD_BUILD_HOST="sovr-builder"

DEFCONFIG="exynos9820-beyond2lte_defconfig"

# Setup Toolchain & CCache
if [ -d "${TOOLCHAIN}/bin" ]; then
    export PATH="${TOOLCHAIN}/bin:${PATH}"
    echo "[+] Toolchain Neutron Clang detectada en: ${TOOLCHAIN}"
else
    echo "[-] Error: Toolchain no encontrada en ${TOOLCHAIN}"
    exit 1
fi

if command -v ccache &>/dev/null; then
    export USE_CCACHE=1
    CCACHE="ccache "
    echo "[+] ccache habilitado ($(ccache -V | head -n 1))"
else
    CCACHE=""
    echo "[*] ccache no detectado, compilando sin caché"
fi

CLANG_VER=$(clang --version | head -n 1)
echo "[+] Compilador: ${CLANG_VER}"

# Parse Arguments
ACTION="all"
if [ "$1" != "" ]; then
    ACTION="$1"
fi

case "$ACTION" in
    clean)
        echo "[*] Limpiando árbol de compilación..."
        make ARCH=arm64 clean
        make ARCH=arm64 mrproper
        rm -rf "${OUT_DIR}"
        echo "[+] Limpieza completada."
        exit 0
        ;;
    config)
        echo "[*] Generando defconfig: ${DEFCONFIG}..."
        make ARCH=arm64 PLATFORM_VERSION=12 ANDROID_MAJOR_VERSION=s "${DEFCONFIG}"
        make ARCH=arm64 PLATFORM_VERSION=12 ANDROID_MAJOR_VERSION=s olddefconfig
        echo "[+] .config generado con éxito."
        exit 0
        ;;
    all|build)
        echo "=================================================================="
        echo " Iniciando compilación de SOVR Kernel para Galaxy S10+ (beyond2lte)"
        echo "=================================================================="

        if [ ! -f "${KERNEL_ROOT}/.config" ]; then
            echo "[*] Generando configuración inicial: ${DEFCONFIG}..."
            make ARCH=arm64 PLATFORM_VERSION=12 ANDROID_MAJOR_VERSION=s "${DEFCONFIG}"
        fi
        make ARCH=arm64 PLATFORM_VERSION=12 ANDROID_MAJOR_VERSION=s olddefconfig

        mkdir -p "${OUT_DIR}"
        mkdir -p "${WINDOWS_OUT}" 2>/dev/null || true

        JOBS="${JOBS:-3}"
        echo "[*] Compilando con ${JOBS} hilos..."
        make -j${JOBS} \
            ARCH=arm64 \
            PLATFORM_VERSION=12 \
            ANDROID_MAJOR_VERSION=s \
            CC="${CCACHE}clang" \
            HOSTCC="${CCACHE}clang" \
            HOSTCXX="${CCACHE}clang++" \
            LD=ld.lld \
            AR=llvm-ar \
            NM=llvm-nm \
            OBJCOPY=llvm-objcopy \
            OBJDUMP=llvm-objdump \
            OBJSIZE=llvm-size \
            STRIP=llvm-strip \
            CLANG_TRIPLE="aarch64-linux-gnu-" \
            CROSS_COMPILE="aarch64-linux-gnu-" \
            CROSS_COMPILE_ARM32="arm-linux-gnueabi-"

        IMAGE="${KERNEL_ROOT}/arch/arm64/boot/Image"
        if [ -f "${IMAGE}" ]; then
            END_TIME=$(date +%s)
            DURATION=$((END_TIME - START_TIME))
            SIZE=$(du -h "${IMAGE}" | awk '{print $1}')
            
            echo ""
            echo "=================================================================="
            echo " [V] ¡COMPILACIÓN COMPLETADA CON ÉXITO!"
            echo " Binario: ${IMAGE} (${SIZE})"
            echo " Tiempo:  $((DURATION / 60))m $((DURATION % 60))s"
            echo "=================================================================="
            
            cp -f "${IMAGE}" "${OUT_DIR}/Image"
            if [ -d "${WINDOWS_OUT}" ]; then
                cp -f "${IMAGE}" "${WINDOWS_OUT}/Image"
                echo "[+] Imagen copiada a: D:\\Kernels\\SOVR S10\\out\\Image"
            fi

            if [ -f "${KERNEL_ROOT}/package_anykernel3.py" ]; then
                echo ""
                python3 "${KERNEL_ROOT}/package_anykernel3.py" --variant auto
            fi
        else
            echo "[-] Error: arch/arm64/boot/Image no fue generado."
            exit 1
        fi
        ;;
    *)
        echo "Uso: $0 [build|config|clean]"
        exit 1
        ;;
esac
