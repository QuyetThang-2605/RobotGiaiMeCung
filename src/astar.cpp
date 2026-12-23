#include "astar.h"
#include <math.h>
#include <stdlib.h>

namespace {

constexpr float INF_COST = 1e9f;

// 4 hướng di chuyển: Bắc, Đông, Nam, Tây
constexpr int8_t DR[4] = {-1, 0, 1, 0};
constexpr int8_t DC[4] = {0, 1, 0, -1};

inline bool isInside(int r, int c, int rows, int cols) {
    return r >= 0 && r < rows && c >= 0 && c < cols;
}

float calcHeuristic(int r1, int c1, int r2, int c2, HeuristicType type) {
    float dr = fabsf(static_cast<float>(r1 - r2));
    float dc = fabsf(static_cast<float>(c1 - c2));
    if (type == HEURISTIC_EUCLIDEAN) {
        return sqrtf(dr * dr + dc * dc);
    }
    // Mặc định: Manhattan (tối ưu cho di chuyển 4 hướng trên lưới)
    return dr + dc;
}

void buildMotionCommands(const AStarResult& pathInfo, Heading startHeading, AStarResult& out) {
    out.commandCount = 0;
    if (!pathInfo.found || pathInfo.pathLength <= 1) {
        return;
    }

    Heading curHeading = startHeading;
    GridPos curPos = pathInfo.path[0];
    int straightHalfSteps = 0;

    for (int i = 1; i < pathInfo.pathLength; ++i) {
        GridPos nextPos = pathInfo.path[i];
        int dr = nextPos.row - curPos.row;
        int dc = nextPos.col - curPos.col;

        Heading desiredHeading = curHeading;
        if (dr == -1 && dc == 0)      desiredHeading = HEADING_NORTH;
        else if (dr == 0 && dc == 1)  desiredHeading = HEADING_EAST;
        else if (dr == 1 && dc == 0)  desiredHeading = HEADING_SOUTH;
        else if (dr == 0 && dc == -1) desiredHeading = HEADING_WEST;

        uint8_t turnDiff = (static_cast<uint8_t>(desiredHeading) + 4 - static_cast<uint8_t>(curHeading)) % 4;
        if (turnDiff != 0) {
            if (straightHalfSteps > 0) {
                out.commands[out.commandCount++] = {CMD_FORWARD, curPos, curHeading};
                straightHalfSteps = 0;
            }
            if (turnDiff == 1) {
                out.commands[out.commandCount++] = {CMD_TURN_RIGHT, curPos, desiredHeading};
            } else if (turnDiff == 2) {
                out.commands[out.commandCount++] = {CMD_TURN_180, curPos, desiredHeading};
            } else if (turnDiff == 3) {
                out.commands[out.commandCount++] = {CMD_TURN_LEFT, curPos, desiredHeading};
            }
        }

        curHeading = desiredHeading;
        curPos = nextPos;
        straightHalfSteps++;

        // Trong mê cung tường mỏng (21x21): 2 bước ma trận (phòng -> cửa -> phòng) = 1 ô thực tế
        if (straightHalfSteps == 2 || i == pathInfo.pathLength - 1) {
            out.commands[out.commandCount++] = {CMD_FORWARD, curPos, curHeading};
            straightHalfSteps = 0;
        }
    }
}

} // namespace

