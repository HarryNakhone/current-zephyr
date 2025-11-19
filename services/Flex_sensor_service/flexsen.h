#ifndef FLEXSEN_SERVICE
#define FLEXSEN_SERVICE

#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/util.h>

extern const int flex_sensor_count;

extern struct k_mutex sensor_mutex;
typedef struct {
   int32_t values[5];
} Data_sen;

extern Data_sen data_sen;


int flex_init(void);

void flex_read_all(void);


#endif