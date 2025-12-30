/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdbool.h>
#include <stdint.h>  
#include "PS2.h"
#include "TungLamMotorTx.h"
#include "TungLamControlUARTOmni3.h"
#include "TungLamControlUART.h"
#include "TUNGLAM_TXtoF4.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define SWERVE_MOTOR_COUNT 3
#define ANGLE_STATE_COUNT 7
#define MOTOR_PWM_COUNT 6


/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
TIM_HandleTypeDef htim1;
TIM_HandleTypeDef htim2;
TIM_HandleTypeDef htim3;
TIM_HandleTypeDef htim5;

UART_HandleTypeDef huart2;
UART_HandleTypeDef huart3;
DMA_HandleTypeDef hdma_usart2_tx;
DMA_HandleTypeDef hdma_usart3_tx;

osThreadId defaultTaskHandle;
osThreadId myTask02Handle;
osThreadId myTask03Handle;
/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_TIM3_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_USART3_UART_Init(void);
static void MX_TIM5_Init(void);
static void MX_TIM2_Init(void);
static void MX_TIM1_Init(void);
void readPS2(void const * argument);
void TX(void const * argument);
void StartTask03(void const * argument);

/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
// User modules: drive control, actuators, and input handling.
// UART swerve speed ramping parameters.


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


typedef struct {
    uint8_t TienUartSwerve[3]; 
	uint8_t LuiUartSwerve[3];
} UartMotorMotionControlSwerve;


MotorSpeedControlUartSwerve motorSpeedControlUartSwerve = {
    .MODEm = 0,
    .current = {0, 0, 0},
    .duty = 100,
    .step_max = 16,
    .step_min = 3,
    .hardLockValue = 0x02,
    .slowDownStep_max = 20,
    .slowDownStep_min = 2,
};

uint8_t CalcStepSwerve(uint8_t current, uint8_t duty, uint8_t maxStep, uint8_t minStep) {
    uint8_t diff = (current > duty) ? current - duty : duty - current;

    if (diff > 100) return maxStep;
    else if (diff > 50) return maxStep / 2;
    else if (diff > 10) return minStep;
    else return 1;
}

UartMotorMotionControlSwerve UartmotorMotionControlSwerve = {
    .TienUartSwerve = {0x01, 0x01, 0x01},
    .LuiUartSwerve  = {0x00, 0x00, 0x00}
};
void TangtocUartSwerve() {
    motorSpeedControlUartSwerve.MODEm = 1;

    for (int i = 0; i < SWERVE_MOTOR_COUNT; i++) {
        uint8_t cur = motorSpeedControlUartSwerve.current[i];
        uint8_t duty = motorSpeedControlUartSwerve.duty;
        uint8_t step = CalcStepSwerve(cur, duty, motorSpeedControlUartSwerve.step_max, motorSpeedControlUartSwerve.step_min);

        if (cur < duty) {
            cur += step;
            if (cur > duty) cur = duty;
        } else if (cur > duty) {
            cur -= step;
            if (cur < duty) cur = duty;
        }

        motorSpeedControlUartSwerve.current[i] = cur;
        motorTx.SPEED[i] = cur;
    }
}

void StopUartSwerve() {
    motorSpeedControlUartSwerve.MODEm = 0;

    for (int i = 0; i < SWERVE_MOTOR_COUNT; i++) {
        uint8_t cur = motorSpeedControlUartSwerve.current[i];
        uint8_t target = motorSpeedControlUartSwerve.hardLockValue;
        uint8_t step = CalcStepSwerve(cur, target, motorSpeedControlUartSwerve.slowDownStep_max, motorSpeedControlUartSwerve.slowDownStep_min);

        if (cur > target) {
            cur -= step;
            if (cur < target) cur = target;
        } else {
            cur = target;
        }

        motorSpeedControlUartSwerve.current[i] = cur;
        motorTx.SPEED[i] = cur;
    }
}
void LuiTx(){
    motorTx.DIR[0] = UartmotorMotionControlSwerve.TienUartSwerve[0];
    motorTx.DIR[1] = UartmotorMotionControlSwerve.TienUartSwerve[1];
    motorTx.DIR[2] = UartmotorMotionControlSwerve.LuiUartSwerve[2];
	
	TangtocUartSwerve();
}
void TienTx(){
    motorTx.DIR[0] = UartmotorMotionControlSwerve.LuiUartSwerve[0];
    motorTx.DIR[1] = UartmotorMotionControlSwerve.LuiUartSwerve[1];
    motorTx.DIR[2] = UartmotorMotionControlSwerve.TienUartSwerve[2];
	
	TangtocUartSwerve();
}
void TraiTx(){
	motorTx.DIR[0] = UartmotorMotionControlSwerve.LuiUartSwerve[0];
    motorTx.DIR[1] = UartmotorMotionControlSwerve.LuiUartSwerve[1];
    motorTx.DIR[2] = UartmotorMotionControlSwerve.TienUartSwerve[2];
		TangtocUartSwerve();
}
void PhaiTx(){
	motorTx.DIR[0] = UartmotorMotionControlSwerve.TienUartSwerve[0];
    motorTx.DIR[1] = UartmotorMotionControlSwerve.TienUartSwerve[1];
    motorTx.DIR[2] = UartmotorMotionControlSwerve.LuiUartSwerve[2];
		TangtocUartSwerve();
}
void N_PhaiTx(){
    motorTx.DIR[0] = UartmotorMotionControlSwerve.LuiUartSwerve[0];
    motorTx.DIR[1] = UartmotorMotionControlSwerve.TienUartSwerve[1];
    motorTx.DIR[2] = UartmotorMotionControlSwerve.TienUartSwerve[2];
	
	TangtocUartSwerve();
}
void N_TraiTx(){
    motorTx.DIR[0] = UartmotorMotionControlSwerve.TienUartSwerve[0];
    motorTx.DIR[1] = UartmotorMotionControlSwerve.LuiUartSwerve[1];
    motorTx.DIR[2] = UartmotorMotionControlSwerve.LuiUartSwerve[2];
	TangtocUartSwerve();
}


