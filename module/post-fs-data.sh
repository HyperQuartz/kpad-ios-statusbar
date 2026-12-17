#!/system/bin/sh
MODDIR=${0%/*}
SRC="$MODDIR/files/KpadIosStatusBarOverlay.apk"
SRC_CC="$MODDIR/files/KpadIosControlCenterOverlay.apk"
LOG=/data/local/tmp/kpad_ios_statusbar_boot.log

if [ -f "$LOG" ] && [ "$(wc -c < "$LOG" 2>/dev/null || echo 0)" -gt 32768 ]; then
    mv -f "$LOG" "${LOG}.prev" 2>/dev/null
fi
exec >> "$LOG" 2>&1
echo "=== kpad_ios_statusbar $(date) ==="

[ -s "$SRC" ] || { echo "ERROR: missing $SRC"; exit 0; }

make_private() {
    if [ -x /data/adb/ksu/bin/busybox ]; then
        /data/adb/ksu/bin/busybox mount --make-private "$1"
    else
        mount --make-private "$1" 2>/dev/null || mount -o private "$1"
    fi
}

MNT_OK=0
MIRROR=/dev/.kpad_po_orig
rm -rf "$MIRROR" 2>/dev/null
mkdir -p "$MIRROR"
if mount --rbind /product/overlay "$MIRROR" 2>/dev/null || mount --bind /product/overlay "$MIRROR"; then
    make_private "$MIRROR"
    priv_rc=$?
    if [ "$priv_rc" -eq 0 ] && mount -t tmpfs -o mode=0755,size=16m tmpfs /product/overlay; then
        chcon u:object_r:system_file:s0 /product/overlay 2>/dev/null
        for f in "$MIRROR"/*; do
            [ -e "$f" ] || [ -L "$f" ] || continue
            base=${f##*/}
            [ "$base" = "KpadIosStatusBarOverlay.apk" ] && continue
            [ "$base" = "KpadIosControlCenterOverlay.apk" ] && continue
            if [ -L "$f" ]; then
                ln -s "$(readlink "$f")" "/product/overlay/$base"
                chcon -h u:object_r:system_file:s0 "/product/overlay/$base" 2>/dev/null
            elif [ -d "$f" ]; then
                mkdir -p "/product/overlay/$base"
                chmod 0755 "/product/overlay/$base"
                chcon u:object_r:system_file:s0 "/product/overlay/$base" 2>/dev/null
                mount --rbind "$f" "/product/overlay/$base" 2>/dev/null || mount --bind "$f" "/product/overlay/$base"
            else
                touch "/product/overlay/$base"
                chmod 0644 "/product/overlay/$base"
                chcon u:object_r:system_file:s0 "/product/overlay/$base" 2>/dev/null
                mount --rbind "$f" "/product/overlay/$base" 2>/dev/null || mount --bind "$f" "/product/overlay/$base"
            fi
        done

        cp -f "$SRC" /product/overlay/KpadIosStatusBarOverlay.apk
        chmod 0644 /product/overlay/KpadIosStatusBarOverlay.apk
        chcon u:object_r:system_file:s0 /product/overlay/KpadIosStatusBarOverlay.apk 2>/dev/null

        if [ -s "$SRC_CC" ]; then
            cp -f "$SRC_CC" /product/overlay/KpadIosControlCenterOverlay.apk
            chmod 0644 /product/overlay/KpadIosControlCenterOverlay.apk
            chcon u:object_r:system_file:s0 /product/overlay/KpadIosControlCenterOverlay.apk 2>/dev/null
        fi

        umount -l "$MIRROR" 2>/dev/null
        rmdir "$MIRROR" 2>/dev/null
        mount -o remount,ro /product/overlay 2>/dev/null
        if [ -s /product/overlay/KpadIosStatusBarOverlay.apk ] && [ -s /product/overlay/KpadIosControlCenterOverlay.apk ] && [ -s /product/overlay/DevicesOverlay.apk ]; then
            MNT_OK=1
            MOD_VER=$(sed -n 's/^version=//p' "$MODDIR/module.prop" 2>/dev/null | head -n 1)
            setprop debug.kpad.suite.statusbar "${MOD_VER:-v2.5.1}"
            setprop debug.kpad.cc.rro 1
            echo "tmpfs magic-mount /product/overlay ok"
        else
            echo "ERROR: verification failed after mount; rolling back"
            umount -l /product/overlay 2>/dev/null
        fi
    else
        echo "tmpfs mount failed priv_rc=$priv_rc"
        umount -l "$MIRROR" 2>/dev/null
        rmdir "$MIRROR" 2>/dev/null
    fi
else
    echo "ERROR: bind /product/overlay failed"
    rmdir "$MIRROR" 2>/dev/null
fi

if [ "$MNT_OK" -ne 1 ]; then
    setprop debug.kpad.cc.rro 0
    echo "ERROR: magic-mount /product/overlay failed; keeping stock overlays"
fi
