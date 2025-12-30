#include "TUNGLAM_TXtoF4.h"
#include <stdint.h>

#define DIRECTION_FORWARD  1
#define DIRECTION_BACKWARD 0

uint8_t data[4] = {0};

void TUNGLAM_TXtoF4(UART_HandleTypeDef *huart, int16_t angle, uint8_t address) {
    

    if (address > 127) address = 127;

    uint8_t direction = (angle >= 0) ? DIRECTION_FORWARD : DIRECTION_BACKWARD;

    uint16_t abs_angle = (angle >= 0) ? angle : -angle;

    data[0] = (direction << 7) | (address & 0x7F);   // Byte 0: bit7 là chi?u, bit6..0 là d?a ch?
    data[1] = (uint8_t)(abs_angle & 0xFF);        	 // Byte 1: byte th?p
    data[2] = (uint8_t)((abs_angle >> 8) & 0xFF); 	 // Byte 2: byte cao
    data[3] = 0xFF;                                  // Byte 3: k?t thúc/frame end

    HAL_UART_Transmit(huart, data, 4, 65);
}
