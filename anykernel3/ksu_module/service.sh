#!/system/bin/sh
# ==============================================================================
#  SOVR Hardware Control & LED - Late Service (v3.4)
# ==============================================================================
MODDIR=${0%/*}

# Keep kernel sysfs nodes root-writable only (0644); KernelSU WebUI runs as root
for led in /sys/class/leds/hrm_*; do
    [ -f "$led/brightness" ] && chmod 0644 "$led/brightness" 2>/dev/null
    [ -f "$led/max_brightness" ] && chmod 0644 "$led/max_brightness" 2>/dev/null
done

for torch in /sys/class/leds/*torch* /sys/class/leds/*sec1*; do
    [ -f "$torch/brightness" ] && chmod 0644 "$torch/brightness" 2>/dev/null
done

WL_NODE="/sys/module/wakeup/parameters/blocked_wakelocks"
if [ -f "$WL_NODE" ]; then
    chmod 0644 "$WL_NODE" 2>/dev/null
    if [ -f "$MODDIR/wakelocks.conf" ]; then
        CLEAN_WL=$(tr -cd 'a-zA-Z0-9_.,:\-\[\] ' < "$MODDIR/wakelocks.conf")
        printf '%s' "$CLEAN_WL" > "$WL_NODE" 2>/dev/null
    fi
fi

# Restore saved rear RGB LED state (R G B integers in 0..255)
if [ -f "$MODDIR/led.conf" ]; then
    read -r R G B < "$MODDIR/led.conf"
    case "$R $G $B" in
        [0-9]*" "[0-9]*" "[0-9]*)
            for c in "$R" "$G" "$B"; do
                [ "$c" -ge 0 ] 2>/dev/null && [ "$c" -le 255 ] 2>/dev/null || exit 0
            done
            [ -f /sys/class/leds/hrm_red/brightness ] && printf '%s' "$R" > /sys/class/leds/hrm_red/brightness 2>/dev/null
            [ -f /sys/class/leds/hrm_green/brightness ] && printf '%s' "$G" > /sys/class/leds/hrm_green/brightness 2>/dev/null
            [ -f /sys/class/leds/hrm_blue/brightness ] && printf '%s' "$B" > /sys/class/leds/hrm_blue/brightness 2>/dev/null
            ;;
    esac
fi

# Restore SOVR MM tunables overwritten by One UI 6 init.memory.rc
[ -w /proc/sys/vm/compaction_proactiveness ] && printf '20' > /proc/sys/vm/compaction_proactiveness 2>/dev/null
[ -w /proc/sys/vm/watermark_boost_factor ] && printf '15000' > /proc/sys/vm/watermark_boost_factor 2>/dev/null
