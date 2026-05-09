#include "pca96.h"


#define PCA DT_NODELABEL(pca)
#define PWM_PERIOD_NS 20000000

static const struct device *pca_dev = DEVICE_DT_GET(PCA);


LOG_MODULE_REGISTER(pca_log, LOG_LEVEL_DBG);

void pca_init(void){

    if (!device_is_ready(pca_dev)) {
        LOG_ERR("PCA device is not ready");
        return;
    }
    LOG_INF("PCA is initialized");


}

void pca_pwm_single_control(float * data, uint8_t servo_num ,float min, float max, uint32_t min_out, uint32_t max_out){

    uint32_t pulse = map_sen_float_to_pwm (*data,  min, max, min_out, max_out);

    printk("Using pulse: %d", pulse);

    int ret = pwm_set(pca_dev, servo_num, PWM_PERIOD_NS, pulse, 0);

    if (ret != 0){
        LOG_ERR("Failed to set a single pwm servo");
    } 
    k_sleep(K_MSEC(200));
}

///Robot arm pca control
void pca_robot_pwm_control(ServoData * data,  uint8_t min_f, uint8_t max_f, uint32_t min_out, uint32_t max_out ){

        uint8_t data_arr[7] = {
            data->s1,
            data->s2,
            data->s3,
            data->s4,
            data->s5,
        };


       for (int ch = 0; ch < 5 ; ch++) {
            uint8_t v = data_arr[ch];
            v = 255 - v;
            uint32_t pulse = map_sen_to_pwm(v, min_f, max_f, min_out, max_out);

            LOG_INF("Using pulse: %d", pulse);


            int ret = pwm_set(pca_dev, ch, PWM_PERIOD_NS, pulse, 0);
            if (ret != 0) {
                LOG_ERR("Failed to set PWM on channel %d: %d", ch, ret);
            }
           
        }
        // Cast to int8_t for signed conversion

        uint32_t pulse_y = map_sen_to_pwm_signed((int8_t)data->s6, -50, 50, min_out, max_out);

        uint32_t pulse_p = map_sen_to_pwm_signed((int8_t)data->s7, -50, 50, min_out, max_out);

        int ret_y = pwm_set(pca_dev, 5, PWM_PERIOD_NS, pulse_y, 0);
        int ret_p = pwm_set(pca_dev, 6, PWM_PERIOD_NS, pulse_p, 0);

         if (ret_y != 0 && ret_p != 0){
        LOG_ERR("Failed to set a single pwm servo");
        } 
        
        k_sleep(K_MSEC(5));
}

/// Multiple sensor to multiple servos
void pca_pwm_control(DataDecoded * data,  uint8_t min, uint8_t max, uint32_t min_out, uint32_t max_out){

        uint8_t data_arr[5] = {
            data->f1,
            data->f2,
            data->f3,
            data->f4,
            data->f5,
        };


       for (int ch = 0; ch < 5 ; ch++) {
            uint8_t v = data_arr[ch];
            v = 255 - v;
            uint32_t pulse = map_sen_to_pwm(v, min, max, min_out, max_out);

            LOG_INF("Using pulse: %d", pulse);


            int ret = pwm_set(pca_dev, ch, PWM_PERIOD_NS, pulse, 0);
            if (ret != 0) {
                LOG_ERR("Failed to set PWM on channel %d: %d", ch, ret);
            }
           
            k_sleep(K_MSEC(20));  // small delay between each servo
        }
        
}

uint32_t map_sen_to_pwm(uint8_t value,  uint8_t min, uint8_t max, uint32_t min_out, uint32_t max_out){

     if (value < min) value = min;
    if (value > max) value = max;

    return (value - min ) * (max_out - min_out) / (max - min) + min_out;

}

uint32_t map_sen_to_pwm_signed(int32_t value,  int32_t min, int32_t max, uint32_t min_out, uint32_t max_out){

     if (value < min) value = min;
    if (value > max) value = max;

    return (uint32_t)(value - min ) * (max_out - min_out) / (max - min) + min_out;

}

uint32_t map_sen_float_to_pwm(float value, float min_in, float max_in,
                        uint32_t min_out, uint32_t max_out)
{
    if (value < min_in) value = min_in;
    if (value > max_in) value = max_in;

    float scale = (value - min_in) / (max_in - min_in);
    return (uint32_t)(scale * (max_out - min_out) + min_out);
}