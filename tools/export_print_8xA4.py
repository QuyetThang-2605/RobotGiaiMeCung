"""
Xuat 2 file PDF vector ty le that 1:1 (59.4 x 59.4 cm, luoi 6x6 o = 9.9 x 9.9 cm/o):
  1. print/map1_tuong_3d.pdf  : Map 1 (tuong dung Formex 5mm, dung 100% anh mau 6x6)
  2. print/map2_vach_den.pdf  : Map 2 (vach den rong 20mm chay doc hanh lang + o dich den)
"""
from pathlib import Path

MM_TO_PT = 72.0 / 25.4
A4_W_MM = 210.0
A4_H_MM = 297.0
A4_W_PT = A4_W_MM * MM_TO_PT
A4_H_PT = A4_H_MM * MM_TO_PT

# Ma tran 13x13 (6x6 o phong) chinh xac 100% theo anh mau
# Start: (4,0) -> (r=9, c=1) | Goal: (1,5) -> (r=3, c=11)
MAZE = [
    [1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1],
    [1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1],
    [1, 0, 1, 0, 1, 0, 1, 0, 1, 1, 1, 1, 1],
    [1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 0, 0, 0],
    [1, 0, 1, 1, 1, 0, 1, 0, 1, 0, 1, 1, 1],
    [1, 0, 1, 0, 0, 0, 1, 0, 1, 0, 1, 0, 1],
    [1, 0, 1, 0, 1, 1, 1, 0, 1, 0, 1, 0, 1],
    [1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 1],
    [1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 0, 1],
    [0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 1],
    [1, 1, 1, 0, 1, 0, 1, 1, 1, 1, 1, 0, 1],
    [1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1],
    [1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1],
]

ROOMS = 6
MAZE_R = len(MAZE)
MAZE_C = len(MAZE[0])
MAP_SIZE_MM = 594.0            # 59.4 x 59.4 cm
CELL_MM = MAP_SIZE_MM / ROOMS  # 99.0 mm/o
WALL_MM = 5.0                  # Do day tam Formex 5 mm (Map 1)
LINE_MM = 20.0                 # Do rong vach den 20 mm (Map 2)


def esc_pdf_text(s: str) -> str:
    return s.replace("\\", "\\\\").replace("(", "\\(").replace(")", "\\)")


class SimplePDF:
    def __init__(self):
        self.pages = []

    def add_page(self, commands: list[str]):
        self.pages.append("\n".join(commands).encode("latin-1"))

    def save(self, path: Path):
        objs = []

        def add_obj(data: bytes) -> int:
            objs.append(data)
            return len(objs)

        add_obj(b"<< /Type /Catalog /Pages 2 0 R >>")
        add_obj(b"")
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

        objs[1] = f"<< /Type /Pages /Kids [{' '.join(page_refs)}] /Count {len(page_refs)} >>".encode("latin-1")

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


def build_map1_overview() -> list[str]:
    cmds = []
    draw_text_mm(cmds, 18, 24, "BAN VE SA BAN ME CUNG - MAP 1: TUONG 3D (TY LE 1:1)", 13.5, bold=True)
    draw_text_mm(cmds, 18, 33, "Kich thuoc tong: 59.4 x 59.4 cm | Luoi: 6 x 6 o (9.9 x 9.9 cm/o) | Tuong Formex: 5 mm", 9.5, rgb=(0.25, 0.25, 0.25))
    draw_text_mm(cmds, 18, 40, "LUU Y KHI IN: Chon 'Actual Size / 100%' (KHONG chon Fit to Page), kho giay A4 Doc (Portrait).", 9.5, bold=True, rgb=(0.82, 0.1, 0.12))

    ox, oy, scale = 30.0, 54.0, 0.24
    ps = MAP_SIZE_MM * scale
    draw_rect_mm(cmds, ox, oy, ps, ps, fill_rgb=(1, 1, 1), stroke_rgb=(0.8, 0.8, 0.8), lw_mm=0.3)

    for sr in range(2):
        for sc in range(3):
            sx = ox + sc * A4_W_MM * scale
            sy = oy + sr * A4_H_MM * scale
            sw = min(A4_W_MM, MAP_SIZE_MM - sc * A4_W_MM) * scale
            sh = A4_H_MM * scale
            draw_rect_mm(cmds, sx, sy, sw, sh, stroke_rgb=(0.55, 0.70, 0.90), lw_mm=0.3)
            p = sr * 3 + sc + 2
            draw_text_mm(cmds, sx + 2, sy + 6, f"Trang {p} (R{sr+1}-C{sc+1})", 7.0, bold=True, rgb=(0.2, 0.4, 0.7))

    for r in range(0, MAZE_R, 2):
        y = oy + (r / 2) * CELL_MM * scale
        for c in range(1, MAZE_C, 2):
            if MAZE[r][c] == 1:
                x1 = ox + ((c - 1) / 2) * CELL_MM * scale
                draw_line_mm(cmds, x1, y, x1 + CELL_MM * scale, y, (0.08, 0.10, 0.14), lw_mm=2.0)
    for r in range(1, MAZE_R, 2):
        y1 = oy + ((r - 1) / 2) * CELL_MM * scale
        for c in range(0, MAZE_C, 2):
            if MAZE[r][c] == 1:
                x = ox + (c / 2) * CELL_MM * scale
                draw_line_mm(cmds, x, y1, x, y1 + CELL_MM * scale, (0.08, 0.10, 0.14), lw_mm=2.0)

    draw_text_mm(cmds, ox + 0.4 * CELL_MM * scale, oy + 4.58 * CELL_MM * scale, "S", 11, bold=True, rgb=(0.05, 0.65, 0.92))
    draw_text_mm(cmds, ox + 5.4 * CELL_MM * scale, oy + 1.58 * CELL_MM * scale, "G", 11, bold=True, rgb=(0.90, 0.50, 0.05))

    ty = oy + ps + 14
    for i, line in enumerate([
        "HUONG DAN THI CONG MAP 1 (TUONG DUNG FORMEX 5 MM):",
        "1. In Trang 2 den Trang 7 o che do 100% (Actual Size), dan ghep 2 hang x 3 cot (59.4 x 59.4 cm).",
        "2. Dan tuong Formex 5 mm (cao 5 cm) dung theo cac vach den 5 mm tren giay.",
        "3. Dat robot tai o S (4,0) huong Dong; tren Web UI chon 'Tuong 3D' -> 'Tim duong A*' -> 'Chay Robot'.",
    ]):
        draw_text_mm(cmds, 18, ty + i * 7.5, line, 9.5, bold=(i == 0), rgb=(0.1, 0.1, 0.1))
    return cmds


