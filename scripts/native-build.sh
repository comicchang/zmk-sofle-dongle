#!/bin/bash
# 本机原生构建 (macOS): 在 build/venv (python3.13+west) 内按官方
# build-user-config.yml 参数构建四目标, 与 scripts/docker-build.sh 同参数.
# 前置: Zephyr SDK 已 setup (见 build/sdk-dl), PATH 里有 cmake/ninja/dtc/gperf.
set -u

ROOT=$(cd "$(dirname "$0")/.." && pwd)
WS="$ROOT/build/local-ws"
ART="$ROOT/build/artifacts-native"
if [ -z "${ZEPHYR_SDK_INSTALL_DIR:-}" ]; then for d in "$ROOT/build/sdk-dl-0.17.0/zephyr-sdk-0.17.0" "$ROOT/build/sdk-dl/zephyr-sdk-0.17.4"; do [ -d "$d" ] && { export ZEPHYR_SDK_INSTALL_DIR="$d"; break; }; done; fi
export ZEPHYR_TOOLCHAIN_VARIANT="${ZEPHYR_TOOLCHAIN_VARIANT:-zephyr}"
mkdir -p "$ART" "$ROOT/build"
if [ ! -d "$WS/.west" ]; then
    rm -rf "$WS"
    mkdir -p "$WS/config"
    cp -R "$ROOT/config/"* "$WS/config/"
    (cd "$WS" && west init -l "$WS/config" > "$ROOT/build/native-init.log" 2>&1) || { echo "west init FAILED"; exit 9; }
else
    mkdir -p "$WS/config"
    cp -R "$ROOT/config/"* "$WS/config/"
fi
cd "$WS" || exit 9
west update > "$ROOT/build/native-update.log" 2>&1 || { echo "west update FAILED"; tail -20 "$ROOT/build/native-update.log"; exit 9; }
west zephyr-export > "$ROOT/build/native-export.log" 2>&1 || echo "zephyr-export warn"
"$ROOT/build/venv/bin/pip" install -q -r zephyr/scripts/requirements.txt >> "$ROOT/build/native-update.log" 2>&1 || { echo "pip zephyr requirements FAILED"; tail -20 "$ROOT/build/native-update.log"; exit 9; }
if [ -f zmk/app/requirements.txt ]; then
    "$ROOT/build/venv/bin/pip" install -q -r zmk/app/requirements.txt >> "$ROOT/build/native-update.log" 2>&1 || echo "pip zmk requirements warn"
fi
"$ROOT/build/venv/bin/pip" install -q protobuf >> "$ROOT/build/native-update.log" 2>&1 || echo "pip protobuf warn (nanopb generator needs it)"
echo "west update OK"

build_one() {
    local name="$1" shield="$2" snippet="${3:-}" extra="${4:-}"
    local d
    d=$(mktemp -d)
    local sarg=""
    if [ -n "$snippet" ]; then sarg="-S $snippet"; fi
    local board
    board=$(awk '/board:/{print $NF; exit}' "$ROOT/build.yaml")
    # shellcheck disable=SC2086
    west build -s zmk/app -d "$d" -b "$board" $sarg -- \
        -DZMK_CONFIG="$WS/config" \
        -DSHIELD="$shield" \
        -DZMK_EXTRA_MODULES="$ROOT" $extra \
        > "$ROOT/build/native-${name}.log" 2>&1
    local code=$?
    if [ -f "$d/zephyr/zmk.uf2" ]; then
        cp "$d/zephyr/zmk.uf2" "$ART/${name}.uf2"
    fi
    echo "BUILD $name exit=$code shield=$shield"
    return $code
}

overall=0
build_one eyelash_sofle_peripheral_left "eyelash_sofle_peripheral_left nice_view" || overall=1
build_one eyelash_sofle_peripheral_right "eyelash_sofle_peripheral_right nice_view" || overall=1
build_one eyelash_sofle_central_dongle_oled "eyelash_sofle_central_dongle dongle_display" "studio-rpc-usb-uart" "-DCONFIG_ZMK_STUDIO=y -DCONFIG_ZMK_STUDIO_LOCKING=n" || overall=1
build_one settings_reset "settings_reset" || overall=1

echo "OVERALL exit=$overall"
ls -la "$ART" || true
exit $overall
