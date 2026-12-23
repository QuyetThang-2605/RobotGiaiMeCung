#include "motor_controller.h"
#include <Arduino.h>
#include <math.h>

namespace {

#if !SIMULATION_MODE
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
#endif

} // namespace

void MotorController::begin(ImuMpu6050* imu, LineSensor* line) {
    imu_ = imu;
    line_ = line;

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
                targetYawDeg_ = 90.0f;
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

    Serial.printf("[MOTOR] %s [%s/%s]%s\n",
                  motionCmdToString(cmd),
                  (driveMode_ == DRIVE_MODE_LINE_FOLLOW) ? "LINE-IR" : "WALL-3D",
                  useImuTurn_ ? "MPU6050" : "TIME",
                  SIMULATION_MODE ? " [SIM]" : "");
}

bool MotorController::update() {
    if (state_ == STATE_IDLE) {
        return false;
    }

    uint32_t elapsed = millis() - stateStartMs_;

    if (state_ == STATE_MOVING) {
        const bool hasImu  = (!SIMULATION_MODE) && (imu_ != nullptr) && imu_->isReady();
        const bool hasLine = (!SIMULATION_MODE) && (driveMode_ == DRIVE_MODE_LINE_FOLLOW) && (line_ != nullptr);

        // 1. CHẾ ĐỘ QUAY 90° / 180°
        if (activeCmd_ != CMD_FORWARD) {
            // Ở chế độ Dò Line: sau khi xoay qua ~65% góc, nếu mắt giữa bắt được vạch đen thì khóa dừng ngay!
            if (hasLine && elapsed >= LINE_SNAP_MIN_MS) {
                bool pastMinAngle = !useImuTurn_ || (fabsf(imu_->getYawDeg()) >= fabsf(targetYawDeg_) * 0.65f);
                if (pastMinAngle && line_->isCenterOnBlack()) {
                    setMotors(0, 0);
                    state_ = STATE_PAUSING;
                    stateStartMs_ = millis();
                    Serial.println("[IR] Da bat lai tam vach den sau khi re!");
                    return false;
                }
            }

            if (useImuTurn_ && hasImu) {
                float err = targetYawDeg_ - imu_->getYawDeg();
                if (fabsf(err) <= IMU_TURN_TOL_DEG || elapsed >= actionDurationMs_) {
                    setMotors(0, 0);
                    state_ = STATE_PAUSING;
                    stateStartMs_ = millis();
                    return false;
                }

                int16_t pwm = static_cast<int16_t>(fabsf(err) * IMU_KP_TURN);
                if (pwm < MIN_TURN_PWM) pwm = MIN_TURN_PWM;
                if (pwm > params_.speedTurn) pwm = params_.speedTurn;
                setMotors((err > 0.0f) ? -pwm : pwm, (err > 0.0f) ? pwm : -pwm);
                return false;
            }

            if (elapsed >= actionDurationMs_) {
                setMotors(0, 0);
                state_ = STATE_PAUSING;
                stateStartMs_ = millis();
            }
            return false;
        }

        // 2. CHẾ ĐỘ ĐI THẲNG (CMD_FORWARD)
        if (hasLine) {
            // Bám vạch đen bằng bộ điều khiển PD hồng ngoại
            int16_t steer = static_cast<int16_t>(
                LINE_KP * line_->getError() + LINE_KD * line_->getDerivative()
            );
            setMotors(params_.speedLeft + steer, params_.speedRight - steer);
        } else if (hasImu) {
            // Giữ thẳng bằng MPU6050 ở Map 1 (Tường 3D)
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