def build_map1_tile(sr: int, sc: int) -> list[str]:
    cmds = ["q", f"0 0 {A4_W_PT:.2f} {A4_H_PT:.2f} re W n"]
    ox, oy = sc * A4_W_MM, sr * A4_H_MM
    half_w = WALL_MM / 2.0

    for rx in range(ROOMS + 1):
        gx = rx * CELL_MM - ox
        if -1 <= gx <= A4_W_MM + 1:
            draw_line_mm(cmds, gx, 0, gx, A4_H_MM, (0.88, 0.90, 0.92), lw_mm=0.25, dash=(2.0, 2.0))
    for ry in range(ROOMS + 1):
        gy = ry * CELL_MM - oy
        if -1 <= gy <= A4_H_MM + 1:
            draw_line_mm(cmds, 0, gy, A4_W_MM, gy, (0.88, 0.90, 0.92), lw_mm=0.25, dash=(2.0, 2.0))

    wall_rgb = (0.08, 0.10, 0.14)
    for r in range(0, MAZE_R, 2):
        gy = (r / 2) * CELL_MM
        y_top = 0.0 if r == 0 else ((MAP_SIZE_MM - WALL_MM) if r == MAZE_R - 1 else gy - half_w)
        for c in range(1, MAZE_C, 2):
            if MAZE[r][c] == 1:
                x1 = ((c - 1) / 2) * CELL_MM - half_w
                w = CELL_MM + WALL_MM
                lx, ly = x1 - ox, y_top - oy
                if lx + w >= 0 and lx <= A4_W_MM and ly + WALL_MM >= 0 and ly <= A4_H_MM:
                    draw_rect_mm(cmds, lx, ly, w, WALL_MM, fill_rgb=wall_rgb)

    for r in range(1, MAZE_R, 2):
        y1 = ((r - 1) / 2) * CELL_MM - half_w
        h = CELL_MM + WALL_MM
        for c in range(0, MAZE_C, 2):
            if MAZE[r][c] == 1:
                gx = (c / 2) * CELL_MM
                x_left = 0.0 if c == 0 else ((MAP_SIZE_MM - WALL_MM) if c == MAZE_C - 1 else gx - half_w)
                lx, ly = x_left - ox, y1 - oy
                if lx + WALL_MM >= 0 and lx <= A4_W_MM and ly + h >= 0 and ly <= A4_H_MM:
                    draw_rect_mm(cmds, lx, ly, WALL_MM, h, fill_rgb=wall_rgb)

    sx, sy = 0.5 * CELL_MM - ox, 4.5 * CELL_MM - oy
    if 0 <= sx <= A4_W_MM and 0 <= sy <= A4_H_MM:
        draw_rect_mm(cmds, sx - 15, sy - 15, 30, 30, stroke_rgb=(0.05, 0.65, 0.92), lw_mm=1.0)
        draw_text_mm(cmds, sx - 8, sy + 7, "S", 24, bold=True, rgb=(0.05, 0.65, 0.92))

    gx, gy = 5.5 * CELL_MM - ox, 1.5 * CELL_MM - oy
    if 0 <= gx <= A4_W_MM and 0 <= gy <= A4_H_MM:
        draw_rect_mm(cmds, gx - 15, gy - 15, 30, 30, stroke_rgb=(0.90, 0.50, 0.05), lw_mm=1.0)
        draw_text_mm(cmds, gx - 9, gy + 7, "G", 24, bold=True, rgb=(0.90, 0.50, 0.05))

    p = sr * 3 + sc + 1
    draw_text_mm(cmds, 8, A4_H_MM - 8, f"MAP 1 (TUONG 3D) - Manh #{p}/6 [Hang {sr+1} - Cot {sc+1}] | 100% Scale (594 x 594 mm)", 7.5, rgb=(0.45, 0.45, 0.45))
    cmds.append("Q")
    return cmds


