#include "PS2.h"

static PS2Buttons *PS2_PS2 = NULL;
static TIM_HandleTypeDef *PS2_TIMER = NULL;

typedef struct {
    uint16_t current;
    uint16_t previous;
} PS2ButtonState;

static PS2ButtonState PS2_ButtonsState = {0, 0};

void delay_us(uint16_t us)
{
    __HAL_TIM_SET_COUNTER(PS2_TIMER, 0);
    while (__HAL_TIM_GET_COUNTER(PS2_TIMER) < us)
        ;
}

uint8_t PS2_SendByte(uint8_t cmd)
{
    uint8_t data = 0x00;
    uint16_t mask;
    for (mask = 0x01; mask < 0x0100; mask <<= 1)
    {
        if (cmd & mask)
            HAL_GPIO_WritePin(MOSI_GPIO_Port, MOSI_Pin, GPIO_PIN_SET);
        else
            HAL_GPIO_WritePin(MOSI_GPIO_Port, MOSI_Pin, GPIO_PIN_RESET);
        
        HAL_GPIO_WritePin(SCK_GPIO_Port, SCK_Pin, GPIO_PIN_SET);
        delay_us(8);
        HAL_GPIO_WritePin(SCK_GPIO_Port, SCK_Pin, GPIO_PIN_RESET);
        delay_us(8);
        
        HAL_GPIO_WritePin(SCK_GPIO_Port, SCK_Pin, GPIO_PIN_SET);
        if (HAL_GPIO_ReadPin(MISO_GPIO_Port, MISO_Pin))
            data |= mask;
    }
    delay_us(8);
    return data;
}

void PS2_Cmd(uint8_t *transmit, uint8_t *receive, uint8_t length)
{
    HAL_GPIO_WritePin(SS_GPIO_Port, SS_Pin, GPIO_PIN_RESET);
    delay_us(8);
    
    for (uint8_t i = 0; i < length; i++)
    {
        receive[i] = PS2_SendByte(transmit[i]);
    }
    
    HAL_GPIO_WritePin(SS_GPIO_Port, SS_Pin, GPIO_PIN_SET);
    delay_us(8);
}

void PS2_Poll(void)
{
    uint8_t transmit[5] = { 0x01, 0x42 };
    uint8_t receive[5]  = { 0 };
    PS2_Cmd(transmit, receive, 5);
}

void PS2_EnterConfig(void)
{
    uint8_t transmit[5] = { 0x01, 0x43, 0x00, 0x01 };
    uint8_t receive[5]  = { 0 };
    PS2_Cmd(transmit, receive, 5);
}

void PS2_AnalogMode(void)
{
    uint8_t transmit[9] = { 0x01, 0x44, 0x00, 0x01, 0x03 };
    uint8_t receive[9]  = { 0 };
    PS2_Cmd(transmit, receive, 9);
}

void PS2_ExitConfig(void)
{
    uint8_t transmit[9] = { 0x01, 0x43, 0x00, 0x00, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A };
    uint8_t receive[9]  = { 0 };
    PS2_Cmd(transmit, receive, 9);
}

void PS2_Init(TIM_HandleTypeDef *timer, PS2Buttons *ps2)
{
    PS2_TIMER = timer;
    PS2_PS2 = ps2;
    
    HAL_TIM_Base_Start(PS2_TIMER);
    
    // Thi?t l?p controller: Poll -> Vào config -> Ch? d? analog -> Poll -> Thoát config
    PS2_Poll();
    PS2_EnterConfig();
    PS2_AnalogMode();
    PS2_Poll();
    PS2_ExitConfig();
}

void PS2_Update(void)
{
    uint8_t transmit[9] = { 0x01, 0x42 };
    uint8_t receive[9]  = { 0 };
    PS2_Cmd(transmit, receive, 9);
    
    if (receive[1] != 0x41 && receive[1] != 0x73)
        return;
    
    PS2_ButtonsState.previous = PS2_ButtonsState.current;
    PS2_ButtonsState.current = receive[3] | (receive[4] << 8);
    
    // Macro c?p nh?t tr?ng thái nút v?i d?u ngo?c du?c làm rõ:
    #define UPDATE_BUTTON(BTN, BIT) \
        PS2_PS2->BTN = !((PS2_ButtonsState.current >> BIT) & 0x01); \
        PS2_PS2->BTN##_PRESS = ((!((PS2_ButtonsState.previous >> BIT) & 0x01)) && (((PS2_ButtonsState.current >> BIT) & 0x01))); \
        PS2_PS2->BTN##_RELEASE = ((((PS2_ButtonsState.previous >> BIT) & 0x01)) && (!((PS2_ButtonsState.current >> BIT) & 0x01)))
    
    UPDATE_BUTTON(SELECT,    0);
    UPDATE_BUTTON(L3,        1);
    UPDATE_BUTTON(R3,        2);
    UPDATE_BUTTON(START,     3);
    UPDATE_BUTTON(UP,        4);
    UPDATE_BUTTON(RIGHT,     5);
    UPDATE_BUTTON(DOWN,      6);
    UPDATE_BUTTON(LEFT,      7);
    UPDATE_BUTTON(L2,        8);
    UPDATE_BUTTON(R2,        9);
    UPDATE_BUTTON(L1,       10);
    UPDATE_BUTTON(R1,       11);
    UPDATE_BUTTON(TRIANGLE, 12);
    UPDATE_BUTTON(CIRCLE,   13);
    UPDATE_BUTTON(CROSS,    14);
    UPDATE_BUTTON(SQUARE,   15);
    
    #undef UPDATE_BUTTON
    
    if (receive[1] == 0x73)
    {
        PS2_PS2->RX = receive[5];
        PS2_PS2->RY = receive[6];
        PS2_PS2->LX = receive[7];
        PS2_PS2->LY = receive[8];
    }
}
