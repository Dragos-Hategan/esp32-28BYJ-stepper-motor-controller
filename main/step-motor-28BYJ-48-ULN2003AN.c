#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_intr_alloc.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "config.h"

#define TAG "STEP28BYJ"

static QueueHandle_t btn_queue;

static int direction;
static int step_type;
static int sequence_size;
static int sequence_index = 0;

/**
 * @brief ISR for button presses.
 *
 * Captures the pin number of the pressed button and pushes it into a queue.
 * This ISR runs in IRAM, so the logic must remain minimal.
 *
 * @param arg Pointer casted from the GPIO pin number.
 */
static void IRAM_ATTR button_isr_handler(void* arg) {
    int direction_pin = (int) arg;
    BaseType_t hpw = pdFALSE;
    xQueueSendFromISR(btn_queue, &direction_pin, &hpw);
    if (hpw) portYIELD_FROM_ISR();
}

/**
 * @brief Configure GPIO pins for motor and buttons.
 *
 * - Motor pins are configured as outputs.
 * - Button pins are inputs with pulldown resistors.
 * - Button ISRs are attached for clockwise and counter-clockwise control.
 */
static void gpio_configuration(void)
{
    gpio_config_t motor_pin_config = {
        .pin_bit_mask = (1ULL<<IN1) | (1ULL<<IN2) | (1ULL<<IN3) | (1ULL<<IN4),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&motor_pin_config);

    gpio_config_t rotation_buttons_config = {
        .pin_bit_mask = (1ULL<<COUNTER_CLOCKWISE_ROTATION_BUTTON_PIN) | (1ULL<<CLOCKWISE_ROTATION_BUTTON_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_POSEDGE
    };
    gpio_config(&rotation_buttons_config);

    // Install ISR service 
    gpio_install_isr_service(ESP_INTR_FLAG_IRAM);
    // Attach the handler
    gpio_isr_handler_add(COUNTER_CLOCKWISE_ROTATION_BUTTON_PIN, button_isr_handler, (void *)COUNTER_CLOCKWISE_ROTATION_BUTTON_PIN);
    gpio_isr_handler_add(CLOCKWISE_ROTATION_BUTTON_PIN, button_isr_handler, (void*)CLOCKWISE_ROTATION_BUTTON_PIN);
}

/**
 * @brief Set the ULN2003 motor coils according to a 4-bit sequence.
 *
 * @param s Pointer to a 4-element array with {IN1, IN2, IN3, IN4} values.
 */
static inline void set_coils(const uint8_t s[4]) {
    for (int i = 0; i < 4; i++){
        gpio_set_level(GPIO_MOTOR_PINS[i], s[i]);
    }
}

/**
 * @brief Turn off all coils to reduce power consumption and heating.
 */
static void coils_off(void) {
    uint8_t step[4] = {0,0,0,0};
    set_coils(step);
}

/**
 * @brief Update the motor step sequence index based on direction.
 *
 * Handles wrap-around logic to stay within sequence bounds.
 *
 * @param dir Direction: CLOCKWISE or COUNTER_CLOCKWISE.
 */
static void update_sequence_index(int direction)
{
    if (direction == CLOCKWISE){
        if (sequence_index == 0){
            sequence_index = sequence_size - 1;
        }else{
            sequence_index--;
        }
    }
    else if(direction == COUNTER_CLOCKWISE){ 
        if (sequence_index == sequence_size - 1){
           sequence_index = 0;
        }else{
            sequence_index++;
        }
    } 
}

/**
 * @brief Perform one step of the motor using the current mode and direction.
 *
 * @param dir Direction: CLOCKWISE or COUNTER_CLOCKWISE.
 */
static void motor_step(void)
{
    update_sequence_index(direction);
    switch(step_type){
        case FULL_STEP: set_coils(FULL_STEP_SEQ[sequence_index]); break;
        case HALF_STEP: set_coils(HALF_STEP_SEQ[sequence_index]); break;
        case WAVE_STEP: set_coils(WAVE_DRIVE_SEQ[sequence_index]); break;
    }
}

/**
 * @brief Set the stepping mode of the motor.
 *
 * Updates both the step type and sequence size.
 *
 * @param step_choice Mode: FULL_STEP, HALF_STEP, or WAVE_STEP.
 */
static void set_step_type(int step_choice)
{
    step_type = step_choice;
    
    if (step_type == FULL_STEP) {sequence_size = sizeof(FULL_STEP_SEQ) / sizeof(FULL_STEP_SEQ[0]);}
    else 
    if (step_type == HALF_STEP) {sequence_size = sizeof(HALF_STEP_SEQ) / sizeof(HALF_STEP_SEQ[0]);}
    else
    if (step_type == WAVE_STEP) {sequence_size = sizeof(WAVE_DRIVE_SEQ) / sizeof(WAVE_DRIVE_SEQ[0]);}
}

/**
 * @brief Set the direction of rotation.
 *
 * @param direction_choice CLOCKWISE or COUNTER_CLOCKWISE.
 */
static void set_direction(int direction_choice)
{
    direction = direction_choice;
}

/**
 * @brief Timer callback used for periodic motor stepping.
 *
 * Called by the high-resolution esp_timer.
 *
 * @param arg Unused argument.
 */
static void periodic_timer_callback(void* arg) {
    motor_step();
}

/**
 * @brief Main application entry point.
 *
 * - Creates button event queue.
 * - Configures GPIO and motor control.
 * - Starts/stops periodic stepping based on button presses.
 */
void app_main(void) {
    btn_queue = xQueueCreate(8, sizeof(int));
    gpio_configuration();
    coils_off();
    
    set_step_type(FULL_STEP);
    
    const esp_timer_create_args_t periodic_timer_args = {
        .callback = &periodic_timer_callback,
        .name = "periodic"
    };
    esp_timer_handle_t periodic_timer;
    ESP_ERROR_CHECK(esp_timer_create(&periodic_timer_args, &periodic_timer));
    
    int button_pressed;

    while (1) {
        if (xQueueReceive(btn_queue, &button_pressed, portMAX_DELAY)){
            vTaskDelay(pdMS_TO_TICKS(10));
            if (gpio_get_level(COUNTER_CLOCKWISE_ROTATION_BUTTON_PIN) && gpio_get_level(CLOCKWISE_ROTATION_BUTTON_PIN)) {
                esp_timer_stop(periodic_timer);
            }
            else if (gpio_get_level(button_pressed)){
                if (button_pressed == COUNTER_CLOCKWISE_ROTATION_BUTTON_PIN){
                    set_direction(COUNTER_CLOCKWISE);
                }else{
                    set_direction(CLOCKWISE);
                }

                if (!esp_timer_is_active(periodic_timer)){
                    ESP_ERROR_CHECK(esp_timer_start_periodic(periodic_timer, STEP_DELAY_US));
                }
            }
        }
    }
}
