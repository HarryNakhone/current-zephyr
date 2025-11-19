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

/// Multiple sensor to multiple servos
void pca_pwm_control(DataDecoded * data,  uint8_t min, uint8_t max, uint32_t min_out, uint32_t max_out){

        uint8_t data_arr[3] = {
            data->f1,
            data->f2,
            data->f3,
        };


       for (int ch = 0; ch < 3 ; ch++) {

            uint32_t pulse = map_sen_to_pwm(data_arr[ch], min, max, min_out, max_out);

            LOG_INF("Using pulse: %d", pulse);


            int ret = pwm_set(pca_dev, ch, PWM_PERIOD_NS, pulse, 0);
            if (ret != 0) {
                LOG_ERR("Failed to set PWM on channel %d: %d", ch, ret);
            }
           
            k_sleep(K_MSEC(100));  // small delay between each servo
        }
        
}

uint32_t map_sen_to_pwm(uint8_t value,  uint8_t min, uint8_t max, uint32_t min_out, uint32_t max_out){

     if (value < min) value = min;
    if (value > max) value = max;

    return (value - min ) * (max_out - min_out) / (max - min) + min_out;

}

uint32_t map_sen_float_to_pwm(float value, float min_in, float max_in,
                        uint32_t min_out, uint32_t max_out)
{
    if (value < min_in) value = min_in;
    if (value > max_in) value = max_in;

    float scale = (value - min_in) / (max_in - min_in);
    return (uint32_t)(scale * (max_out - min_out) + min_out);
}