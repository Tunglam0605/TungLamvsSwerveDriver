#ifndef INC_PS2_PS2_H_
#define INC_PS2_PS2_H_

#include "main.h"

/*
 * C?u trúc luu tr?ng thái các nút PS2.
 * Các tru?ng *_PRESS và *_RELEASE du?c c?p nh?t d?a trên so sánh tr?ng thái tru?c và hi?n t?i.
 */
typedef struct {
    // Tr?ng thái nút (gi?)
    uint8_t SELECT;
    uint8_t L3;
    uint8_t R3;
    uint8_t START;
    uint8_t UP;
    uint8_t RIGHT;
    uint8_t DOWN;
    uint8_t LEFT;
    uint8_t L2;
    uint8_t R2;
    uint8_t L1;
    uint8_t R1;
    uint8_t TRIANGLE;
    uint8_t CIRCLE;
    uint8_t CROSS;
    uint8_t SQUARE;
    
    // Tr?ng thái "nh?n" (v?a chuy?n t? không nh?n -> nh?n)
    uint8_t SELECT_PRESS;
    uint8_t L3_PRESS;
    uint8_t R3_PRESS;
    uint8_t START_PRESS;
    uint8_t UP_PRESS;
    uint8_t RIGHT_PRESS;
    uint8_t DOWN_PRESS;
    uint8_t LEFT_PRESS;
    uint8_t L2_PRESS;
    uint8_t R2_PRESS;
    uint8_t L1_PRESS;
    uint8_t R1_PRESS;
    uint8_t TRIANGLE_PRESS;
    uint8_t CIRCLE_PRESS;
    uint8_t CROSS_PRESS;
    uint8_t SQUARE_PRESS;
    
    // Tr?ng thái "nh?" (v?a chuy?n t? nh?n -> không nh?n)
    uint8_t SELECT_RELEASE;
    uint8_t L3_RELEASE;
    uint8_t R3_RELEASE;
    uint8_t START_RELEASE;
    uint8_t UP_RELEASE;
    uint8_t RIGHT_RELEASE;
    uint8_t DOWN_RELEASE;
    uint8_t LEFT_RELEASE;
    uint8_t L2_RELEASE;
    uint8_t R2_RELEASE;
    uint8_t L1_RELEASE;
    uint8_t R1_RELEASE;
    uint8_t TRIANGLE_RELEASE;
    uint8_t CIRCLE_RELEASE;
    uint8_t CROSS_RELEASE;
    uint8_t SQUARE_RELEASE;
    
    // Giá tr? c?a joystick analog
    uint8_t RX;
    uint8_t RY;
    uint8_t LX;
    uint8_t LY;
} PS2Buttons;


extern PS2Buttons *PS2_PS2;


// Các prototype hàm
void delay_us(uint16_t us);
uint8_t PS2_SendByte(uint8_t cmd);
void PS2_Cmd(uint8_t *transmit, uint8_t *receive, uint8_t length);
void PS2_Poll(void);
void PS2_EnterConfig(void);
void PS2_AnalogMode(void);
void PS2_ExitConfig(void);
void PS2_Init(TIM_HandleTypeDef *timer, PS2Buttons *ps2);
void PS2_Update(void);

#endif /* INC_PS2_PS2_H_ */
