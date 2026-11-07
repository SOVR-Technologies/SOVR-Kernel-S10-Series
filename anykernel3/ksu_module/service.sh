#!/system/bin/sh
# ==============================================================================
#  SOVR LED Notifier - Post-fs-data / Late Service
# ==============================================================================
MODDIR=${0%/*}

# Set permissive permissions on rear HRM RGB LEDs so userland tools and scripts can control them
for led in /sys/class/leds/hrm_*; do
    if [ -f "$led/brightness" ]; then
        chmod 0666 "$led/brightness" 2>/dev/null
    fi
    if [ -f "$led/max_brightness" ]; then
        chmod 0644 "$led/max_brightness" 2>/dev/null
    fi
done

# Set permissions on flash/torch leds if present
for torch in /sys/class/leds/*torch* /sys/class/leds/*sec1*; do
    if [ -f "$torch/brightness" ]; then
        chmod 0666 "$torch/brightness" 2>/dev/null
    fi
done

# SOVR Wakelock Blocker sysfs interface permissions
if [ -f "/sys/module/wakeup/parameters/blocked_wakelocks" ]; then
    chmod 0666 "/sys/module/wakeup/parameters/blocked_wakelocks" 2>/dev/null
fi
