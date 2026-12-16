// FreeRTOS
#include "button_types.h"
#include "freertos/FreeRTOS.h"
#include "freertos/idf_additions.h"
#include "freertos/projdefs.h"
#include "freertos/task.h"

// GPIO
#include "driver/gpio.h"

// Buttons
#include "iot_button.h"
#include "button_gpio.h"

// Misc
#include "esp_random.h"
#include "esp_timer.h"
#include "esp_log.h"

// Custom components
#include "gpio_io.h"
#include "portmacro.h"
#include <string.h>

static const char* TAG = "reaction-test";

static const gpio_num_t red_pin = GPIO_NUM_15;
static const gpio_num_t green_pin = GPIO_NUM_16;
static const gpio_num_t button_pin = GPIO_NUM_17;

TaskHandle_t handleMainTask = NULL;
TaskHandle_t handleTimerTask = NULL;
TaskHandle_t handleWriteTask = NULL;

static QueueHandle_t time_queue;
static QueueHandle_t button_queue;

typedef enum {
    START_GAME,
    STOP_TIMER
} button_event;

void MainTask(void* arg) {
    button_event msg;

    do {
	xQueueReceive(button_queue, &msg, portMAX_DELAY);
    } while (msg != START_GAME);

    ESP_LOGI(TAG, "start game called!");

    do {
	xQueueReceive(button_queue, &msg, portMAX_DELAY);
    } while (msg != STOP_TIMER);

    ESP_LOGI(TAG, "stop timer called!");

    vTaskDelete(NULL);
}

void TimerTask(void* arg) {
    vTaskDelete(NULL);
}

void WriteTask(void* arg) {
    vTaskDelete(NULL);
}

static void button_down(void *arg, void *user_data) {
    ESP_LOGI(TAG, "sending stop timer...");
    button_event msg = STOP_TIMER;
    xQueueSend(button_queue, &msg, 0);
}
static void button_double_click(void *arg, void *user_data) {
    ESP_LOGI(TAG, "sending start game...");
    button_event msg = START_GAME;
    xQueueSend(button_queue, &msg, 0);
}

void app_main(void)
{
    // Initalize the LED pins.
    init_pins(red_pin, green_pin);

    // Initalize queues before buttons.
    time_queue = xQueueCreate(1, sizeof(int));
    button_queue = xQueueCreate(3, sizeof(button_event));

    // Initalize the button's pin.
    const button_config_t btn_cfg = {0};
    const button_gpio_config_t btn_gpio_cfg = {
	.gpio_num = button_pin,
	.active_level = 0
    };
    button_handle_t btn_handle = NULL;
    iot_button_new_gpio_device(&btn_cfg, &btn_gpio_cfg, &btn_handle);

    // Set the button's callback functions.
    iot_button_register_cb(btn_handle, BUTTON_PRESS_DOWN, NULL, button_down, NULL);
    iot_button_register_cb(btn_handle, BUTTON_DOUBLE_CLICK, NULL, button_double_click, NULL);

    // Start the tasks.
    xTaskCreate(MainTask, "main", 2048, NULL, 1, NULL);
    xTaskCreate(TimerTask, "timer", 2048, NULL, 1, NULL);
    xTaskCreate(WriteTask, "write", 2048, NULL, 1, NULL);
}
