# ooxx 融合 keymap — Eyelash Sofle Dongle 版

硬件：淘宝睫毛家 Eyelash Sofle「带旋钮摇杆屏幕接收器版本」（Dongle 版，
`a741725193/zmk-sofle-dongle`，nRF52840 接收器作 Central）。
不是纯蓝牙双模版（`zmk-sofle`），也不是原版有线 Sofle（QMK），
本固件是 ZMK，配置文件只改 `config/eyelash_sofle.keymap`，
原厂备份在 `config/eyelash_sofle.keymap.stock`。

## 层与入口

| 层 | 入口 | 内容 |
|---|---|---|
| BASE (0) | 默认 | 对齐 Q1 Max / ErgoDone + Sofle 社区镜像底行：HRM `A/S/D/K/L/;`、Caps 位 Globe/Hyper、`F/J` 长按 SPACEFN、`G/H` 长按 SYM、`C/M` 长按 MOUSE、底行 `LCTRL/LOPT/LCMD/SFN(SPC)/SYM(ENT)` ‖ `SYM(ENT)/SFN(SPC)/RCMD/ROPT/RCTL`、左上角 `&gresc`、摇杆默认鼠标移动+左键 |
| SPACEFN (1) | `F/J` 或双侧 Space 拇指 (56/60) 长按 (250ms) | 数字行 `1..0`=`F1..F10`、`O/P`=`F11/F12`、`BSPC`=`DEL`、`\`=`PSCRN`、`HJKL` 方向键、`W`=`PgUp`、`A/S/D` & `Z/X/C/V`=`Home/PgDn/PgUp/End`、`N/M/,`=`Space/\`/~`、摇杆=4 向滚轮+右键 |
| SYM (2) | `G/H`/`'`/Enter 长按 | 符号层（`QWERTY`=`\` 1..0 =`、`ASDF`=`!@#$%^&*()-`、`ZXCV`=`~|{[+_]};'\`）；`'` 位 (38) 长按进 PASSWD |
| MOUSE (3) | `C/M` 长按 | 鼠标键/滚轮/移动 + 媒体/亮度（`5/T`=`RGB_BRD/RGB_BRI`）；摇杆变鼠标移动、摇杆按下与双侧 Space 为左键；`'` 位 (38) 长按进 PASSWD |
| PASSWD (4) | SYM/MOUSE `'` 位 (38) 长按 | PW1/PW2/PW3 密码宏（数字 `2/3/4`，对齐 Q1 Max/ErgoDone）+ 其余 CLR (连打 20 下退格)；摇杆与拇指位禁用防误触 |
| SYS (5) | Tri-Layer（同时按住 SPACEFN + SYM，停顿 >150ms 后按住） | 硬件维护层：左 `1..4`=`BT_SEL 0..3`、`A/S`=`OUT_USB/BLE`、底行 `53/54`=`Debounce -/+`；右 `0(11)`=`BT_CLR`、外侧列 `25/38/51`=`sys_reset/bootloader/soft_off`（反射键 `ESC/BSPC` 与其余键均为 `&none` 防误触） |

全局防误触策略（同步 Q1 Max ooxx 2026-12 优先降低误触方案）：
- `&mt` / `&lt` 统一 `flavor = "tap-preferred"`、`tapping-term-ms = 250ms`、`quick-tap-ms = 200ms`、`require-prior-idle-ms = 150ms`（等价 QMK Flow Tap 150ms，连续打字直接判 Tap）。
- 6 个 Home Row Mods（左手 `hml`：`A/S/D`，右手 `hmr`：`K/L/;` 对应 `RGUI/RALT/RCTRL`）启用 `hold-trigger-key-positions` + `hold-trigger-on-release` 对侧手过滤（等价 QMK 限定 HRM 的 Chordal Hold，同手滚键强制判 Tap）；所有 `&lt` 层键放行同手组合。
- 高风险入口 per-key 阈值对齐 Q1 Max：`'`（`lt_sym_qt`）= 350ms、PASSWD 入口（SYM/MOUSE `'` 位 38 `lt_pwd`）= 400ms；Caps（`hypg`）= `hold-preferred` 150ms（`hyper_macro` `wait-ms=0`）。
- 运行时动态防抖（上游 `a741725193/zmk-sofle-dongle@16671cc`）：`SYS` 层 53/54 位或 DYA Studio (`https://studio.dya.cormoran.works/`) 可实时调 1–20ms（默认 6ms，掉电保存并双半同步）。
- Combos 30ms（严格限定 BASE 层防跨层劫持）：`QW=- ER=_ UI=\` OP=| IO=\ TY=~ JK=ESC`（`Q+S+Z` 关机 `soft_off` 限定 `SYS` 层）。

