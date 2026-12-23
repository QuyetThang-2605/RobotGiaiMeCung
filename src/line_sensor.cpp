#include "line_sensor.h"
#include "config.h"
#include <Arduino.h>

namespace {
constexpr int IR_PINS[5] = {PIN_IR_L2, PIN_IR_L1, PIN_IR_C, PIN_IR_R1, PIN_IR_R2};
constexpr float IR_WEIGHTS[5] = {-2.0f, -1.0f, 0.0f, 1.0f, 2.0f};
} // namespace

void LineSensor::begin() {
#if USE_IR_LINE_SENSOR && !SIMULATION_MODE
    activePins_ = (IR_SENSOR_COUNT == 3) ? 3 : 5;
    int startIdx = (IR_SENSOR_COUNT == 3) ? 1 : 0;
    int endIdx   = (IR_SENSOR_COUNT == 3) ? 3 : 4;
    for (int i = startIdx; i <= endIdx; ++i) {
        pinMode(IR_PINS[i], INPUT);
    }
    Serial.printf("[IR] Khoi tao cam bien hong ngoai do line (%u mat)\n", activePins_);
#else
    activePins_ = (IR_SENSOR_COUNT == 3) ? 3 : 5;
#endif
}

void LineSensor::update() {
#if !USE_IR_LINE_SENSOR || SIMULATION_MODE
    mask_ = 0x04; // Giả lập mắt giữa nằm trên line khi chạy SIMULATION_MODE
    activeCount_ = 1;
    error_ = 0.0f;
    deriv_ = 0.0f;
    return;
#else
    uint8_t m = 0;
    uint8_t cnt = 0;
    float weightedSum = 0.0f;

    int startIdx = (IR_SENSOR_COUNT == 3) ? 1 : 0;
    int endIdx   = (IR_SENSOR_COUNT == 3) ? 3 : 4;

    for (int i = startIdx; i <= endIdx; ++i) {
        int raw = digitalRead(IR_PINS[i]);
        bool onBlack = IR_BLACK_IS_HIGH ? (raw == HIGH) : (raw == LOW);
        if (onBlack) {
            m |= (1u << i);
            weightedSum += IR_WEIGHTS[i];
            cnt++;
        }
    }

    mask_ = m;
    activeCount_ = cnt;

    if (cnt > 0) {
        float newErr = weightedSum / static_cast<float>(cnt);
        deriv_ = newErr - lastError_;
        lastError_ = newErr;
        error_ = newErr;
    } else {
        // Mất vạch tạm thời: giữ nguyên hướng sai số cũ để tự tìm lại vạch
        deriv_ = 0.0f;
    }
#endif
}
