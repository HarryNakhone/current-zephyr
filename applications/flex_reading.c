#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/logging/log.h>
#include "flexsen.h"
#include <string.h>

/// Stack for reading Flex sensors thread
#define STACK_SIZE 1024
static K_THREAD_STACK_DEFINE(adc_stack, STACK_SIZE);
static struct k_thread adc_thread_data;

/// Stack for printing the thread
static K_THREAD_STACK_DEFINE(print_stack, STACK_SIZE);
static struct k_thread print_thread_data;

/// Struct to hold flex sensor data (from flexsensor.h)
Data_sen local_flex_data;

uint8_t convert_to_u8(int32_t adc, int16_t min, int16_t max)
{

    if (adc < min) adc = min;
    if (adc > max) adc = max;

    return (uint8_t)((adc - min) * 255 / (max - min));
}

static void flex_thread (void *p1, void *p2, void *p3){
    flex_read_all();
}

static void print_sensor(void *p1, void *p2, void *p3){
    while (1){
        if(k_mutex_lock(&sensor_mutex, K_MSEC(5))==0){
            local_flex_data = data_sen;
            printk("Data: %d, %d, %d, %d, %d \n", convert_to_u8(local_flex_data.values[0], 620, 1220), convert_to_u8(local_flex_data.values[1], 600, 1230), convert_to_u8(local_flex_data.values[2], 470, 1020), convert_to_u8(local_flex_data.values[3], 540, 1140), convert_to_u8(local_flex_data.values[4], 480, 1220));
            k_mutex_unlock(&sensor_mutex);

            // printk("Data: %d, %d, %d, %d, %d \n",local_flex_data.values[0], local_flex_data.values[1], local_flex_data.values[2], local_flex_data.values[3], local_flex_data.values[4]);
            // k_mutex_unlock(&sensor_mutex);

        } else{
            printk("Could not lock mutex\n");   
        }
        k_sleep(K_MSEC(20));
    }
}

int main(void){


    if (!flex_init()){

        printk("Unable to set up flex init");
        return 0;
    }

    k_tid_t adc_tid = k_thread_create(&adc_thread_data, adc_stack, K_THREAD_STACK_SIZEOF(adc_stack), flex_thread, NULL, NULL, NULL, 4, 0, K_NO_WAIT);

    k_tid_t print_tid = k_thread_create(&print_thread_data, print_stack, K_THREAD_STACK_SIZEOF(print_stack), print_sensor, NULL, NULL, NULL, 6, 0, K_NO_WAIT);



}