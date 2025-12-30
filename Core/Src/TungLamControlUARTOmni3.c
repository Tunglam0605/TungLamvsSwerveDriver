// TungLamControlUARTOmni3: omni-3 kinematics and speed ramping.
#include "TungLamControlUARTOmni3.h"
#include <math.h>
#include "TungLamMotorTx.h"

MotorSpeedControlUart motorSpeedControlUart = {
    .MODEm = 0,
    .current = {0, 0, 0},
    .duty = 100,
    .step_max = 16,
    .step_min = 3,
    .hardLockValue = 0x02,
    .slowDownStep_max = 20,
    .slowDownStep_min = 2,
};

UartMotorMotionControl UartmotorMotionControl = {
    .TienUart = {0x01, 0x01, 0x01},
    .LuiUart  = {0x00, 0x00, 0x00}
};

uint8_t CalcStep(uint8_t current, uint8_t duty, uint8_t maxStep, uint8_t minStep) {
    uint8_t diff = (current > duty) ? current - duty : duty - current;

    if (diff > 100) return maxStep;
    else if (diff > 50) return maxStep / 2;
    else if (diff > 10) return minStep;
    else return 1;
}

float R = 30.0f;
float s[3] = {0};

void TangtocUart() {
    motorSpeedControlUart.MODEm = 1;

    for (int i = 0; i < 3; i++) {
        uint8_t cur = motorSpeedControlUart.current[i];
        uint8_t duty = motorSpeedControlUart.duty;
        uint8_t step = CalcStep(cur, duty, motorSpeedControlUart.step_max, motorSpeedControlUart.step_min);

        if (cur < duty) {
            cur += step;
            if (cur > duty) cur = duty;
        } else if (cur > duty) {
            cur -= step;
            if (cur < duty) cur = duty;
        }

        motorSpeedControlUart.current[i] = cur;
        motorTx.SPEED[i] = cur;
    }
}

void StopUart() {
    motorSpeedControlUart.MODEm = 0;

    for (int i = 0; i < 3; i++) {
        uint8_t cur = motorSpeedControlUart.current[i];
        uint8_t target = motorSpeedControlUart.hardLockValue;
        uint8_t step = CalcStep(cur, target, motorSpeedControlUart.slowDownStep_max, motorSpeedControlUart.slowDownStep_min);

        if (cur > target) {
            cur -= step;
            if (cur < target) cur = target;
        } else {
            cur = target;
        }

        motorSpeedControlUart.current[i] = cur;
        motorTx.SPEED[i] = cur;
    }
}

void OmniControl(float Vx, float Vy, float omega) {

    s[2] = -0.5f * Vx + 0.866f * Vy + R * omega;
    s[0] = -0.5f * Vx - 0.866f * Vy + R * omega;
    s[1] = Vx + R * omega;

    float max_val = fabsf(s[0]);
    for (int i = 1; i < 3; i++) {
        if (fabsf(s[i]) > max_val) max_val = fabsf(s[i]);
    }
    if (max_val < 1e-3f) max_val = 1.0f;

    for (int i = 0; i < 3; i++) {
        motorTx.DIR[i] = (s[i] >= 0) ? UartmotorMotionControl.TienUart[i] : UartmotorMotionControl.LuiUart[i];
        float norm_speed = fabsf(s[i]) / max_val;
        motorSpeedControlUart.current[i] = (uint8_t)(norm_speed * motorSpeedControlUart.duty);
        motorTx.SPEED[i] = motorSpeedControlUart.current[i];
    }
}
