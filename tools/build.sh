#!/usr/bin/env bash
set -euo pipefail

export MSYS_NO_PATHCONV=1
ROOT="$(cd "$(dirname "$0")/.." && pwd)"

to_host_path() {
  if command -v cygpath >/dev/null 2>&1; then
    cygpath -w "$1"
  else
    echo "$1"
  fi
}

detect_sdk() {
  for cand in "${ANDROID_HOME:-}" "${ANDROID_SDK_ROOT:-}" "/d/Harness/Android/Sdk" "$HOME/Android/Sdk"; do
    if [ -n "$cand" ] && [ -d "$cand/build-tools" ]; then
      echo "$cand"
      return 0
    fi
  done
  return 1
}

SDK="$(detect_sdk || true)"
[ -n "$SDK" ] || { echo "ANDROID_HOME/ANDROID_SDK_ROOT not set and Android SDK not found" >&2; exit 1; }

BUILD_TOOLS="$(ls -1d "$SDK/build-tools"/* 2>/dev/null | sort -V | tail -n 1 || true)"
PLATFORM_DIR="$(ls -1d "$SDK/platforms"/android-* 2>/dev/null | sort -V | tail -n 1 || true)"
PLATFORM_JAR="$PLATFORM_DIR/android.jar"
[ -d "$BUILD_TOOLS" ] && [ -f "$PLATFORM_JAR" ] || { echo "Android build-tools or android.jar not found under $SDK" >&2; exit 1; }

if [ -x "$BUILD_TOOLS/aapt2.exe" ]; then
  AAPT2="$BUILD_TOOLS/aapt2.exe"
  ZIPALIGN="$BUILD_TOOLS/zipalign.exe"
  APKSIGNER="$BUILD_TOOLS/apksigner.bat"
  D8="$BUILD_TOOLS/d8.bat"
else
  AAPT2="$BUILD_TOOLS/aapt2"
  ZIPALIGN="$BUILD_TOOLS/zipalign"
  APKSIGNER="$BUILD_TOOLS/apksigner"
  D8="$BUILD_TOOLS/d8"
fi

if [ -n "${JAVA_HOME:-}" ] && [ -x "${JAVA_HOME}/bin/keytool.exe" ]; then
  KEYTOOL="${JAVA_HOME}/bin/keytool.exe"
  JAVAC="${JAVA_HOME}/bin/javac.exe"
elif [ -n "${JAVA_HOME:-}" ] && [ -x "${JAVA_HOME}/bin/keytool" ]; then
  KEYTOOL="${JAVA_HOME}/bin/keytool"
  JAVAC="${JAVA_HOME}/bin/javac"
else
  KEYTOOL="$(command -v keytool)"
  JAVAC="$(command -v javac)"
fi

detect_ndk() {
  if [ -n "${ANDROID_NDK_HOME:-}" ] && [ -d "$ANDROID_NDK_HOME" ]; then
    echo "$ANDROID_NDK_HOME"
    return 0
  fi
  for base in "$SDK/ndk" "${ANDROID_HOME:-}/ndk" "${ANDROID_SDK_ROOT:-}/ndk" "$HOME/Android/Sdk/ndk"; do
    [ -d "$base" ] || continue
    local cand
    cand="$(ls -1d "$base"/* 2>/dev/null | sort -V | tail -n 1 || true)"
    if [ -n "$cand" ] && [ -d "$cand" ]; then
      echo "$cand"
      return 0
    fi
  done
  return 1
}

NDK="$(detect_ndk || true)"
[ -n "$NDK" ] || { echo "ANDROID_NDK_HOME not set and NDK not found" >&2; exit 1; }

NDKBIN=""
for tag in windows-x86_64 linux-x86_64 darwin-arm64 darwin-x86_64; do
  if [ -d "$NDK/toolchains/llvm/prebuilt/$tag/bin" ]; then
    NDKBIN="$NDK/toolchains/llvm/prebuilt/$tag/bin"
    break
  fi
done
[ -n "$NDKBIN" ] || { echo "LLVM prebuilt toolchain not found under $NDK" >&2; exit 1; }

if [ -x "$NDKBIN/clang++.exe" ]; then
  CXX="$NDKBIN/clang++.exe"
  STRIP="$NDKBIN/llvm-strip.exe"
  READELF="$NDKBIN/llvm-readelf.exe"
  NM="$NDKBIN/llvm-nm.exe"
else
  CXX="$NDKBIN/clang++"
  STRIP="$NDKBIN/llvm-strip"
  READELF="$NDKBIN/llvm-readelf"
  NM="$NDKBIN/llvm-nm"
fi

