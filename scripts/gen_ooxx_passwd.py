#!/usr/bin/env python3
"""按 config/ooxx_secrets.h (gitignore, 勿提交真实密码) 生成 PASSWD 宏绑定。

用法:
  1. cp 本仓 config/ooxx_secrets.h.example config/ooxx_secrets.h, 填真实密码
     (格式同 Q1 Max ooxx 的 secrets.h: #define PW1_STRING "..." 等三行)
  2. python3 scripts/gen_ooxx_passwd.py
     把 PW1/PW2/PW3 的字符序列写进 config/eyelash_sofle.keymap 的
     // OOXX_PASSWD_BEGIN ... // OOXX_PASSWD_END 标记块。
未知字符直接报错退出, 不写文件 (避免生成错码的密码宏)。
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SECRETS = ROOT / "config" / "ooxx_secrets.h"
KEYMAP = ROOT / "config" / "eyelash_sofle.keymap"

CHARMAP = {
    " ": "SPACE",
    "-": "MINUS", "_": "UNDER", "=": "EQUAL", "+": "PLUS",
    "[": "LEFT_BRACKET", "]": "RIGHT_BRACKET",
    "{": "LEFT_BRACE", "}": "RIGHT_BRACE",
    "\\": "BACKSLASH", "|": "PIPE",
    ";": "SEMI", ":": "COLON",
    "'": "APOS", '"': "DOUBLE_QUOTES",
    ",": "COMMA", "<": "LESS_THAN", ".": "DOT", ">": "GREATER_THAN",
    "/": "FSLH", "?": "QUESTION",
    "`": "GRAVE", "~": "TILDE",
    "!": "EXCLAMATION", "@": "AT", "#": "HASH", "$": "DOLLAR",
    "%": "PERCENT", "^": "CARET", "&": "AMPERSAND", "*": "ASTERISK",
    "(": "LEFT_PARENTHESIS", ")": "RIGHT_PARENTHESIS",
}


def key_name(ch: str) -> str:
    if ch.isalpha():
        return ch.upper()
    if ch.isdigit():
        return f"N{ch}"
    if ch in CHARMAP:
        return CHARMAP[ch]
    raise ValueError(f"未知字符 {ch!r}, 请在 CHARMAP 中补 ZMK 键名后再生成")


def macro_block(name: str, label: str, keys: list[str]) -> str:
    bindings = ", ".join(f"<&kp {k}>" for k in keys) or "<&none>"
    return (
        f'        {name}: {name} {{\n'
        f'            compatible = "zmk,behavior-macro";\n'
        f'            #binding-cells = <0>;\n'
        f'            bindings = {bindings};\n'
        f'            label = "{label}";\n'
        f'        }};\n'
    )


def main() -> int:
    text = SECRETS.read_text(encoding="utf-8")
    passwords = {}
    for i in (1, 2, 3):
        m = re.search(rf'#define PW{i}_STRING\s+"((?:[^"\\]|\\.)*)"', text)
        if not m:
            print(f"缺 PW{i}_STRING 定义", file=sys.stderr)
            return 1
        passwords[i] = bytes(m.group(1), "utf-8").decode("unicode_escape")

    block = "\n".join(
        macro_block(f"pw{i}", f"PW{i}", [key_name(c) for c in passwords[i]]).rstrip()
        for i in (1, 2, 3)
    )

    keymap = KEYMAP.read_text(encoding="utf-8")
    begin_marker = "// OOXX_PASSWD_BEGIN"
    end_marker = "// OOXX_PASSWD_END"
    b = keymap.find(begin_marker)
    e = keymap.find(end_marker, b) if b != -1 else -1
    if b == -1 or e == -1:
        print("keymap 中找不到 OOXX_PASSWD 标记块", file=sys.stderr)
        return 1
    line_end = keymap.index("\n", b) + 1
    new = keymap[:line_end] + block + "\n" + keymap[e:]
    KEYMAP.write_text(new, encoding="utf-8")
    print("已生成 PW1/PW2/PW3 宏绑定 (密码本身未打印)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
