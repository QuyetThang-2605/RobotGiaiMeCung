"""
Xuat file PDF vector ty le that 1:1 (8 to A4 ghep 2 hang x 4 cot = 840 x 594 mm)
khop 100% voi ban do 4x6 (ma tran 9x13) trong src/main.cpp va include/web_ui.h.

Khong can thu vien ngoai (thuan Python 3).
"""
from pathlib import Path

MM_TO_PT = 72.0 / 25.4
A4_W_MM = 210.0
A4_H_MM = 297.0
A4_W_PT = A4_W_MM * MM_TO_PT
A4_H_PT = A4_H_MM * MM_TO_PT

# Ban do 5x7 phong (ma tran 11x15) dong bo 100% voi src/main.cpp
MAZE = [
    [1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1],
    [1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1],
    [1, 0, 1, 1, 1, 0, 1, 0, 1, 1, 1, 0, 1, 0, 1],
    [1, 0, 1, 0, 0, 0, 1, 0, 1, 0, 0, 0, 1, 0, 1],
    [1, 0, 1, 0, 1, 1, 1, 0, 1, 0, 1, 1, 1, 0, 1],
    [1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 1],
    [1, 1, 1, 0, 1, 0, 1, 1, 1, 1, 1, 0, 1, 1, 1],
    [1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1],
    [1, 0, 1, 1, 1, 1, 1, 0, 1, 0, 1, 0, 1, 0, 1],
    [1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 1],
    [1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1],
]

ROOMS_Y = 5
ROOMS_X = 7
MAZE_R = len(MAZE)
MAZE_C = len(MAZE[0])
MAP_W_MM = 4 * A4_W_MM  # 840.0 mm
MAP_H_MM = 2 * A4_H_MM  # 594.0 mm
CELL_W_MM = MAP_W_MM / ROOMS_X  # 120.0 mm
CELL_H_MM = MAP_H_MM / ROOMS_Y  # 118.8 mm
WALL_THICK_MM = 5.0  # Chuan do day tam Formex 5mm


def esc_pdf_text(s: str) -> str:
    return s.replace("\\", "\\\\").replace("(", "\\(").replace(")", "\\)")


class SimplePDF:
    """Trinh tao PDF vector 1.4 thuan Python, do chinh xac tung milimet."""

    def __init__(self):
        self.pages = []

    def add_page(self, commands: list[str]):
        self.pages.append("\n".join(commands).encode("latin-1"))

    def save(self, path: Path):
        objs = []

        def add_obj(data: bytes) -> int:
            objs.append(data)
            return len(objs)

        # 1: Catalog, 2: Pages (placeholder), 3: Font Helvetica, 4: Font Helvetica-Bold
        add_obj(b"<< /Type /Catalog /Pages 2 0 R >>")
        add_obj(b"")  # placeholder for /Pages
        add_obj(b"<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica >>")
        add_obj(b"<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica-Bold >>")

        page_refs = []
        for stream in self.pages:
            content_id = add_obj(
                f"<< /Length {len(stream)} >>\nstream\n".encode("latin-1")
                + stream
                + b"\nendstream"
            )
            page_id = add_obj(
                f"<< /Type /Page /Parent 2 0 R "
                f"/MediaBox [0 0 {A4_W_PT:.2f} {A4_H_PT:.2f}] "
                f"/Resources << /Font << /F1 3 0 R /F2 4 0 R >> >> "
                f"/Contents {content_id} 0 R >>".encode("latin-1")
            )
            page_refs.append(f"{page_id} 0 R")

        objs[1] = (
            f"<< /Type /Pages /Kids [{' '.join(page_refs)}] /Count {len(page_refs)} >>"
        ).encode("latin-1")

        out = bytearray(b"%PDF-1.4\n")
        offsets = [0]
        for idx, obj in enumerate(objs, start=1):
            offsets.append(len(out))
            out.extend(f"{idx} 0 obj\n".encode("latin-1"))
            out.extend(obj)
            out.extend(b"\nendobj\n")

        xref_pos = len(out)
        out.extend(f"xref\n0 {len(objs) + 1}\n".encode("latin-1"))
        out.extend(b"0000000000 65535 f \n")
        for off in offsets[1:]:
            out.extend(f"{off:010d} 00000 n \n".encode("latin-1"))

        out.extend(
            f"trailer\n<< /Size {len(objs) + 1} /Root 1 0 R >>\n"
            f"startxref\n{xref_pos}\n%%EOF\n".encode("latin-1")
        )
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(out)