//------------------------------
// Robot drive mode selection.
typedef enum {
	OMNI, 
	SWERVE
} ROBOT;

ROBOT robot;

typedef struct {
    uint8_t CamBienQuang[1];
} CB;

CB ReadSensor = {
    .CamBienQuang = {0}
};

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
	(void)GPIO_Pin;
	
	ReadSensor.CamBienQuang[0] = !HAL_GPIO_ReadPin(GPIOD, GPIO_PIN_3);
	
}
//------------------------------- PWM LO QUAN  --------------------------------------------------------------
// PWM mapping for intake, lift, and shooter actuators.
typedef struct {
    volatile uint32_t *CCRx;       // Con tr? d?n thanh ghi CCRx (PWM)
	volatile uint32_t *ARRx;
} MotorPWM;

static const MotorPWM motors[MOTOR_PWM_COUNT] = {
    { .CCRx = &(TIM3->CCR4), .ARRx = &(TIM3->ARR) }, 			   // LO DUOI
    { .CCRx = &(TIM3->CCR3), .ARRx = &(TIM3->ARR) },			  // LO DUOI
    { .CCRx = &(TIM3->CCR2), .ARRx = &(TIM3->ARR) },	  		 // LO UP
    { .CCRx = &(TIM3->CCR1), .ARRx = &(TIM3->ARR) },			// LO SHOOT UP
    { .CCRx = &(TIM2->CCR1), .ARRx = &(TIM2->ARR) },		   // LO SHOOT DOWN 
	{ .CCRx = &(TIM1->CCR1), .ARRx = &(TIM1->ARR) },
};

void Motor_SetSpeed(uint8_t index, float speed_percent) {
    if (index >= 5) return;

    if (speed_percent > 100.0f) speed_percent = 100.0f;
    if (speed_percent < 0.0f) speed_percent = 0.0f;

    uint32_t arr = *(motors[index].ARRx);

    uint32_t pwm_value = (uint32_t)((speed_percent / 100.0f) * arr);

    *(motors[index].CCRx) = pwm_value;
}


void LoduoiIN(){
	Motor_SetSpeed(0, 50);
	Motor_SetSpeed(1, 0);
}

void LoduoiOUT(){
	Motor_SetSpeed(1, 50);
	Motor_SetSpeed(0, 0);
}

void STOPGetBall(){
	Motor_SetSpeed(0, 0);
	Motor_SetSpeed(1, 0);
}

void BallUP(){
	Motor_SetSpeed(2, 50);
}

void BallSTOP(){
	Motor_SetSpeed(2, 0);
}

float Tocdo1 = 12.5;
float Tocdo2 = 12.5;

void ShootBall(float UP, float down){
	Motor_SetSpeed(3, UP);
	Motor_SetSpeed(4, down);
	Motor_SetSpeed(5, down);
}

void NOShoot(){
	Motor_SetSpeed(3, 0);
	Motor_SetSpeed(4, 0);
	Motor_SetSpeed(5, 0);
}


//------------------------------- Góc SWERVE INIT --------------------------------------------------------------
// Swerve angle presets and addresses.

typedef struct {
    uint8_t address[3];
    int16_t angle[3];
	int16_t Xoay[3];
    int16_t TienLui[3];
    int16_t Ngang[3];
	int16_t CheoPhai[3];
	int16_t CheoTrai[3];
	uint8_t Mode;
} SwerveDrive;
  
