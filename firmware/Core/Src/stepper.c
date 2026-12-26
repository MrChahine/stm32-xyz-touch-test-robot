#include "stepper.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>   // abs()

#include "stm32h7xx_nucleo.h"

#define STEP_DELAY_TICKS_XY   5000   // busy-wait ticks per half-step, tuned for X and Y
#define STEP_DELAY_TICKS_Z    5000   // busy-wait ticks per half-step for Z (tap)

#define Z_CLICK_PRESS_MS      50   // time in contact for each tap
#define Z_CLICK_INTERVAL_MS   10   // time between taps



/* =======================
 *   Global state (3 axes)
 * ======================= */

// Logical position in mm (updated after each move)
float   y_pos_mm  = 0.0f;
float   y_max_mm  = 0.0f;
uint8_t y_max_set = 0;

float   x_pos_mm  = 0.0f;
float   x_max_mm  = 0.0f;
uint8_t x_max_set = 0;

float   z_pos_mm  = 0.0f;
float   z_max_mm  = 0.0f;
uint8_t z_max_set = 0;

// Current index in the half-step sequence
static int8_t y_step_idx = 0;
static int8_t x_step_idx = 0;
static int8_t z_step_idx = 0;

/* 8-step half-step sequence for 28BYJ-48 */
static const uint8_t step_seq[8][4] = {
    {1,0,0,0},
    {1,1,0,0},
    {0,1,0,0},
    {0,1,1,0},
    {0,0,1,0},
    {0,0,1,1},
    {0,0,0,1},
    {1,0,0,1}
};

void UART_Send(const char *s)
{
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)s, strlen(s), HAL_MAX_DELAY);
}

/* Busy-wait that sets the step rate. Higher = slower.
 * Too low and the motors lose steps.
 */
static inline void short_delay(uint32_t ticks)
{
    for (volatile uint32_t k = 0; k < ticks; k++);
}

/* =======================
 *        Y AXIS
 * ======================= */

