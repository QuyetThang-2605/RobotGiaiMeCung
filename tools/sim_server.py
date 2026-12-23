"""
Server mo phong ESP32-S3 ngay tren may tinh (http://localhost:8080).
Doc truc tiep giao dien WEB_UI_HTML tu include/web_ui.h de ban test het
cac tinh nang (ve me cung, A*, chay robot, dung khan cap, test dong co)
truoc khi nap vao chip ESP32-S3 that.
"""
import json
import re
import threading
import time
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlparse

from test_astar import CMD_NAMES, COLS, ROWS, solve_astar

ROOT = Path(__file__).resolve().parent.parent


def load_web_ui_html():
    text = (ROOT / "include" / "web_ui.h").read_text(encoding="utf-8")
    m = re.search(r'R"rawliteral\((.*?)\)rawliteral"', text, re.S)
    if not m:
        raise RuntimeError("Khong doc duoc WEB_UI_HTML tu include/web_ui.h")
    return m.group(1)


HTML_PAGE = load_web_ui_html()

state_lock = threading.Lock()
state = {
    "maze": [[0] * 13 for _ in range(13)],
    "start": (9, 1),
    "goal": (3, 11),
    "start_heading": 1,
    "robot_r": 9,
    "robot_c": 1,
    "robot_h": 1,
    "plan": None,
    "running": False,
    "finished": False,
    "cmd_idx": 0,
    "sl": 185, "sr": 185, "st": 165, "tc": 340, "t90": 260, "t180": 510,
}


def run_robot_worker():
    while True:
        with state_lock:
            if not state["running"] or not state["plan"]:
                return
            cmds = state["plan"]["commands"]
            idx = state.get("cmd_idx", 0)
            if idx >= len(cmds):
                state["running"] = False
                state["finished"] = True
                print("[SIM-ROBOT] DA HOAN THANH HANH TRINH TOI DICH!")
                return
            cmd, (tr, tc), th = cmds[idx]
            print(f"[SIM-ROBOT] Buoc {idx+1}/{len(cmds)}: {CMD_NAMES[cmd]} -> ({tr},{tc}) h={th}")

        time.sleep(0.45)

        with state_lock:
            if not state["running"]:
                return
            state["robot_r"] = tr
            state["robot_c"] = tc
            state["robot_h"] = th
            state["cmd_idx"] = idx + 1


class Handler(BaseHTTPRequestHandler):
    def log_message(self, fmt, *args):
        pass

    def _send_json(self, obj, code=200):
        body = json.dumps(obj).encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        parsed = urlparse(self.path)
        if parsed.path == "/":
            body = HTML_PAGE.encode("utf-8")
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
        elif parsed.path == "/api/state":
            with state_lock:
                self._send_json({
                    "rows": ROWS,
                    "cols": COLS,
                    "sim": True,
                    "running": state["running"],
                    "finished": state["finished"],
                    "cmdIdx": state["cmd_idx"] if state["running"] else -1,
                    "robotR": state["robot_r"],
                    "robotC": state["robot_c"],
                    "robotH": state["robot_h"],
                    "imu": False,
                    "tof": False,
                    "yaw": 0.0,
                    "ir": 4,
                    "lineMode": True,
                    "sl": state["sl"], "sr": state["sr"], "st": state["st"],
                    "tc": state["tc"], "t90": state["t90"], "t180": state["t180"],
                })
        else:
            self.send_error(404)

    def do_POST(self):
        parsed = urlparse(self.path)
        q = parse_qs(parsed.query)

        if parsed.path == "/api/solve":
            rows = int(q.get("rows", [ROWS])[0])
            cols = int(q.get("cols", [COLS])[0])
            grid = q.get("grid", [""])[0]
            sr = int(q.get("sr", [1])[0])
            sc = int(q.get("sc", [1])[0])
            gr = int(q.get("gr", [rows - 2])[0])
            gc = int(q.get("gc", [cols - 2])[0])
            hd = int(q.get("hd", [1])[0])
            h_type = int(q.get("h", [0])[0])

            maze = [[0] * cols for _ in range(rows)]
            if len(grid) == rows * cols:
                for r in range(rows):
                    for c in range(cols):
                        maze[r][c] = 1 if grid[r * cols + c] == "1" else 0

            t0 = time.perf_counter_ns()
            res = solve_astar(maze, (sr, sc), (gr, gc), hd, h_type)
            dt_us = max(1, (time.perf_counter_ns() - t0) // 1000)

            with state_lock:
                state["line_mode"] = (q.get("mode", ["wall3d"])[0] == "line")
                state["running"] = False
                state["finished"] = False
                state["maze"] = maze
                state["start"] = (sr, sc)
                state["goal"] = (gr, gc)
                state["start_heading"] = hd
                state["robot_r"] = sr
                state["robot_c"] = sc
                state["robot_h"] = hd
                state["plan"] = res

            self._send_json({
                "found": res["found"],
                "computeTimeUs": dt_us,
                "pathLength": len(res["path"]),
                "exploredCount": len(res["explored"]),
                "explored": [list(p) for p in res["explored"]],
                "path": [list(p) for p in res["path"]],
                "commands": [CMD_NAMES[c[0]] for c in res["commands"]],
            })

        elif parsed.path == "/api/run":
            with state_lock:
                plan = state["plan"]
                if not plan or not plan["found"]:
                    self._send_json({"ok": False, "msg": "Chua co duong di A* hop le!"})
                    return
                if len(plan["commands"]) == 0:
                    state["finished"] = True
                    self._send_json({"ok": True, "msg": "Robot da o ngay dich!"})
                    return
                state["robot_r"], state["robot_c"] = state["start"]
                state["robot_h"] = state["start_heading"]
                state["cmd_idx"] = 0
                state["running"] = True
                state["finished"] = False

            threading.Thread(target=run_robot_worker, daemon=True).start()
            self._send_json({"ok": True})

        elif parsed.path == "/api/stop":
            with state_lock:
                state["line_mode"] = (q.get("mode", ["wall3d"])[0] == "line")
                state["running"] = False
            print("[SIM-ROBOT] DUNG KHAN CAP!")
            self._send_json({"ok": True})

        elif parsed.path == "/api/reset":
            with state_lock:
                state["line_mode"] = (q.get("mode", ["wall3d"])[0] == "line")
                state["running"] = False
                state["finished"] = False
                state["plan"] = None
                state["cmd_idx"] = 0
                state["start"] = (9, 1)
                state["goal"] = (3, 11)
                state["robot_r"] = 9
                state["robot_c"] = 1
                state["robot_h"] = state["start_heading"]
            print("[SIM-ROBOT] RESET VE TRANG THAI BAN DAU!")
            self._send_json({"ok": True})

        elif parsed.path == "/api/test":
            cmd = int(q.get("cmd", [0])[0])
            print(f"[SIM-TEST] Lenh test dong co: {CMD_NAMES[cmd]}")
            self._send_json({"ok": True})

        elif parsed.path == "/api/config":
            with state_lock:
                for k in ("sl", "sr", "st", "tc", "t90", "t180"):
                    if k in q:
                        state[k] = int(q[k][0])
            self._send_json({"ok": True})

        else:
            self.send_error(404)


if __name__ == "__main__":
    import sys
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 8899
    print(f"=== ESP32-S3 Maze Robot PC Simulator ===")
    print(f"Mo trinh duyet tai: http://localhost:{port}")
    print("Nhan Ctrl+C de dung server.")
    HTTPServer(("127.0.0.1", port), Handler).serve_forever()
