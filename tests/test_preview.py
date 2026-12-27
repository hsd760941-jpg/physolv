#!/usr/bin/env python3
"""
Generate 396x224 visual previews (tests/preview_menu.png, tests/preview_solver.png)
using the exact 12x16 bitmaps from src/font_ar.h and dark theme colors from src/config.h.
Also verifies all 21 Physics 3-1 formula definitions in src/formulas.c.
"""

from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parent.parent
ARNOTES_TESTS = Path(r"C:\Users\AG\.gemini\antigravity\scratch\arnotes\tests")
sys.path.insert(0, str(ARNOTES_TESTS))

import test_logic as tl  # Reuse exact font parser, Arabic shaper, BiDi, PNG canvas

FONT_H = ROOT / "src" / "font_ar.h"
FORMULAS_C = ROOT / "src" / "formulas.c"
OUT_MENU = ROOT / "tests" / "preview_menu.png"
OUT_SOLVER = ROOT / "tests" / "preview_solver.png"

SCREEN_W, SCREEN_H = 396, 224
TOP_BAR_H, BOT_BAR_H = 22, 18
MENU_TOP, MENU_BOTTOM, MENU_ROW_H = 24, 204, 18

c_rgb = tl.c_rgb
COL_BG           = c_rgb(2, 3, 5)
COL_BG_BAR       = c_rgb(4, 6, 10)
COL_HDR_BLUE     = c_rgb(3, 10, 22)
COL_HDR_BORDER   = c_rgb(7, 17, 30)
COL_SEL_GREEN    = c_rgb(3, 13, 6)
COL_SEL_BORDER   = c_rgb(6, 27, 12)
COL_EQ_BG        = c_rgb(3, 6, 13)
COL_EQ_BORDER    = c_rgb(6, 20, 28)
COL_EQ_TEXT      = c_rgb(10, 28, 31)
COL_RES_BG       = c_rgb(2, 11, 5)
COL_RES_BORDER   = c_rgb(6, 28, 12)
COL_RES_TEXT     = c_rgb(15, 31, 18)
COL_INPUT_BG     = c_rgb(3, 5, 9)
COL_INPUT_ACT    = c_rgb(5, 10, 18)
COL_INPUT_BORDER = c_rgb(9, 13, 19)
COL_INPUT_FOCUS  = c_rgb(10, 24, 31)
COL_BORDER       = c_rgb(9, 12, 17)
COL_TEXT         = c_rgb(30, 30, 31)
COL_TEXT_DIM     = c_rgb(17, 19, 23)
COL_GOLD         = c_rgb(31, 25, 8)
COL_CYAN         = c_rgb(10, 27, 31)
COL_SCROLL_TRK   = c_rgb(6, 8, 12)
COL_SCROLL_THB   = c_rgb(12, 22, 16)


def draw_box(cv, x0, y0, x1, y1, fill, border):
    cv.rect(x0, y0, x1, y1, fill)
    cv.rect(x0, y0, x1, y0, border)
    cv.rect(x0, y1, x1, y1, border)
    cv.rect(x0, y0, x0, y1, border)
    cv.rect(x1, y0, x1, y1, border)


def draw_header(cv, ar_title, left_ascii, glyphs, fb):
    cv.rect(0, 0, SCREEN_W - 1, TOP_BAR_H - 1, COL_HDR_BLUE)
    cv.rect(0, TOP_BAR_H - 1, SCREEN_W - 1, TOP_BAR_H - 1, COL_HDR_BORDER)
    lw = cv.draw_ascii(8, 3, left_ascii, COL_CYAN, glyphs, fb) + 6
    cv.draw_text_box(lw, SCREEN_W - 8, 2, ar_title, COL_TEXT, glyphs, fb, 0, TOP_BAR_H - 1, 2)


