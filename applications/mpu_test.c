#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/logging/log.h>
#include <zephyr/kernel.h>
#include <zephyr/random/random.h>
#include "mpu92.h"


int main(void)
{

    printk("Starting the program\n");

    start_mpu_main();

    printk("Initialized buffers and slave api dev");
    

    while (1){

    float ya = get_atomic_float(&yaw_pitch_data.yaw);
    float pi= get_atomic_float(&yaw_pitch_data.pitch);

    uint8_t yaw = (uint8_t)((int8_t)(ya * 100));
    uint8_t pitch = (uint8_t)((int8_t)(pi * 100));
    //int16_t yaw = (int16_t)(ya * 1000);
   // int16_t pitch = (int16_t)(pi * 1000);
   int8_t decoded_y = (int8_t)yaw;
   int8_t decoded_p = (int8_t)pitch;


    printf("values yaw:  %d , pitch: %d \n", decoded_y, decoded_p);

    k_sleep(K_MSEC(15)); // match sensor read interval

    }
    
    return 0;
}
