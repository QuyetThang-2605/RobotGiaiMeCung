#pragma once

#include <stdint.h>

class LineSensor {
public:
    void begin();

    // Đọc 5 (hoặc 3) mắt hồng ngoại; gọi liên tục trong loop()
    void update();

    // Sai số vị trí vạch đen trong khoảng [-2.0 .. +2.0]
    // Âm = vạch lệch sang trái (cần rẽ trái); Dương = vạch lệch sang phải (cần rẽ phải)
    float getError() const { return error_; }

    // Đạo hàm sai số (cho thành phần D của PID)
    float getDerivative() const { return deriv_; }

    bool isOnLine() const { return activeCount_ > 0; }
    bool isCenterOnBlack() const { return (mask_ & 0x04) != 0; } // Bit 2 = mắt giữa (C)
    bool isJunction() const { return activeCount_ >= 3 || ((mask_ & 0x01) != 0) || ((mask_ & 0x10) != 0); }
    bool isAllBlack() const { return activeCount_ >= activePins_; }

    // 5-bit mask: bit0=L2, bit1=L1, bit2=C, bit3=R1, bit4=R2
    uint8_t getBitmask() const { return mask_; }

private:
    uint8_t mask_ = 0;
    uint8_t activeCount_ = 0;
    uint8_t activePins_ = 5;
    float   error_ = 0.0f;
    float   lastError_ = 0.0f;
    float   deriv_ = 0.0f;
};
