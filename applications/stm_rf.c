#include <zephyr/kernel.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <string.h>
#include <zephyr/logging/log.h>
/// CSN chip select
///
///RX mode 
// PWR_UP and PRIM_RX and CE pin high

//TX mode 
/// PWR_UP set high and PRIM_RX set low, high oulse on CE for more than 10us.

#define OP_FLAG (SPI_OP_MODE_MASTER | SPI_WORD_SET(8) | SPI_TRANSFER_MSB)

// struct spi_config cfg = {
//     .frequency = 200000,
//     .operation = OP_FLAG,
//     .slave = 0,
//     .cs = NULL,   
//     };

static struct gpio_dt_spec ce_pin = GPIO_DT_SPEC_GET(DT_NODELABEL(ce_pin), gpios);

// const struct device * nrf_dev = DEVICE_DT_GET(DT_NODELABEL(spi2));

const struct spi_dt_spec nrf_dev = SPI_DT_SPEC_GET(DT_NODELABEL(nrf24), SPI_OP_MODE_MASTER | SPI_WORD_SET(8) | SPI_TRANSFER_MSB, 0);

static inline void ce_low(void){
    gpio_pin_set_dt(&ce_pin, 0);
}
static inline void ce_high(void){
    gpio_pin_set_dt(&ce_pin, 1);
}




// ------------- nRF24 register ----///
#define R_REGISTER     0x00
#define W_REGISTER     0x20
#define REGISTER_MASK  0x1F
#define R_RX_PAYLOAD   0x61
#define W_TX_PAYLOAD   0xA0
#define FLUSH_RX       0xE2
#define FLUSH_TX       0xE1
#define CONFIG_REG     0x00

#define EN_AA          0x01
#define EN_RXADDR      0x02
#define SETUP_AW       0x03
#define SETUP_RETR     0x04
#define RF_CH          0x05
#define RF_SETUP       0x06
#define STATUS_REG     0x07
#define RX_ADDR_P0     0x0A
#define RX_PW_P0       0x11
#define FIFO_STATUS    0x17

static int8_t spi_txrx(uint8_t val, uint8_t * buf){

    struct spi_buf txb = {
        .buf = &val,
        .len = 1
    };


    struct spi_buf_set tx = {
        .buffers = &txb,
        .count = 1

    };

    uint8_t rx_byte;


    struct spi_buf rxb = {
        .buf = &rx_byte,
        .len = 1
    };

     struct spi_buf_set rx = {
        .buffers = &rxb,
        .count = 1
    };

    int ret = spi_transceive(nrf_dev, &cfg, &tx, &rx);
    if (ret == 0 && buf){
        *buf = rx_byte;

    }

    return ret;
}

static uint8_t nrf_read_reg(uint8_t reg, uint8_t val){
    uint8_t temp_buffer = 0;

    uint8_t frame = R_REGISTER | (reg & REGISTER_MASK);
   
    csn_low();
    spi_txrx(frame, NULL);
    spi_txrx(val, &temp_buffer);
    csn_high();

    return temp_buffer;

}

static void nrf_write_reg(uint8_t reg, uint8_t val){

    csn_low();
    uint8_t frame = W_REGISTER | (reg & REGISTER_MASK);
    spi_txrx(frame, NULL);
    spi_txrx(val, NULL);
    csn_high();
}

static void nrf_write_buffer(uint8_t reg,const uint8_t * buf, size_t len){

    csn_low();
    uint8_t frame = W_REGISTER | (reg & REGISTER_MASK);
    spi_txrx(frame, NULL);
    for (uint8_t i = 0; i < len; i++){
        spi_txrx(buf[i], NULL);
    }

    csn_high();

}

static void nrf_read_payload(uint8_t *buffer, uint8_t len){

    csn_low();
    spi_txrx(R_RX_PAYLOAD, NULL);

    for (uint8_t i = 0; i < len; i++){
        spi_txrx(0xFF, &buffer[i]);
    }
    csn_high();
}

static void nrf_cmd(uint8_t cmd){

    csn_low();
    spi_txrx(cmd, NULL);
    csn_high();

}

static void nrf_rx_init(const uint8_t addr[5], uint8_t len){

    ce_low();
    nrf_write_reg(STATUS_REG, 0x70);
    nrf_cmd(FLUSH_RX);
    nrf_cmd(FLUSH_TX);
    nrf_write_reg(EN_AA, 0x00);
    nrf_write_reg(EN_RXADDR, 0x01);
    nrf_write_reg(SETUP_AW, 0x03);
    nrf_write_reg(SETUP_RETR, 0x00);
    nrf_write_reg(RF_CH, 2);
    nrf_write_reg(RF_SETUP, 0x06);
    nrf_write_buffer(RX_ADDR_P0, addr, 5);
    nrf_write_reg(RX_PW_P0, len);

    nrf_write_reg(CONFIG_REG, 0x03);
    k_msleep(10);
    ce_high();
    
}

int main(void){

    if(!device_is_ready(nrf_dev)){
        printk("NRF device is not ready\n");
        return 0;
    }

    if (!device_is_ready(csn_pin.port)){
        printk("CSN is not ready\n");
        return 0;
    }

    if (!device_is_ready(ce_pin.port)){
        printk("CSN is not ready\n");
        return 0;
    }

    // struct spi_cs_control cs_ctrl = (struct spi_cs_control){
	// 	.gpio = GPIO_DT_SPEC_GET(DT_NODELABEL(gpio_k), csn_pin),
	// 	.delay = 0u,
	// };

   gpio_pin_configure_dt(&csn_pin, GPIO_OUTPUT_ACTIVE);
    gpio_pin_configure_dt(&ce_pin, GPIO_OUTPUT_INACTIVE);

    printk("Giving radio 100ms to stabilize...\n");
    k_msleep(100);

    // Now read the registers
    printk("Reading initial registers...\n");
    volatile uint8_t status = nrf_read_reg(STATUS_REG, 0xFF);
    volatile uint8_t config = nrf_read_reg(CONFIG_REG, 0xFF);
    
    printk("Initial STATUS: 0x%02X\n", status);
    printk("Initial CONFIG: 0x%02X\n", config);

    const uint8_t addr[5] = {0xE7,0xE7, 0xE7, 0xE7, 0xE7};

    const char target[] = "Hello world";
    const uint8_t len = sizeof(target)-1;
    uint8_t buf[12];
    nrf_rx_init(addr, len);
    
    printk("Successfully configured SPI for NRF\n");
    while(1){

        uint8_t st = nrf_read_reg(STATUS_REG, 0xFF);
        
        if(st & (1<<6)){
            printk("A");
            nrf_read_payload(buf, len);   
            nrf_write_reg(STATUS_REG, 1<<6);
            printk("C");
            if (memcmp(buf, target, len) == 0){
            printk("Received: %.*s\n", len, buf);
        }

        }
        

        k_msleep(1);
       
    }

    return 0;
}

