#ifndef L298N
#define L298N

#include <zephyr/devicetree/gpio.h>
#include <zephyr/devicetree/pwms.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/device.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/atomic.h>

extern atomic_t motor_enabled;

void motor_init(void);

void motor_control(void);

void motor_reverse(void);

void motor_stop(void);

void motor_update_speed(uint32_t duty);
#endif