def draw_fkeybar(cv, labels, glyphs, fb):
    y0 = SCREEN_H - BOT_BAR_H
    cw = SCREEN_W // 6
    cv.rect(0, y0, SCREEN_W - 1, SCREEN_H - 1, COL_BG_BAR)
    cv.rect(0, y0, SCREEN_W - 1, y0, COL_BORDER)
    for i, lbl in enumerate(labels):
        x0 = i * cw
        x1 = (SCREEN_W - 1) if i == 5 else (x0 + cw - 1)
        if i > 0:
            cv.rect(x0, y0 + 2, x0, SCREEN_H - 2, COL_BORDER)
        if lbl:
            lw = cv.measure_ascii(lbl, glyphs, fb)
            col = COL_RES_TEXT if i == 5 else COL_TEXT
            cv.draw_ascii(x0 + (x1 - x0 + 1 - lw) // 2, y0 + 1, lbl, col, glyphs, fb)


def parse_formulas_c():
    txt = FORMULAS_C.read_text(encoding="utf-8")
    pat = re.compile(
        r'\{\s*(\d+),\s*"([^"]+)",\s*"([^"]+)",\s*"([^"]+)",\s*"([^"]+)",\s*(\d+),\s*\{(.*?)\}\s*\}',
        re.S,
    )
    items = []
    for m in pat.finditer(txt):
        fid, chap, name, eq, seq, vcnt, vblk = m.groups()
        vlist = re.findall(r'\{\s*"([^"]+)",\s*"([^"]+)",\s*"([^"]+)"\s*\}', vblk)
        assert len(vlist) == int(vcnt), f"Formula {fid} var mismatch"
        items.append((int(fid), chap, name, eq, seq, vlist))
    return items


def main() -> int:
    glyphs, fb = tl.parse_font_header(FONT_H)
    formulas = parse_formulas_c()
    assert len(formulas) == 21, f"Expected 21 formulas, got {len(formulas)}"
    print(f"[PASS] Parsed {len(formulas)} formulas from src/formulas.c")

    # 1. Main menu preview
    cv = tl.Canvas(SCREEN_W, SCREEN_H, COL_BG)
    sel = 2
    draw_header(cv, "قوانين فيزياء 3-1", f"{sel+1}/{len(formulas)}", glyphs, fb)
    for r in range(10):
        fid, chap, name, eq, seq, _ = formulas[r]
        y = MENU_TOP + r * MENU_ROW_H
        is_sel = (r == sel)
        if is_sel:
            cv.rect(0, y, SCREEN_W - 8, y + MENU_ROW_H - 1, COL_SEL_GREEN)
            cv.rect(SCREEN_W - 10, y + 1, SCREEN_W - 8, y + MENU_ROW_H - 2, COL_SEL_BORDER)
        cv.draw_ascii(6, y + 1, seq, COL_RES_TEXT if is_sel else COL_TEXT_DIM, glyphs, fb)
        eq_w = cv.measure_ascii(seq, glyphs, fb)
        cv.draw_text_box(12 + eq_w, SCREEN_W - 14, y + 1, f"[{chap}] {name}",
                         COL_RES_TEXT if is_sel else COL_TEXT, glyphs, fb, MENU_TOP, MENU_BOTTOM, 2)
    cv.rect(SCREEN_W - 5, MENU_TOP, SCREEN_W - 3, MENU_BOTTOM - 1, COL_SCROLL_TRK)
    cv.rect(SCREEN_W - 5, MENU_TOP, SCREEN_W - 3, MENU_TOP + 84, COL_SCROLL_THB)
    draw_fkeybar(cv, ["PgUp", "PgDn", "", "", "", "Open"], glyphs, fb)
    cv.save_png(OUT_MENU)

    # 2. Solver preview (Formula #13: Mirrors & Lenses 1/f = 1/do + 1/di)
    fid, chap, name, eq, seq, vlist = formulas[12]
    vals = ["10", "30", "15"]
    cv2 = tl.Canvas(SCREEN_W, SCREEN_H, COL_BG)
    draw_header(cv2, f"[{chap}] {name}", f"#{fid+1}/21", glyphs, fb)
    draw_box(cv2, 8, 25, SCREEN_W - 8, 46, COL_EQ_BG, COL_EQ_BORDER)
    eq_w = cv2.measure_ascii(eq, glyphs, fb)
    cv2.draw_ascii((SCREEN_W - eq_w) // 2, 28, eq, COL_EQ_TEXT, glyphs, fb)

    y = 50
    for i, (ar_lbl, sym, unit) in enumerate(vlist):
        active = (i == 2)
        solved = (i == 2)
        if active:
            cv2.rect(4, y, SCREEN_W - 5, y + 21, c_rgb(4, 7, 13))
        cv2.draw_ascii(8, y + 3, unit, COL_TEXT_DIM, glyphs, fb)
        draw_box(cv2, 50, y + 1, 206, y + 20, COL_INPUT_ACT if active else COL_INPUT_BG,
                 COL_SEL_BORDER if solved else COL_INPUT_BORDER)
        cv2.draw_ascii(56, y + 3, vals[i], COL_RES_TEXT if solved else COL_TEXT, glyphs, fb)
        cv2.draw_ascii(212, y + 3, sym, COL_GOLD if active else COL_CYAN, glyphs, fb)
        cv2.draw_text_box(246, SCREEN_W - 8, y + 2, ar_lbl,
                          COL_TEXT if active else COL_TEXT_DIM, glyphs, fb, 0, SCREEN_H, 2)
        y += 24

    draw_box(cv2, 8, 151, SCREEN_W - 8, 201, COL_RES_BG, COL_RES_BORDER)
    cv2.draw_text_box(16, SCREEN_W - 16, 156, "النتيجة: بعد الصورة", COL_RES_TEXT, glyphs, fb, 151, 201, 2)
    ans_line = "di = 15 cm"
    aw = cv2.measure_ascii(ans_line, glyphs, fb)
    cv2.draw_ascii((SCREEN_W - aw) // 2, 178, ans_line, COL_TEXT, glyphs, fb)
    draw_fkeybar(cv2, ["Clr", "(-)", "E", "", "Menu", "SOLVE"], glyphs, fb)
    cv2.save_png(OUT_SOLVER)

    print(f"[PASS] Saved previews: {OUT_MENU} and {OUT_SOLVER}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