SwerveDrive swerveAngle; 

void Swerve_Init() {
    swerveAngle.address[0] = 1;
    swerveAngle.address[1] = 2;
    swerveAngle.address[2] = 3;

    swerveAngle.Mode = 0;

    swerveAngle.TienLui[0]  = -30;
    swerveAngle.TienLui[1]  =  90;
    swerveAngle.TienLui[2]  =  30;

    swerveAngle.Ngang[0]    =  60;
    swerveAngle.Ngang[1]    =   0;
    swerveAngle.Ngang[2]    = -60;

    swerveAngle.CheoPhai[0] =  15;
    swerveAngle.CheoPhai[1] = -45;
    swerveAngle.CheoPhai[2] =  75;

    swerveAngle.CheoTrai[0] = -75;
    swerveAngle.CheoTrai[1] =  45;
    swerveAngle.CheoTrai[2] = -15;

    swerveAngle.Xoay[0] = 0;
    swerveAngle.Xoay[1] = 0;
    swerveAngle.Xoay[2] = 0;
}

typedef enum {
    STOP,
	XOAY,
    TIEN,
    LUI,
    NGANG,
    CHEOTRAI,
    CHEOPHAI
} StateAngle;

StateAngle stateAngle;

void AngleSwerve() {
    int16_t *anglePtr = NULL;

    switch (stateAngle) {
        case STOP:
			anglePtr = swerveAngle.angle;
            break;
		case XOAY:
            anglePtr = swerveAngle.Xoay;
            break;

        case TIEN:
			anglePtr = swerveAngle.TienLui;
            break;
        case LUI:
            anglePtr = swerveAngle.TienLui;
            break;

        case NGANG:
            anglePtr = swerveAngle.Ngang;
            break;

        case CHEOTRAI:
            anglePtr = swerveAngle.CheoTrai;
            break;

        case CHEOPHAI:
            anglePtr = swerveAngle.CheoPhai;
            break;

        default:
            return;  
    }
	if (swerveAngle.Mode == 0){
		for (int i = 0; i < SWERVE_MOTOR_COUNT; i++) {
			TUNGLAM_TXtoF4(&huart3, anglePtr[i], swerveAngle.address[i]);
		}
	}
}

void SetGoc(){
	  TUNGLAM_TXtoF4(&huart3, 00, 0x1f);
	  TUNGLAM_TXtoF4(&huart3, 00, 0x2f);
	  TUNGLAM_TXtoF4(&huart3, 00, 0x3f);
}


//------------------------------- Góc SWERVE CHANGE --------------------------------------------------------------
// Incremental angle transitions for state changes.

typedef struct {
    int16_t initialAngle[3];  // Luu góc ban d?u cho t?ng bánh
    bool enabled;             // C? ch? c?p nh?t initialAngle m?t l?n duy nh?t khi vào state m?i
    int16_t limit;            // Gi?i h?n l?ch t?i da ±limit
} AngleStateControl;

AngleStateControl angleControl[ANGLE_STATE_COUNT];  // STOP, XOAY, TIEN, LUI, NGANG, CHEOTRAI, CHEOPHAI

uint32_t lastTick = 0;
uint32_t updateInterval = 50;
int16_t angleIncrement = 3;


int16_t* GetCurrentAnglePointer(uint8_t state) {
    switch (state) {
        case STOP:     return swerveAngle.angle;
        case XOAY:     return swerveAngle.Xoay;
        case TIEN:
        case LUI:      return swerveAngle.TienLui;
        case NGANG:    return swerveAngle.Ngang;
        case CHEOTRAI: return swerveAngle.CheoTrai;
        case CHEOPHAI: return swerveAngle.CheoPhai;
        default:       return NULL;
    }
}

void InitAngleControl() {
    for (int i = 0; i < ANGLE_STATE_COUNT; i++) {
        angleControl[i].enabled = true;
        angleControl[i].limit = 90;
    }
}

