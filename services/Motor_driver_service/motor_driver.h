#ifndef MOTOR_DRIVER_H
#define MOTOR_DRIVER_H


#include <zephyr/devicetree/gpio.h>
#include <zephyr/devicetree/pwms.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/device.h>
#include <zephyr/logging/log.h>


int motor_init(void);

void motor_direction(uint8_t a, uint8_t b, uint8_t c, uint8_t d);

void motor_speed_update(uint32_t speed);



#endif