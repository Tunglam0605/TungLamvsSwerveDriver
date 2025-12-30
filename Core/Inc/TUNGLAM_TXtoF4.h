#ifndef TUNGLAM_TXTOF4_H
#define TUNGLAM_TXTOF4_H

#include "stm32f4xx_hal.h"  // Ch?c ch?n dã bao g?m thu vi?n HAL

// Ð?nh nghia các hu?ng di chuy?n
#define DIRECTION_FORWARD  1
#define DIRECTION_BACKWARD 0

// Hàm g?i d? li?u t?i F4 qua UART b?ng DMA
// @param huart: con tr? d?n c?u trúc UART_HandleTypeDef
// @param angle: góc c?n g?i (int16_t)
// @param address: d?a ch? (uint8_t)
void TUNGLAM_TXtoF4(UART_HandleTypeDef *huart, int16_t angle, uint8_t address);

#endif // TUNGLAM_TXTOF4_H
