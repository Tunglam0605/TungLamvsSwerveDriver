// TungLamControlUARTOmni3: public API for omni-3 control.
#ifndef __TUNGLAM_CONTROL_UART_H
#define __TUNGLAM_CONTROL_UART_H

#include "stm32f4xx_hal.h"

typedef struct {
    uint8_t current[3];        // T?c d? hi?n t?i c?a t?ng bánh
    uint8_t duty;              // M?c duty cycle m?c tiêu (0–100)
    uint8_t step_max;          // Bu?c tang t?c t?i da
    uint8_t step_min;          // Bu?c tang t?c t?i thi?u
    uint8_t hardLockValue;     // Giá tr? d?ng c?ng
    uint8_t slowDownStep_max;  // Bu?c gi?m t?c t?i da
    uint8_t slowDownStep_min;  // Bu?c gi?m t?c t?i thi?u
    uint8_t MODEm;             // Ch? d? di?u khi?n: 0 = d?ng, 1 = ch?y
} MotorSpeedControlUart;

extern MotorSpeedControlUart motorSpeedControlUart;

typedef struct {
    uint8_t TienUart[3];       // Hu?ng ti?n cho t?ng bánh
    uint8_t LuiUart[3];        // Hu?ng lùi cho t?ng bánh
} UartMotorMotionControl;

extern UartMotorMotionControl UartmotorMotionControl;

extern float R;
extern float s[3];

// Hàm tính bu?c di?u ch?nh t?c d?
uint8_t CalcStep(uint8_t current, uint8_t duty, uint8_t maxStep, uint8_t minStep);

// Hàm tang t?c
void TangtocUart(void);

// Hàm d?ng robot
void StopUart(void);

// Hàm di?u khi?n robot omni 3 bánh
void OmniControl(float Vx, float Vy, float omega);

#endif /* __TUNGLAM_CONTROL_UART_H */
