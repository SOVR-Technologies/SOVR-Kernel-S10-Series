# AnyKernel3 Ramdisk Mod Script
# SOVR Kernel for Samsung Galaxy S10+ (beyond2lte / exynos9820)

## AnyKernel setup
# begin properties
properties() { '
kernel.string=SOVR Kernel v2.2 (LineageOS / AOSP) - Galaxy S10+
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
ramdisk_compression=auto;

## AnyKernel methods (DO NOT CHANGE)
. tools/ak3-core.sh;

ui_print " ";
ui_print "  • Optimizando almacenamiento (/data)...";
$bin/busybox fstrim -v /data 2>/dev/null;

## Boot install
ui_print "  • Desempaquetando boot.img existente...";
split_boot;

# Preserving LineageOS native cmdline

ui_print "  • Inyectando SOVR Kernel Image...";
flash_boot;

ui_print "  • ¡Instalación completada con éxito!";
## end boot install
