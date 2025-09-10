#ifndef CONFIG_H
#define CONFIG_H

#include "driver/gpio.h"

/**
 * @file config.h
 * @brief Pin mappings, step sequences, and enums for 28BYJ-48 stepper motor control.
 */

#define COUNTER_CLOCKWISE_ROTATION_BUTTON_PIN GPIO_NUM_23 
#define CLOCKWISE_ROTATION_BUTTON_PIN GPIO_NUM_22 

// ULN2003 pins
#define IN1 GPIO_NUM_14
#define IN2 GPIO_NUM_27
#define IN3 GPIO_NUM_26
#define IN4 GPIO_NUM_32

const gpio_num_t GPIO_MOTOR_PINS[4] = {IN1, IN2, IN3, IN4};

const int STEP_DELAY_MS = 3;
const int STEP_DELAY_US = STEP_DELAY_MS * 1000;
const int FIRST_STEP_TO_CONTINUOUS_ROTATION_DELAY_MS = 500;

typedef enum{
    FULL_STEP,
    HALF_STEP,
    WAVE_STEP
} step_t;

typedef enum{
    CLOCKWISE,
    COUNTER_CLOCKWISE
} direction_t;

/*
    BEST PRECISION
    Half-step sequence (IN1..IN4)
*/
const uint8_t HALF_STEP_SEQ[8][4] = {
    {1,0,0,0},
    {1,1,0,0},
    {0,1,0,0},
    {0,1,1,0},
    {0,0,1,0},
    {0,0,1,1},
    {0,0,0,1},
    {1,0,0,1}
};

/*
    BEST TORQUE
    Full-step sequence (IN1..IN4)
*/
const uint8_t FULL_STEP_SEQ[4][4] = {
    {1,1,0,0},
    {0,1,1,0},
    {0,0,1,1},
    {1,0,0,1}
};

/*
    Wave-drive sequence (IN1..IN4)
*/
const uint8_t WAVE_DRIVE_SEQ[4][4] = {
    {1,0,0,0},
    {0,1,0,0},
    {0,0,1,0},
    {0,0,0,1}
};

#endif