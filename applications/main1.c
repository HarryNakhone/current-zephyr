#include <zephyr/device.h>
#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/printk.h>
#include <zephyr/drivers/auxdisplay.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_DBG);

#define STACK_SIZE 1024
#define PRIORITY 5

K_THREAD_STACK_DEFINE(lcd_stack, STACK_SIZE);
struct k_thread my_thread_data;


void sensor_LCD_thread(void *a, void *b, void *c){

    const struct device *const lcd = DEVICE_DT_GET(DT_NODELABEL(auxdisplay_0));
    const struct device * ultrasonic = DEVICE_DT_GET(DT_ALIAS(ultrasonic));
    int ret;

    uint8_t data[32];

    if (!device_is_ready(lcd)){
        printk("LCD not ready");
        return;
    }

    if(!device_is_ready(ultrasonic)){
        LOG_INF("Device HC-SR04 is not ready");
        return;
    }

    auxdisplay_cursor_set_enabled(lcd, true);

    auxdisplay_backlight_set(lcd, 0xff);

    // auxdisplay_clear(lcd);
    snprintk(data, sizeof(data), "Screen is Ready");
    auxdisplay_write(lcd, data, strlen(data) );

    LOG_INF("HC-SR04 is initialized");


    while (1){

        ret = sensor_sample_fetch(ultrasonic);
        if (ret < 0){
            LOG_ERR("Failed to fetch sample %d",ret);
            k_sleep(K_MSEC(1500));
            continue;
        }

        struct sensor_value val;
        ret = sensor_channel_get(ultrasonic, SENSOR_CHAN_DISTANCE, &val);

        if (ret < 0){
            LOG_ERR("Failed to get channel data %d",ret);
            k_sleep(K_MSEC(1500));
            continue;
        }
        // LOG_INF("Distance: %d.%06d m\n", val.val1, val.val2);
      
        int distance_cm = val.val1 * 100 + val.val2 /10000;
        snprintk(data, sizeof(data), "Distance %d cm", distance_cm);

        auxdisplay_clear(lcd);
        auxdisplay_write(lcd, data, strlen(data));

        LOG_INF("%d cm\n", distance_cm);
        k_sleep(K_MSEC(800));
    }


}

int main(void){

    LOG_INF("system starting\n");

    k_tid_t th_tid = k_thread_create(&my_thread_data, 
                                    lcd_stack, 
                                    K_THREAD_STACK_SIZEOF(lcd_stack), 
                                    sensor_LCD_thread, NULL, NULL, NULL, 
                                    PRIORITY, 
                                    0, 
                                    K_NO_WAIT);


    return 0;
}

