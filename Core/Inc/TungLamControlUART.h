// TungLamControlUART: swerve UART speed control helpers.
#ifndef __TUNGLAM_CONTROL_UART_H
#define __TUNGLAM_CONTROL_UART_H

#include "stm32f4xx_hal.h" 
#include "TungLamMotorTx.h"
#include "TungLamControlUARTOmni3.h"

typedef struct {
    uint8_t current[3];        // T?c d? hi?n t?i c?a t?ng bánh
    uint8_t duty;              // M?c duty cycle m?c tiêu (0–100)
    uint8_t step_max;          // Bu?c tang t?c t?i da
    uint8_t step_min;          // Bu?c tang t?c t?i thi?u
    uint8_t hardLockValue;     // Giá tr? d?ng c?ng
    uint8_t slowDownStep_max;  // Bu?c gi?m t?c t?i da
    uint8_t slowDownStep_min;  // Bu?c gi?m t?c t?i thi?u
    uint8_t MODEm;             // Ch? d? di?u khi?n: 0 = d?ng, 1 = ch?y
} MotorSpeedControlUartSwerve;

extern MotorSpeedControlUartSwerve motorSpeedControlUartSwerve;

typedef struct {
    uint8_t TienUartSwerve[3]; 
	uint8_t LuiUartSwerve[3];
} UartMotorMotionControlSwerve;

extern UartMotorMotionControlSwerve UartmotorMotionControlSwerve;

uint8_t CalcStepSwerve(uint8_t current, uint8_t duty, uint8_t maxStep, uint8_t minStep);

// Hàm tang t?c
void TangtocUartSwerve(void);

// Hàm d?ng robot
void StopUartSwerve(void);

void TienTx(void);

void LuiTx(void);

void TraiTx(void);

void PhaiTx(void);

void N_TraiTx(void);

void N_PhaiTx(void);

#endif /* __TUNGLAM_CONTROL_UART_H */
