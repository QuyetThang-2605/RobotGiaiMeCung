#pragma once

#include <stdint.h>
#include "config.h"

struct GridPos {
    int8_t row;
    int8_t col;

    bool operator==(const GridPos& other) const {
        return row == other.row && col == other.col;
    }
    bool operator!=(const GridPos& other) const {
        return !(*this == other);
    }
};

// Hướng mặt hiện tại của robot bánh xe trên lưới 2D
enum Heading : uint8_t {
    HEADING_NORTH = 0, // Đi lên (row - 1)
    HEADING_EAST  = 1, // Đi phải (col + 1)
    HEADING_SOUTH = 2, // Đi xuống (row + 1)
    HEADING_WEST  = 3  // Đi trái (col - 1)
};

// Hàm ước lượng heuristic theo gợi ý đề tài
enum HeuristicType : uint8_t {
    HEURISTIC_MANHATTAN = 0,
    HEURISTIC_EUCLIDEAN = 1
};

// Tập lệnh điều khiển cơ bản cho robot bánh xe 2WD
enum MotionCmd : uint8_t {
    CMD_FORWARD    = 0,
    CMD_TURN_LEFT  = 1,
    CMD_TURN_RIGHT = 2,
    CMD_TURN_180   = 3
};

// Mỗi bước thực thi kèm vị trí & hướng kỳ vọng sau khi hoàn thành bước đó
struct MotionStep {
    MotionCmd cmd;
    GridPos   targetPos;
    Heading   targetHeading;
};

struct AStarResult {
    bool       found;
    GridPos    path[MAX_CELLS];
    int        pathLength;
    GridPos    explored[MAX_CELLS];
    int        exploredCount;
    MotionStep commands[MAX_CELLS * 2];
    int        commandCount;
    uint32_t   computeTimeUs;
};

bool solveAStar(
    const uint8_t maze[MAZE_ROWS][MAZE_COLS],
    int rows,
    int cols,
    GridPos start,
    GridPos goal,
    Heading startHeading,
    HeuristicType heuristic,
    AStarResult& out
);

const char* headingToString(Heading h);
const char* motionCmdToString(MotionCmd c);
const char* heuristicToString(HeuristicType h);
