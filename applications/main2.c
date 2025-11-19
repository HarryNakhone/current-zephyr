
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/pwm.h>
#include "l298n.h"
#include "hc_threads.h"

#define PWM_P_SEC 1000

#define STACK_SIZE 1024
#define PRIORITY 5

K_THREAD_STACK_DEFINE(t_stack, STACK_SIZE);
struct k_thread my_thread_struct;

LOG_MODULE_REGISTER(main, LOG_LEVEL_DBG);

static bool motorOnOrOff = false;
static uint64_t last_touch = 0;
static const uint64_t debounce_time_ms = 300;

static const struct gpio_dt_spec touch_sen = GPIO_DT_SPEC_GET(DT_NODELABEL(touch_sensor), gpios);
static struct gpio_callback touch_cb_data;

void  touched_callback(const struct device *dev, struct gpio_callback *cb, uint32_t pins){
    LOG_INF("Touch interrupt triggered");

    int64_t current_time  = k_uptime_get();
    if(current_time - last_touch < debounce_time_ms){

        LOG_INF("Touch ignored");
        return;
    }

    last_touch = current_time;

    LOG_INF("Touch Detected");

    if(motorOnOrOff){
        motor_stop();
        motorOnOrOff = false;
        LOG_INF("motor off");

    }else{
        motor_control();
        motorOnOrOff = true;
        LOG_INF("motor on");
    }


}
void touch_sensor_threads(void *a, void *b, void *c){
    int sen;

    if (!device_is_ready(touch_sen.port)){
        LOG_ERR("Touch sensor is not ready");
        return;
    }

    sen = gpio_pin_configure_dt(&touch_sen, GPIO_INPUT | GPIO_PULL_DOWN);

    if (sen != 0){
        LOG_ERR("Touch sensor GPIO is not ready\n");
        return;
    }else{
        LOG_INF("Sensor GPIO is set");
    }

    int st = gpio_pin_get_dt(&touch_sen);
    LOG_INF("Initial state: %d\n", st);

    sen = gpio_pin_interrupt_configure_dt(&touch_sen, GPIO_INT_EDGE_TO_ACTIVE);

    if (sen != 0){
        LOG_ERR("Error setting up interrupt");
        return;
    }

    gpio_init_callback(&touch_cb_data, touched_callback, BIT(touch_sen.pin));
    gpio_add_callback(touch_sen.port, &touch_cb_data);

    while(1){
        k_msleep(100);
    }

}
int main(void){
    
    LOG_INF("System starting....");

    motor_init();

    hc_thread_create();

    k_tid_t th_tid = k_thread_create(&my_thread_struct, 
                                    t_stack,
                                    K_THREAD_STACK_SIZEOF(t_stack),
                                    touch_sensor_threads, NULL, NULL, NULL, 
                                    PRIORITY,
                                    0, 
                                    K_NO_WAIT);
    
                                    
    return 0;
}