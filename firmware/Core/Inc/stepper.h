#ifndef STEPPER_H
#define STEPPER_H

#include "main.h"
#include <stdint.h>

/* =======================
 *  PINS X (ULN2003 IN1..IN4)
 *  X axis: PD3, PE2, PE4, PE5
 * ======================= */
#define X_IN1_GPIO_Port GPIOD
#define X_IN1_Pin       GPIO_PIN_3

#define X_IN2_GPIO_Port GPIOE
#define X_IN2_Pin       GPIO_PIN_2

#define X_IN3_GPIO_Port GPIOE
#define X_IN3_Pin       GPIO_PIN_4

#define X_IN4_GPIO_Port GPIOE
#define X_IN4_Pin       GPIO_PIN_5


/* =======================
 *  PINS Y (ULN2003 IN1..IN4)
 *  Y axis: PD7, PD6, PD5, PD4
 * ======================= */
#define Y_IN1_GPIO_Port GPIOD
#define Y_IN1_Pin       GPIO_PIN_7

#define Y_IN2_GPIO_Port GPIOD
#define Y_IN2_Pin       GPIO_PIN_6

#define Y_IN3_GPIO_Port GPIOD
#define Y_IN3_Pin       GPIO_PIN_5

#define Y_IN4_GPIO_Port GPIOD
#define Y_IN4_Pin       GPIO_PIN_4


/* =======================
 *  PINS Z (ULN2003 IN1..IN4)
 *  Z axis: PE6, PE3, PF8, PF7
 * ======================= */
#define Z_IN1_GPIO_Port GPIOE
#define Z_IN1_Pin       GPIO_PIN_6

#define Z_IN2_GPIO_Port GPIOE
#define Z_IN2_Pin       GPIO_PIN_3

#define Z_IN3_GPIO_Port GPIOF
#define Z_IN3_Pin       GPIO_PIN_8

#define Z_IN4_GPIO_Port GPIOF
#define Z_IN4_Pin       GPIO_PIN_7


/* =======================
 *  Mechanics / calibration
 * ======================= */
#define MIN_POS_MM       0.0f

#define MAX_POS_X_MM     110.0f
#define MAX_POS_Y_MM     100.0f
#define MAX_POS_Z_MM     20.0f

#define STEPS_PER_MM_X   89.83f
#define STEPS_PER_MM_Y   89.83f
#define STEPS_PER_MM_Z   89.83f

#define Z_CLICK_MM       8.0f


/* =======================
 *  State variables
 * ======================= */
extern float x_pos_mm;
extern float y_pos_mm;
extern float z_pos_mm;

/* Reserved for learned travel limits (not used yet) */
extern float   x_max_mm;
extern uint8_t x_max_set;

extern float   y_max_mm;
extern uint8_t y_max_set;

extern float   z_max_mm;
extern uint8_t z_max_set;


/* =======================
 *  API
 * ======================= */
void X_MoveMM(float mm);
void Y_MoveMM(float mm);
void Z_MoveMM(float mm);
void Z_ClickMulti(uint8_t count);
void Z_Click(void);
void XY_MoveMM(float x_mm, float y_mm);
void UART_Send(const char *s);

#endif