void UpdateAngleWithTime() {
    uint32_t currentTick = HAL_GetTick();
    if ((currentTick - lastTick) < updateInterval) return;
    lastTick = currentTick;

    int16_t* anglePtr = GetCurrentAnglePointer(stateAngle);
    if (anglePtr == NULL) return;

    if (angleControl[stateAngle].enabled) {
        for (int i = 0; i < SWERVE_MOTOR_COUNT; i++) {
            angleControl[stateAngle].initialAngle[i] = anglePtr[i];
        }
        angleControl[stateAngle].enabled = false;
    }

    for (int i = 0; i < SWERVE_MOTOR_COUNT; i++) {
        int16_t delta = angleControl[stateAngle].initialAngle[i] - anglePtr[i];

        if (delta < angleControl[stateAngle].limit) {
            anglePtr[i] -= angleIncrement;
            if ((angleControl[stateAngle].initialAngle[i] - anglePtr[i]) > angleControl[stateAngle].limit) {
                anglePtr[i] = angleControl[stateAngle].initialAngle[i] - angleControl[stateAngle].limit;
            }
        }

        TUNGLAM_TXtoF4(&huart3, anglePtr[i], swerveAngle.address[i]);
    }

    for (int i = 0; i < ANGLE_STATE_COUNT; i++) {
        if (i != stateAngle) angleControl[i].enabled = true;
    }
}

void UpdateAngleWithTimeDown() {
    uint32_t currentTick = HAL_GetTick();
    if ((currentTick - lastTick) < updateInterval) return;
    lastTick = currentTick;

    int16_t* anglePtr = GetCurrentAnglePointer(stateAngle);
    if (anglePtr == NULL) return;

    if (angleControl[stateAngle].enabled) {
        for (int i = 0; i < SWERVE_MOTOR_COUNT; i++) {
            angleControl[stateAngle].initialAngle[i] = anglePtr[i];
        }
        angleControl[stateAngle].enabled = false;
    }

    for (int i = 0; i < SWERVE_MOTOR_COUNT; i++) {
        int16_t delta = anglePtr[i] - angleControl[stateAngle].initialAngle[i];

        if (delta < angleControl[stateAngle].limit) {
            anglePtr[i] += angleIncrement;
            if ((anglePtr[i] - angleControl[stateAngle].initialAngle[i]) > angleControl[stateAngle].limit) {
                anglePtr[i] = angleControl[stateAngle].initialAngle[i] + angleControl[stateAngle].limit;
            }
        }

        TUNGLAM_TXtoF4(&huart3, anglePtr[i], swerveAngle.address[i]);
    }

    for (int i = 0; i < ANGLE_STATE_COUNT; i++) {
        if (i != stateAngle) angleControl[i].enabled = true;
    }
}


/*------------------- SETUP CONTROL HAND PS2 -------------------------------*/
// PS2 input state and mapping helpers.
PS2Buttons PS2;
int LX2, LY2, RX2, RY2;

bool L1 = 1;
bool L2 = 1;
bool SELECT = 0;
bool SQUARE = 0;
bool CROSS = 1;
bool TAMGIAC = 1;

typedef struct {
    uint8_t JOYTRAI[5];
	uint8_t JOYPHAI[5];
} JOYSTICK_STATE;

JOYSTICK_STATE StateJoys = {
    .JOYTRAI = {0},
    .JOYPHAI = {0}
};


