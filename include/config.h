#pragma once

#include <stdint.h>

// ============================================================================
// 1. CHẾ ĐỘ CHẠY & CẤU HÌNH PHẦN CỨNG THỰC TẾ
// ============================================================================
// Đặt = 1 để test Web UI trên board ESP32-S3 trần (chưa gắn động cơ).
// Đặt = 0 để xuất PWM điều khiển L298N + 2 động cơ thật.
#define SIMULATION_MODE         1

// Mạch cầu H thực tế: L298N
#define MOTOR_DRIVER_TB6612     0
#define MOTOR_DRIVER_L298N      1

// Bật cảm biến góc MPU6050 (tự động fallback về chế độ thời gian nếu chưa cắm MPU6050)
#define USE_MPU6050             1

// Bật cảm biến hồng ngoại dò line đen (TCRT5000 5 mắt hoặc 3 mắt)
#define USE_IR_LINE_SENSOR      1
#define IR_SENSOR_COUNT         5   // Đổi thành 3 nếu bạn dùng thanh 3 mắt (dùng GPIO 11, 12, 13)
#define IR_BLACK_IS_HIGH        1   // 1: gặp vạch đen ra mức HIGH; đổi thành 0 nếu module ngược logic

// ============================================================================
// 2. CẤU HÌNH MÊ CUNG (MA TRẬN 0 = Ô TRỐNG, 1 = TƯỜNG)
// ============================================================================
// Kích thước sa bàn chuẩn 6x6 ô (ma trận 13x13: tọa độ lẻ = phòng, chẵn = tường)
constexpr int   MAZE_ROWS      = 13;
constexpr int   MAZE_COLS      = 13;
constexpr int   MAX_CELLS      = MAZE_ROWS * MAZE_COLS;

constexpr float MAP_HEIGHT_CM  = 59.4f; // Chiều dọc (6 ô)
constexpr float MAP_WIDTH_CM   = 59.4f; // Chiều ngang (6 ô)
constexpr float CELL_HEIGHT_CM = 9.9f;  // 59.4 / 6
constexpr float CELL_WIDTH_CM  = 9.9f;  // 59.4 / 6
constexpr float CELL_SIZE_CM   = 9.9f;  // Bước di chuyển 1 ô (~10 cm)
constexpr float ROBOT_SIZE_CM  = 7.5f;  // Khung xe 2WD mini ~7.5 x 7.5 cm

// ============================================================================
// 3. CẤU HÌNH WI-FI ACCESS POINT (PHÁT TỪ ESP32-S3)
// ============================================================================
constexpr const char* AP_SSID = "MazeRobot-S3";
constexpr const char* AP_PASS = "12345678";

// ============================================================================
// 4. SƠ ĐỒ CHÂN GPIO ESP32-S3 (L298N + MPU6050 + ToF VL53L0X)
// ============================================================================
// L298N — Động cơ trái (Motor A)
constexpr int PIN_MOTOR_L_PWM = 4;  // -> ENA (tháo jumper ENA trên L298N)
constexpr int PIN_MOTOR_L_IN1 = 5;  // -> IN1
constexpr int PIN_MOTOR_L_IN2 = 6;  // -> IN2

// L298N — Động cơ phải (Motor B)
constexpr int PIN_MOTOR_R_PWM = 7;  // -> ENB (tháo jumper ENB trên L298N)
constexpr int PIN_MOTOR_R_IN1 = 15; // -> IN3
constexpr int PIN_MOTOR_R_IN2 = 16; // -> IN4

// Không dùng khi chọn L298N (chỉ giữ để tương thích nếu đổi sang TB6612)
constexpr int PIN_MOTOR_STBY  = 17;

// Bus I2C dùng chung cho MPU6050 (0x68) và ToF VL53L0X (0x29)
constexpr int PIN_I2C_SDA     = 8;  // -> SDA của MPU6050 & ToF
constexpr int PIN_I2C_SCL     = 9;  // -> SCL của MPU6050 & ToF
constexpr uint8_t I2C_ADDR_MPU6050 = 0x68;
constexpr uint8_t I2C_ADDR_TOF     = 0x29;

// Thanh cảm biến hồng ngoại dò line (từ trái sang phải: L2, L1, C, R1, R2)
// Nếu dùng loại 3 mắt (IR_SENSOR_COUNT = 3): chỉ cần nối GPIO 11 (Trái), 12 (Giữa), 13 (Phải)
constexpr int PIN_IR_L2       = 10; // Ngoài cùng trái
constexpr int PIN_IR_L1       = 11; // Trái
constexpr int PIN_IR_C        = 12; // Giữa (tâm line)
constexpr int PIN_IR_R1       = 13; // Phải
constexpr int PIN_IR_R2       = 14; // Ngoài cùng phải

// ============================================================================
// 5. THÔNG SỐ PWM & CÂN CHỈNH MẶC ĐỊNH (CÓ THỂ CHỈNH TRỰC TIẾP TRÊN WEB)
// ============================================================================
constexpr int PWM_FREQ        = 20000; // 20 kHz
constexpr int PWM_RES_BITS    = 8;     // 0..255
constexpr int PWM_CH_LEFT     = 0;
constexpr int PWM_CH_RIGHT    = 1;

// L298N sụt áp ~2V nên PWM mặc định nhỉnh hơn một chút (có thể chỉnh trên Web)
constexpr uint8_t  DEFAULT_SPEED_FWD_LEFT  = 185;
constexpr uint8_t  DEFAULT_SPEED_FWD_RIGHT = 185;
constexpr uint8_t  DEFAULT_SPEED_TURN      = 165;
constexpr uint8_t  MIN_TURN_PWM            = 120; // PWM tối thiểu khi gần tới góc 90°

constexpr uint32_t DEFAULT_TIME_CELL_MS    = 340; // Thời gian đi thẳng 1 ô (~9.9 cm)
constexpr uint32_t DEFAULT_TIME_TURN90_MS  = 260; // Dùng khi không có MPU6050 (fallback)
constexpr uint32_t DEFAULT_TIME_TURN180_MS = 510; // Dùng khi không có MPU6050 (fallback)
constexpr uint32_t TIME_STEP_PAUSE_MS      = 150; // Nghỉ ngắn giữa 2 động tác
constexpr uint32_t TURN_TIMEOUT_MS         = 1800;// Bảo vệ chống kẹt khi quay bằng MPU6050

// Hệ số điều khiển P với MPU6050
constexpr float IMU_KP_STRAIGHT  = 3.5f; // Giữ xe đi thẳng theo góc yaw (Map 1)
constexpr float IMU_KP_TURN      = 2.2f; // Giảm tốc mượt khi gần đạt 90°/180°
constexpr float IMU_TURN_TOL_DEG = 2.0f; // Ngưỡng dừng góc quay (±2°)

// Hệ số điều khiển PD bám vạch đen bằng cảm biến hồng ngoại (Map 2)
constexpr float LINE_KP          = 34.0f; // Độ nhạy bẻ lái theo sai số vị trí line (-2..+2)
constexpr float LINE_KD          = 18.0f; // Giảm lắc đầu xe khi bám line
constexpr uint32_t LINE_SNAP_MIN_MS = 160; // Sau thời gian quay tối thiểu mới bắt lại vạch đen giữa

// Cấu trúc thông số cho phép chỉnh trực tiếp từ Web Dashboard
struct DriveParams {
    uint8_t  speedLeft;
    uint8_t  speedRight;
    uint8_t  speedTurn;
    uint32_t timeCellMs;
    uint32_t timeTurn90Ms;
    uint32_t timeTurn180Ms;
};
