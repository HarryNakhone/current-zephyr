#include "HCSR04_service.h"
#include "l298n.h"
#include "inttypes.h"


#define MIN_CM 1
#define MAX_CM 35
#define NO_OBJECT 1200
#define MIN_DUTY_SEC 50
#define MAX_DUTY_SEC 300

LOG_MODULE_REGISTER(hc_service, LOG_LEVEL_DBG);

static const struct device * const lcd = DEVICE_DT_GET(DT_NODELABEL(auxdisplay_0));
static const struct device * ultrasonic = DEVICE_DT_GET(DT_ALIAS(ultrasonic));

static char data[32];

uint32_t dis_to_duty(int distance){
    if(distance >= NO_OBJECT || distance > MAX_CM){
        LOG_INF("Duty max: %u\n", MAX_DUTY_SEC);
        return MAX_DUTY_SEC;
    } else if (distance <= MIN_CM){
        LOG_INF("Duty min: %u\n", MIN_DUTY_SEC);
        return MIN_DUTY_SEC;
    } else {
        uint32_t duty =  MIN_DUTY_SEC + ((MAX_DUTY_SEC - MIN_DUTY_SEC) * (distance - MIN_CM)) / (MAX_CM - MIN_CM);
        LOG_INF("Duty recorded: %u\n", duty);
        return duty;
    }
}

void hc_sr04_init(void){

    
    if (!device_is_ready(lcd)){
        LOG_INF("LCD not ready");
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

}

void hc_dis_control(void){
    
    int ret;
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

        if (atomic_get(&motor_enabled)){
            LOG_INF("atomic if read");
            uint32_t duty = dis_to_duty(distance_cm);
            motor_update_speed(duty);
        }

        LOG_INF("atomic state: %ld", atomic_get(&motor_enabled));
        
        snprintk(data, sizeof(data), "Distance %d cm", distance_cm);

        auxdisplay_clear(lcd);
        auxdisplay_write(lcd, data, strlen(data));

        LOG_INF("%d cm\n", distance_cm);
        k_sleep(K_MSEC(600));
    }

}
