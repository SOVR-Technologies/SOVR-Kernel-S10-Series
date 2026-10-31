cmd_drivers/media/platform/exynos/fimc-is2/vendor/mcd/crc32.o := clang -Wp,-MD,drivers/media/platform/exynos/fimc-is2/vendor/mcd/.crc32.o.d -nostdinc -isystem /home/rui/toolchains/neutron-clang/lib/clang/24/include -I./arch/arm64/include -I./arch/arm64/include/generated  -I./include -I./arch/arm64/include/uapi -I./arch/arm64/include/generated/uapi -I./include/uapi -I./include/generated/uapi -include ./include/linux/kconfig.h -D__KERNEL__ -mlittle-endian -Qunused-arguments -Wall -Wundef -Wstrict-prototypes -Wno-trigraphs -fno-strict-aliasing -fno-common -fshort-wchar -Werror-implicit-function-declaration -Wno-format-security -Xassembler -march=armv8-a+lse -std=gnu89 -DANDROID_VERSION=120000 -DANDROID_MAJOR_VERSION=s --target=aarch64-linux-gnu --prefix=/home/rui/kernel_s10/toolchain/bin/aarch64-linux-gnu- --gcc-toolchain=/home/rui/kernel_a50/mint_kernel/toolchain -no-integrated-as -Werror=unknown-warning-option -fno-PIE -mno-implicit-float -mstrict-align -march=armv8.2-a+crypto+crc+rcpc+dotprod+fp16 -mtune=exynos-m4 -DCONFIG_AS_LSE=1 -fno-asynchronous-unwind-tables -fno-pic -Wno-asm-operand-widths -fno-delete-null-pointer-checks -Wno-frame-address -Wno-format-truncation -Wno-format-overflow -Wno-int-in-bool-context -Wno-address-of-packed-member -Wno-attribute-alias -O2 -DCC_HAVE_ASM_GOTO -Wframe-larger-than=4096 -fstack-protector-strong -Wno-format-invalid-specifier -Wno-gnu -Wno-address-of-packed-member -Wno-duplicate-decl-specifier -Wno-tautological-compare -Wno-default-const-init-field-unsafe -Wno-default-const-init-var-unsafe -Wno-default-const-init-unsafe -Wno-sizeof-pointer-memaccess -Wno-unused-variable -Wno-int-conversion -Wno-cast-function-type-strict -Wno-unused-but-set-variable -Wno-deprecated-non-prototype -Wno-strict-prototypes -mno-global-merge -Wno-unused-but-set-variable -Wno-unused-const-variable -fno-omit-frame-pointer -fno-optimize-sibling-calls -Wdeclaration-after-statement -Wno-pointer-sign -Wno-array-bounds -fno-strict-overflow -fno-merge-all-constants -fno-stack-check -Werror=implicit-int -Werror=strict-prototypes -Werror=date-time -Werror=incompatible-pointer-types -fmacro-prefix-map=./= -Wno-initializer-overrides -Wno-unused-value -Wno-format -Wno-sign-compare -Wno-format-zero-length -Wno-uninitialized -Wno-pointer-to-enum-cast -Wno-unaligned-access -Wno-cast-function-type-strict -Wno-enum-compare-conditional -Wno-enum-enum-conversion -Idrivers/media/platform/exynos/fimc-is2 -Idrivers/media/platform/exynos/fimc-is2/include -Idrivers/media/platform/exynos/fimc-is2/interface -Idrivers/media/platform/exynos/fimc-is2/hardware -Idrivers/media/platform/exynos/fimc-is2/hardware/api -Idrivers/media/platform/exynos/fimc-is2/vendor -Idrivers/media/platform/exynos/fimc-is2/sensor/csi -Idrivers/media/platform/exynos/fimc-is2/sensor/module_framework -Idrivers/media/platform/exynos/fimc-is2/vendor/mcd/preprocessor -Idrivers/media/platform/exynos/fimc-is2/ischain/fimc-is-v7_0_0 -Idrivers/media/platform/exynos/fimc-is2/vendor/mcd -Idrivers/media/platform/exynos/fimc-is2 -Idrivers/media/platform/exynos/fimc-is2/include -Idrivers/media/platform/exynos/fimc-is2/sensor/module_framework -Idrivers/media/platform/exynos/fimc-is2/sensor/module_framework/iris    -DKBUILD_BASENAME='"crc32"'  -DKBUILD_MODNAME='"crc32"' -c -o drivers/media/platform/exynos/fimc-is2/vendor/mcd/.tmp_crc32.o drivers/media/platform/exynos/fimc-is2/vendor/mcd/crc32.c

source_drivers/media/platform/exynos/fimc-is2/vendor/mcd/crc32.o := drivers/media/platform/exynos/fimc-is2/vendor/mcd/crc32.c

deps_drivers/media/platform/exynos/fimc-is2/vendor/mcd/crc32.o := \
  include/linux/compiler_types.h \
    $(wildcard include/config/have/arch/compiler/h.h) \
    $(wildcard include/config/enable/must/check.h) \
    $(wildcard include/config/enable/warn/deprecated.h) \
  include/linux/compiler-gcc.h \
    $(wildcard include/config/arch/supports/optimized/inlining.h) \
    $(wildcard include/config/optimize/inlining.h) \
    $(wildcard include/config/retpoline.h) \
    $(wildcard include/config/arm64.h) \
    $(wildcard include/config/gcov/kernel.h) \
    $(wildcard include/config/arch/use/builtin/bswap.h) \
  include/linux/compiler-clang.h \
    $(wildcard include/config/lto/clang.h) \
    $(wildcard include/config/ftrace/mcount/record.h) \
  drivers/media/platform/exynos/fimc-is2/vendor/mcd/crc32.h \

drivers/media/platform/exynos/fimc-is2/vendor/mcd/crc32.o: $(deps_drivers/media/platform/exynos/fimc-is2/vendor/mcd/crc32.o)

$(deps_drivers/media/platform/exynos/fimc-is2/vendor/mcd/crc32.o):