def build_map2_overview() -> list[str]:
    cmds = []
    draw_text_mm(cmds, 18, 24, "BAN VE SA BAN ME CUNG - MAP 2: VACH DEN (TY LE 1:1)", 13.5, bold=True)
    draw_text_mm(cmds, 18, 33, "Kich thuoc tong: 59.4 x 59.4 cm | Luoi: 6 x 6 o (9.9 x 9.9 cm/o) | Vach den: 20 mm", 9.5, rgb=(0.25, 0.25, 0.25))
    draw_text_mm(cmds, 18, 40, "LUU Y KHI IN: Chon 'Actual Size / 100%' (KHONG chon Fit to Page), kho giay A4 Doc (Portrait).", 9.5, bold=True, rgb=(0.82, 0.1, 0.12))

    ox, oy, scale = 30.0, 54.0, 0.24
    ps = MAP_SIZE_MM * scale
    draw_rect_mm(cmds, ox, oy, ps, ps, fill_rgb=(1, 1, 1), stroke_rgb=(0.8, 0.8, 0.8), lw_mm=0.3)

    for sr in range(2):
        for sc in range(3):
            sx = ox + sc * A4_W_MM * scale
            sy = oy + sr * A4_H_MM * scale
            sw = min(A4_W_MM, MAP_SIZE_MM - sc * A4_W_MM) * scale
            sh = A4_H_MM * scale
            draw_rect_mm(cmds, sx, sy, sw, sh, stroke_rgb=(0.55, 0.70, 0.90), lw_mm=0.3)
            p = sr * 3 + sc + 2
            draw_text_mm(cmds, sx + 2, sy + 6, f"Trang {p} (R{sr+1}-C{sc+1})", 7.0, bold=True, rgb=(0.2, 0.4, 0.7))

    black = (0.05, 0.05, 0.06)
    for r in range(1, MAZE_R, 2):
        cy = oy + ((r - 1) / 2 + 0.5) * CELL_MM * scale
        for c in range(2, MAZE_C - 1, 2):
            if MAZE[r][c] == 0:
                x1 = ox + ((c - 2) / 2 + 0.5) * CELL_MM * scale
                x2 = ox + (c / 2 + 0.5) * CELL_MM * scale
                draw_line_mm(cmds, x1, cy, x2, cy, black, lw_mm=2.4)
    for r in range(2, MAZE_R - 1, 2):
        y1 = oy + ((r - 2) / 2 + 0.5) * CELL_MM * scale
        y2 = oy + (r / 2 + 0.5) * CELL_MM * scale
        for c in range(1, MAZE_C, 2):
            if MAZE[r][c] == 0:
                cx = ox + ((c - 1) / 2 + 0.5) * CELL_MM * scale
                draw_line_mm(cmds, cx, y1, cx, y2, black, lw_mm=2.4)

    gx, gy = ox + 5.5 * CELL_MM * scale, oy + 1.5 * CELL_MM * scale
    draw_rect_mm(cmds, gx - 6, gy - 6, 12, 12, fill_rgb=black)
    draw_text_mm(cmds, ox + 0.35 * CELL_MM * scale, oy + 4.58 * CELL_MM * scale, "S", 10, bold=True, rgb=(0.05, 0.65, 0.92))
    draw_text_mm(cmds, gx - 2.5, gy + 2.5, "G", 9, bold=True, rgb=(1, 1, 1))

    ty = oy + ps + 14
    for i, line in enumerate([
        "HUONG DAN SU DUNG MAP 2 (VACH DEN 20 MM DUA THEO CUNG BO CUC 6x6):",
        "1. In Trang 2 den Trang 7 o che do 100% (Actual Size), dan ghep 2 hang x 3 cot (59.4 x 59.4 cm).",
        "2. Dat robot tai o S (4,0) huong Dong; tren Web UI chon 'Vach den' -> 'Tim duong A*' -> 'Chay Robot'.",
    ]):
        draw_text_mm(cmds, 18, ty + i * 7.5, line, 9.5, bold=(i == 0), rgb=(0.1, 0.1, 0.1))
    return cmds