def draw_rect_mm(cmds, x_mm, y_top_mm, w_mm, h_mm, fill_rgb=None, stroke_rgb=None, lw_mm=0.3):
    """Ve hinh chu nhat voi goc (0,0) o goc TREN-TRAI cua trang A4."""
    x = x_mm * MM_TO_PT
    y = (A4_H_MM - y_top_mm - h_mm) * MM_TO_PT
    w = w_mm * MM_TO_PT
    h = h_mm * MM_TO_PT
    if fill_rgb is not None:
        cmds.append(f"{fill_rgb[0]:.3f} {fill_rgb[1]:.3f} {fill_rgb[2]:.3f} rg")
    if stroke_rgb is not None:
        cmds.append(f"{stroke_rgb[0]:.3f} {stroke_rgb[1]:.3f} {stroke_rgb[2]:.3f} RG")
        cmds.append(f"{lw_mm * MM_TO_PT:.3f} w")
    op = "B" if (fill_rgb and stroke_rgb) else ("f" if fill_rgb else "S")
    cmds.append(f"{x:.2f} {y:.2f} {w:.2f} {h:.2f} re {op}")


def draw_line_mm(cmds, x1_mm, y1_top_mm, x2_mm, y2_top_mm, rgb, lw_mm=0.3, dash=None):
    x1 = x1_mm * MM_TO_PT
    y1 = (A4_H_MM - y1_top_mm) * MM_TO_PT
    x2 = x2_mm * MM_TO_PT
    y2 = (A4_H_MM - y2_top_mm) * MM_TO_PT
    cmds.append("q")
    cmds.append(f"{rgb[0]:.3f} {rgb[1]:.3f} {rgb[2]:.3f} RG")
    cmds.append(f"{lw_mm * MM_TO_PT:.3f} w")
    if dash:
        cmds.append(f"[{dash[0]*MM_TO_PT:.2f} {dash[1]*MM_TO_PT:.2f}] 0 d")
    cmds.append(f"{x1:.2f} {y1:.2f} m {x2:.2f} {y2:.2f} l S")
    cmds.append("Q")


def draw_text_mm(cmds, x_mm, y_top_mm, text, size_pt=10, bold=False, rgb=(0, 0, 0)):
    x = x_mm * MM_TO_PT
    y = (A4_H_MM - y_top_mm) * MM_TO_PT
    font = "F2" if bold else "F1"
    cmds.append(
        f"BT /{font} {size_pt:.1f} Tf "
        f"{rgb[0]:.3f} {rgb[1]:.3f} {rgb[2]:.3f} rg "
        f"{x:.2f} {y:.2f} Td ({esc_pdf_text(text)}) Tj ET"
    )


def build_overview_page(dark_mode: bool) -> list[str]:
    """Trang 1: So do huong dan ghep 8 to A4 (2 hang x 4 cot = 840 x 594 mm)."""
    cmds = []
    draw_text_mm(cmds, 18, 24, "SO DO GHEP SA BAN ME CUNG 8 TO A4 (TY LE 1:1)", 14, bold=True)
    draw_text_mm(
        cmds, 18, 33,
        "Kich thuoc tong: 84.0 x 59.4 cm | Luoi: 5 x 7 o (12.0 x 11.88 cm/o) | Tuong Formex: 5 mm",
        9.5, rgb=(0.25, 0.25, 0.25),
    )
    draw_text_mm(
        cmds, 18, 40,
        "LUU Y KHI IN: Chon 'Actual Size / 100%' (KHONG chon Fit to Page), kho giay A4 Doc (Portrait).",
        9.5, bold=True, rgb=(0.82, 0.1, 0.12),
    )

    # Ve mini preview ty le 1:5 (840mm -> 168mm, 594mm -> 118.8mm)
    ox, oy = 21.0, 56.0
    scale = 0.20  # 1 mm that = 0.20 mm tren trang overview
    pw = MAP_W_MM * scale
    ph = MAP_H_MM * scale

    bg = (0.04, 0.04, 0.05) if dark_mode else (0.98, 0.98, 0.98)
    draw_rect_mm(cmds, ox, oy, pw, ph, fill_rgb=bg, stroke_rgb=(0.2, 0.2, 0.2), lw_mm=0.4)

    # Ve ranh gioi 8 to A4
    for sr in range(2):
        for sc in range(4):
            sx = ox + sc * A4_W_MM * scale
            sy = oy + sr * A4_H_MM * scale
            sw = A4_W_MM * scale
            sh = A4_H_MM * scale
            draw_rect_mm(cmds, sx, sy, sw, sh, stroke_rgb=(0.35, 0.55, 0.85), lw_mm=0.35)
            page_num = sr * 4 + sc + 2
            lbl_col = (0.65, 0.80, 1.0) if dark_mode else (0.15, 0.35, 0.65)
            draw_text_mm(cmds, sx + 3, sy + 7, f"Trang {page_num} (R{sr+1}-C{sc+1})", 7.5, bold=True, rgb=lbl_col)

    # Ve tuong me cung thu nho
    wall_rgb = (0.88, 0.11, 0.14)
    for r in range(0, MAZE_R, 2):
        y = oy + (r / 2) * CELL_H_MM * scale
        for c in range(1, MAZE_C, 2):
            if MAZE[r][c] == 1:
                x1 = ox + ((c - 1) / 2) * CELL_W_MM * scale
                draw_line_mm(cmds, x1, y, x1 + CELL_W_MM * scale, y, wall_rgb, lw_mm=1.1)
    for r in range(1, MAZE_R, 2):
        y1 = oy + ((r - 1) / 2) * CELL_H_MM * scale
        for c in range(0, MAZE_C, 2):
            if MAZE[r][c] == 1:
                x = ox + (c / 2) * CELL_W_MM * scale
                draw_line_mm(cmds, x, y1, x, y1 + CELL_H_MM * scale, wall_rgb, lw_mm=1.1)

    # Start & Goal
    draw_text_mm(cmds, ox + CELL_W_MM * 0.42 * scale, oy + CELL_H_MM * 0.58 * scale, "S", 11, bold=True, rgb=(0.05, 0.65, 0.92))
    draw_text_mm(cmds, ox + CELL_W_MM * (ROOMS_X - 0.58) * scale, oy + CELL_H_MM * (ROOMS_Y - 0.42) * scale, "G", 11, bold=True, rgb=(0.95, 0.62, 0.05))

    # Bang thong so thi cong
    ty = oy + ph + 16
    lines = [
        "HUONG DAN THI CONG SA BAN:",
        "1. In Trang 2 den Trang 9 o che do 100% (Actual Size), giay A4 doc (210 x 297 mm).",
        "2. Dan ghep thanh 2 hang x 4 cot theo dung so Trang 2..9 nhu so do phia tren.",
        "3. Vach do day dung 5 mm la vi tri dan tuong Formex 5 mm (cao 5 - 7 cm).",
        "4. Dat robot banh xe (khung ~8 x 8 cm) tai o S (0,0), quay mat ve huong Dong (sang phai).",
        "5. Ket noi Wi-Fi 'MazeRobot-S3' (pass: 12345678), mo http://192.168.4.1 de chay A*.",
    ]
    for i, line in enumerate(lines):
        draw_text_mm(cmds, 18, ty + i * 7.5, line, 9.5, bold=(i == 0), rgb=(0.1, 0.1, 0.1))

    return cmds


