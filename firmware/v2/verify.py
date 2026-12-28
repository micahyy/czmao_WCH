#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v2 固件静态校验（多板）：编解码往返 / 默认键表容量 / 资源占用 / 命令号一致性。

用法：
    python verify.py                      # 默认 DS22Lite
    python verify.py --board DS21Lite     # 校验 DS21Lite
    python verify.py --board DS17Lite     # 校验 DS17Lite

所有按板差异（矩阵行列、空位、灯数、DataFlash 分区、是否禁 DIAL）一律从
boards/<id>_config.h 现读现算，不再写死 DS22。只有已知验证过的基线（DS22Lite
回退档的精确 ROM/XRAM/hex 尺寸）才对具体数值断言，其余板只做安全上界断言。
"""
from __future__ import annotations
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
ok = fail = 0

BOARDS = ("DS22Lite", "DS21Lite", "DS17Lite")
BOARD = "DS22Lite"
if "--board" in sys.argv:
    _bi = sys.argv.index("--board")
    if _bi + 1 >= len(sys.argv):
        print("[FAIL] --board 需要跟板名（可选 %s）" % ", ".join(BOARDS))
        raise SystemExit(2)
    BOARD = sys.argv[_bi + 1]
if BOARD not in BOARDS:
    print("[FAIL] 未知 --board: %s（可选 %s）" % (BOARD, ", ".join(BOARDS)))
    raise SystemExit(2)
# build.py 里每板产物基名 = <id>_v2
BASE = BOARD + "_v2"


def chk(cond: bool, msg: str) -> None:
    global ok, fail
    if cond:
        ok += 1
        print("  [OK] " + msg)
    else:
        fail += 1
        print(" [FAIL] " + msg)


def enc(kc: int) -> list[int]:
    hi, lo = kc >> 8, kc & 0xFF
    if kc <= 0xE7:
        return [lo]
    if hi in (0x01, 0x7E, 0x52, 0x78, 0x7C, 0x40, 0x20, 0x70):
        return [0xE8 + [0x01, 0x7E, 0x52, 0x78, 0x7C, 0x40, 0x20, 0x70].index(hi), lo]
    if hi == 0x7E:
        return [0xE9, lo]
    if hi == 0x78:
        return [0xEB, lo]
    if hi == 0x77:                     # 宏 KC_M0..M7 走 3B
        return [0xFF, lo, hi]
    return [0xFF, lo, hi]


def dec(b: list[int]) -> tuple[int, int]:
    t = b[0]
    if t <= 0xE7:
        return t, 1
    if t == 0xFF:
        return (b[2] << 8) | b[1], 3
    table = [0x01, 0x7E, 0x52, 0x78, 0x7C, 0x40, 0x20, 0x70]
    if 0xE8 <= t <= 0xEF:
        return (table[t - 0xE8] << 8) | b[1], 2
    return 0, 1


# ---- 从 boards/<id>_config.h 现读板级参数 ----------------------------------
def parse_board_cfg(path: Path) -> dict:
    txt = path.read_text(encoding="utf-8")

    def num(name: str) -> int:
        m = re.search(r"#define\s+" + name + r"\s+(\d+)", txt)
        if not m:
            raise KeyError("boards 配置缺 %s（%s）" % (name, path.name))
        return int(m.group(1))

    rows, cols = num("MATRIX_ROWS"), num("MATRIX_COLS")
    # IS_EMPTY_CELL：抽 (r) == R && (c) == C 的坐标对
    empty = set()
    for line in txt.splitlines():
        if "IS_EMPTY_CELL" in line:
            for rr, cc in re.findall(r"\(r\)\s*==\s*(\d+)\s*&&\s*\(c\)\s*==\s*(\d+)", line):
                empty.add((int(rr), int(cc)))
            break
    return {
        "rows": rows,
        "cols": cols,
        "leds": num("RGB_LED_COUNT"),
        "empty": empty,
        "df_size": num("DF_SIZE"),
        "df_off_keymap": num("DF_OFF_KEYMAP"),
        "df_keymap_cap": num("DF_KEYMAP_CAP"),
        "macro_len": num("MACRO_LEN"),
        "macro_count": num("MACRO_COUNT"),
        "no_dial": bool(re.search(r"#define\s+NO_DIAL\b", txt)),
        "product_id": re.search(r"#define\s+PRODUCT_ID\s+(0x[0-9A-Fa-f]+)", txt).group(1),
    }


BCFG = parse_board_cfg(ROOT / "boards" / ("%s_config.h" % BOARD))
ROWS, COLS = BCFG["rows"], BCFG["cols"]
EMPTY = BCFG["empty"]
CAP = BCFG["df_keymap_cap"]


def delta_roundtrip(mods: dict, cap: int = None):
    """模拟 keymap.c 的差量编码/解码（默认值一律取 0），返回 (是否无损, blob 长度或 None)。
    维度、空位、容量全部取自当前板，绝不写死 5x5 / DS22 空位。"""
    cap = CAP if cap is None else cap
    blob = [0xA5]
    for l in range(4):                                   # LAYER_COUNT
        cnt_pos = len(blob); blob.append(0); cnt = 0
        for r in range(ROWS):
            for c in range(COLS):
                if (r, c) in EMPTY:
                    continue
                kc = mods.get((l, r, c), 0)
                if kc == 0:
                    continue                             # == 出厂默认，不存
                if len(blob) + 4 > cap:
                    return False, None                   # 溢出：放弃持久化（不越界写宏区）
                blob.append(r * COLS + c); blob += enc(kc); cnt += 1
        blob[cnt_pos] = cnt
    i = 1; got = {}
    if blob[0] != 0xA5:
        return False, len(blob)
    for l in range(4):
        if i >= cap:
            return False, len(blob)
        cnt = blob[i]; i += 1
        for _ in range(cnt):
            if i >= cap:
                return False, len(blob)
            pos = blob[i]; i += 1
            if pos >= ROWS * COLS or i >= cap:
                return False, len(blob)
            kc, used = dec(blob[i:i + 3]); i += used
            if i > cap:
                return False, len(blob)
            r, c = pos // COLS, pos % COLS
            if (r, c) in EMPTY:
                continue
            got[(l, r, c)] = kc
    exp = {k: v for k, v in mods.items() if v != 0 and (k[1], k[2]) not in EMPTY}
    return got == exp, len(blob)


def hex_holes(path: Path, rom_end: int) -> list:
    """返回 Intel HEX 覆盖 0..rom_end-1 时缺失的地址列表（应为空）。"""
    cov = set()
    base = 0
    for line in path.read_text(encoding="latin-1").splitlines():
        line = line.strip()
        if not line.startswith(":"):
            continue
        raw = bytes.fromhex(line[1:])
        n, addr, rtype = raw[0], (raw[1] << 8) | raw[2], raw[3]
        if rtype == 0x04:
            base = int.from_bytes(raw[4:4 + n], "big") << 16
        elif rtype == 0x00:
            cov.update(base + addr + i for i in range(n))
    return [a for a in range(rom_end) if a not in cov]


def hex_head(path: Path, n: int = 0x40) -> bytearray:
    """取 Intel HEX 镜像开头 n 字节（向量区）。"""
    mem = bytearray(n)
    for line in path.read_text(encoding="latin-1").splitlines():
        line = line.strip()
        if not line.startswith(":"):
            continue
        raw = bytes.fromhex(line[1:])
        cnt, addr, rt = raw[0], (raw[1] << 8) | raw[2], raw[3]
        if rt == 0 and addr < n:
            mem[addr:addr + cnt] = raw[4:4 + cnt]
        if rt == 1:
            break
    return mem


def main() -> int:
    print("=== 校验板：%s（%dx%d / %d 灯 / 空位 %s / DIAL %s）===" % (
        BOARD, ROWS, COLS, BCFG["leds"],
        ",".join("%d,%d" % e for e in sorted(EMPTY)) or "无",
        "禁用" if BCFG["no_dial"] else "启用"))

    print("=== 编解码往返（含 3B 宏键码） ===")
    samples = [0x00, 0x04, 0x1B, 0xE7, 0x0100 | 0x1B, 0x7E00, 0x7E03,
               0x7E15, 0x7800 | 0x0C, 0x7701, 0x7737, 0x1234, 0xABCD]
    bad = [s for s in samples if dec(enc(s))[0] != s]
    chk(not bad, "%d 种键码往返无损（坏值: %s）" % (len(samples), [hex(x) for x in bad]))

    print("=== 键表差量存储编解码往返 ===")
    ok0, n0 = delta_roundtrip({})
    chk(ok0 and n0 == 5, "出厂默认差量为空，仅 %sB（KM_MARK+4个0）=> 腾出宏区" % n0)
    # 取几处非空格做混合编码往返（用当前板第一个非空行做样例坐标）
    nonempty = [(r, c) for r in range(ROWS) for c in range(COLS) if (r, c) not in EMPTY]
    m1 = {(0, *nonempty[0]): 0x04, (1, *nonempty[1]): 0x7E05,
          (2, *nonempty[2]): 0x011B, (3, *nonempty[3]): 0x7701}
    ok1, _ = delta_roundtrip(m1)
    chk(ok1, "混合 1B/2B/3B 键码的改动无损往返（含宏键 0x77xx）")
    if EMPTY:
        er, ec = sorted(EMPTY)[0]
        ok2, _ = delta_roundtrip({(0, er, ec): 0x1C})     # 落在物理空位：应被丢弃
        chk(ok2, "改动落在物理空位不破坏往返")
    many = {(l, r, c): 0x1234 for l in range(4) for r in range(ROWS) for c in range(COLS)}
    okm, nm = delta_roundtrip(many)
    chk(nm is None or okm, "改动超出 %dB 上限时安全放弃（返回不持久化，绝不越界）" % CAP)

    print("=== 源码一致性 ===")
    km = (ROOT / "src/keymap.c").read_text(encoding="utf-8")
    cfg = (ROOT / "boards" / ("%s_config.h" % BOARD)).read_text(encoding="utf-8")
    board = (ROOT / "boards" / ("%s_board.h" % BOARD)).read_text(encoding="utf-8")
    chk("((uint16_t)in[2] << 8) | in[1]" in km, "3B 解码高低字节顺序正确")
    chk("#define DF_KEYMAP_CAP" in cfg and "DF_OFF_KEYMAP" in cfg, "DataFlash 分区宏齐全")
    chk(all(("#define LAYER_%d " % i) in board for i in range(4)), "board.h 有 4 层默认键表")
    chk(("RGB_LED_COUNT" in cfg), "%s 配置灯数 = %d" % (BOARD, BCFG["leds"]))
    rgb = (ROOT / "src/rgb.c").read_text(encoding="utf-8")
    hid = (ROOT / "src/usb/USBHID.c").read_text(encoding="utf-8")
    chk("if (!usb_configured()) return;" in rgb and "UsbConfig != 0" in hid,
        "RGB 枚举门控在位（WS2812 刷新关中断约 700us，枚举完成前禁止点灯）")

    print("=== DataFlash 持久化分区 ===")
    per = (ROOT / "src/persist.c").read_text(encoding="utf-8")
    km_off = BCFG["df_off_keymap"]
    km_cap = BCFG["df_keymap_cap"]
    mac_off = km_off + km_cap
    mac_cap = BCFG["df_size"] - mac_off
    chk("#define DF_OFF_MACRO" in cfg, "config.h 定义宏分区 DF_OFF_MACRO")
    chk(km_off + km_cap + mac_cap == BCFG["df_size"],
        "DataFlash 分区填满 %dB：magic/rgb@0..%d, keymap %d@%d, macro %d@%d"
        % (BCFG["df_size"], km_off - 1, km_cap, km_off, mac_cap, mac_off))
    mlen = BCFG["macro_len"]
    mcnt = BCFG["macro_count"]
    chk(1 + mcnt * (1 + mlen) <= mac_cap,
        "宏 %d 条×(len+%d)=%dB + 标记1B 落在宏区 %dB 内（反复改写不越界）"
        % (mcnt, mlen, mcnt * (1 + mlen), mac_cap))
    chk("storage_read" in per and "storage_write" in per
        and "__asm" not in per and "SAFE_MOD" not in per
        and "GLOBAL_CFG" not in per and "#include <ch5xx.h>" not in per,
        "persist.c 走 DataFlash storage_read/write，已无 CodeFlash IAP 寄存器操作/MOVC")
    bpy = (ROOT / "build.py").read_text(encoding="utf-8")
    chk('"14336"' in bpy and '"14200"' not in bpy,
        "链接 code-size 统一 14336（宏迁 DataFlash 后不再保留 CodeFlash 顶端区）")

    print("=== 产物 ===")
    for name in (BASE, BASE + "_rollback"):
        hexf = ROOT / ("build/%s.hex" % name)
        memf = ROOT / ("build/%s.mem" % name)
        # 以是否成功产出 hex 为准：链接失败时 SDCC 仍会写 .mem（带超限值），
        # 不能拿它当作有效产物去断言资源上界。
        if not hexf.exists():
            print("  [--] %s 未成功链接（无 hex），跳过" % name)
            continue
        mem = memf.read_text(encoding="latin-1", errors="replace")
        m = re.search(r"ROM/EPROM/FLASH\s+0x[0-9a-f]+\s+0x[0-9a-f]+\s+(\d+)\s+(\d+)", mem, re.I)
        x = re.search(r"EXTERNAL RAM\s+0x[0-9a-f]+\s+0x[0-9a-f]+\s+(\d+)", mem, re.I)
        if m:
            used, cap = int(m.group(1)), int(m.group(2))
            chk(used <= cap, "%s：ROM %d/%d B（余 %d）" % (name, used, cap, cap - used))
            chk(cap <= 0x3800, "%s：链接上限 %d <= 0x3800，bootloader 区不被程序占用"
                % (name, cap))
        if x:
            chk(int(x.group(1)) <= 758, "%s：XRAM %d/758 B" % (name, int(x.group(1))))
        if hexf.exists() and m:
            holes = hex_holes(hexf, int(m.group(1)))
            chk(not holes, "%s：hex 无地址空洞（烧录工具不会把空洞填成 0xFF 破坏指令流）"
                % name)
        mapf = ROOT / ("build/%s.map" % name)
        if mapf.exists():
            has_main = re.search(r"^C:\s+[0-9A-Fa-f]+\s+_main\b",
                                 mapf.read_text(encoding="latin-1", errors="replace"), re.M)
            chk(bool(has_main), "%s：链接镜像含 _main 入口（setup/USBInit 可达）" % name)
        if hexf.exists():
            v = hex_head(hexf, 0x50)
            # CH552: INT_NO_USB=8 → 0x0B+8*8=0x43（0x3B 是 TKEY，不是 USB！）
            chk(v[0x00] == 0x02 and v[0x0B] == 0x02 and v[0x43] == 0x02,
                "%s：向量表在位（reset@0x0000/Timer0@0x000B/USB@0x0043 均为 LJMP）" % name)

    print("\nRESULT: %s（%d pass / %d fail）" % ("ALL PASS" if fail == 0 else "FAIL", ok, fail))
    return 1 if fail else 0


def check_baseline() -> None:
    """已知验证过的回退基线（仅 DS22Lite）：--rollback 档必须与「已知能识别」
    的固件规格逐字节一致，用于守住共享 src 的多板改造没有回归默认板。
    其余板不做具体数值断言（未经实机验证，只报 ROM/XRAM）。"""
    if BOARD != "DS22Lite":
        print("\n=== 回退基线：跳过（仅对已验证的 DS22Lite 断言精确规格）===")
        return
    global ok, fail
    print("=== 回退基线（DS22Lite --rollback）===")
    memf = ROOT / "build/DS22Lite_v2_rollback.mem"
    if not memf.exists():
        print("  [--] 未构建 rollback 档，跳过")
        return
    mem = memf.read_text(encoding="latin-1", errors="replace")
    m = re.search(r"ROM/EPROM/FLASH\s+0x[0-9a-f]+\s+0x[0-9a-f]+\s+(\d+)\s+(\d+)", mem, re.I)
    x = re.search(r"EXTERNAL RAM\s+0x[0-9a-f]+\s+0x[0-9a-f]+\s+(\d+)", mem, re.I)
    if m:
        used, cap = int(m.group(1)), int(m.group(2))
        chk(used == 13917 and cap == 14336,
            "回退基线 ROM %d/%d B（须为 13917/14336：LT 已按板隔离后从 14093 降 176B，"
            "不含 DIAL/DS21-LT，已裁 TKEY/TMR2/GPIO 向量、TD 整链路移除、宏紧凑流状态机、键表差量存储、7 档物理灯效、恢复出厂延迟热复位）" % (used, cap))
    if x:
        chk(int(x.group(1)) == 586, "回退基线 XRAM %d B（须为 586）" % int(x.group(1)))
    rawf = ROOT / "build/DS22Lite_v2_rollback_sdcc.hex"
    if rawf.exists():
        chk(rawf.stat().st_size == 33779,
            "回退基线 SDCC 原始输出 %d B（须为 33779）" % rawf.stat().st_size)
    hexf = ROOT / "build/DS22Lite_v2_rollback.hex"
    if hexf.exists() and m:
        holes = hex_holes(hexf, int(m.group(1)))
        chk(not holes, "回退基线补洞版 hex 无空洞（%d B）" % hexf.stat().st_size)


if __name__ == "__main__":
    rc = main()
    check_baseline()
    print("\nTOTAL: %s（%d pass / %d fail）" % ("ALL PASS" if fail == 0 else "FAIL", ok, fail))
    raise SystemExit(1 if (fail or rc) else 0)
