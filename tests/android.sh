#!/bin/sh
# Android regression: a program that asks for its place links the place
# service on Android, and the provider compiles for each ABI with the zone
# from the system property and the bundled tables.
set -eu
cd "$(dirname "$0")/../../.."
root=$PWD
export ZIRAN_ROOT=$root
compiler=${BUILD_DIR:-build}/ziran-compile
case "$compiler" in /*) ;; *) compiler=$root/$compiler ;; esac
sdk=${ANDROID_SDK_ROOT:-${ANDROID_HOME:-$HOME/Android/Sdk}}
ndk=${ANDROID_NDK_HOME:-$(ls -d "$sdk"/ndk/* 2>/dev/null | sort -V | tail -1)}
toolchain=$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin
test -d "$toolchain" || { echo "Android NDK not found under $sdk/ndk" >&2; exit 1; }
work=$(mktemp -d "${TMPDIR:-/tmp}/place-android.XXXXXX")
trap 'rm -rf "$work"' EXIT
fail() { echo "place Android regression: $*" >&2; exit 1; }

./ziran build modules/place/tests/android-consumer.ts -o "$work/consumer.zx" >/dev/null
"$compiler" services "$work/consumer.zx" --sdk-from modules/place/tests/android-consumer.ts \
    --target android -o "$work/services"
grep -qx "$root/modules/place/native.c" "$work/services/services.sources" ||
    fail "the Android provider does not list native.c"

for abi in ${ZIRAN_ANDROID_ABIS:-armeabi-v7a arm64-v8a}; do
    case "$abi" in
        armeabi-v7a) cc=armv7a-linux-androideabi21-clang ;;
        arm64-v8a) cc=aarch64-linux-android21-clang ;;
        x86) cc=i686-linux-android21-clang ;;
        x86_64) cc=x86_64-linux-android21-clang ;;
        *) fail "unsupported ABI $abi" ;;
    esac
    "$toolchain/$cc" -std=gnu11 -O2 -fPIC -Wall -Wextra -Wno-unused-parameter -Werror -c \
        -I"$root/src" -I"$root/modules/host" -include "$work/services/services.h" \
        modules/place/native.c -o "$work/$abi.o"
    "$toolchain/llvm-nm" "$work/$abi.o" | grep -q ' U __system_property_get$' ||
        fail "$abi does not read the Android zone property"
    "$toolchain/llvm-strings" "$work/$abi.o" | grep -qx 'bundled' ||
        fail "$abi does not answer with the bundled tables"
    echo "place Android $abi: provider compiles with the system zone and bundled tables"
done
