#pragma once

#include <stdint.h>

class ImuMpu6050 {
public:
    // Khởi tạo bus I2C (SDA/SCL), kiểm tra MPU6050 (0x68) và ToF VL53L0X (0x29)
    // Nếu có MPU6050, tự động lấy mẫu cân chỉnh sai số 0 trục Z (~0.5 giây, giữ xe đứng yên)
    bool begin();

    // Cập nhật tích phân góc Yaw (độ), gọi liên tục trong loop()
    void update();

    // Đặt lại góc Yaw về 0 trước mỗi động tác tiến/quay
    void resetYaw();

    float getYawDeg() const { return yawDeg_; }
    bool  isReady() const { return ready_; }
    bool  isTofDetected() const { return tofFound_; }

private:
    bool     ready_ = false;
    bool     tofFound_ = false;
    float    gyroZBias_ = 0.0f;
    float    yawDeg_ = 0.0f;
    uint32_t lastMicros_ = 0;

    bool checkI2CDevice(uint8_t addr);
    void writeReg(uint8_t reg, uint8_t val);
    bool readGyroZRaw(int16_t& rawZ);
};
