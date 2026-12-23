"""
Bo kiem thu tu dong thuat toan A*, bo sinh lenh lai robot banh xe
va kiem tra cu phap JS trong include/web_ui.h truoc khi nap ESP32-S3.
"""
import math
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ROWS, COLS = 11, 15
DR = [-1, 0, 1, 0]  # N, E, S, W
DC = [0, 1, 0, -1]
CMD_NAMES = ["TIEN 1 O", "RE TRAI 90", "RE PHAI 90", "QUAY 180"]


def calc_heuristic(r1, c1, r2, c2, h_type):
    dr = abs(r1 - r2)
    dc = abs(c1 - c2)
    return math.hypot(dr, dc) if h_type == 1 else float(dr + dc)


def solve_astar(maze, start, goal, start_heading, h_type=0):
    rows = len(maze)
    cols = len(maze[0])
    sr, sc = start
    gr, gc = goal
    if not (0 <= sr < rows and 0 <= sc < cols and 0 <= gr < rows and 0 <= gc < cols):
        return {"found": False, "path": [], "explored": [], "commands": []}
    if maze[sr][sc] != 0 or maze[gr][gc] != 0:
        return {"found": False, "path": [], "explored": [], "commands": []}
    if start == goal:
        return {"found": True, "path": [start], "explored": [start], "commands": []}

    INF = 1e9
    g = [[INF] * cols for _ in range(rows)]
    f = [[INF] * cols for _ in range(rows)]
    h = [[calc_heuristic(r, c, gr, gc, h_type) for c in range(cols)] for r in range(rows)]
    in_open = [[False] * cols for _ in range(rows)]
    closed = [[False] * cols for _ in range(rows)]
    parent = [[None] * cols for _ in range(rows)]

    g[sr][sc] = 0.0
    f[sr][sc] = h[sr][sc]
    in_open[sr][sc] = True
    explored = []

    while True:
        best_r, best_c = -1, -1
        best_f, best_h = INF, INF
        for r in range(rows):
            for c in range(cols):
                if not in_open[r][c]:
                    continue
                if f[r][c] < best_f - 1e-5 or (abs(f[r][c] - best_f) <= 1e-5 and h[r][c] < best_h):
                    best_f, best_h = f[r][c], h[r][c]
                    best_r, best_c = r, c

        if best_r == -1:
            return {"found": False, "path": [], "explored": explored, "commands": []}

        in_open[best_r][best_c] = False
        closed[best_r][best_c] = True
        explored.append((best_r, best_c))

        if (best_r, best_c) == goal:
            path = []
            cur = goal
            while cur is not None:
                path.append(cur)
                if cur == start:
                    break
                cur = parent[cur[0]][cur[1]]
            path.reverse()
            cmds = build_commands(path, start_heading)
            return {"found": True, "path": path, "explored": explored, "commands": cmds}

        for d in range(4):
            nr, nc = best_r + DR[d], best_c + DC[d]
            if not (0 <= nr < rows and 0 <= nc < cols):
                continue
            if maze[nr][nc] != 0 or closed[nr][nc]:
                continue
            tg = g[best_r][best_c] + 1.0
            if not in_open[nr][nc] or tg < g[nr][nc]:
                parent[nr][nc] = (best_r, best_c)
                g[nr][nc] = tg
                f[nr][nc] = tg + h[nr][nc]
                in_open[nr][nc] = True


def build_commands(path, start_heading):
    cmds = []
    cur_h = start_heading
    cur_r, cur_c = path[0]
    straight_half = 0
    for idx, (nr, nc) in enumerate(path[1:], start=1):
        dr, dc = nr - cur_r, nc - cur_c
        if (dr, dc) == (-1, 0):
            des = 0
        elif (dr, dc) == (0, 1):
            des = 1
        elif (dr, dc) == (1, 0):
            des = 2
        elif (dr, dc) == (0, -1):
            des = 3
        else:
            raise AssertionError(f"Buoc di khong hop le: {(cur_r, cur_c)} -> {(nr, nc)}")

        diff = (des + 4 - cur_h) % 4
        if diff != 0:
            if straight_half > 0:
                cmds.append((0, (cur_r, cur_c), cur_h))
                straight_half = 0
            if diff == 1:
                cmds.append((2, (cur_r, cur_c), des))  # TURN_RIGHT
            elif diff == 2:
                cmds.append((3, (cur_r, cur_c), des))  # TURN_180
            elif diff == 3:
                cmds.append((1, (cur_r, cur_c), des))  # TURN_LEFT

        cur_h = des
        cur_r, cur_c = nr, nc
        straight_half += 1
        if straight_half == 2 or idx == len(path) - 1:
            cmds.append((0, (cur_r, cur_c), cur_h))
            straight_half = 0
    return cmds


