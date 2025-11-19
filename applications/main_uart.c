#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/sys/ring_buffer.h>
#include <zephyr/sys/printk.h>
#include <string.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(main_a, LOG_LEVEL_DBG);

#define R_B_SIZE 1000

#define RX_B_SIZE 64

#define RECEIVE_TIMEOUT 0

#define STACK_SIZE 1024

#define UART_DEVICE_NODE DT_NODELABEL(usart1)

static volatile bool tx_ready = true;

static const struct device *const uart_dev = DEVICE_DT_GET(UART_DEVICE_NODE);

const struct uart_config uart_cfg = {.baudrate = 115200,
                                .parity = UART_CFG_PARITY_NONE,
                                .stop_bits = UART_CFG_STOP_BITS_1,
                                .data_bits = UART_CFG_DATA_BITS_8,
                                .flow_ctrl = UART_CFG_FLOW_CTRL_NONE};

RING_BUF_DECLARE(ring_buf, R_B_SIZE);  // Define a ring buff "ring_buf"

static uint8_t rx_buffer[R_B_SIZE];

static K_THREAD_STACK_DEFINE(uart_rx_stack, STACK_SIZE); // Thread size
static K_THREAD_STACK_DEFINE(uart_tx_stack, STACK_SIZE);

static struct k_thread uart_rx_thread_data;   //struct uart_event async_evt 

static struct k_thread uart_tx_thread_data;  
 

void uart_send( const uint8_t *message, size_t length){

    LOG_INF("Sending data from MCU A:-> \n");

    if(tx_ready){
        tx_ready = false;
        int err = uart_tx(uart_dev, message, length, SYS_FOREVER_US );
        if (err < 0 ){
             LOG_ERR(" Failed to send! : %d", err);
        }else {
            LOG_INF(" data sent!");
        }
       
    }

}

static void uart_rx_thread(void * p1, void *p2, void *p3){

    uint8_t rx_data[RX_B_SIZE];
    size_t len;
 
    LOG_INF("RX Thread is running...");

    while(1){
      

        printk("Accessing the rx thread loop...\n");
        len = ring_buf_get(&ring_buf, rx_data, sizeof(rx_data));

        if (len > 0){
            printk("Received %zu bytes:", len);
            for (size_t i = 0; i < len; i++){
                printk(" Byte[%zu]: 0x%02X (%c)\n", i, rx_data[i], rx_data[i]);
            }
            // rx_data[len] = '\0';
        }else {
            printk("Nothing in the queue\n");
        }

        k_sleep(K_MSEC(1000));
    }
}

static void uart_tx_thread(void *p1, void *p2, void *p3){

    char message[] = "Hello\n";
    size_t size= strlen(message);

    LOG_INF("Thread TX running... \n");
    while (1){

        LOG_INF("Sending from STM32 A \n");
        //uart_send((const uint8_t *)message, size);
        k_sleep(K_SECONDS(5));
    }

     LOG_INF("Thread TX Ended... \n");

    

}


void uart_cb(const struct device *dev, struct uart_event *evt, void *user_data)
{
    switch (evt->type) {
        case UART_RX_RDY:

            ring_buf_put(&ring_buf, evt->data.rx.buf + evt->data.rx.offset, evt->data.rx.len); // Place data into the ring buffer
            LOG_DBG("Add data to buff, %d bytes \n", evt->data.rx.len);
            break;

        case UART_RX_DISABLED:

            uart_rx_enable(uart_dev, rx_buffer, sizeof(rx_buffer), RECEIVE_TIMEOUT); // Re-enable RX
            break;

        case UART_TX_DONE:
            tx_ready = true;
             LOG_INF("Transmitting done!. \n");
            break;

        default:
            break;
    }
}

int main(void){
    if (!uart_dev) {
        LOG_ERR("Failed to get UART device\n");
        return 1;
    }

    int err = uart_configure(uart_dev, &uart_cfg);

    if (err == -ENOSYS){
        LOG_ERR("Configuraton fails check device or driver UART config\n");
        return -ENOSYS;
    }

    int cb = uart_callback_set(uart_dev, uart_cb, NULL);

     if (cb == 0){
        LOG_INF("Successfully set callback\n");
       
    } 


    uart_rx_enable(uart_dev, rx_buffer, sizeof(rx_buffer), RECEIVE_TIMEOUT);

    LOG_INF("Starting Thread.... \n");

    k_tid_t tid = k_thread_create(&uart_rx_thread_data
                                    ,uart_rx_stack
                                    , K_THREAD_STACK_SIZEOF(uart_rx_stack)
                                    ,uart_rx_thread
                                    ,NULL,
                                     NULL,
                                    NULL, 5, 0, K_NO_WAIT);

    k_tid_t tid_two = k_thread_create(&uart_tx_thread_data, 
                                  uart_tx_stack,
                                  K_THREAD_STACK_SIZEOF(uart_tx_stack),
                                  uart_tx_thread,
                                  NULL, NULL, NULL,
                                  6, 0, K_NO_WAIT);

    return 0;
}