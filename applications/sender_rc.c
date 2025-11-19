#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/logging/log.h>
#include <zephyr/drivers/uart.h>
#include <string.h>
#include <pb_encode.h>
#include <pb_decode.h>
#include "applications/proto/motor_uart.pb.h"

struct tx_buffer {
    const uint8_t * data;
    size_t length;
};

typedef struct {
    int8_t m_left;
    int8_t m_left2;
    int8_t m_right;
    int8_t m_right2;
    int32_t m_speed;
    int32_t s_direction;
} DataInfo;

#define UART_DEVICE_NODE DT_NODELABEL(usart3)

static const struct device * const dev = DEVICE_DT_GET(UART_DEVICE_NODE);

#define STACK_SIZE 1024

LOG_MODULE_REGISTER(main_tx, LOG_LEVEL_DBG);

static K_THREAD_STACK_DEFINE(uart_rx_stack, STACK_SIZE);

static struct k_thread thread_data;

bool encode_message(uint8_t *buffer, size_t buffer_size, size_t *message_length, DataInfo * dataInfo){

    SystemData data = SystemData_init_zero;
    pb_ostream_t stream = pb_ostream_from_buffer(buffer, buffer_size);

    data.motor_left = dataInfo->m_left;
    data.motor_left_2 = dataInfo->m_left2;
    data.motor_right = dataInfo->m_right;
    data.motor_right_2 = dataInfo->m_right2;
    data.motor_speed = dataInfo->m_speed;
    data.servo_direction = dataInfo->s_direction;



    
    bool status =  pb_encode(&stream, SystemData_fields, &data);
    *message_length = stream.bytes_written;


    if (!status)
    {
        LOG_ERR("Encoding failed: %s", PB_GET_ERROR(&stream));
    }

    return status;

}

static void uart_tx_thread(void *p1, void *p2, void *p3){
  
    uint8_t tx_buffer[64];
    size_t encoded_length;
    int rc;
    int step = 0;
    DataInfo dataInfo = {
        .m_left = 0,
        .m_left2 = 0,
        .m_right = 0,
        .m_right2 = 0,
        .m_speed = 0,
        .s_direction = 0

    };

    LOG_INF("TX thread is running...");
    while (1){
        switch(step){

            case 0:
                dataInfo.m_left = 1;
                dataInfo.m_left2 = 0;
                dataInfo.m_right = 1;
                dataInfo.m_right2 = 0;
                dataInfo.m_speed = 100;
                dataInfo.s_direction = 1000;
                break;
            
            case 1:
                dataInfo.m_left = 0;
                dataInfo.m_left2 = 1;
                dataInfo.m_right = 0;
                dataInfo.m_right2 = 1;
                dataInfo.m_speed = 100;
                dataInfo.s_direction = 2200;
                break;

             case 2:
                dataInfo.m_left = 1;
                dataInfo.m_left2 = 0;
                dataInfo.m_right = 1;
                dataInfo.m_right2 = 0;
                dataInfo.m_speed = 150;
                dataInfo.s_direction = 1600;
                break;

        }


        if (encode_message(tx_buffer + 1, sizeof(tx_buffer) -1, &encoded_length, &dataInfo)){

            tx_buffer[0] = (uint8_t)encoded_length;
            size_t tx_max_length = 16;
            size_t new_ptr = encoded_length + 1;

            if (new_ptr < tx_max_length){
                memset(tx_buffer + new_ptr, 0xAA, tx_max_length - new_ptr);
            }
            
            rc = uart_tx(dev, tx_buffer, tx_max_length, SYS_FOREVER_US);
                
             if (rc != 0){
                LOG_ERR("Failed to transmit: %d", rc);
            }else {
                LOG_HEXDUMP_INF(tx_buffer, tx_max_length, "TX Sent");
                LOG_INF("Sent!!!");
            }

        }

        step = (step + 1) % 3;
       
        k_sleep(K_SECONDS(5));
    }


}

static void uart_callback_func(const struct device *dev, struct uart_event *evt, void *user_data){

   LOG_INF("Event: %d", evt->type);


   switch (evt->type){
    case UART_TX_DONE:

        LOG_INF("TX Done");
         break;
    
        
    default:
        LOG_WRN("Unhandled event %d", evt->type);
        break;
    
    }
   


}
int main(void){
    if (!device_is_ready(dev)){
        LOG_ERR("Uart is not ready");
        return 1;
    }

    LOG_INF("Uart device is ready");

    uart_callback_set(dev, uart_callback_func, NULL);   

    k_tid_t tid = k_thread_create(&thread_data, uart_rx_stack, K_THREAD_STACK_SIZEOF(uart_rx_stack),uart_tx_thread, NULL, NULL, NULL, 5, 0, K_NO_WAIT);

    k_thread_name_set(tid, "TX_blud");



}