bool solveAStar(
    const uint8_t maze[MAZE_ROWS][MAZE_COLS],
    int rows,
    int cols,
    GridPos start,
    GridPos goal,
    Heading startHeading,
    HeuristicType heuristic,
    AStarResult& out
) {
    out.found = false;
    out.pathLength = 0;
    out.exploredCount = 0;
    out.commandCount = 0;
    out.computeTimeUs = 0;

    if (rows <= 0 || rows > MAZE_ROWS || cols <= 0 || cols > MAZE_COLS) {
        return false;
    }
    if (!isInside(start.row, start.col, rows, cols) || !isInside(goal.row, goal.col, rows, cols)) {
        return false;
    }
    if (maze[start.row][start.col] != 0 || maze[goal.row][goal.col] != 0) {
        return false;
    }

    if (start == goal) {
        out.found = true;
        out.path[0] = start;
        out.pathLength = 1;
        out.explored[0] = start;
        out.exploredCount = 1;
        return true;
    }

    // Dùng static để lưu trong DRAM/BSS, tránh tràn stack 8KB của ESP32-S3
    static float gScore[MAZE_ROWS][MAZE_COLS];
    static float fScore[MAZE_ROWS][MAZE_COLS];
    static float hScore[MAZE_ROWS][MAZE_COLS];
    static bool inOpen[MAZE_ROWS][MAZE_COLS];
    static bool closed[MAZE_ROWS][MAZE_COLS];
    static GridPos parent[MAZE_ROWS][MAZE_COLS];
    static GridPos revPath[MAX_CELLS];

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            gScore[r][c] = INF_COST;
            fScore[r][c] = INF_COST;
            hScore[r][c] = calcHeuristic(r, c, goal.row, goal.col, heuristic);
            inOpen[r][c] = false;
            closed[r][c] = false;
            parent[r][c] = {-1, -1};
        }
    }

    gScore[start.row][start.col] = 0.0f;
    fScore[start.row][start.col] = hScore[start.row][start.col];
    inOpen[start.row][start.col] = true;

    while (true) {
        // Tìm ô có f(n) nhỏ nhất trong Open List (ưu tiên h(n) nhỏ hơn khi bằng nhau)
        int bestR = -1;
        int bestC = -1;
        float bestF = INF_COST;
        float bestH = INF_COST;

        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                if (!inOpen[r][c]) continue;
                if (fScore[r][c] < bestF - 1e-5f ||
                    (fabsf(fScore[r][c] - bestF) <= 1e-5f && hScore[r][c] < bestH)) {
                    bestF = fScore[r][c];
                    bestH = hScore[r][c];
                    bestR = r;
                    bestC = c;
                }
            }
        }

        // Open List rỗng => không có đường đi
        if (bestR == -1) {
            return false;
        }

        inOpen[bestR][bestC] = false;
        closed[bestR][bestC] = true;
        if (out.exploredCount < MAX_CELLS) {
            out.explored[out.exploredCount++] = {static_cast<int8_t>(bestR), static_cast<int8_t>(bestC)};
        }

        // Đã tới đích => truy vết đường đi ngắn nhất
        if (bestR == goal.row && bestC == goal.col) {
            int count = 0;
            GridPos cur = goal;

            while (cur.row != -1 && cur.col != -1 && count < MAX_CELLS) {
                revPath[count++] = cur;
                if (cur == start) break;
                cur = parent[cur.row][cur.col];
            }

            out.pathLength = count;
            for (int i = 0; i < count; ++i) {
                out.path[i] = revPath[count - 1 - i];
            }
            out.found = true;
            buildMotionCommands(out, startHeading, out);
            return true;
        }

        // Mở rộng 4 ô lân cận
        for (int dir = 0; dir < 4; ++dir) {
            int nr = bestR + DR[dir];
            int nc = bestC + DC[dir];

            if (!isInside(nr, nc, rows, cols)) continue;
            if (maze[nr][nc] != 0) continue; // Tường
            if (closed[nr][nc]) continue;

            float tentativeG = gScore[bestR][bestC] + 1.0f;
            if (!inOpen[nr][nc] || tentativeG < gScore[nr][nc]) {
                parent[nr][nc] = {static_cast<int8_t>(bestR), static_cast<int8_t>(bestC)};
                gScore[nr][nc] = tentativeG;
                fScore[nr][nc] = tentativeG + hScore[nr][nc];
                inOpen[nr][nc] = true;
            }
        }
    }
}

const char* headingToString(Heading h) {
    switch (h) {
        case HEADING_NORTH: return "NORTH";
        case HEADING_EAST:  return "EAST";
        case HEADING_SOUTH: return "SOUTH";
        case HEADING_WEST:  return "WEST";
        default:            return "UNKNOWN";
    }
}

const char* motionCmdToString(MotionCmd c) {
    switch (c) {
        case CMD_FORWARD:    return "TIEN 1 O";
        case CMD_TURN_LEFT:  return "RE TRAI 90";
        case CMD_TURN_RIGHT: return "RE PHAI 90";
        case CMD_TURN_180:   return "QUAY 180";
        default:             return "STOP";
    }
}

const char* heuristicToString(HeuristicType h) {
    return (h == HEURISTIC_EUCLIDEAN) ? "Euclidean" : "Manhattan";
}