// Map analog sticks to discrete direction states.
void Joystick(){
	LX2 = PS2.LX -128;
	LY2 = PS2.LY -127;
	RX2 = PS2.RX -128;
	RY2 = PS2.RY -127;
	
	if (LX2 <= 10 && LY2 <= 10 && RX2 <= 10 && RY2 <= 10 && LX2 >= -10 && LY2 >= -10 && RX2 >= -10 && RY2 >= -10 ) { 
				for (int i =0; i <4; i++){
					StateJoys.JOYPHAI[i] = 0;
					StateJoys.JOYTRAI[i] = 0;
					}
			swerveAngle.Mode = 0;
			StopUart();
			stateAngle = STOP;
		}
	if (LX2 >= -10 && LX2 <= 10 && LY2 > -10 && LY2 < 10) {  
			StateJoys.JOYTRAI[0] = 0;
			StateJoys.JOYTRAI[1] = 0;
			StateJoys.JOYTRAI[2] = 0;
			StateJoys.JOYTRAI[3] = 0;
			StateJoys.JOYTRAI[4] = 1;
		}
		
		
	if (RX2 >= -10 && RX2 <= 10 && RY2 > -10 && RY2 < 10) {  
			StateJoys.JOYPHAI[0] = 0;
			StateJoys.JOYPHAI[1] = 0;
			StateJoys.JOYPHAI[2] = 0;
			StateJoys.JOYPHAI[3] = 0;
			StateJoys.JOYPHAI[4] = 1;
		}
	
	if (RX2 >=  120 && RY2 > -10 && RY2 < 10) {  
			StateJoys.JOYPHAI[0] = 0;
			StateJoys.JOYPHAI[1] = 1;
			StateJoys.JOYPHAI[2] = 0;
			StateJoys.JOYPHAI[3] = 0;
			StateJoys.JOYPHAI[4] = 0;
		}
	
		
	if (RX2 <= -120 && RY2 > -10 && RY2 < 10) { 
			
			StateJoys.JOYPHAI[0] = 0;
			StateJoys.JOYPHAI[1] = 0;
			StateJoys.JOYPHAI[2] = 0;
			StateJoys.JOYPHAI[3] = 1;
			StateJoys.JOYPHAI[4] = 0;
	
		}
	if (RX2 > -10 && RX2 < 10 && RY2 <= -120) { 
	
			StateJoys.JOYPHAI[0] = 0;
			StateJoys.JOYPHAI[1] = 0;
			StateJoys.JOYPHAI[2] = 1;
			StateJoys.JOYPHAI[3] = 0;
			StateJoys.JOYPHAI[4] = 0;
		}
	if (RX2 > -10 && RX2 < 10 && RY2 >=  120) { 
			
			StateJoys.JOYPHAI[0] = 1;
			StateJoys.JOYPHAI[1] = 0;
			StateJoys.JOYPHAI[2] = 0;
			StateJoys.JOYPHAI[3] = 0;  
			StateJoys.JOYPHAI[4] = 0;
		}
	if (LX2 > -10 && LX2 < 10 && LY2 <= -120) { 
	
			StateJoys.JOYTRAI[0] = 0;
			StateJoys.JOYTRAI[1] = 0;
			StateJoys.JOYTRAI[2] = 1;
			StateJoys.JOYTRAI[3] = 0;
			StateJoys.JOYTRAI[4] = 0;
		
		}
	if (LX2 > -10 && LX2 < 10 && LY2 >=  120) { 
			
			StateJoys.JOYTRAI[0] = 1;
			StateJoys.JOYTRAI[1] = 0;
			StateJoys.JOYTRAI[2] = 0;
			StateJoys.JOYTRAI[3] = 0;
			StateJoys.JOYTRAI[4] = 0;
	
		}
	if (LX2 >=  120 && LY2 > -10 && LY2 < 10) { 
			
			StateJoys.JOYTRAI[0] = 0;
			StateJoys.JOYTRAI[1] = 1;
			StateJoys.JOYTRAI[2] = 0;
			StateJoys.JOYTRAI[3] = 0;
			StateJoys.JOYTRAI[4] = 0;
	
		}
	if (LX2 <= -120 && LY2 > -10 && LY2 < 10) { 
			
			StateJoys.JOYTRAI[0] = 0;
			StateJoys.JOYTRAI[1] = 0;
			StateJoys.JOYTRAI[2] = 0;
			StateJoys.JOYTRAI[3] = 1;
			StateJoys.JOYTRAI[4] = 0;
	
		} 
	osDelay(10);
}


// Handle button toggles and actuator control.
void Buttun(){
	if (PS2.START_PRESS) {
			swerveAngle.Mode =! swerveAngle.Mode;
			SetGoc();
		}

			/// ---------- GET BALL ----------------------------------------------------------------------
		if (PS2.L2_PRESS){
			L2 =!  L2;
				
		}
		
		if(ReadSensor.CamBienQuang[0] == 1 &&  L1 == 0 ) { L2 = 0;}
		
		if (L2 == 1) 	 {	TAMGIAC = 0; LoduoiIN();}
		
		if (TAMGIAC == 1){	L2 = 0; 	 LoduoiOUT();}
			
		if (L2 == 0 && TAMGIAC == 0) { STOPGetBall();}

		/// ----------- UP DOWN BALL --------------------------------------------------------------------
		if (PS2.L1_PRESS){
			L1 =!  L1;
			if (L1){ BallUP(); L2 = 1;}
			else   { BallSTOP();}	
		}
		if (PS2.TRIANGLE_PRESS){
			TAMGIAC =!  TAMGIAC;
			
		}
		/// ----------- SHOOT BALL --------------------------------------------------------------------
		if (PS2.CROSS_PRESS){
			CROSS =!  CROSS;
				
		}
		if (CROSS){ ShootBall(Tocdo1, Tocdo2);}
			else   { NOShoot();}
			
		/// ----------- UP DOWN SPEED SHOOT BALL --------------------------------------------------------------------
		if (PS2.UP_PRESS){
			if (PS2.R1) Tocdo1 += 0.5f; 
			if (PS2.R2) Tocdo2 += 0.5f;
			if (Tocdo1 > 100.0f) Tocdo1 = 100.0f;
			if (Tocdo2 > 100.0f) Tocdo2 = 100.0f;
		}
		if (PS2.DOWN_PRESS){
			if (PS2.R1) Tocdo1 -= 0.5f; 
			if (PS2.R2) Tocdo2 -= 0.5f;
			if (Tocdo1 < 0.0f) Tocdo1 = 0.0f;
			if (Tocdo2 < 0.0f) Tocdo2 = 0.0f;
		}

//////////////////////// CONTROL SPEED ROBOT /////////////////////////////////////////////////////
		/// ---------- Khóa bánh xe ----------------------------------------------------------------------
		if (PS2.SELECT_PRESS){
			SELECT =!  SELECT;
			if (SELECT) { motorSpeedControlUartSwerve.hardLockValue = 0x00;}
			else 		{ motorSpeedControlUartSwerve.hardLockValue = 0x02;}	
		}
		/// ----------- UP DOWN SPEED --------------------------------------------------------------------
		if (PS2.SQUARE_PRESS){
			SQUARE =!  SQUARE;
			if (SQUARE){ motorSpeedControlUartSwerve.duty = 0x18;}
			else 	   { motorSpeedControlUartSwerve.duty = 0x30;}	
		}
		
}


