#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>

#include "config.h"
#include "astar.h"
#include "imu_mpu6050.h"
#include "line_sensor.h"
#include "motor_controller.h"
#include "web_ui.h"

// ============================================================================
// TRẠNG THÁI TOÀN CỤC CỦA ROBOT
// ============================================================================
WebServer server(80);
ImuMpu6050 imu;
LineSensor lineSensor;
MotorController motors;

int gRows = 13;
int gCols = 13;

// Map 1 mặc định: đúng 100% mê cung 6x6 (13x13) theo ảnh mẫu
uint8_t gMaze[MAZE_ROWS][MAZE_COLS] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,1,0,0,0,0,0,0,0,1},
    {1,0,1,0,1,0,1,0,1,1,1,1,1},
    {1,0,1,0,1,0,1,0,1,0,0,0,0},
    {1,0,1,1,1,0,1,0,1,0,1,1,1},
    {1,0,1,0,0,0,1,0,1,0,1,0,1},
    {1,0,1,0,1,1,1,0,1,0,1,0,1},
    {1,0,0,0,0,0,1,0,0,0,1,0,1},
    {1,1,1,1,1,0,1,1,1,1,1,0,1},
    {0,0,0,0,1,0,1,0,0,0,0,0,1},
    {1,1,1,0,1,0,1,1,1,1,1,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1}
};

GridPos gStart = {9, 1};
GridPos gGoal  = {3, 11};
Heading gStartHeading = HEADING_EAST;

GridPos gRobotPos = {9, 1};
Heading gRobotHeading = HEADING_EAST;

AStarResult gPlan = {};
bool gIsRunning = false;
bool gFinished  = false;
int  gCurrentCmdIdx = 0;

// ============================================================================
// HÀM TIỆN ÍCH IN SERIAL & TẠO JSON
// ============================================================================
void printPlanToSerial(const AStarResult& res, HeuristicType hType) {
    Serial.println("\n================ KET QUA A* ================");
    Serial.printf("Heuristic     : %s\n", heuristicToString(hType));
    Serial.printf("Thoi gian tinh: %lu us\n", static_cast<unsigned long>(res.computeTimeUs));
    Serial.printf("So o da duyet : %d\n", res.exploredCount);

    if (!res.found) {
        Serial.println("Trang thai    : KHONG TIM THAY DUONG DI!");
        return;
    }

    Serial.printf("Do dai duong  : %d buoc (%d o)\n", res.pathLength - 1, res.pathLength);
    Serial.print("Duong di      : ");
    for (int i = 0; i < res.pathLength; ++i) {
        Serial.printf("(%d,%d)%s", res.path[i].row, res.path[i].col, (i + 1 < res.pathLength) ? " -> " : "\n");
    }

    Serial.printf("Chuoi lenh (%d lenh):\n", res.commandCount);
    for (int i = 0; i < res.commandCount; ++i) {
        Serial.printf("  %2d. %-11s -> (%d,%d) [%s]\n",
                      i + 1,
                      motionCmdToString(res.commands[i].cmd),
                      res.commands[i].targetPos.row,
                      res.commands[i].targetPos.col,
                      headingToString(res.commands[i].targetHeading));
    }
    Serial.println("============================================\n");
}

// ============================================================================
// CÁC API HANDLER CHO WEB DASHBOARD
// ============================================================================
void handleRoot() {
    server.send_P(200, "text/html", WEB_UI_HTML);
}

void handleState() {
    const DriveParams& p = motors.getParams();
    String json = "{";
    json += "\"rows\":" + String(gRows) + ",";
    json += "\"cols\":" + String(gCols) + ",";
    json += "\"sim\":" + String(SIMULATION_MODE ? "true" : "false") + ",";
    json += "\"running\":" + String(gIsRunning ? "true" : "false") + ",";
    json += "\"finished\":" + String(gFinished ? "true" : "false") + ",";
    json += "\"cmdIdx\":" + String(gIsRunning ? gCurrentCmdIdx : -1) + ",";
    json += "\"robotR\":" + String(gRobotPos.row) + ",";
    json += "\"robotC\":" + String(gRobotPos.col) + ",";
    json += "\"robotH\":" + String(static_cast<int>(gRobotHeading)) + ",";
    json += "\"imu\":" + String(imu.isReady() ? "true" : "false") + ",";
    json += "\"tof\":" + String(imu.isTofDetected() ? "true" : "false") + ",";
    json += "\"yaw\":" + String(imu.getYawDeg(), 1) + ",";
    json += "\"ir\":" + String(lineSensor.getBitmask()) + ",";
    json += "\"lineMode\":" + String(motors.getDriveMode() == DRIVE_MODE_LINE_FOLLOW ? "true" : "false") + ",";
    json += "\"sl\":" + String(p.speedLeft) + ",";
    json += "\"sr\":" + String(p.speedRight) + ",";
    json += "\"st\":" + String(p.speedTurn) + ",";
    json += "\"tc\":" + String(p.timeCellMs) + ",";
    json += "\"t90\":" + String(p.timeTurn90Ms) + ",";
    json += "\"t180\":" + String(p.timeTurn180Ms);
    json += "}";
    server.send(200, "application/json", json);
}

