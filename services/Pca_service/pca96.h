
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
    uint8_t f4;
    uint8_t f5;
} DataDecoded;

extern DataDecoded data_pca;

typedef struct {
    uint8_t s1;
    uint8_t s2;
    uint8_t s3;
    uint8_t s4;
    uint8_t s5;
    uint8_t s6;
    uint8_t s7;
} ServoData;

extern ServoData servo_data;

void pca_init(void);

void pca_pwm_single_control(float * data, uint8_t servo_num ,float min, float max, uint32_t min_out, uint32_t max_out);

void pca_pwm_control(DataDecoded * data,  uint8_t min, uint8_t max, uint32_t min_out, uint32_t max_out);

void pca_robot_pwm_control(ServoData * data,  uint8_t min_f, uint8_t max_f, uint32_t min_out, uint32_t max_out );

uint32_t map_sen_to_pwm(uint8_t value,  uint8_t min, uint8_t max, uint32_t min_out, uint32_t max_out);

uint32_t map_sen_to_pwm_signed(int32_t value,  int32_t min, int32_t max, uint32_t min_out, uint32_t max_out);

uint32_t map_sen_float_to_pwm(float value, float min_in, float max_in,
                        uint32_t min_out, uint32_t max_out);
#endif