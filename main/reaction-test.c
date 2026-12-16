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
#include <float.h>

// Custom components
#include "gpio_io.h"

static const char* TAG = "reaction-test";

#define MIN_DELAY_MS 4000
#define MAX_DELAY_MS 10000

static const gpio_num_t red_pin = GPIO_NUM_15;
static const gpio_num_t green_pin = GPIO_NUM_16;
static const gpio_num_t button_pin = GPIO_NUM_17;

TaskHandle_t handleMainTask = NULL;
TaskHandle_t handleTimerTask = NULL;
TaskHandle_t handleWriteTask = NULL;

static QueueHandle_t timer_queue;
static QueueHandle_t button_queue;

typedef enum {
    START_GAME,
    STOP_TIMER
} button_event;

void MainTask(void* arg) {
    while (1) {
	button_event msg;

	// Waits for a queue to start the game.
        do {
    	xQueueReceive(button_queue, &msg, portMAX_DELAY);
        } while (msg != START_GAME);
    
	// Makes the LED red and waits a random delay.
	red_light(red_pin, green_pin);
	uint32_t random_delay = MIN_DELAY_MS + (esp_random() % (MAX_DELAY_MS - MIN_DELAY_MS + 1));
	vTaskDelay(pdMS_TO_TICKS(random_delay));
	xQueueReset(button_queue);

	// Start the "timer" and put the LED to green.
	int64_t start_time = esp_timer_get_time();
	green_light(red_pin, green_pin);

	// Waits for a queue to stop the timer.
        do {
    	xQueueReceive(button_queue, &msg, portMAX_DELAY);
        } while (msg != STOP_TIMER);
    
	light_off(red_pin, green_pin);	
	float total_time = (esp_timer_get_time() - start_time) / 1000.f;
	xQueueSend(timer_queue, &total_time, 0);
    }
}

void TimerTask(void* arg) {
    float high_score = FLT_MAX;
    float new_time;

    while (1) {
	if (xQueueReceive(timer_queue, &new_time, portMAX_DELAY) == pdTRUE) {
	    ESP_LOGI(TAG, "Your reaction time: %.3f ms", new_time);

	    if (new_time < high_score) {
		high_score = new_time;
		ESP_LOGI(TAG, "New high score!");
	    } else {
		ESP_LOGI(TAG, "Your high score is: %.3f ms", high_score);
	    }
	}
    }
}

void WriteTask(void* arg) {
    vTaskDelete(NULL);
}

static void button_down(void *arg, void *user_data) {
    button_event msg = STOP_TIMER;
    xQueueSend(button_queue, &msg, 0);
}
static void button_double_click(void *arg, void *user_data) {
    button_event msg = START_GAME;
    xQueueSend(button_queue, &msg, 0);
}

void app_main(void)
{
    // Initalize the LED pins.
    init_pins(red_pin, green_pin);
    light_off(red_pin, green_pin);

    // Initalize queues before buttons.
    timer_queue = xQueueCreate(1, sizeof(float));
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
