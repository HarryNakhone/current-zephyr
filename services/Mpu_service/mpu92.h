#ifndef MPU92_H
#define MPU92_H

#include <zephyr/drivers/sensor.h>
#include <stdio.h>
#include <zephyr/device.h>
#include <zephyr/logging/log.h>
#include <zephyr/kernel.h>
#include <math.h>
#include <zsl/zsl.h>
#include <zsl/orientation/orientation.h>
#include <zsl/instrumentation.h>
#include <stdio.h>

#define M_PI (3.14159265358979323846)
#define DEG2RAD ((float)M_PI / 180.0f)

extern zsl_real_t yaw;
extern zsl_real_t pitch;

struct sensor_attributes{
    atomic_t yaw;
    atomic_t pitch;
};

extern struct sensor_attributes yaw_pitch_data;
struct sensor_state {  /// struct state for each sensor, data for madgwick filter
    struct zsl_quat q;
    struct zsl_euler e;
    zsl_real_t acc_data[3];
    struct zsl_vec av;
    zsl_real_t gyr_data[3];
    struct zsl_vec gv;
    zsl_real_t mag_data[3];
    struct zsl_vec mv;
    uint32_t time;
};

struct sensors_data {
    zsl_real_t acc1;
    zsl_real_t acc2;
    zsl_real_t acc3;
    zsl_real_t gyr1;
    zsl_real_t gyr2;
    zsl_real_t gyr3;
    zsl_real_t mag1;
    zsl_real_t mag2;
    zsl_real_t mag3;

};

struct log_data_t{
    uint8_t sensorId;
    zsl_real_t roll;
    zsl_real_t pitch;
    zsl_real_t yaw;
};
void set_atomic_float(atomic_t *a, float value);

float get_atomic_float(atomic_t *a);

void state_init(struct sensor_state * s);

void logging_thread_funct(void * p1, void *p2, void *p3);

int process_mpu9250(const struct device * dev, struct sensors_data *data);

void madg_cal(const struct device *dev);

void mpu_data_ready(const struct device *dev, const struct sensor_trigger * trig);

void start_mpu_main(void);

#endif