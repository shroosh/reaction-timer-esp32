#include "gpio_io.h"

#include "driver/gpio.h"

// Initalizes the GPIO pins to output mode.
void init_pins(const gpio_num_t red_pin, const gpio_num_t green_pin) {
    gpio_config_t gpio_conf = {
	.pin_bit_mask = (1ULL << red_pin) | (1ULL << green_pin), 
	.mode = GPIO_MODE_OUTPUT,

	.intr_type = GPIO_INTR_DISABLE,
	.pull_down_en = GPIO_PULLDOWN_DISABLE,
	.pull_up_en = GPIO_PULLUP_DISABLE
    };

    gpio_config(&gpio_conf);
};


// Turns the LED red.
void red_light(const gpio_num_t red_pin, const gpio_num_t green_pin) {
    gpio_set_level(green_pin, 0);
    gpio_set_level(red_pin, 1);
};

// Turns the LED green.
void green_light(const gpio_num_t red_pin, const gpio_num_t green_pin) {
    gpio_set_level(green_pin, 1);
    gpio_set_level(red_pin, 0);
};

// Turns off the LED.
void light_off(const gpio_num_t red_pin, const gpio_num_t green_pin) {
    gpio_set_level(red_pin, 0);
    gpio_set_level(green_pin, 0);
};