static void Y_SetStep(uint8_t a, uint8_t b, uint8_t c, uint8_t d)
{
    HAL_GPIO_WritePin(Y_IN1_GPIO_Port, Y_IN1_Pin, a ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(Y_IN2_GPIO_Port, Y_IN2_Pin, b ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(Y_IN3_GPIO_Port, Y_IN3_Pin, c ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(Y_IN4_GPIO_Port, Y_IN4_Pin, d ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void Y_StepOne(int dir)
{
    Y_SetStep(
        step_seq[y_step_idx][0],
        step_seq[y_step_idx][1],
        step_seq[y_step_idx][2],
        step_seq[y_step_idx][3]
    );

    short_delay(STEP_DELAY_TICKS_XY);

    y_step_idx += dir;
    if (y_step_idx > 7) y_step_idx = 0;
    if (y_step_idx < 0) y_step_idx = 7;
}

/* Relative Y move in mm, clamped to MIN_POS_MM / MAX_POS_Y_MM */
void Y_MoveMM(float mm)
{
    if (mm == 0.0f) {
        UART_Send("No movement Y (0 mm)\r\n");
        return;
    }

    float target = y_pos_mm + mm;

    // Clamp MIN
    if (target < MIN_POS_MM) {
        UART_Send("Warning Y: below MIN, clamping.\r\n");
        mm     = MIN_POS_MM - y_pos_mm;
        target = MIN_POS_MM;
    }

    // Clamp MAX
    if (target > MAX_POS_Y_MM) {
        UART_Send("Warning Y: above MAX, clamping.\r\n");
        mm     = MAX_POS_Y_MM - y_pos_mm;
        target = MAX_POS_Y_MM;
    }

    if (mm == 0.0f) {
        UART_Send("No movement Y (already at limit).\r\n");
        return;
    }

    // Y direction: mm > 0 => dir = -1
    int dir = (mm > 0.0f) ? -1 : +1;
    uint32_t steps = (uint32_t)(fabsf(mm) * STEPS_PER_MM_Y);

    char buf[64];
    int mm10   = (int)(mm * 10.0f);
    int mm_int = mm10 / 10;
    int mm_dec = abs(mm10 % 10);

    int n = snprintf(buf, sizeof(buf),
                     "Moving Y: %d.%01d mm -> %lu steps\r\n",
                     mm_int, mm_dec, (unsigned long)steps);
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)buf, n, HAL_MAX_DELAY);

    for (uint32_t i = 0; i < steps; i++) {
        Y_StepOne(dir);
    }

    UART_Send(" done\r\n");

    y_pos_mm = target;

    int pos10   = (int)(y_pos_mm * 10.0f);
    int pos_int = pos10 / 10;
    int pos_dec = abs(pos10 % 10);

    n = snprintf(buf, sizeof(buf),
                 "New Y = %d.%01d mm\r\n",
                 pos_int, pos_dec);
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)buf, n, HAL_MAX_DELAY);
}

static void Y_StepOne_NoDelay(int dir)
{
    Y_SetStep(
        step_seq[y_step_idx][0],
        step_seq[y_step_idx][1],
        step_seq[y_step_idx][2],
        step_seq[y_step_idx][3]
    );

    y_step_idx += dir;
    if (y_step_idx > 7) y_step_idx = 0;
    if (y_step_idx < 0) y_step_idx = 7;
}

/* =======================
 *        X AXIS
 * ======================= */

static void X_SetStep(uint8_t a, uint8_t b, uint8_t c, uint8_t d)
{
    HAL_GPIO_WritePin(X_IN1_GPIO_Port, X_IN1_Pin, a ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(X_IN2_GPIO_Port, X_IN2_Pin, b ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(X_IN3_GPIO_Port, X_IN3_Pin, c ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(X_IN4_GPIO_Port, X_IN4_Pin, d ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void X_StepOne(int dir)
{
    X_SetStep(
        step_seq[x_step_idx][0],
        step_seq[x_step_idx][1],
        step_seq[x_step_idx][2],
        step_seq[x_step_idx][3]
    );

    short_delay(STEP_DELAY_TICKS_XY);

    x_step_idx += dir;
    if (x_step_idx > 7) x_step_idx = 0;
    if (x_step_idx < 0) x_step_idx = 7;
}

/* Relative X move in mm, clamped to MIN_POS_MM / MAX_POS_X_MM */
void X_MoveMM(float mm)
{
    if (mm == 0.0f) {
        UART_Send("No movement X (0 mm)\r\n");
        return;
    }

    float target = x_pos_mm + mm;

    if (target < MIN_POS_MM) {
        UART_Send("Warning X: below MIN, clamping.\r\n");
        mm     = MIN_POS_MM - x_pos_mm;
        target = MIN_POS_MM;
    }

    if (target > MAX_POS_X_MM) {
        UART_Send("Warning X: above MAX, clamping.\r\n");
        mm     = MAX_POS_X_MM - x_pos_mm;
        target = MAX_POS_X_MM;
    }

    if (mm == 0.0f) {
        UART_Send("No movement X (already at limit).\r\n");
        return;
    }

    /* X direction: mm > 0 => dir = -1 */
    int dir = (mm > 0.0f) ? -1 : +1;
    uint32_t steps = (uint32_t)(fabsf(mm) * STEPS_PER_MM_X);

    char buf[64];
    int mm10   = (int)(mm * 10.0f);
    int mm_int = mm10 / 10;
    int mm_dec = abs(mm10 % 10);

    int n = snprintf(buf, sizeof(buf),
                     "Moving X: %d.%01d mm -> %lu steps\r\n",
                     mm_int, mm_dec, (unsigned long)steps);
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)buf, n, HAL_MAX_DELAY);

    for (uint32_t i = 0; i < steps; i++) {
        X_StepOne(dir);
    }

    UART_Send(" done\r\n");

    x_pos_mm = target;

    int pos10   = (int)(x_pos_mm * 10.0f);
    int pos_int = pos10 / 10;
    int pos_dec = abs(pos10 % 10);

    n = snprintf(buf, sizeof(buf),
                 "New X = %d.%01d mm\r\n",
                 pos_int, pos_dec);
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)buf, n, HAL_MAX_DELAY);
}

static void X_StepOne_NoDelay(int dir)
{
    X_SetStep(
        step_seq[x_step_idx][0],
        step_seq[x_step_idx][1],
        step_seq[x_step_idx][2],
        step_seq[x_step_idx][3]
    );

    x_step_idx += dir;
    if (x_step_idx > 7) x_step_idx = 0;
    if (x_step_idx < 0) x_step_idx = 7;
}

/* =======================
 *        Z AXIS
 * ======================= */

static void Z_SetStep(uint8_t a, uint8_t b, uint8_t c, uint8_t d)
{
    HAL_GPIO_WritePin(Z_IN1_GPIO_Port, Z_IN1_Pin, a ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(Z_IN2_GPIO_Port, Z_IN2_Pin, b ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(Z_IN3_GPIO_Port, Z_IN3_Pin, c ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(Z_IN4_GPIO_Port, Z_IN4_Pin, d ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void Z_StepOne(int dir)
{
    Z_SetStep(
        step_seq[z_step_idx][0],
        step_seq[z_step_idx][1],
        step_seq[z_step_idx][2],
        step_seq[z_step_idx][3]
    );

    short_delay(STEP_DELAY_TICKS_Z);

    z_step_idx += dir;
    if (z_step_idx > 7) z_step_idx = 0;
    if (z_step_idx < 0) z_step_idx = 7;
}

/* Relative Z move in mm, clamped to MIN_POS_MM / MAX_POS_Z_MM */
void Z_MoveMM(float mm)
{
    if (mm == 0.0f) {
        UART_Send("No movement Z (0 mm)\r\n");
        return;
    }

    float target = z_pos_mm + mm;

    if (target < MIN_POS_MM) {
        UART_Send("Warning Z: below MIN, clamping.\r\n");
        mm     = MIN_POS_MM - z_pos_mm;
        target = MIN_POS_MM;
    }

    if (target > MAX_POS_Z_MM) {
        UART_Send("Warning Z: above MAX, clamping.\r\n");
        mm     = MAX_POS_Z_MM - z_pos_mm;
        target = MAX_POS_Z_MM;
    }

    if (mm == 0.0f) {
        UART_Send("No movement Z (already at limit).\r\n");
        return;
    }

    /* Z direction: mm > 0 => dir = +1 (down) */
    int dir = (mm > 0.0f) ? +1 : -1;
    uint32_t steps = (uint32_t)(fabsf(mm) * STEPS_PER_MM_Z);

    char buf[64];
    int mm10   = (int)(mm * 10.0f);
    int mm_int = mm10 / 10;
    int mm_dec = abs(mm10 % 10);

    int n = snprintf(buf, sizeof(buf),
                     "Moving Z: %d.%01d mm -> %lu steps\r\n",
                     mm_int, mm_dec, (unsigned long)steps);
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)buf, n, HAL_MAX_DELAY);

    for (uint32_t i = 0; i < steps; i++) {
        Z_StepOne(dir);
    }

    UART_Send(" done\r\n");

    z_pos_mm = target;

    int pos10   = (int)(z_pos_mm * 10.0f);
    int pos_int = pos10 / 10;
    int pos_dec = abs(pos10 % 10);

    n = snprintf(buf, sizeof(buf),
                 "New Z = %d.%01d mm\r\n",
                 pos_int, pos_dec);
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)buf, n, HAL_MAX_DELAY);
}

/* ========= Z CLICK (screen tap) =========
 * Go down by Z_CLICK_MM, hold briefly, come back up.
 * Relative to the current logical position.
 */
void Z_Click(void)
{
    // Down to tap depth
    Z_MoveMM(Z_CLICK_MM);

    // Give the touchscreen time to detect the contact
    HAL_Delay(80);   // tunable: 20-100 ms

    // Back up
    Z_MoveMM(-Z_CLICK_MM);
}

void Z_ClickMulti(uint8_t count)
{
    for (uint8_t i = 0; i < count; i++)
    {
        Z_MoveMM(Z_CLICK_MM);
        HAL_Delay(Z_CLICK_PRESS_MS);
        Z_MoveMM(-Z_CLICK_MM);

        if (i + 1 < count)
        {
            HAL_Delay(Z_CLICK_INTERVAL_MS);
        }
    }
}

/* =======================
 *        X AND Y AXIS
 * ======================= */

void XY_MoveMM(float x_mm, float y_mm)
{
    if (x_mm == 0.0f && y_mm == 0.0f) {
        UART_Send("No movement XY (0,0)\r\n");
        return;
    }

    /* --- Clamp targets independently (same logic as X_MoveMM/Y_MoveMM) --- */
    float x_target = x_pos_mm + x_mm;
    float y_target = y_pos_mm + y_mm;

    if (x_target < MIN_POS_MM) {
        UART_Send("Warning X: below MIN, clamping.\r\n");
        x_mm = MIN_POS_MM - x_pos_mm;
        x_target = MIN_POS_MM;
    }
    if (x_target > MAX_POS_X_MM) {
        UART_Send("Warning X: above MAX, clamping.\r\n");
        x_mm = MAX_POS_X_MM - x_pos_mm;
        x_target = MAX_POS_X_MM;
    }

    if (y_target < MIN_POS_MM) {
        UART_Send("Warning Y: below MIN, clamping.\r\n");
        y_mm = MIN_POS_MM - y_pos_mm;
        y_target = MIN_POS_MM;
    }
    if (y_target > MAX_POS_Y_MM) {
        UART_Send("Warning Y: above MAX, clamping.\r\n");
        y_mm = MAX_POS_Y_MM - y_pos_mm;
        y_target = MAX_POS_Y_MM;
    }

    if (x_mm == 0.0f && y_mm == 0.0f) {
        UART_Send("No movement XY (already at limits).\r\n");
        return;
    }

    int dirX = (x_mm > 0.0f) ? -1 : +1;
    int dirY = (y_mm > 0.0f) ? -1 : +1;

    uint32_t stepsX = (uint32_t)(fabsf(x_mm) * STEPS_PER_MM_X);
    uint32_t stepsY = (uint32_t)(fabsf(y_mm) * STEPS_PER_MM_Y);

    uint32_t N = (stepsX > stepsY) ? stepsX : stepsY;
    if (N == 0) {
        /* Very small move rounded to 0 steps */
        UART_Send("No movement XY (rounded to 0 steps).\r\n");
        return;
    }

    char buf[96];
    int nx = snprintf(buf, sizeof(buf),
                      "Moving XY: X=%.2fmm(%lu)  Y=%.2fmm(%lu)\r\n",
                      (double)x_mm, (unsigned long)stepsX,
                      (double)y_mm, (unsigned long)stepsY);
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)buf, nx, HAL_MAX_DELAY);

    /* --- DDA/Bresenham style interleaving --- */
    uint32_t accX = 0;
    uint32_t accY = 0;

    for (uint32_t i = 0; i < N; i++)
    {
        accX += stepsX;
        if (stepsX && accX >= N) {
            X_StepOne_NoDelay(dirX);
            accX -= N;
        }

        accY += stepsY;
        if (stepsY && accY >= N) {
            Y_StepOne_NoDelay(dirY);
            accY -= N;
        }

        /* single delay shared by both axes */
        short_delay(STEP_DELAY_TICKS_XY);
    }

    UART_Send(" done\r\n");

    x_pos_mm = x_target;
    y_pos_mm = y_target;

    int n = snprintf(buf, sizeof(buf),
                     "New XY: X=%.2f mm  Y=%.2f mm\r\n",
                     (double)x_pos_mm, (double)y_pos_mm);
    HAL_UART_Transmit(&hcom_uart[COM1], (uint8_t*)buf, n, HAL_MAX_DELAY);
}