def simulate_wheeled_robot(maze, start, start_heading, cmds):
    """Mo phong vat ly robot banh xe chay tung lenh (1 lenh TIEN = 2 buoc ma tran = 1 o phong)."""
    rows = len(maze)
    cols = len(maze[0])
    r, c = start
    h = start_heading
    for cmd, exp_pos, exp_h in cmds:
        if cmd == 0:  # FORWARD 1 o phong (qua cua o giua)
            for _ in range(2):
                r += DR[h]
                c += DC[h]
                assert 0 <= r < rows and 0 <= c < cols, f"Xe chay ra ngoai luoi tai {(r, c)}"
                assert maze[r][c] == 0, f"Xe dam vao tuong tai {(r, c)}"
                if (r, c) == exp_pos:
                    break
        elif cmd == 1:  # TURN_LEFT
            h = (h + 3) % 4
        elif cmd == 2:  # TURN_RIGHT
            h = (h + 1) % 4
        elif cmd == 3:  # TURN_180
            h = (h + 2) % 4
        assert (r, c) == exp_pos and h == exp_h, f"Sai lech trang thai: got {(r, c, h)} != {(exp_pos, exp_h)}"
    return (r, c), h


def test_all():
    preset = [
        [1,1,1,1,1,1,1,1,1,1,1,1,1,1,1],
        [1,0,0,0,0,0,1,0,0,0,0,0,0,0,1],
        [1,0,1,1,1,0,1,0,1,1,1,0,1,0,1],
        [1,0,1,0,0,0,1,0,1,0,0,0,1,0,1],
        [1,0,1,0,1,1,1,0,1,0,1,1,1,0,1],
        [1,0,0,0,1,0,0,0,1,0,0,0,1,0,1],
        [1,1,1,0,1,0,1,1,1,1,1,0,1,1,1],
        [1,0,0,0,1,0,0,0,0,0,1,0,0,0,1],
        [1,0,1,1,1,1,1,0,1,0,1,0,1,0,1],
        [1,0,0,0,0,0,0,0,1,0,0,0,1,0,1],
        [1,1,1,1,1,1,1,1,1,1,1,1,1,1,1],
    ]

    # 1. Preset maze 11x15 (5x7 rooms, 84.0 x 59.4 cm): Manhattan vs Euclidean + all 4 start headings
    res_m = solve_astar(preset, (1, 1), (9, 13), 1, h_type=0)
    res_e = solve_astar(preset, (1, 1), (9, 13), 1, h_type=1)
    assert res_m["found"] and res_e["found"], "Khong tim thay duong tren me cung 5x7"
    assert len(res_m["path"]) == len(res_e["path"]), "Manhattan va Euclidean phai cho cung do dai ngan nhat"
    print(f"[PASS] Me cung 5x7 (11x15 / 84.0x59.4 cm): do dai = {(len(res_m['path'])-1)//2} o | "
          f"Manhattan duyet {len(res_m['explored'])} nut | Euclidean duyet {len(res_e['explored'])} nut")

    for sh in range(4):
        res = solve_astar(preset, (1, 1), (9, 13), sh, h_type=0)
        end_pos, _ = simulate_wheeled_robot(preset, (1, 1), sh, res["commands"])
        assert end_pos == (9, 13), f"Robot khong toi dich voi huong dau {sh}"
    print("[PASS] Mo phong robot banh xe chay thanh cong voi ca 4 huong xuat phat (N/E/S/W)")

    # 2. U-turn test (start facing West at (1,1), must turn 180 to go East)
    res_u = solve_astar(preset, (1, 1), (1, 3), 3, h_type=0)
    assert res_u["commands"][0][0] == 3, "Phai sinh lenh QUAY 180 khi nguoc huong"
    end_pos, _ = simulate_wheeled_robot(preset, (1, 1), 3, res_u["commands"])
    assert end_pos == (1, 3)
    print("[PASS] Kiem tra quay dau 180 do (CMD_TURN_180)")

    # 3. Blocked maze (no path)
    blocked = [row[:] for row in preset]
    blocked[8][13] = 1
    res_b = solve_astar(blocked, (1, 1), (9, 13), 1, h_type=0)
    assert not res_b["found"], "Me cung bit kin phai tra ve found=False"
    print("[PASS] Xu ly me cung bi bit kin (khong co duong di)")

    # 4. Start == Goal
    res_same = solve_astar(preset, (3, 3), (3, 3), 0, h_type=0)
    assert res_same["found"] and len(res_same["path"]) == 1 and len(res_same["commands"]) == 0
    print("[PASS] Xu ly truong hop Start == Goal")

    # 5. Start or Goal on wall
    assert not solve_astar(preset, (0, 0), (9, 13), 1)["found"]
    assert not solve_astar(preset, (1, 1), (0, 0), 1)["found"]
    print("[PASS] Tu choi khi Start hoac Goal nam vao o tuong (1)")

    # 5b. Test Map 2 (6x6 = 13x13 theo anh mau: Start (4,0)->(9,1), Goal (1,5)->(3,11))
    map2 = [
        [1,1,1,1,1,1,1,1,1,1,1,1,1],
        [1,0,0,0,1,0,0,0,0,0,0,0,1],
        [1,0,1,0,1,0,1,0,1,1,1,1,1],
        [1,0,1,0,1,0,1,0,1,0,0,0,0],
        [1,0,1,1,1,0,1,0,1,0,1,1,1],
        [1,0,1,0,0,0,1,0,1,0,1,0,1],
        [1,0,1,0,1,1,1,0,1,0,1,0,1],
        [1,0,0,0,0,0,1,0,0,0,1,0,1],
        [1,1,1,1,1,0,1,1,1,1,1,0,1],
        [0,0,0,0,1,0,1,0,0,0,0,0,1],
        [1,1,1,0,1,0,1,1,1,1,1,0,1],
        [1,0,0,0,0,0,0,0,0,0,0,0,1],
        [1,1,1,1,1,1,1,1,1,1,1,1,1],
    ]
    res_m2 = solve_astar(map2, (9, 1), (3, 11), 1, h_type=0)
    assert res_m2["found"], "Khong tim thay duong tren Map 2 (6x6)"
    end_m2, _ = simulate_wheeled_robot(map2, (9, 1), 1, res_m2["commands"])
    assert end_m2 == (3, 11), "Robot khong toi dich Map 2"
    print(f"[PASS] Map 2 (6x6 dung anh mau): do dai = {(len(res_m2['path'])-1)//2} o | "
          f"duyet {len(res_m2['explored'])} nut")

    # 6. Validate JS syntax inside include/web_ui.h using Node.js
    web_h = (ROOT / "include" / "web_ui.h").read_text(encoding="utf-8")
    m = re.search(r"<script>(.*?)</script>", web_h, re.S)
    assert m, "Khong tim thay the <script> trong web_ui.h"
    with tempfile.NamedTemporaryFile("w", suffix=".js", delete=False, encoding="utf-8") as tf:
        tf.write(m.group(1))
        js_path = tf.name
    try:
        proc = subprocess.run(["node", "--check", js_path], capture_output=True, text=True)
        assert proc.returncode == 0, f"Loi cu phap JS trong web_ui.h:\n{proc.stderr}"
        print("[PASS] Kiem tra cu phap JavaScript trong include/web_ui.h (node --check OK)")
    finally:
        Path(js_path).unlink(missing_ok=True)

    print("\n>>> TAT CA 6 NHOM KIEM THU DEU PASS 100%! <<<")


if __name__ == "__main__":
    test_all()