void handleConfig() {
    DriveParams p = motors.getParams();
    if (server.hasArg("sl"))   p.speedLeft     = constrain(server.arg("sl").toInt(), 60, 255);
    if (server.hasArg("sr"))   p.speedRight    = constrain(server.arg("sr").toInt(), 60, 255);
    if (server.hasArg("st"))   p.speedTurn     = constrain(server.arg("st").toInt(), 60, 255);
    if (server.hasArg("tc"))   p.timeCellMs    = constrain(server.arg("tc").toInt(), 100, 3000);
    if (server.hasArg("t90"))  p.timeTurn90Ms  = constrain(server.arg("t90").toInt(), 80, 2000);
    if (server.hasArg("t180")) p.timeTurn180Ms = constrain(server.arg("t180").toInt(), 150, 3000);
    motors.setParams(p);
    Serial.printf("[CFG] PWM(L=%u,R=%u,T=%u) | Time(cell=%lu,90=%lu,180=%lu)\n",
                  p.speedLeft, p.speedRight, p.speedTurn,
                  static_cast<unsigned long>(p.timeCellMs),
                  static_cast<unsigned long>(p.timeTurn90Ms),
                  static_cast<unsigned long>(p.timeTurn180Ms));
    server.send(200, "application/json", "{\"ok\":true}");
}

void handleSolve() {
    if (gIsRunning) {
        motors.stop();
        gIsRunning = false;
    }

    if (server.hasArg("mode")) {
        bool isLine = (server.arg("mode") == "line");
        motors.setDriveMode(isLine ? DRIVE_MODE_LINE_FOLLOW : DRIVE_MODE_WALL3D);
    }

    if (server.hasArg("rows")) gRows = constrain(server.arg("rows").toInt(), 3, MAZE_ROWS);
    if (server.hasArg("cols")) gCols = constrain(server.arg("cols").toInt(), 3, MAZE_COLS);

    if (server.hasArg("grid")) {
        String grid = server.arg("grid");
        if (grid.length() == static_cast<unsigned int>(gRows * gCols)) {
            for (int r = 0; r < gRows; ++r) {
                for (int c = 0; c < gCols; ++c) {
                    gMaze[r][c] = (grid[r * gCols + c] == '1') ? 1 : 0;
                }
            }
        }
    }

    if (server.hasArg("sr")) gStart.row = constrain(server.arg("sr").toInt(), 0, gRows - 1);
    if (server.hasArg("sc")) gStart.col = constrain(server.arg("sc").toInt(), 0, gCols - 1);
    if (server.hasArg("gr")) gGoal.row  = constrain(server.arg("gr").toInt(), 0, gRows - 1);
    if (server.hasArg("gc")) gGoal.col  = constrain(server.arg("gc").toInt(), 0, gCols - 1);
    if (server.hasArg("hd")) gStartHeading = static_cast<Heading>(constrain(server.arg("hd").toInt(), 0, 3));

    HeuristicType hType = HEURISTIC_MANHATTAN;
    if (server.hasArg("h") && server.arg("h").toInt() == 1) {
        hType = HEURISTIC_EUCLIDEAN;
    }

    gRobotPos = gStart;
    gRobotHeading = gStartHeading;
    gFinished = false;

    uint32_t t0 = micros();
    solveAStar(gMaze, gRows, gCols, gStart, gGoal, gStartHeading, hType, gPlan);
    gPlan.computeTimeUs = micros() - t0;

    printPlanToSerial(gPlan, hType);

    // Đóng gói JSON trả về Web UI
    String json;
    json.reserve(10240);
    json += "{\"found\":" + String(gPlan.found ? "true" : "false");
    json += ",\"computeTimeUs\":" + String(gPlan.computeTimeUs);
    json += ",\"pathLength\":" + String(gPlan.pathLength);
    json += ",\"exploredCount\":" + String(gPlan.exploredCount);

    json += ",\"explored\":[";
    for (int i = 0; i < gPlan.exploredCount; ++i) {
        if (i > 0) json += ",";
        json += "[" + String(gPlan.explored[i].row) + "," + String(gPlan.explored[i].col) + "]";
    }

    json += "],\"path\":[";
    for (int i = 0; i < gPlan.pathLength; ++i) {
        if (i > 0) json += ",";
        json += "[" + String(gPlan.path[i].row) + "," + String(gPlan.path[i].col) + "]";
    }

    json += "],\"commands\":[";
    for (int i = 0; i < gPlan.commandCount; ++i) {
        if (i > 0) json += ",";
        json += "\"" + String(motionCmdToString(gPlan.commands[i].cmd)) + "\"";
    }
    json += "]}";

    server.send(200, "application/json", json);
}

