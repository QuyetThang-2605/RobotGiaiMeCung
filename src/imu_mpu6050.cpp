#include "imu_mpu6050.h"
#include "config.h"
#include <Arduino.h>
#include <Wire.h>

namespace {
constexpr uint8_t REG_SMPLRT_DIV   = 0x19;
constexpr uint8_t REG_CONFIG       = 0x1A;
constexpr uint8_t REG_GYRO_CONFIG  = 0x1B;
constexpr uint8_t REG_GYRO_ZOUT_H  = 0x47;
constexpr uint8_t REG_PWR_MGMT_1   = 0x6B;

// Dải đo ±500 deg/s => 65.5 LSB / (deg/s)
constexpr float GYRO_SENSITIVITY_500DPS = 65.5f;
} // namespace

bool ImuMpu6050::checkI2CDevice(uint8_t addr) {
    Wire.beginTransmission(addr);
    return (Wire.endTransmission() == 0);
}

void ImuMpu6050::writeReg(uint8_t reg, uint8_t val) {
    Wire.beginTransmission(I2C_ADDR_MPU6050);
    Wire.write(reg);
    Wire.write(val);
    Wire.endTransmission();
}

bool ImuMpu6050::readGyroZRaw(int16_t& rawZ) {
    Wire.beginTransmission(I2C_ADDR_MPU6050);
    Wire.write(REG_GYRO_ZOUT_H);
    if (Wire.endTransmission(false) != 0) {
        return false;
    }
    if (Wire.requestFrom(static_cast<int>(I2C_ADDR_MPU6050), 2) != 2) {
        return false;
    }
    uint8_t hi = Wire.read();
    uint8_t lo = Wire.read();
    rawZ = static_cast<int16_t>((hi << 8) | lo);
    return true;
}

bool ImuMpu6050::begin() {
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    Wire.setClock(400000); // Fast-mode I2C 400 kHz
    delay(50);

    // Kiểm tra cảm biến ToF VL53L0X (0x29) dùng chung bus I2C
    tofFound_ = checkI2CDevice(I2C_ADDR_TOF);
    Serial.printf("[I2C] ToF VL53L0X (0x29): %s\n", tofFound_ ? "DA KET NOI" : "Chua cam");

#if !USE_MPU6050
    ready_ = false;
    return false;
#else
    if (!checkI2CDevice(I2C_ADDR_MPU6050)) {
        Serial.println("[I2C] MPU6050 (0x68): Chua cam -> dung che do canh thoi gian (fallback)");
        ready_ = false;
        return false;
    }

    // Đánh thức MPU6050, bật lọc thông thấp DLPF ~44Hz, dải gyro ±500 deg/s
    writeReg(REG_PWR_MGMT_1, 0x00);
    delay(50);
    writeReg(REG_SMPLRT_DIV, 0x04);  // ~200 Hz
    writeReg(REG_CONFIG, 0x03);      // DLPF 44 Hz
    writeReg(REG_GYRO_CONFIG, 0x08); // FS_SEL = 1 (±500 deg/s)
    delay(50);

    // Hiệu chuẩn sai số 0 trục Z (giữ robot đứng yên ~0.5s)
    Serial.print("[IMU] Dang hieu chuan MPU6050 (giu xe dung yen)...");
    long sum = 0;
    int valid = 0;
    for (int i = 0; i < 250; ++i) {
        int16_t rz = 0;
        if (readGyroZRaw(rz)) {
            sum += rz;
            valid++;
        }
        delay(2);
    }

    if (valid > 50) {
        gyroZBias_ = static_cast<float>(sum) / static_cast<float>(valid);
        yawDeg_ = 0.0f;
        lastMicros_ = micros();
        ready_ = true;
        Serial.printf(" OK! (bias=%.2f)\n", gyroZBias_);
    } else {
        ready_ = false;
        Serial.println(" LOI DOC DU LIEU!");
    }
    return ready_;
#endif
}

void ImuMpu6050::resetYaw() {
    yawDeg_ = 0.0f;
    lastMicros_ = micros();
}

void ImuMpu6050::update() {
    if (!ready_) return;

    uint32_t now = micros();
    float dt = static_cast<float>(now - lastMicros_) * 1e-6f;
    if (dt < 0.002f) return; // Tối đa ~500 Hz
    lastMicros_ = now;

    int16_t rz = 0;
    if (!readGyroZRaw(rz)) return;

    float degPerSec = (static_cast<float>(rz) - gyroZBias_) / GYRO_SENSITIVITY_500DPS;
    // Bỏ qua nhiễu cực nhỏ khi đứng yên (< 0.4 deg/s)
    if (degPerSec > -0.4f && degPerSec < 0.4f) {
        degPerSec = 0.0f;
    }
    yawDeg_ += degPerSec * dt;
}
