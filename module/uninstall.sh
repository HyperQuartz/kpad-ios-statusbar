#!/system/bin/sh
settings put system status_bar_show_notification_icon 3 2>/dev/null || true
settings put system battery_indicator_style 3 2>/dev/null || true
rm -f /data/local/tmp/kpad_ios_statusbar_boot.log /data/local/tmp/kpad_ios_statusbar_boot.log.prev 2>/dev/null || true
