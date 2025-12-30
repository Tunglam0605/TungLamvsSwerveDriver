// TungLamMotorTx: build and transmit 3-motor speed/dir frames over UART DMA.
#include "TungLamMotorTx.h"

MotorTx motorTx;
uint8_t DataTX[3][3];

void MotorTx_Init(void) {
    for (int i = 0; i < 3; i++) {
        motorTx.SPEED[i] = 0;
        motorTx.DIR[i] = 0;
    }
}

void Prepare_Data(UART_HandleTypeDef *huart) {
    TxSendPID motors[3] = {
        {1, motorTx.SPEED[0], motorTx.DIR[0]},
        {2, motorTx.SPEED[1], motorTx.DIR[1]},
        {3, motorTx.SPEED[2], motorTx.DIR[2]},
    };

    for (int i = 0; i < 3; i++) {
        DataTX[i][0] = (motors[i].direction << 7) | (motors[i].address & 0x7F);
        DataTX[i][1] = motors[i].speed;
        DataTX[i][2] = 0xFF;
    }

    HAL_UART_Transmit_DMA(huart, (uint8_t*)DataTX, sizeof(DataTX));
}
