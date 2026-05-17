#ifndef DEVICEDECLARATOR
#define DEVICEDECLARATOR

#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/drivers/adc.h>

//**********NAME OF DECLARING STRUCT AND THE ALIAS OF DT MUST BE THE SAME */


#define DEC_GPIO(name) \
    static const struct gpio_dt_spec name = \
    GPIO_DT_SPEC_GET(DT_ALIAS(name), gpios)


#define DEC_ADC(name, path) \
    static const struct adc_dt_spec name = \
    ADC_DT_SPEC_GET(DT_PATH(path))

#endif 
