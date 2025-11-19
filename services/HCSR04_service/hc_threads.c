#include "hc_threads.h"
#include "HCSR04_service.h"

LOG_MODULE_REGISTER(hc_th, LOG_LEVEL_DBG);

#define STACK_SIZE 1024
#define PRIORITY 5

K_THREAD_STACK_DEFINE(lcd_stack, STACK_SIZE);
struct k_thread my_thread_data;

void hc_start_th(void *a, void *b, void *c){

    hc_sr04_init();
    hc_dis_control();
}

void hc_thread_create(void){

    LOG_INF("system starting\n");

    k_tid_t th_tid = k_thread_create(&my_thread_data, 
                                    lcd_stack, 
                                    K_THREAD_STACK_SIZEOF(lcd_stack), 
                                    hc_start_th, NULL, NULL, NULL, 
                                    PRIORITY, 
                                    0, 
                                    K_NO_WAIT);

    
}