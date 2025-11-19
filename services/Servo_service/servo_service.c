#include "servo_service.h"

LOG_MODULE_REGISTER(servo, LOG_LEVEL_DBG);

static const struct pwm_dt_spec servo = PWM_DT_SPEC_GET(DT_NODELABEL(servo));

// static const uint32_t min_pulse = DT_PROP(DT_NODELABEL(servo), min_pulse);
// static const uint32_t max_pulse = DT_PROP(DT_NODELABEL(servo), max_pulse);

int servo_init(void){

    if (!pwm_is_ready_dt(&servo)){
        LOG_ERR("Servo is not ready");
        return -1;
    }

    LOG_INF("servo is initialized");
    return 0;

}

void servo_angles(uint32_t pulse_width){

    int pwm = PWM_USEC(pulse_width);

   int ret =  pwm_set_pulse_dt(&servo, pwm);

   if (ret < 0){
    LOG_ERR("Error %d: failed to set pulse width\n", ret);
			return;
   }

   LOG_INF("Pulse width set to %d \n", pwm);


}