## Sofle 特色硬件映射

- **5 向摇杆**（中列位置 6/19/32/45 + 按下 58）：BASE/SYM/MOUSE 层为鼠标移动 + 左键；SPACEFN 层为 4 向滚轮 + 右键。
- **左半旋钮**（EC11）：BASE 音量；SPACEFN/SYM/MOUSE 层为
  上一首/下一首（Q1 Max ooxx 旋钮分层映射）；PASSWD 层无动作。
- **MTAP 多击媒体**（位置 52 = 左手 EC11 旋钮按下，源 Q1 Max 右上角多击 Mute）：
  单击播放/暂停、双击下一首、三击上一首（窗口 300ms，经 `mtap_kp` 保证 20ms 脉冲防丢触发）。
- **屏幕**：Dongle OLED（`width=128`, `segment-offset=2`, `MAC_MODIFIERS=y`, 顺序重排为 `⇧ ⌃ ⌥ ⌘`）显示 Bongo Cat / 当前层名 / 三方电量 / 输出通道 / 修饰键；左右半 nice!view 仅保留顶部本半电量与连接图标，主体留空，并通过 `config/nice_view.overlay` 关闭 33ms 串口 VCOM 翻转消除低频闪烁。

## 已知偏差（ZMK 无对应机制）

- QMK 的 `CK_TESC` 已用 ZMK `&gresc`（配置 `keep-mods` 保留 Shift/Gui）实现（左上角位 0：单按 `ESC`、Shift 出 `~`、Cmd 出 ``Cmd+` ``；macOS 强制退出 `Opt+Cmd+Esc` 走 `Opt+Cmd+(J+K)`）。
- 因 Sofle 比 Q1 Max / ErgoDone 少最右 2 列，BASE 层无独立 `-`/`=`/`[`/`]`/`` ` `` 键（由 `SYM` 层与 `QW=-`/`UI=\`` 等 combo 补齐）；右小指位 51 保留 `SYM/ENTER`，全键盘无 `RSHFT`（按用户低频偏好去除）。
- MOUSE 层 MCt/LPd 无原生 consumer 码，用宏模拟 `Ctrl+↑`（macOS 默认 Mission Control）/ `Ctrl+Cmd+↓`（Launchpad 需在 macOS 系统设置手动绑定该快捷键）。
- 密码宏默认占位 `***`。填真实密码：复制 `config/ooxx_secrets.h.example`
  为 `config/ooxx_secrets.h`（已 gitignore，勿提交），运行
  `python3 scripts/gen_ooxx_passwd.py` 后重新编译。

## 编译与刷机

优先 GitHub Actions（仓库 `.github/workflows/build.yml` 调用官方
`build-user-config.yml`，产物含 central_dongle / peripheral_left /
peripheral_right / settings_reset 的 .uf2）。

本地 Docker 等效命令（在仓库根目录）：

```bash
docker run --rm -v "$PWD":/workspace -w /workspace \
  zmkfirmware/zmk-build-arm:stable \
  bash -c "west init -l config && west update && west build -p auto -b nice_nano//zmk -- -DSHIELD='eyelash_sofle_peripheral_left nice_view' -DZMK_CONFIG=$PWD/config"
```

刷机顺序：接收器、左右半分别用线连电脑按背面复位孔进 U 盘模式拖 .uf2；
跨角色/大版本更新后先刷 `settings_reset` 再刷正式固件并重新配对。
本机未实刷验证，首次刷机前请保留原厂 .uf2 备份。

## 上游 Rebase 与基线同步（2026-12，fork 分支 `rebase-upstream-2026-12`）

- 核心：`comicchang/zmk` 的 `v0.3-branch+dya`（含 DYA 全部补丁，基于 `zmkfirmware/zmk@603bc3c7`，Zephyr 4.1 pre-v0.4，上游主干最新）。
- 硬件配置上游：已合入 `a741725193/zmk-sofle-dongle@16671cc`（新增运行时动态防抖 `EYELASH_DEBOUNCE_ADJUST`）。
- 板型按 HWMv2 改为 `nice_nano//zmk`（见 `build.yaml`）；CI workflow 固定到同一上游 SHA。
- 模块基线（`config/west.yml`）：`zmk-feature-custom-settings` 由旧 `zmk-v0.3-compat` 升至 `cormoran/main`，`zmk-module-runtime-input-processor` 升至 `cormoran/main`，`dongle-display` / `ble-management` / 其余 DYA 模块均为 `main`。
- 仓库归属：本配置仓是 `a741725193/zmk-sofle-dongle` 的 fork（`comicchang/zmk-sofle-dongle`），个人配列在 `rebase-upstream-2026-12` 分支；`ooxx` 分支是 rebase 前的旧核心版本备份。
