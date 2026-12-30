# AnyKernel3 Ramdisk Mod Script
# SOVR Kernel for Samsung Galaxy S10 Series (beyond0lte/1lte/2lte / exynos9820)

## AnyKernel setup
# begin properties
properties() { '
kernel.string=SOVR Kernel v4.0 Quantum (OneUI 6 / Android 14) - Galaxy S10 Series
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
'; } # end properties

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

# Preserving One UI 6 native cmdline
if [ -f "$ramdisk/fstab.exynos9820" ] && [ ! -f "$ramdisk/fstab.default" ]; then
    cp -f "$ramdisk/fstab.exynos9820" "$ramdisk/fstab.default";
fi;

ui_print "  • Inyectando SOVR Kernel Image...";
flash_boot;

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

ui_print "  • ¡Instalación de SOVR Kernel v4.0 Quantum completada!";
## end boot install