bool TangGiam =0; // khóa tang giam goc huong di chuyen


// High-level motion state machine.
void Dichuyen(){
// Just JoyLeft
	if (  StateJoys.JOYPHAI[4] == 1 ){
			TangGiam = 0;
			Swerve_Init();
			if ( swerveAngle.Mode == 1) {
				Swerve_Init();
				swerveAngle.Mode = 0;
			}
			
		
		if ( StateJoys.JOYTRAI[0] == 1 ){
			if ( robot == SWERVE ) TienTx();
			if ( robot == OMNI ) OmniControl(0.0, -100.0, 0.0);
			
			stateAngle = TIEN;
			}
		
		if ( StateJoys.JOYTRAI[2] == 1 ){
			if ( robot == SWERVE ) LuiTx();
			if ( robot == OMNI ) OmniControl(0.0, 100.0, 0.0);
			stateAngle = LUI;
			}
		
		if ( StateJoys.JOYTRAI[1] == 1 ){
			if ( robot == SWERVE ) N_PhaiTx();
			if ( robot == OMNI ) OmniControl(-300.0, -10.0, 0.0);
			stateAngle = NGANG;
			}
		
		if ( StateJoys.JOYTRAI[3] == 1 ){
			if ( robot == SWERVE ) N_TraiTx();
			if ( robot == OMNI ) OmniControl(300.0, 10.0, 0.0);
			stateAngle = NGANG;
			}
	}
	
	if (  StateJoys.JOYTRAI[4] == 1 ){
			TangGiam = 0;
			Swerve_Init();
			if ( swerveAngle.Mode == 1) {
				Swerve_Init();
				swerveAngle.Mode = 0;
			}
			
		
		if ( StateJoys.JOYPHAI[0] == 1 ){
			if ( robot == SWERVE )TienTx();
			if ( robot == OMNI ) OmniControl(0.0, -100.0, 0.0);
			stateAngle = TIEN;
			}
		
		if ( StateJoys.JOYPHAI[2] == 1 ){
			if ( robot == SWERVE ) LuiTx();
			if ( robot == OMNI ) OmniControl(0.0, 100.0, 0.0);
			stateAngle = LUI;
			}
		
		if ( StateJoys.JOYPHAI[1] == 1 ){
			if ( robot == SWERVE ) PhaiTx();
			if ( robot == OMNI ) OmniControl(0.0, 0.0, 100.0);
			stateAngle = XOAY;
			}
		
		if ( StateJoys.JOYPHAI[3] == 1 ){
			if ( robot == SWERVE )TraiTx();
			if ( robot == OMNI ) OmniControl(0.0, 0.0, -100.0);
			stateAngle = XOAY;
			}
	}
	
// cua tien	
	else if ( StateJoys.JOYPHAI[1] == 1  && StateJoys.JOYTRAI[0] == 1 ){
			
			swerveAngle.Mode = 1;
			if ( robot == SWERVE ) TienTx();
			if ( robot == OMNI ) OmniControl(0.0, 100.0, -100.0);
			if ( TangGiam == 0) {
				stateAngle = TIEN;
				TangGiam = 1;
			}
			
			UpdateAngleWithTime();
			
		}
	
	else if ( StateJoys.JOYPHAI[3] == 1  && StateJoys.JOYTRAI[0] == 1 ){
			if ( robot == SWERVE ) TienTx();
			if ( robot == OMNI ) OmniControl(0.0, 100.0, 100.0);
			swerveAngle.Mode = 1;
			if ( TangGiam == 0) {
				stateAngle = TIEN;
				TangGiam = 1;
			}
			UpdateAngleWithTimeDown();
		}
// cua lui	
	else if ( StateJoys.JOYPHAI[3] == 1  && StateJoys.JOYTRAI[2] == 1 ){
			//LuiTx();
			OmniControl(0.0, -100.0, -100.0);
			swerveAngle.Mode = 1;
			if ( TangGiam == 0) {
				stateAngle = LUI;
				TangGiam = 1;
			}
			UpdateAngleWithTime();
		}
	
	else if ( StateJoys.JOYPHAI[1] == 1  && StateJoys.JOYTRAI[2] == 1 ){
			if ( robot == SWERVE ) LuiTx();
			if ( robot == OMNI ) OmniControl(0.0, -100.0, 100.0);
			swerveAngle.Mode = 1;
			if ( TangGiam == 0) {
				stateAngle = LUI;
				TangGiam = 1;
			}
			UpdateAngleWithTimeDown();
		}
	
// cua ngang trai	
	else if ( StateJoys.JOYPHAI[0] == 1  && StateJoys.JOYTRAI[3] == 1 ){
			if ( robot == SWERVE ) N_TraiTx();
			if ( robot == OMNI ) OmniControl(80.0, 0.0, -300.0);
			swerveAngle.Mode = 1;
			if ( TangGiam == 0) {
				stateAngle = NGANG;
				TangGiam = 1;
			}
			UpdateAngleWithTime();
		}
	
	else if ( StateJoys.JOYPHAI[2] == 1  && StateJoys.JOYTRAI[3] == 1 ){
			if ( robot == SWERVE ) N_TraiTx();
			if ( robot ==  OMNI ) OmniControl(80.0, 0.0, 300.0);
			swerveAngle.Mode = 1;
			if ( TangGiam == 0) {
				stateAngle = NGANG;
				TangGiam = 1;
			}
			UpdateAngleWithTimeDown();
		}	

// cua ngang phai	
	else if ( StateJoys.JOYPHAI[2] == 1  && StateJoys.JOYTRAI[1] == 1 ){
			if ( robot == SWERVE ) N_PhaiTx();
			if ( robot == OMNI )OmniControl(-80.0, 0.0, -300.0);
			swerveAngle.Mode = 1;
		
			if ( TangGiam == 0) {
				stateAngle = NGANG;
				TangGiam = 1;
			}
			UpdateAngleWithTime();
		}
	
	else if ( StateJoys.JOYPHAI[0] == 1  && StateJoys.JOYTRAI[1] == 1 ){
			if ( robot == SWERVE ) N_PhaiTx();
			if ( robot == OMNI ) OmniControl(-80.0, 0.0, 300.0);
			swerveAngle.Mode = 1;
			if ( TangGiam == 0) {
				stateAngle = NGANG;
				TangGiam = 1;
			}
			UpdateAngleWithTimeDown();
		}	

}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_TIM3_Init();
  MX_USART2_UART_Init();
  MX_USART3_UART_Init();
  MX_TIM5_Init();
  MX_TIM2_Init();
  MX_TIM1_Init();
  /* USER CODE BEGIN 2 */
