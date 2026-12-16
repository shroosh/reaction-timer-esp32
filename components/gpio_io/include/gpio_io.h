#pragma once

#include "driver/gpio.h"

void init_pins(const gpio_num_t red_pin, const gpio_num_t green_pin); 

void red_light(const gpio_num_t red_pin, const gpio_num_t green_pin);

void green_light(const gpio_num_t red_pin, const gpio_num_t green_pin);

void light_off(const gpio_num_t red_pin, const gpio_num_t green_pin);
