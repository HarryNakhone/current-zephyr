
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/sys/printk.h>
#include <zephyr/drivers/gpio.h>
#include <iostream>

#include "devices/Device.hpp"
#include "devices/gpio/GpioDevice.hpp"

#include "devices/DeviceDeclarator.hpp"

#define TIME_MS  200

//#define LED13  DT_ALIAS(led13)

//static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED13, gpios);


DEC_GPIO(led); //declare a struct "led" from device tree

int main(void) {

    GpioDevice led13(led);

    int ret;
    bool led_state = true;

    led13.isReady();   // check if the device is ready
    led13.configure(GPIO_OUTPUT_ACTIVE);

    if(ret < 0) {
        return 0;
    }

    while (1){

        led13.toggle();
        if (ret < 0) {
            return 0;
        }

        led_state = !led_state;

        printk("LED_state: %s\n", led_state ? "ON" : "OFF");

        led13.deviceName();

        printk("Pin:  %d", led13.getPin());
        k_msleep(TIME_MS);
    }


    return 0;
}