def build_tile_page(sheet_r: int, sheet_c: int, dark_mode: bool) -> list[str]:
    """Tao 1 trang A4 ty le that 1:1 cho o to giay (sheet_r in 0..1, sheet_c in 0..3)."""
    cmds = []
    # Clip toan bo ve trong dung trang A4
    cmds.append("q")
    cmds.append(f"0 0 {A4_W_PT:.2f} {A4_H_PT:.2f} re W n")

    if dark_mode:
        draw_rect_mm(cmds, 0, 0, A4_W_MM, A4_H_MM, fill_rgb=(0.03, 0.035, 0.045))

    ox = sheet_c * A4_W_MM  # Toa do X toan cuc cua mep trai to A4 nay (mm)
    oy = sheet_r * A4_H_MM  # Toa do Y toan cuc cua mep tren to A4 nay (mm)

    # 1. Luoi mo chia o + dau '+' tam o (giup dat robot & can chinh 14.0 x 14.85 cm)
    grid_rgb = (0.16, 0.18, 0.22) if dark_mode else (0.85, 0.87, 0.90)
    cross_rgb = (0.28, 0.32, 0.40) if dark_mode else (0.65, 0.68, 0.72)

    for rx in range(ROOMS_X + 1):
        gx = rx * CELL_W_MM - ox
        if -1 <= gx <= A4_W_MM + 1:
            draw_line_mm(cmds, gx, 0, gx, A4_H_MM, grid_rgb, lw_mm=0.25, dash=(2.0, 2.0))
    for ry in range(ROOMS_Y + 1):
        gy = ry * CELL_H_MM - oy
        if -1 <= gy <= A4_H_MM + 1:
            draw_line_mm(cmds, 0, gy, A4_W_MM, gy, grid_rgb, lw_mm=0.25, dash=(2.0, 2.0))

    for ry in range(ROOMS_Y):
        for rx in range(ROOMS_X):
            cx = (rx + 0.5) * CELL_W_MM - ox
            cy = (ry + 0.5) * CELL_H_MM - oy
            if -15 <= cx <= A4_W_MM + 15 and -15 <= cy <= A4_H_MM + 15:
                draw_line_mm(cmds, cx - 5, cy, cx + 5, cy, cross_rgb, lw_mm=0.3)
                draw_line_mm(cmds, cx, cy - 5, cx, cy + 5, cross_rgb, lw_mm=0.3)
                txt_rgb = (0.35, 0.40, 0.48) if dark_mode else (0.55, 0.58, 0.62)
                draw_text_mm(cmds, cx + 6, cy + 3, f"({ry},{rx})", 8.5, rgb=txt_rgb)

    # 2. Ve cac doan tuong do day dung 5 mm (vi tri dan tuong Formex 5 mm)
    wall_rgb = (0.88, 0.11, 0.14)
    half_w = WALL_THICK_MM / 2.0

    # Tuong ngang (hang chan, cot le)
    for r in range(0, MAZE_R, 2):
        gy = (r / 2) * CELL_H_MM
        # Giu tuong bao ngoai nam tron ben trong mep giay
        if r == 0:
            y_top = 0.0
        elif r == MAZE_R - 1:
            y_top = MAP_H_MM - WALL_THICK_MM
        else:
            y_top = gy - half_w

        for c in range(1, MAZE_C, 2):
            if MAZE[r][c] == 1:
                x1 = ((c - 1) / 2) * CELL_W_MM - half_w
                w = CELL_W_MM + WALL_THICK_MM
                lx = x1 - ox
                ly = y_top - oy
                if lx + w >= 0 and lx <= A4_W_MM and ly + WALL_THICK_MM >= 0 and ly <= A4_H_MM:
                    draw_rect_mm(cmds, lx, ly, w, WALL_THICK_MM, fill_rgb=wall_rgb)

    # Tuong doc (hang le, cot chan)
    for r in range(1, MAZE_R, 2):
        y1 = ((r - 1) / 2) * CELL_H_MM - half_w
        h = CELL_H_MM + WALL_THICK_MM
        for c in range(0, MAZE_C, 2):
            if MAZE[r][c] == 1:
                gx = (c / 2) * CELL_W_MM
                if c == 0:
                    x_left = 0.0
                elif c == MAZE_C - 1:
                    x_left = MAP_W_MM - WALL_THICK_MM
                else:
                    x_left = gx - half_w
                lx = x_left - ox
                ly = y1 - oy
                if lx + WALL_THICK_MM >= 0 and lx <= A4_W_MM and ly + h >= 0 and ly <= A4_H_MM:
                    draw_rect_mm(cmds, lx, ly, WALL_THICK_MM, h, fill_rgb=wall_rgb)

    # 3. Ky hieu Start (0,0) va Goal (4,6)
    if sheet_r == 0 and sheet_c == 0:
        sx = 0.5 * CELL_W_MM - ox
        sy = 0.5 * CELL_H_MM - oy
        draw_rect_mm(cmds, sx - 18, sy - 18, 36, 36, stroke_rgb=(0.05, 0.65, 0.92), lw_mm=1.0)
        draw_text_mm(cmds, sx - 9, sy + 7, "S", 28, bold=True, rgb=(0.05, 0.65, 0.92))
        draw_text_mm(cmds, sx - 14, sy + 16, "START", 8.5, bold=True, rgb=(0.05, 0.65, 0.92))

    if sheet_r == 1 and sheet_c == 3:
        gx = (ROOMS_X - 0.5) * CELL_W_MM - ox
        gy = (ROOMS_Y - 0.5) * CELL_H_MM - oy
        draw_rect_mm(cmds, gx - 18, gy - 18, 36, 36, stroke_rgb=(0.95, 0.62, 0.05), lw_mm=1.0)
        draw_text_mm(cmds, gx - 10, gy + 7, "G", 28, bold=True, rgb=(0.95, 0.62, 0.05))
        draw_text_mm(cmds, gx - 12, gy + 16, "GOAL", 8.5, bold=True, rgb=(0.95, 0.62, 0.05))

    # 4. Nhan so to giay nho o goc (de ghep khong bi nham)
    page_num = sheet_r * 4 + sheet_c + 2
    lbl_rgb = (0.45, 0.50, 0.58) if dark_mode else (0.45, 0.45, 0.45)
    draw_text_mm(
        cmds, 8, A4_H_MM - 8,
        f"A4 #{page_num - 1}/8  [Hang {sheet_r+1} - Cot {sheet_c+1}]  |  100% Scale (840 x 594 mm)",
        7.5, rgb=lbl_rgb,
    )

    cmds.append("Q")
    return cmds


def export_pdf(filename: str, dark_mode: bool):
    pdf = SimplePDF()
    pdf.add_page(build_overview_page(dark_mode))
    for sr in range(2):
        for sc in range(4):
            pdf.add_page(build_tile_page(sr, sc, dark_mode))
    out_path = Path(__file__).resolve().parent.parent / "print" / filename
    pdf.save(out_path)
    print(f"[OK] Da xuat: {out_path} ({out_path.stat().st_size:,} bytes, {len(pdf.pages)} trang)")


if __name__ == "__main__":
    export_pdf("maze_8xA4_white_print.pdf", dark_mode=False)
    export_pdf("maze_8xA4_black_micromouse.pdf", dark_mode=True)
