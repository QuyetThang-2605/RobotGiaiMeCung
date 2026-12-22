#include "motor_controller.h"
#include <Arduino.h>
#include <math.h>

namespace {

void setupPwmPin(int pin, int ch) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
    ledcAttach(pin, PWM_FREQ, PWM_RES_BITS);
#else
    ledcSetup(ch, PWM_FREQ, PWM_RES_BITS);
    ledcAttachPin(pin, ch);
#endif
}

void writePwmPin(int pin, int ch, uint8_t duty) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
    ledcWrite(pin, duty);
#else
    ledcWrite(ch, duty);
#endif
}

} // namespace

void MotorController::begin(ImuMpu6050* imu) {
    imu_ = imu;

#if !SIMULATION_MODE
    pinMode(PIN_MOTOR_L_IN1, OUTPUT);
    pinMode(PIN_MOTOR_L_IN2, OUTPUT);
    pinMode(PIN_MOTOR_R_IN1, OUTPUT);
    pinMode(PIN_MOTOR_R_IN2, OUTPUT);

#if MOTOR_DRIVER_TB6612
    pinMode(PIN_MOTOR_STBY, OUTPUT);
    digitalWrite(PIN_MOTOR_STBY, HIGH);
#endif

    setupPwmPin(PIN_MOTOR_L_PWM, PWM_CH_LEFT);
    setupPwmPin(PIN_MOTOR_R_PWM, PWM_CH_RIGHT);
#endif
    stop();
}

void MotorController::applyWheel(int pinIn1, int pinIn2, int pwmPin, int pwmCh, int16_t speed) {
#if SIMULATION_MODE
    (void)pinIn1; (void)pinIn2; (void)pwmPin; (void)pwmCh; (void)speed;
    return;
#else
    if (speed > 255) speed = 255;
    if (speed < -255) speed = -255;

    if (speed > 0) {
        digitalWrite(pinIn1, HIGH);
        digitalWrite(pinIn2, LOW);
        writePwmPin(pwmPin, pwmCh, static_cast<uint8_t>(speed));
    } else if (speed < 0) {
        digitalWrite(pinIn1, LOW);
        digitalWrite(pinIn2, HIGH);
        writePwmPin(pwmPin, pwmCh, static_cast<uint8_t>(-speed));
    } else {
        digitalWrite(pinIn1, LOW);
        digitalWrite(pinIn2, LOW);
        writePwmPin(pwmPin, pwmCh, 0);
    }
#endif
}

void MotorController::setMotors(int16_t leftSpeed, int16_t rightSpeed) {
    applyWheel(PIN_MOTOR_L_IN1, PIN_MOTOR_L_IN2, PIN_MOTOR_L_PWM, PWM_CH_LEFT, leftSpeed);
    applyWheel(PIN_MOTOR_R_IN1, PIN_MOTOR_R_IN2, PIN_MOTOR_R_PWM, PWM_CH_RIGHT, rightSpeed);
}

void MotorController::stop() {
    setMotors(0, 0);
    state_ = STATE_IDLE;
}

void MotorController::startCommand(MotionCmd cmd) {
    activeCmd_ = cmd;
    stateStartMs_ = millis();
    state_ = STATE_MOVING;
    useImuTurn_ = false;
    targetYawDeg_ = 0.0f;

    const bool hasImu = (!SIMULATION_MODE) && (imu_ != nullptr) && imu_->isReady();
    if (hasImu) {
        imu_->resetYaw();
    }

    switch (cmd) {
        case CMD_FORWARD:
            actionDurationMs_ = params_.timeCellMs;
            setMotors(params_.speedLeft, params_.speedRight);
            break;

        case CMD_TURN_LEFT:
            if (hasImu) {
                useImuTurn_ = true;
                targetYawDeg_ = 90.0f; // CCW dương trên trục Z của MPU6050
                actionDurationMs_ = TURN_TIMEOUT_MS;
            } else {
                actionDurationMs_ = params_.timeTurn90Ms;
            }
            setMotors(-params_.speedTurn, params_.speedTurn);
            break;

        case CMD_TURN_RIGHT:
            if (hasImu) {
                useImuTurn_ = true;
                targetYawDeg_ = -90.0f;
                actionDurationMs_ = TURN_TIMEOUT_MS;
            } else {
                actionDurationMs_ = params_.timeTurn90Ms;
            }
            setMotors(params_.speedTurn, -params_.speedTurn);
            break;

        case CMD_TURN_180:
            if (hasImu) {
                useImuTurn_ = true;
                targetYawDeg_ = -180.0f;
                actionDurationMs_ = TURN_TIMEOUT_MS + 600;
            } else {
                actionDurationMs_ = params_.timeTurn180Ms;
            }
            setMotors(params_.speedTurn, -params_.speedTurn);
            break;
    }

    Serial.printf("[MOTOR] %s (%s)%s\n",
                  motionCmdToString(cmd),
                  useImuTurn_ ? "MPU6050" : "TIME",
                  SIMULATION_MODE ? " [SIM]" : "");
}

bool MotorController::update() {
    if (state_ == STATE_IDLE) {
        return false;
    }

    uint32_t elapsed = millis() - stateStartMs_;

    if (state_ == STATE_MOVING) {
        const bool hasImu = (!SIMULATION_MODE) && (imu_ != nullptr) && imu_->isReady();

        if (useImuTurn_ && hasImu) {
            float err = targetYawDeg_ - imu_->getYawDeg();
            if (fabsf(err) <= IMU_TURN_TOL_DEG || elapsed >= actionDurationMs_) {
                setMotors(0, 0);
                state_ = STATE_PAUSING;
                stateStartMs_ = millis();
                Serial.printf("[IMU] Hoan thanh quay: yaw=%.1f deg (muc tieu %.0f)\n",
                              imu_->getYawDeg(), targetYawDeg_);
                return false;
            }

            // Giảm tốc mượt theo bộ điều khiển P khi gần tới góc đích
            int16_t pwm = static_cast<int16_t>(fabsf(err) * IMU_KP_TURN);
            if (pwm < MIN_TURN_PWM) pwm = MIN_TURN_PWM;
            if (pwm > params_.speedTurn) pwm = params_.speedTurn;

            if (err > 0.0f) {
                setMotors(-pwm, pwm); // Quay trái (CCW)
            } else {
                setMotors(pwm, -pwm); // Quay phải (CW)
            }
            return false;
        }

        // Đi thẳng có giữ hướng bằng MPU6050 (nếu có cắm)
        if (activeCmd_ == CMD_FORWARD && hasImu) {
            int16_t corr = static_cast<int16_t>(imu_->getYawDeg() * IMU_KP_STRAIGHT);
            setMotors(params_.speedLeft + corr, params_.speedRight - corr);
        }

        if (elapsed >= actionDurationMs_) {
            setMotors(0, 0);
            state_ = STATE_PAUSING;
            stateStartMs_ = millis();
        }
        return false;
    }

    if (state_ == STATE_PAUSING) {
        if (elapsed >= TIME_STEP_PAUSE_MS) {
            state_ = STATE_IDLE;
            return true;
        }
    }

    return false;
}