def build_map2_tile(sr: int, sc: int) -> list[str]:
    cmds = ["q", f"0 0 {A4_W_PT:.2f} {A4_H_PT:.2f} re W n"]
    ox, oy = sc * A4_W_MM, sr * A4_H_MM
    half_lw = LINE_MM / 2.0

    for rx in range(ROOMS + 1):
        gx = rx * CELL_MM - ox
        if -1 <= gx <= A4_W_MM + 1:
            draw_line_mm(cmds, gx, 0, gx, A4_H_MM, (0.88, 0.90, 0.92), lw_mm=0.25, dash=(2.0, 2.0))
    for ry in range(ROOMS + 1):
        gy = ry * CELL_MM - oy
        if -1 <= gy <= A4_H_MM + 1:
            draw_line_mm(cmds, 0, gy, A4_W_MM, gy, (0.88, 0.90, 0.92), lw_mm=0.25, dash=(2.0, 2.0))

    black = (0.05, 0.05, 0.06)
    for r in range(1, MAZE_R, 2):
        cy = ((r - 1) / 2 + 0.5) * CELL_MM
        for c in range(2, MAZE_C - 1, 2):
            if MAZE[r][c] == 0:
                x1 = ((c - 2) / 2 + 0.5) * CELL_MM - half_lw
                w = CELL_MM + LINE_MM
                lx, ly = x1 - ox, (cy - half_lw) - oy
                if lx + w >= 0 and lx <= A4_W_MM and ly + LINE_MM >= 0 and ly <= A4_H_MM:
                    draw_rect_mm(cmds, lx, ly, w, LINE_MM, fill_rgb=black)

    for r in range(2, MAZE_R - 1, 2):
        y1 = ((r - 2) / 2 + 0.5) * CELL_MM - half_lw
        h = CELL_MM + LINE_MM
        for c in range(1, MAZE_C, 2):
            if MAZE[r][c] == 0:
                cx = ((c - 1) / 2 + 0.5) * CELL_MM
                lx, ly = (cx - half_lw) - ox, y1 - oy
                if lx + LINE_MM >= 0 and lx <= A4_W_MM and ly + h >= 0 and ly <= A4_H_MM:
                    draw_rect_mm(cmds, lx, ly, LINE_MM, h, fill_rgb=black)

    sx, sy = 0.5 * CELL_MM - ox, 4.5 * CELL_MM - oy
    if 0 <= sx <= A4_W_MM and 0 <= sy <= A4_H_MM:
        draw_rect_mm(cmds, sx - 16, sy - 16, 32, 32, fill_rgb=(1, 1, 1), stroke_rgb=(0.05, 0.65, 0.92), lw_mm=1.2)
        draw_text_mm(cmds, sx - 8, sy + 7, "S", 24, bold=True, rgb=(0.05, 0.65, 0.92))

    gx, gy = 5.5 * CELL_MM - ox, 1.5 * CELL_MM - oy
    if 0 <= gx <= A4_W_MM and 0 <= gy <= A4_H_MM:
        draw_rect_mm(cmds, gx - 30, gy - 30, 60, 60, fill_rgb=black)
        draw_text_mm(cmds, gx - 9, gy + 8, "G", 26, bold=True, rgb=(1, 1, 1))

    p = sr * 3 + sc + 1
    draw_text_mm(cmds, 8, A4_H_MM - 8, f"MAP 2 (VACH DEN) - Manh #{p}/6 [Hang {sr+1} - Cot {sc+1}] | 100% Scale (594 x 594 mm)", 7.5, rgb=(0.45, 0.45, 0.45))
    cmds.append("Q")
    return cmds


def export_all():
    out_dir = Path(__file__).resolve().parent.parent / "print"

    p1 = SimplePDF()
    p1.add_page(build_map1_overview())
    for sr in range(2):
        for sc in range(3):
            p1.add_page(build_map1_tile(sr, sc))
    f1 = out_dir / "map1_tuong_3d.pdf"
    p1.save(f1)
    print(f"[OK] {f1} ({f1.stat().st_size:,} bytes, {len(p1.pages)} trang)")

    p2 = SimplePDF()
    p2.add_page(build_map2_overview())
    for sr in range(2):
        for sc in range(3):
            p2.add_page(build_map2_tile(sr, sc))
    f2 = out_dir / "map2_vach_den.pdf"
    p2.save(f2)
    print(f"[OK] {f2} ({f2.stat().st_size:,} bytes, {len(p2.pages)} trang)")


if __name__ == "__main__":
    export_all()
