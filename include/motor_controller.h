#pragma once

#include <stdint.h>
#include "astar.h"
#include "config.h"
#include "imu_mpu6050.h"

class MotorController {
public:
    void begin(ImuMpu6050* imu = nullptr);

    // Bắt đầu thực hiện 1 lệnh lái (non-blocking)
    void startCommand(MotionCmd cmd);

    // Gọi liên tục trong loop(); trả về true đúng thời điểm lệnh hiện tại vừa hoàn thành
    bool update();

    // Dừng khẩn cấp ngay lập tức
    void stop();

    bool isBusy() const { return state_ != STATE_IDLE; }

    // Đọc / cập nhật thông số cân chỉnh trực tiếp từ Web Dashboard
    const DriveParams& getParams() const { return params_; }
    void setParams(const DriveParams& p) { params_ = p; }

    // Điều khiển trực tiếp 2 bánh (-255..255)
    void setMotors(int16_t leftSpeed, int16_t rightSpeed);

private:
    enum ExecState : uint8_t {
        STATE_IDLE = 0,
        STATE_MOVING,
        STATE_PAUSING
    };

    ImuMpu6050* imu_ = nullptr;
    DriveParams params_ = {
        DEFAULT_SPEED_FWD_LEFT,
        DEFAULT_SPEED_FWD_RIGHT,
        DEFAULT_SPEED_TURN,
        DEFAULT_TIME_CELL_MS,
        DEFAULT_TIME_TURN90_MS,
        DEFAULT_TIME_TURN180_MS
    };

    ExecState state_ = STATE_IDLE;
    MotionCmd activeCmd_ = CMD_FORWARD;
    bool      useImuTurn_ = false;
    float     targetYawDeg_ = 0.0f;
    uint32_t  stateStartMs_ = 0;
    uint32_t  actionDurationMs_ = 0;

    void applyWheel(int pinIn1, int pinIn2, int pwmPin, int pwmCh, int16_t speed);
};