// User initialization sequence for control modules.
//-------------------- PS2 --------------------------------------------------------------
	PS2_Init(&htim5, &PS2);
	
//-------------------- UART SEND PID SPEED ----------------------------------------------
	MotorTx_Init();
	Prepare_Data(&huart2);
	
//-------------------- MODE ROBOT -------------------------------------------------------	
	robot = SWERVE;
	
//-------------------- UART SEND PID SWERVE	---------------------------------------------
	Swerve_Init();
	SetGoc();
	InitAngleControl();
	
//--------------------- TIMER SUPPORT  --------------------------------------------------	
	TIM3->CCER |= TIM_CCER_CC1E;  // Kênh 1
	TIM3->CCER |= TIM_CCER_CC2E;  // Kênh 2
	TIM3->CCER |= TIM_CCER_CC3E;  // Kênh 3
	TIM3->CCER |= TIM_CCER_CC4E;  // Kênh 4
	
	TIM3->CR1 |= TIM_CR1_CEN;
	
	TIM3->CCR1 = 0;
	TIM3->CCR2 = 0;
	TIM3->CCR3 = 0;
	TIM3->CCR4 = 0;
	
	HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
	HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
	
	TIM1->CCR1 = 0;
	TIM2->CCR1 = 0;
//-------------------- OFF LÔ ------------------------------------------------------------
	STOPGetBall();
	BallSTOP();
	NOShoot();
	
  /* USER CODE END 2 */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* definition and creation of defaultTask */
  osThreadDef(defaultTask, readPS2, osPriorityHigh, 0, 1024);
  defaultTaskHandle = osThreadCreate(osThread(defaultTask), NULL);

  /* definition and creation of myTask02 */
  osThreadDef(myTask02, TX, osPriorityNormal, 0, 128);
  myTask02Handle = osThreadCreate(osThread(myTask02), NULL);

  /* definition and creation of myTask03 */
  osThreadDef(myTask03, StartTask03, osPriorityNormal, 0, 512);
  myTask03Handle = osThreadCreate(osThread(myTask03), NULL);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 168;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief TIM1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM1_Init(void)
{

  /* USER CODE BEGIN TIM1_Init 0 */

  /* USER CODE END TIM1_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};
  TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

  /* USER CODE BEGIN TIM1_Init 1 */

  /* USER CODE END TIM1_Init 1 */
  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 167;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 999;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
  sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
  sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
  sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
  sBreakDeadTimeConfig.DeadTime = 0;
  sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
  sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
  sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;
  if (HAL_TIMEx_ConfigBreakDeadTime(&htim1, &sBreakDeadTimeConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM1_Init 2 */

  /* USER CODE END TIM1_Init 2 */
  HAL_TIM_MspPostInit(&htim1);

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 83;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 999;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */
  HAL_TIM_MspPostInit(&htim2);

}

/**
  * @brief TIM3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 167;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 999;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_3) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_4) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */
  HAL_TIM_MspPostInit(&htim3);

}

/**
  * @brief TIM5 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM5_Init(void)
{

  /* USER CODE BEGIN TIM5_Init 0 */

  /* USER CODE END TIM5_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM5_Init 1 */

  /* USER CODE END TIM5_Init 1 */
  htim5.Instance = TIM5;
  htim5.Init.Prescaler = 83;
  htim5.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim5.Init.Period = 999;
  htim5.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim5.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim5) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim5, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim5, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM5_Init 2 */

  /* USER CODE END TIM5_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief USART3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART3_UART_Init(void)
{

  /* USER CODE BEGIN USART3_Init 0 */

  /* USER CODE END USART3_Init 0 */

  /* USER CODE BEGIN USART3_Init 1 */

  /* USER CODE END USART3_Init 1 */
  huart3.Instance = USART3;
  huart3.Init.BaudRate = 115200;
  huart3.Init.WordLength = UART_WORDLENGTH_8B;
  huart3.Init.StopBits = UART_STOPBITS_1;
  huart3.Init.Parity = UART_PARITY_NONE;
  huart3.Init.Mode = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART3_Init 2 */

  /* USER CODE END USART3_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Stream3_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Stream3_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA1_Stream3_IRQn);
  /* DMA1_Stream6_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Stream6_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA1_Stream6_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
/* USER CODE BEGIN MX_GPIO_Init_1 */
/* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, MOSI_Pin|SS_Pin|SCK_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : MISO_Pin */
  GPIO_InitStruct.Pin = MISO_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(MISO_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : MOSI_Pin SS_Pin SCK_Pin */
  GPIO_InitStruct.Pin = MOSI_Pin|SS_Pin|SCK_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PD3 */
  GPIO_InitStruct.Pin = GPIO_PIN_3;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

/* USER CODE BEGIN MX_GPIO_Init_2 */
/* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/* USER CODE BEGIN Header_readPS2 */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_readPS2 */
void readPS2(void const * argument)
{
  /* USER CODE BEGIN 5 */
  /* Infinite loop */
  for(;;)
  {
    // Task: poll controller and update control state.
//--------------------- UPDATE PS2 ---------------------------------------------------------
		PS2_Update();
	  
//--------------------- CONTROL HANDLE -----------------------------------------------------
		Joystick();
		Buttun();
	  
    osDelay(1);
  }
  /* USER CODE END 5 */
}

/* USER CODE BEGIN Header_TX */
/**
* @brief Function implementing the myTask02 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_TX */
void TX(void const * argument)
{
  /* USER CODE BEGIN TX */
  /* Infinite loop */
  for(;;)
  {
	// Task: send motor speed frames over UART.
	ReadSensor.CamBienQuang[0] = !HAL_GPIO_ReadPin(GPIOD, GPIO_PIN_3);
//--------------------- SEND UART PID SPEED ------------------------------------------------------	
	Prepare_Data(&huart2);  
    osDelay(10);
  }
  /* USER CODE END TX */
}

/* USER CODE BEGIN Header_StartTask03 */
/**
* @brief Function implementing the myTask03 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask03 */
void StartTask03(void const * argument)
{
  /* USER CODE BEGIN StartTask03 */
  /* Infinite loop */
  for(;;)
  {
	// Task: update motion state and swerve angles.
	ReadSensor.CamBienQuang[0] = !HAL_GPIO_ReadPin(GPIOD, GPIO_PIN_3);
// update uart swerve
	Dichuyen();   
	AngleSwerve();
    osDelay(10);
  }
  /* USER CODE END StartTask03 */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
