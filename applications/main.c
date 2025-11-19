#include <zephyr/device.h>
#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/printk.h>
#include "Flying_fish_service.h"
//#include <zephyr/drivers/auxdisplay.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_DBG);

int main(void){


    //const struct device *lcd = DEVICE_DT_GET(DT_NODELABEL(aux_display));

    // uint8_t data[32];

    // if (!device_is_ready(lcd)){
    //     printk("LCD not ready");
    //     return;
    // }
    // auxdisplay_cursor_set_enabled(lcd, true);
    // auxdisplay_backlight_set(lcd, 0xff);

    // auxdisplay_clear(lcd);
    // snprintk(data, sizeof(data), "Humyai hee");
    // auxdisplay_write(lcd, data, strlen(data) );
    
    int ret;
    LOG_WRN("WRN: dont forget to wash yo hands\n");
    LOG_INF("Starting sen....\n");
    printk("Heeman\n");
   
   

    ret = flying_fish_init();

    if(ret < 0){
        LOG_ERR("Failed to intialize Flying fish sensor: %d", ret);
        return;
    }

    while(1){
        int value = flying_fish_read();
        if(value < 0){
            LOG_ERR("Failed to read data");
             printk("Failed to read data\n");
            // auxdisplay_clear(lcd);
        
            //  auxdisplay_write(lcd, "No Motion", 9);
        }else{
            LOG_INF("IR sensor value: %d", value);
            LOG_DBG("DBG: hee\n");
             printk("Sensor detected\n");
            // auxdisplay_clear(lcd);
            //  auxdisplay_write(lcd, "Motion Detected", 15);
        }

        k_msleep(1000);
    }  

    return 0;
}

// ir_sensor: ir_sensor {
//         compatible = "gpio-keys";
//         label = "IR Sensor";

//         ir_key: ir_key {
//             gpios = <&gpioa 7 GPIO_ACTIVE_LOW>;
//             label = "IR Input";
//         };
//     };

// aux_display: hd44780{
//         status = "okay";
//         compatible = "hit,hd44780";
//         columns = <16>;
//         rows = <2>;
//         mode = <4>;

//         register-select-gpios = <&pcf8574 0 GPIO_ACTIVE_HIGH>;
//         read-write-gpios = <&pcf8574 1 GPIO_ACTIVE_HIGH>;
//         enable-gpios = <&pcf8574 2 GPIO_ACTIVE_HIGH>;
//         backlight-gpios = <&pcf8574 3 GPIO_ACTIVE_HIGH>;

//         data-bus-gpios = <0>, <0>, <0>, <0>, <&pcf8574 4 GPIO_ACTIVE_HIGH>,
//                                             <&pcf8574 5 GPIO_ACTIVE_HIGH>,
//                                             <&pcf8574 6 GPIO_ACTIVE_HIGH>,
//                                             <&pcf8574 7 GPIO_ACTIVE_HIGH>;

//     };

// &i2c1{
//     status = "okay";

//     pcf8574: pcf8574@27 {

//         compatible = "nxp,pcf857x";
//         reg=<0x27>;
//         gpio-controller;
//         #gpio-cells = <2>;
//         ngpios = <8>;
//         label = "PCF8574";
//     };
// };
