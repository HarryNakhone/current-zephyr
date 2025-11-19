#ifndef SERVO_SERVICE_H
#define SERVO_SERVICE_H

#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/device.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/logging/log.h>

int servo_init(void);

void servo_angles(uint32_t pw);

#endif