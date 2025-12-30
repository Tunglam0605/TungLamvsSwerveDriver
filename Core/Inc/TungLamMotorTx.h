// TungLamMotorTx: data types and API for UART motor frames.
#ifndef __TUNGLAM_MOTOR_TX_H
#define __TUNGLAM_MOTOR_TX_H

#include "stdint.h"
#include "stm32f4xx_hal.h"

typedef struct {
    uint8_t address;
    uint8_t speed;
    uint8_t direction;
} TxSendPID;

typedef struct {
    uint8_t SPEED[3];
    uint8_t DIR[3];
} MotorTx;

extern MotorTx motorTx;

void MotorTx_Init(void);
void Prepare_Data(UART_HandleTypeDef *huart); 

#endif // __TUNGLAM_MOTOR_TX_H