mkdir -p "$ROOT/build/zygisk" "$ROOT/dist" "$ROOT/overlay/res/drawable" "$ROOT/overlay/res/drawable-night" "$ROOT/overlay_cc/res/drawable"
rm -f "$ROOT/overlay/res/drawable"/*.xml "$ROOT/overlay/res/drawable-night"/*.xml "$ROOT/overlay_cc/res/drawable"/*.xml

ROOT_W="$(to_host_path "$ROOT")"
PY_CMD="python"
command -v python >/dev/null 2>&1 || PY_CMD="python3"
"$PY_CMD" "$(to_host_path "$ROOT/tools/gen_drawables.py")"

PLATFORM_JAR_W="$(to_host_path "$PLATFORM_JAR")"
RES_ZIP="$(to_host_path "$ROOT/build/res.zip")"
UNSIGNED_APK="$(to_host_path "$ROOT/build/unsigned.apk")"
ALIGNED_APK="$(to_host_path "$ROOT/build/aligned.apk")"
KEYSTORE="$(to_host_path "$ROOT/build/debug.jks")"
OUT_APK="$(to_host_path "$ROOT/build/KpadIosStatusBarOverlay.apk")"

CC_RES_ZIP="$(to_host_path "$ROOT/build/cc_res.zip")"
CC_UNSIGNED_APK="$(to_host_path "$ROOT/build/cc_unsigned.apk")"
CC_ALIGNED_APK="$(to_host_path "$ROOT/build/cc_aligned.apk")"
CC_OUT_APK="$(to_host_path "$ROOT/build/KpadIosControlCenterOverlay.apk")"

rm -f "$ROOT/build/res.zip" "$ROOT/build/unsigned.apk" "$ROOT/build/aligned.apk" "$ROOT/build/KpadIosStatusBarOverlay.apk" \
      "$ROOT/build/cc_res.zip" "$ROOT/build/cc_unsigned.apk" "$ROOT/build/cc_aligned.apk" "$ROOT/build/KpadIosControlCenterOverlay.apk"

"$AAPT2" compile --dir "$(to_host_path "$ROOT/overlay/res")" -o "$RES_ZIP"
"$AAPT2" link \
  -I "$PLATFORM_JAR_W" \
  --manifest "$(to_host_path "$ROOT/overlay/AndroidManifest.xml")" \
  --auto-add-overlay \
  -o "$UNSIGNED_APK" \
  "$RES_ZIP"

"$ZIPALIGN" -f -p 4 "$UNSIGNED_APK" "$ALIGNED_APK"

if [ ! -f "$ROOT/build/debug.jks" ]; then
  "$KEYTOOL" -genkeypair -v \
    -keystore "$KEYSTORE" \
    -storepass android -keypass android \
    -alias kpad -keyalg RSA -keysize 2048 -validity 10000 \
    -dname "CN=kpad, OU=dev, O=kpad, L=Local, ST=Local, C=CN"
fi

"$APKSIGNER" sign \
  --ks "$KEYSTORE" \
  --ks-pass pass:android \
  --key-pass pass:android \
  --out "$OUT_APK" \
  "$ALIGNED_APK"

"$APKSIGNER" verify "$OUT_APK"
echo "verified APK: $OUT_APK"

"$AAPT2" compile --dir "$(to_host_path "$ROOT/overlay_cc/res")" -o "$CC_RES_ZIP"
"$AAPT2" link \
  -I "$PLATFORM_JAR_W" \
  --manifest "$(to_host_path "$ROOT/overlay_cc/AndroidManifest.xml")" \
  --auto-add-overlay \
  -o "$CC_UNSIGNED_APK" \
  "$CC_RES_ZIP"

"$ZIPALIGN" -f -p 4 "$CC_UNSIGNED_APK" "$CC_ALIGNED_APK"

"$APKSIGNER" sign \
  --ks "$KEYSTORE" \
  --ks-pass pass:android \
  --key-pass pass:android \
  --out "$CC_OUT_APK" \
  "$CC_ALIGNED_APK"

"$APKSIGNER" verify "$CC_OUT_APK"
echo "verified APK: $CC_OUT_APK"

cd "$ROOT"
rm -rf "$ROOT/build/java_cls" "$ROOT/build/java_dex"
mkdir -p "$ROOT/build/java_cls" "$ROOT/build/java_dex"
"$JAVAC" -Xlint:-options -source 8 -target 8 -encoding UTF-8 -cp "$PLATFORM_JAR_W" \
  -d "$(to_host_path "$ROOT/build/java_cls")" \
  "$(to_host_path "$ROOT/src/java/KpadLsDateFilter.java")"
"$D8" --min-api 26 --output "$(to_host_path "$ROOT/build/java_dex")" \
  "$(to_host_path "$ROOT/build/java_cls/KpadLsDateFilter.class")"
"$PY_CMD" - "$(to_host_path "$ROOT/build/java_dex/classes.dex")" "$(to_host_path "$ROOT/build/ls_date_filter_dex.h")" <<'PY'
import sys
dex_path, hdr_path = sys.argv[1], sys.argv[2]
data = open(dex_path, "rb").read()
with open(hdr_path, "w", encoding="utf-8") as f:
    f.write("#pragma once\n#include <cstdint>\n\nstatic const uint8_t kLsDateFilterDex[] = {\n")
    for i in range(0, len(data), 16):
        chunk = ", ".join(f"0x{b:02x}" for b in data[i:i+16])
        f.write(f"    {chunk},\n")
    f.write("};\n")
print(f"generated {hdr_path} ({len(data)} bytes)")
PY

"$CXX" \
  --target=aarch64-linux-android26 \
  -shared -fPIC -O3 -flto=thin -std=c++17 \
  -fno-exceptions -fno-rtti \
  -fvisibility=hidden -fvisibility-inlines-hidden \
  -ffunction-sections -fdata-sections \
  -mbranch-protection=standard \
  -Wall -Wextra \
  -I"src" \
  -I"build" \
  "src/statusbar_ios.cpp" \
  -o "build/zygisk/arm64-v8a.so" \
  -llog -static-libstdc++ \
  -Wl,--gc-sections -Wl,--icf=safe -Wl,--exclude-libs,ALL \
  -Wl,-z,max-page-size=16384 -Wl,--version-script=src/exports.map -Wl,--no-undefined

"$STRIP" --strip-all "build/zygisk/arm64-v8a.so"
echo "built: $ROOT/build/zygisk/arm64-v8a.so ($(stat -c %s "$ROOT/build/zygisk/arm64-v8a.so") bytes)"

if [ -x "$NM" ]; then
  EXPORTS="$("$NM" -D --defined-only "build/zygisk/arm64-v8a.so" | awk '{print $NF}' | tr '\n' ',' | sed 's/,$//')"
  [ "$EXPORTS" = "zygisk_module_entry" ] || { echo "ELF export check failed: $EXPORTS" >&2; exit 1; }
fi
if [ -x "$READELF" ]; then
  "$READELF" -l "build/zygisk/arm64-v8a.so" | awk '/LOAD/ { align=$NF; if (strtonum(align) < 16384) { print "BAD ALIGN: " $0 > "/dev/stderr"; exit 1 } }'
fi

PROP_VER="$(sed -n 's/^version=//p' "$ROOT/module/module.prop" | head -n 1 || echo "v2.0.0")"
OUT_ZIP="$(to_host_path "$ROOT/dist/kpad-ios-statusbar-${PROP_VER}.zip")"

"$PY_CMD" - "$ROOT_W" "$OUT_ZIP" <<'PY'
import os
import sys
import zipfile

root, out_zip = sys.argv[1], sys.argv[2]

def add_file(zf, src_path, arcname, mode=0o644):
    data = open(src_path, "rb").read()
    if arcname.endswith(".sh"):
        data = data.replace(b"\r\n", b"\n")
    zi = zipfile.ZipInfo(arcname)
    zi.external_attr = (mode & 0xFFFF) << 16
    zf.writestr(zi, data)

with zipfile.ZipFile(out_zip, "w", compression=zipfile.ZIP_DEFLATED) as zf:
    add_file(zf, os.path.join(root, "module", "module.prop"), "module.prop", 0o644)
    add_file(zf, os.path.join(root, "module", "customize.sh"), "customize.sh", 0o644)
    add_file(zf, os.path.join(root, "module", "post-fs-data.sh"), "post-fs-data.sh", 0o755)
    add_file(zf, os.path.join(root, "module", "uninstall.sh"), "uninstall.sh", 0o755)
    add_file(
        zf,
        os.path.join(root, "build", "KpadIosStatusBarOverlay.apk"),
        "files/KpadIosStatusBarOverlay.apk",
        0o644,
    )
    add_file(
        zf,
        os.path.join(root, "build", "KpadIosControlCenterOverlay.apk"),
        "files/KpadIosControlCenterOverlay.apk",
        0o644,
    )
    add_file(
        zf,
        os.path.join(root, "build", "zygisk", "arm64-v8a.so"),
        "zygisk/arm64-v8a.so",
        0o644,
    )
print(f"packaged: {out_zip} ({os.path.getsize(out_zip)} bytes)")
PY
