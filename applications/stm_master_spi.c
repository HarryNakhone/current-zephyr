#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/logging/log.h>
#include <zephyr/kernel.h>
#include <zephyr/random/random.h>
#include "pca96.h"



#if defined(CONFIG_MASTER_SPI)

LOG_MODULE_REGISTER(master, LOG_LEVEL_DBG);

#define PB12 12

#define OP_FLAG (SPI_OP_MODE_MASTER | SPI_WORD_SET(8) | SPI_TRANSFER_MSB)


  struct __packed sensor_msg {
        uint8_t header;
        uint8_t s1;
        uint8_t s2;
        uint8_t s3;
        uint8_t checksum;
    };

int main(void)
{
    // const struct gpio_dt_spec cs_gpio = SPI_CS_GPIOS_DT_SPEC_GET(DT_NODELABEL(spi2));
    // const struct gpio_dt_spec cs_gpio = GPIO_DT_SPEC_GET(DT_NODELABEL(spi2), cs_gpios);

    // printk("CS GPIO dev ptr: %p\n", cs_gpio.port);
    // if (cs_gpio.port) {
    //     printk("CS GPIO name: %s, ready=%d\n",
    //            cs_gpio.port->name,
    //            device_is_ready(cs_gpio.port));
    // }

    // if(!device_is_ready(cs_gpio.port)){
    //     LOG_ERR("Cannot find CS port");
    //     return 0;
    // }

    // printk("Found CS 12\n");

    const struct device *spi_bus = DEVICE_DT_GET(DT_NODELABEL(spi2));

    if(!device_is_ready(spi_bus)){
        LOG_ERR("Cannot find SPI2");
        return 0;
    }

    printk("Found SPI2\n");

    // struct spi_cs_control cs_ctrl = {
    // .gpio = cs_gpio,
    // .delay = 0,
    // };
    struct spi_config cfg = {
    .frequency = 2000000,
    .operation = OP_FLAG,
    .slave = 0,
    .cs = NULL,   
    };

    //uint8_t tx_buffer[30];

    struct sensor_msg msg;

    const struct spi_buf tx_buf  = {
        .buf = &msg,
        .len = sizeof(msg),
    };

    const struct spi_buf_set spi_tx = {
        .buffers = &tx_buf,
        .count = 1,
    };

    LOG_INF("Initialized buffers and slave api dev");

    while (1){

        msg.header = 0xAA;
        msg.s1 = sys_rand8_get();
        msg.s2 = sys_rand8_get();
        msg.s3 = sys_rand8_get();
        msg.checksum = msg.header ^ msg.s1 ^ msg.s2 ^ msg.s3;
       // snprintf(tx_buffer, sizeof(tx_buffer), sensor_msg);

        LOG_INF("Master node sending message");

        int ret =spi_write(spi_bus, &cfg, &spi_tx);

        if (ret == 0 ){
        
            LOG_INF("Master sent..");
            LOG_HEXDUMP_INF(&msg, sizeof(msg), "Master Sent: ");
          
        } else {
           LOG_ERR("SPI transceive failed: %d", ret);
        }
        k_sleep(K_MSEC(1000));
    }
    
    return 0;
}

#elif defined(CONFIG_SLAVE_SPI)


LOG_MODULE_REGISTER(slave, LOG_LEVEL_DBG);

#define MAX_PWM 2500000
#define MIN_PWM 500000
#define MAX_SEN  0.50
#define MIN_SEN  -0.60

#define OP_SLAVE_FLAG (SPI_OP_MODE_SLAVE | SPI_WORD_SET(8) | SPI_TRANSFER_MSB)

struct __packed sensor_msg {
        uint8_t header;
        uint8_t s1;
        uint8_t s2;
        uint8_t s3;
        uint8_t checksum;
    };

int main(void)
{
    const struct device *spi_bus = DEVICE_DT_GET(DT_NODELABEL(spi2));

    struct spi_config cfg = {
    .frequency = 2000000,
    .operation = OP_SLAVE_FLAG,
    .slave = 0, 
    .cs = NULL, 

    };

    if(!device_is_ready(spi_bus)){
        LOG_ERR(" Slave spi is not ready");
        return 0;

    }

    pca_init();

    //uint8_t rx_buffer[30];
    struct sensor_msg msg;

    LOG_INF("Initialized SPI and buffers, waiting for message");

    const struct spi_buf rx_buf = {
        .buf = &msg,
        .len = sizeof(msg),
    };

    const struct spi_buf_set spi_rx = {
        .buffers = &rx_buf,
        .count = 1,
    };

    while (1){ 
        //memset(rx_buffer, 0, sizeof(rx_buffer));
        int ret = spi_read(spi_bus, &cfg, &spi_rx);

        if (ret == 0 ){
            //rx_buffer[ sizeof(rx_buffer) - 1] = '\0';
            printk("Slave received data");
            LOG_HEXDUMP_INF(&msg, sizeof(msg), "RX_RECEIVED");

            if (msg.header == 0xAA ){
                 uint8_t calSum = msg.header ^ msg.s1 ^ msg.s2 ^ msg.s3;
                if (calSum == msg.checksum){

                    LOG_INF("Received s1: %d, s2: %d, s3: %d", msg.s1, msg.s2, msg.s3);

                    DataDecoded data_pca;

                    data_pca.f1 = msg.s1;
                    data_pca.f2 = msg.s2;
                    data_pca.f3 = msg.s3;

                  pca_pwm_control(&data_pca, MIN_SEN, MAX_SEN, MIN_PWM, MAX_PWM);

                }else {
                    LOG_ERR("Checksum mismatch: %02X  not %02X ", calSum, msg.checksum);
                }
                    
            }else {
                LOG_ERR("Header mismatch: %02X", msg.header);

            }
        } else {
           LOG_ERR("SPI transceive failed (slave): %d", ret);
        }

    }
    return 0;
}

#endif
