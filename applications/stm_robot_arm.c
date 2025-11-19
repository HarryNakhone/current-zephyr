#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/logging/log.h>
#include <zephyr/kernel.h>
#include <zephyr/random/random.h>



#if defined(CONFIG_MASTER_SPI)

#include "mpu92.h"

LOG_MODULE_REGISTER(master, LOG_LEVEL_INF);

#define PB12 12

#define OP_FLAG (SPI_OP_MODE_MASTER | SPI_WORD_SET(8) | SPI_TRANSFER_MSB)


  struct __packed sensor_msg {
        uint8_t header;
        uint8_t data;
        uint8_t extra_bit;
        uint8_t checksum;
    };

    
    struct sensor_packet {
        uint8_t header;
        int16_t yaw;
        int16_t pitch;
        uint8_t checksum;
    } __packed pkt;

union float_converter {
    float f_val;
    uint8_t bytes[sizeof(float)];
};

static uint8_t calculate_checksum(const struct sensor_packet *p)
{
    const uint8_t *bytes = (const uint8_t *)p;
    uint8_t chk = 0;

    for (size_t i = 0; i < sizeof(*p) - 1; i++) {
        chk += bytes[i];
    }

    return chk;
}

int main(void)
{

    const struct device *spi_bus = DEVICE_DT_GET(DT_NODELABEL(spi2));

    if(!device_is_ready(spi_bus)){
        LOG_ERR("Cannot find SPI2");
        return 0;
    }

    printk("Found SPI2\n");

    start_mpu_main();

    struct spi_config cfg = {
    .frequency = 2000000,
    .operation = OP_FLAG,
    .slave = 0,
    .cs = NULL,   
    };
   

    const struct spi_buf tx_buf  = {
        .buf = &pkt,
        .len = sizeof(pkt),
    };

    const struct spi_buf_set spi_tx = {
        .buffers = &tx_buf,
        .count = 1,
    };

    printk("Initialized buffers and slave api dev");
    

    while (1){

    pkt.header = 0xAA;
    float ya = get_atomic_float(&yaw_pitch_data.yaw);
    float pi= get_atomic_float(&yaw_pitch_data.pitch);


    pkt.yaw = (int16_t)(ya * 1000);
    pkt.pitch = (int16_t)(pi * 1000);

    pkt.checksum = calculate_checksum(&pkt); 

    // Compute checksum over all byte
   
    printf("Sent: h: %d y: %d p: %d c: %d \n", pkt.header, pkt.yaw, pkt.pitch, pkt.checksum);

    // Send via SPI
    int ret = spi_write(spi_bus, &cfg, &spi_tx);
    if (ret != 0) {
        LOG_ERR("SPI transceive failed: %d", ret);
    }

    k_sleep(K_MSEC(15)); // match sensor read interval

    }
    
    return 0;
}

#elif defined(CONFIG_SLAVE_SPI)

#include "pca96.h"

LOG_MODULE_REGISTER(slave, LOG_LEVEL_DBG);

#define MAX_PWM 2500000
#define MIN_PWM 500000
#define MAX_SEN  0.30
#define MIN_SEN  -0.30

#define OP_SLAVE_FLAG (SPI_OP_MODE_SLAVE | SPI_WORD_SET(8) | SPI_TRANSFER_MSB)

 struct sensor_packet {
        uint8_t header;
        int16_t yaw;
        int16_t pitch;
        uint8_t checksum;
    } __packed pkt;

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

    LOG_INF("Initialized SPI and buffers, waiting for message");

    const struct spi_buf rx_buf = {
        .buf = &pkt,
        .len = sizeof(pkt),
    };

    const struct spi_buf_set spi_rx = {
        .buffers = &rx_buf,
        .count = 1,
    };

    while (1){ 

        int ret = spi_read(spi_bus, &cfg, &spi_rx);

        if (ret != 0){
            LOG_ERR("SPI transceive failed (slave): %d", ret);
            continue;
        }
        
        uint8_t *rx = (uint8_t*)&pkt;

        if (pkt.header != 0xAA){
            LOG_ERR("Header mismatch: %02X", rx[0]);
            continue;
        }
        uint8_t chk = 0;

        for (size_t i = 0; i < sizeof(pkt) - 1; i++) {
            chk += rx[i];
        }

        if (chk != pkt.checksum){
            LOG_ERR("Checksum mismatch: %02X not %02X", chk, pkt.checksum);
            continue;
        }
        
        //back to float
        float yaw_f = pkt.yaw / 1000.0f;
        float pitch_f = pkt.pitch / 1000.0f;

        printf("Received y: %.2f , x: %.2f ", (double) yaw_f, (double) pitch_f);

        pca_pwm_single_control(&yaw_f, 0, MIN_SEN, MAX_SEN, MIN_PWM, MAX_PWM);
        pca_pwm_single_control(&pitch_f, 1,  MIN_SEN, MAX_SEN, MIN_PWM, MAX_PWM);

    }
    return 0;
}

#endif
