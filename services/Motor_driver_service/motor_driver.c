#include "motor_driver.h"

LOG_MODULE_REGISTER(motor_driv, LOG_LEVEL_DBG);

static const struct gpio_dt_spec in1 = GPIO_DT_SPEC_GET(DT_NODELABEL(in1_pin), gpios);

static const struct gpio_dt_spec in2 = GPIO_DT_SPEC_GET(DT_NODELABEL(in2_pin), gpios);

static const struct gpio_dt_spec in3 = GPIO_DT_SPEC_GET(DT_NODELABEL(in3_pin), gpios);

static const struct gpio_dt_spec in4 = GPIO_DT_SPEC_GET(DT_NODELABEL(in4_pin), gpios);

static const struct pwm_dt_spec pwm_one = PWM_DT_SPEC_GET(DT_ALIAS(pmotor));

static const struct pwm_dt_spec pwm_two = PWM_DT_SPEC_GET(DT_ALIAS(pmotor2));

int motor_init(void){
    if(!device_is_ready(in1.port) ||!device_is_ready(in3.port) || !device_is_ready(pwm_one.dev) || !device_is_ready(pwm_two.dev) ){
        LOG_ERR("Some devices are not ready");
        return -1;
    }

    gpio_pin_configure_dt(&in1, GPIO_OUTPUT);
    gpio_pin_configure_dt(&in2, GPIO_OUTPUT);
    gpio_pin_configure_dt(&in3, GPIO_OUTPUT);
    gpio_pin_configure_dt(&in4, GPIO_OUTPUT);
    
    LOG_INF("Successfully set up motors");
    return 0;
}

void motor_direction(uint8_t a, uint8_t b, uint8_t c, uint8_t d){
    k_sleep(K_MSEC(500));
 
    gpio_pin_set_dt(&in1, a);
    gpio_pin_set_dt(&in2, b);
    gpio_pin_set_dt(&in3, c);
    gpio_pin_set_dt(&in4, d);

    if (a && c) LOG_INF("moving forward");
    else if (b && d) LOG_INF("moving backward");
    else LOG_INF("stop moving");

}

void motor_speed_update(uint32_t duty_sec){
    pwm_set_dt(&pwm_one, PWM_USEC(500), PWM_USEC(duty_sec));
     
    pwm_set_dt(&pwm_two, PWM_USEC(500), PWM_USEC(duty_sec));
}