void handleRun() {
    if (!gPlan.found) {
        server.send(200, "application/json", "{\"ok\":false,\"msg\":\"Chua co duong di A* hop le!\"}");
        return;
    }
    if (gPlan.commandCount == 0) {
        gFinished = true;
        server.send(200, "application/json", "{\"ok\":true,\"msg\":\"Robot da o ngay dich!\"}");
        return;
    }

    gRobotPos = gStart;
    gRobotHeading = gStartHeading;
    gCurrentCmdIdx = 0;
    gIsRunning = true;
    gFinished = false;

    motors.startCommand(gPlan.commands[gCurrentCmdIdx].cmd);
    server.send(200, "application/json", "{\"ok\":true}");
}

void handleTestMotor() {
    if (gIsRunning || motors.isBusy()) {
        server.send(200, "application/json", "{\"ok\":false,\"msg\":\"Robot dang chay!\"}");
        return;
    }
    int cmd = server.hasArg("cmd") ? constrain(server.arg("cmd").toInt(), 0, 3) : 0;
    motors.startCommand(static_cast<MotionCmd>(cmd));
    server.send(200, "application/json", "{\"ok\":true}");
}

void handleStop() {
    motors.stop();
    gIsRunning = false;
    Serial.println("[ROBOT] DUNG KHAN CAP!");
    server.send(200, "application/json", "{\"ok\":true}");
}

void handleReset() {
    motors.stop();
    gIsRunning = false;
    gFinished = false;
    gCurrentCmdIdx = 0;
    gPlan.found = false;
    gPlan.pathLength = 0;
    gPlan.commandCount = 0;
    gRobotPos = gStart;
    gRobotHeading = gStartHeading;
    imu.resetYaw();
    Serial.println("[ROBOT] RESET VE TRANG THAI BAN DAU!");
    server.send(200, "application/json", "{\"ok\":true}");
}

// ============================================================================
// SETUP & LOOP
// ============================================================================
void setup() {
    Serial.begin(115200);
    delay(400);
    Serial.println("\n=== KHOI DONG ROBOT GIAI ME CUNG A* (ESP32-S3) ===");

    imu.begin();
    lineSensor.begin();
    motors.begin(&imu, &lineSensor);
    motors.setDriveMode(DRIVE_MODE_LINE_FOLLOW);

    // Phát Wi-Fi AP trực tiếp từ ESP32-S3
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASS);
    Serial.printf("Wi-Fi AP  : %s (Pass: %s)\n", AP_SSID, AP_PASS);
    Serial.printf("Dashboard : http://%s\n", WiFi.softAPIP().toString().c_str());

    server.on("/", HTTP_GET, handleRoot);
    server.on("/api/state", HTTP_GET, handleState);
    server.on("/api/solve", HTTP_POST, handleSolve);
    server.on("/api/run", HTTP_POST, handleRun);
    server.on("/api/stop", HTTP_POST, handleStop);
    server.on("/api/reset", HTTP_POST, handleReset);
    server.on("/api/test", HTTP_POST, handleTestMotor);
    server.on("/api/config", HTTP_POST, handleConfig);
    server.begin();

    // Chạy thử A* một lần trên mê cung mẫu để in log Serial kiểm tra
    uint32_t t0 = micros();
    solveAStar(gMaze, gRows, gCols, gStart, gGoal, gStartHeading, HEURISTIC_MANHATTAN, gPlan);
    gPlan.computeTimeUs = micros() - t0;
    printPlanToSerial(gPlan, HEURISTIC_MANHATTAN);
}

void loop() {
    server.handleClient();
    imu.update();
    lineSensor.update();

    if (gIsRunning) {
        if (motors.update()) {
            // Cập nhật vị trí & hướng robot sau khi hoàn thành 1 lệnh
            gRobotPos     = gPlan.commands[gCurrentCmdIdx].targetPos;
            gRobotHeading = gPlan.commands[gCurrentCmdIdx].targetHeading;
            gCurrentCmdIdx++;

            if (gCurrentCmdIdx < gPlan.commandCount) {
                motors.startCommand(gPlan.commands[gCurrentCmdIdx].cmd);
            } else {
                motors.stop();
                gIsRunning = false;
                gFinished = true;
                Serial.println("[ROBOT] DA HOAN THANH HANH TRINH TOI DICH!");
            }
        }
    } else {
        // Cập nhật trạng thái khi đang chạy lệnh test động cơ đơn lẻ
        motors.update();
    }
}
