#!/bin/bash
# 在 zmkfirmware/zmk-build-arm:stable 容器内 (/workspace 已挂载本仓) 按官方
# build-user-config.yml 的参数本地构建四目标. 日志与 .uf2 落到 /workspace/build/.
set -u

WS=/tmp/zmk-config
mkdir -p /workspace/build/artifacts
rm -rf "$WS"
mkdir -p "$WS/config"
cp -R /workspace/config/* "$WS/config/"
cd "$WS" || exit 9

west init -l "$WS/config" > /workspace/build/init.log 2>&1 || { echo "west init FAILED"; exit 9; }
west update > /workspace/build/update.log 2>&1 || { echo "west update FAILED"; tail -20 /workspace/build/update.log; exit 9; }
west zephyr-export > /workspace/build/export.log 2>&1 || echo "zephyr-export warn"
echo "west update OK"

build_one() {
    local name="$1" shield="$2" snippet="${3:-}" extra="${4:-}"
    local d
    d=$(mktemp -d)
    local sarg=""
    if [ -n "$snippet" ]; then sarg="-S $snippet"; fi
    local board
    board=$(awk '/board:/{print $NF; exit}' /workspace/build.yaml)
    # shellcheck disable=SC2086
    west build -s zmk/app -d "$d" -b "$board" $sarg -- \
        -DZMK_CONFIG="$WS/config" \
        -DSHIELD="$shield" \
        -DZMK_EXTRA_MODULES=/workspace $extra \
        > "/workspace/build/${name}.log" 2>&1
    local code=$?
    if [ -f "$d/zephyr/zmk.uf2" ]; then
        cp "$d/zephyr/zmk.uf2" "/workspace/build/artifacts/${name}.uf2"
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
ls -la /workspace/build/artifacts/ || true
exit $overall
