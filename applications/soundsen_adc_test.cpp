#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/sys/printk.h>
#include <zephyr/drivers/gpio.h>

#include <zephyr/drivers/adc.h>
#include <iostream>


#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>

#include "devices/Device.hpp"
#include "devices/gpio/GpioDevice.hpp"
#include "devices/adc/AdcDevice.hpp"
#include "devices/DeviceDeclarator.hpp"


//static const struct adc_dt_spec adc_channel = ADC_DT_SPEC_GET(DT_PATH(zephyr_user)); // zephyr,user in device tree

DEC_ADC(adc, zephyr_user);
DEC_GPIO(gpio6);

int main(void){

    GpioDevice gpio(gpio6);
    AdcDevice adc1(adc);

    gpio.isReady();   // check if the device is ready
    gpio.configure(GPIO_INPUT);

    if (!adc1.isReady()) {
        printk("ADC is not ready blud");
        return 0;
    }

    int temp;

    temp = adc1.adcSetup();  // setup adc channel

    temp = adc1.adcSequenceInit(); // setup adc sequence and buffers

    int32_t val_mv;
    while (1) {
        // GPIO pin get value   
        uint16_t diout = gpio_pin_get_dt(gpio.getSpec());
        printk("digital output %d", diout );

        // ADC read sample
        temp = adc1.readSample();
        if (temp < 0) {
             printk("Could not read (%d)", temp);
           continue;
        }    

        if (adc1.getChannelCfg().differential){
            val_mv = (int32_t)((int16_t)adc1.getBuffer());
            printk("differential");
        } else {
            val_mv = (int32_t)adc1.getBuffer();
            printk("single");
        }

        printk(" % " PRId32, val_mv);
        temp = adc_raw_to_millivolts_dt(adc1.getSpec(), &val_mv);
    /* conversion to mV may not be supported, skip if not */
        if (temp < 0) {
                 printk(" (value in mV not available)\n");
        } else {
            // printk(" = %d mV", val_mv);
            printk(" = %" PRId32" mV\n", val_mv);
            }

            k_msleep(50);

        
    }



    return 0;
}