#ifndef HCSR04_SERVICE
#define HCSR04_SERVICE

#include <string.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/logging/log.h>
#include <zephyr/drivers/auxdisplay.h>
#include <zephyr/device.h>
#include <zephyr/kernel.h>


void hc_sr04_init(void);

void hc_dis_control(void);


#endif