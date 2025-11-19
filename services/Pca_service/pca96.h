
#ifndef PCA96_H
#define PCA96_H

#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/device.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/logging/log.h>


typedef struct {
    uint8_t f1;
    uint8_t f2;
    uint8_t f3;
} DataDecoded;

extern DataDecoded data_pca;

void pca_init(void);

void pca_pwm_single_control(float * data, uint8_t servo_num ,float min, float max, uint32_t min_out, uint32_t max_out);

void pca_pwm_control(DataDecoded * data,  uint8_t min, uint8_t max, uint32_t min_out, uint32_t max_out);

uint32_t map_sen_to_pwm(uint8_t value,  uint8_t min, uint8_t max, uint32_t min_out, uint32_t max_out);

uint32_t map_sen_float_to_pwm(float value, float min_in, float max_in,
                        uint32_t min_out, uint32_t max_out);
#endif