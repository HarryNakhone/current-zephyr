/*
 * Minimal nRF24L01+ TX-only example for Zephyr
 *
 * - Initializes nRF24L01+ in TX mode
 * - Sends a static payload every second
 *
 * Adapted from: github.com/everedero/driver_nrf24l01 (TX subset only)
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(nrf24_min_tx, LOG_LEVEL_INF);

/* ----------------- nRF24L01 register map & commands ----------------- */

#define NRF24_CMD_R_REGISTER        0x00
#define NRF24_CMD_W_REGISTER        0x20
#define NRF24_CMD_R_RX_PAYLOAD      0x61
#define NRF24_CMD_W_TX_PAYLOAD      0xA0
#define NRF24_CMD_FLUSH_TX          0xE1
#define NRF24_CMD_FLUSH_RX          0xE2
#define NRF24_CMD_NOP               0xFF

#define NRF24_REG_CONFIG            0x00
#define NRF24_REG_EN_AA             0x01
#define NRF24_REG_EN_RXADDR         0x02
#define NRF24_REG_SETUP_AW          0x03
#define NRF24_REG_SETUP_RETR        0x04
#define NRF24_REG_RF_CH             0x05
#define NRF24_REG_RF_SETUP          0x06
#define NRF24_REG_STATUS            0x07
#define NRF24_REG_OBSERVE_TX        0x08
#define NRF24_REG_RPD               0x09
#define NRF24_REG_RX_ADDR_P0        0x0A
#define NRF24_REG_TX_ADDR           0x10
#define NRF24_REG_RX_PW_P0          0x11
#define NRF24_REG_FIFO_STATUS       0x17
#define NRF24_REG_DYNPD             0x1C
#define NRF24_REG_FEATURE           0x1D

/* CONFIG bits */
#define NRF24_CONFIG_MASK_RX_DR     BIT(6)
#define NRF24_CONFIG_MASK_TX_DS     BIT(5)
#define NRF24_CONFIG_MASK_MAX_RT    BIT(4)
#define NRF24_CONFIG_EN_CRC         BIT(3)
#define NRF24_CONFIG_CRCO           BIT(2)
#define NRF24_CONFIG_PWR_UP         BIT(1)
#define NRF24_CONFIG_PRIM_RX        BIT(0)

/* STATUS bits */
#define NRF24_STATUS_RX_DR          BIT(6)
#define NRF24_STATUS_TX_DS          BIT(5)
#define NRF24_STATUS_MAX_RT         BIT(4)

/* FIFO_STATUS bits */
#define NRF24_FIFO_STATUS_TX_REUSE  BIT(6)
#define NRF24_FIFO_STATUS_TX_FULL   BIT(5)
#define NRF24_FIFO_STATUS_TX_EMPTY  BIT(4)

/* RF_SETUP bits */
#define NRF24_RF_SETUP_RF_DR_LOW    BIT(5)
#define NRF24_RF_SETUP_RF_DR_HIGH   BIT(3)
#define NRF24_RF_SETUP_RF_PWR_0DBM  (BIT(2) | BIT(1))

/* Default radio configuration (edit to match your setup) */
#define NRF24_CHANNEL               76      /* 2.476 GHz */
#define NRF24_STATIC_PAYLOAD_SIZE   8       /* bytes */

static const uint8_t tx_address[5] = { 0xE7, 0xE7, 0xE7, 0xE7, 0xE7 };

/* ----------------- Zephyr device bindings ----------------- */

/*
 * Example DT overlay (adapt to your board):
 *
 * &spi1 {
 *     status = "okay";
 *     nrf24l01@0 {
 *         compatible = "nordic,nrf24l01";
 *         reg = <0>;
 *         spi-max-frequency = <8000000>;
 *         cs-gpios = <&gpio0 15 GPIO_ACTIVE_LOW>;   // CSN
 *         ce-gpios = <&gpio0 14 GPIO_ACTIVE_HIGH>;  // CE
 *     };
 * };
 */



const struct spi_dt_spec spi_dev = SPI_DT_SPEC_GET(DT_NODELABEL(nrf24), SPI_OP_MODE_MASTER | SPI_WORD_SET(8) | SPI_TRANSFER_MSB, 0);


static struct gpio_dt_spec ce_gpio = GPIO_DT_SPEC_GET(DT_NODELABEL(ce_pin), gpios);

/* ----------------- Low-level SPI helpers ----------------- */

static int nrf24_spi_write_read(const uint8_t *tx_buf, uint8_t *rx_buf, size_t len)
{
    const struct spi_buf tx = {
        .buf = (void *)tx_buf,
        .len = len,
    };
    const struct spi_buf_set tx_set = {
        .buffers = &tx,
        .count = 1,
    };

    struct spi_buf rx = {
        .buf = rx_buf,
        .len = len,
    };
    const struct spi_buf_set rx_set = {
        .buffers = &rx,
        .count = 1,
    };

    return spi_transceive_dt(&spi_dev, &tx_set, &rx_set);
}

static int nrf24_write_reg(uint8_t reg, uint8_t value)
{
    uint8_t tx[2];
    uint8_t rx[2];

    tx[0] = NRF24_CMD_W_REGISTER | (reg & 0x1F);
    tx[1] = value;

    return nrf24_spi_write_read(tx, rx, sizeof(tx));
}

static int nrf24_read_reg(uint8_t reg, uint8_t *value)
{
    uint8_t tx[2];
    uint8_t rx[2];

    tx[0] = NRF24_CMD_R_REGISTER | (reg & 0x1F);
    tx[1] = NRF24_CMD_NOP;

    int ret = nrf24_spi_write_read(tx, rx, sizeof(tx));
    if (ret == 0) {
        *value = rx[1];
    }
    return ret;
}

static int nrf24_write_buf(uint8_t reg, const uint8_t *buf, size_t len)
{
    uint8_t tx_head = NRF24_CMD_W_REGISTER | (reg & 0x1F);

    struct spi_buf tx_bufs[2] = {
        { .buf = &tx_head, .len = 1 },
        { .buf = (void *)buf, .len = len },
    };
    const struct spi_buf_set tx = {
        .buffers = tx_bufs,
        .count = 2,
    };

    return spi_write_dt(&spi_dev, &tx);
}

static int nrf24_cmd(uint8_t cmd)
{
    uint8_t tx = cmd;
    uint8_t rx;

    return nrf24_spi_write_read(&tx, &rx, 1);
}

/* ----------------- Radio configuration helpers ----------------- */

static int nrf24_power_up_tx(void)
{
    int ret;
    uint8_t config;

    ret = nrf24_read_reg(NRF24_REG_CONFIG, &config);
    if (ret) {
        return ret;
    }

    /* PWR_UP=1, PRIM_RX=0 (TX mode), CRC enabled, 1 byte CRC */
    config |= NRF24_CONFIG_PWR_UP | NRF24_CONFIG_EN_CRC;
    config &= ~NRF24_CONFIG_PRIM_RX;

    ret = nrf24_write_reg(NRF24_REG_CONFIG, config);
    if (ret) {
        return ret;
    }

    /* Wait tpd2stby (~1.5 ms) */
    k_msleep(2);

    return 0;
}

static int nrf24_init_tx_mode(void)
{
    int ret;

    /* Basic RF setup: 1 Mbps, 0 dBm */
    ret = nrf24_write_reg(NRF24_REG_RF_CH, NRF24_CHANNEL);
    if (ret) return ret;

    ret = nrf24_write_reg(NRF24_REG_RF_SETUP,
                          NRF24_RF_SETUP_RF_PWR_0DBM);  /* 1 Mbps by default */
    if (ret) return ret;

    /* Address width: 5 bytes */
    ret = nrf24_write_reg(NRF24_REG_SETUP_AW, 0x03);
    if (ret) return ret;

    /* Disable auto-ack, use only pipe 0 */
    ret = nrf24_write_reg(NRF24_REG_EN_AA, 0x00);
    if (ret) return ret;
    ret = nrf24_write_reg(NRF24_REG_EN_RXADDR, 0x01);
    if (ret) return ret;

    /* Set TX and RX pipe 0 addresses to the same value (required by HW) */
    ret = nrf24_write_buf(NRF24_REG_TX_ADDR, tx_address, sizeof(tx_address));
    if (ret) return ret;
    ret = nrf24_write_buf(NRF24_REG_RX_ADDR_P0, tx_address, sizeof(tx_address));
    if (ret) return ret;

    /* Static payload width on pipe 0 */
    ret = nrf24_write_reg(NRF24_REG_RX_PW_P0, NRF24_STATIC_PAYLOAD_SIZE);
    if (ret) return ret;

    /* Disable dynamic payload and features */
    ret = nrf24_write_reg(NRF24_REG_DYNPD, 0x00);
    if (ret) return ret;
    ret = nrf24_write_reg(NRF24_REG_FEATURE, 0x00);
    if (ret) return ret;

    /* Clear pending IRQ flags */
    ret = nrf24_write_reg(NRF24_REG_STATUS,
                          NRF24_STATUS_RX_DR | NRF24_STATUS_TX_DS | NRF24_STATUS_MAX_RT);
    if (ret) return ret;

    /* Flush FIFOs */
    ret = nrf24_cmd(NRF24_CMD_FLUSH_TX);
    if (ret) return ret;
    ret = nrf24_cmd(NRF24_CMD_FLUSH_RX);
    if (ret) return ret;

    /* Power up in TX mode */
    ret = nrf24_power_up_tx();
    if (ret) return ret;

    return 0;
}

static int nrf24_tx_payload(const uint8_t *payload, size_t len)
{
    int ret;

    if (len > NRF24_STATIC_PAYLOAD_SIZE) {
        len = NRF24_STATIC_PAYLOAD_SIZE;
    }

    /* Write payload to TX FIFO */
    uint8_t cmd = NRF24_CMD_W_TX_PAYLOAD;
    struct spi_buf tx_bufs[2] = {
        { .buf = &cmd,     .len = 1 },
        { .buf = (void *)payload, .len = len },
    };
    const struct spi_buf_set tx = {
        .buffers = tx_bufs,
        .count = 2,
    };

    ret = spi_write_dt(&spi_dev, &tx);
    if (ret) {
        return ret;
    }

    /* Pulse CE to start transmission (CE high >10 µs) */
    ret = gpio_pin_set_dt(&ce_gpio, 1);
    if (ret) return ret;
    k_busy_wait(20);  /* 20 µs */
    ret = gpio_pin_set_dt(&ce_gpio, 0);
    if (ret) return ret;

    /* Poll STATUS until TX_DS or MAX_RT */
    uint8_t status;
    int retries = 100;
    do {
        ret = nrf24_read_reg(NRF24_REG_STATUS, &status);
        if (ret) return ret;
        if (status & (NRF24_STATUS_TX_DS | NRF24_STATUS_MAX_RT)) {
            break;
        }
        k_msleep(1);
    } while (--retries);

    /* Clear TX_DS and MAX_RT flags */
    ret = nrf24_write_reg(NRF24_REG_STATUS,
                          NRF24_STATUS_TX_DS | NRF24_STATUS_MAX_RT);
    if (ret) return ret;

    /* If MAX_RT, flush TX FIFO to recover */
    if (status & NRF24_STATUS_MAX_RT) {
        (void)nrf24_cmd(NRF24_CMD_FLUSH_TX);
        return -EIO;
    }

    return 0;
}

/* ----------------- Application main ----------------- */

void main(void)
{
    int ret;

    if (!device_is_ready(spi_dev.bus)) {
        LOG_ERR("SPI device not ready");
        return;
    }

    if (!device_is_ready(ce_gpio.port)) {
        LOG_ERR("CE GPIO not ready");
        return;
    }

    ret = gpio_pin_configure_dt(&ce_gpio, GPIO_OUTPUT_INACTIVE);
    if (ret) {
        LOG_ERR("Failed to configure CE GPIO (%d)", ret);
        return;
    }

    // ret = gpio_pin_configure_dt(&spi_cs.gpio, GPIO_OUTPUT_INACTIVE);
    // if (ret) {
    //     LOG_ERR("Failed to configure CSN GPIO (%d)", ret);
    //     return;
    // }

    LOG_INF("Initializing nRF24L01+ in TX mode...");
    ret = nrf24_init_tx_mode();

    uint8_t value_one = 0;
    uint8_t value_two = 0;
    volatile uint8_t status2 = nrf24_read_reg(NRF24_REG_SETUP_AW, &value_one);
    volatile uint8_t config2 = nrf24_read_reg(NRF24_REG_EN_RXADDR, &value_two);

    printk("STATUS After init: 0x%02X  and value : 0x%02X\n", status2, value_one);
    printk("CONFIG After init: 0x%02X  and valeu : 0x%02X\n", config2, value_two);

    if (ret) {
        LOG_ERR("nRF24L01+ init failed (%d)", ret);
        return;
    }

    LOG_INF("nRF24L01+ TX ready, starting transmit loop");

    uint8_t counter = 0;
    uint8_t payload[NRF24_STATIC_PAYLOAD_SIZE];

    while (1) {
        /* Build a simple payload: first byte = counter, rest = fixed pattern */
        payload[0] = counter++;
        for (int i = 1; i < NRF24_STATIC_PAYLOAD_SIZE; i++) {
            payload[i] = 0xAA;
        }

        ret = nrf24_tx_payload(payload, sizeof(payload));
        if (ret == 0) {
            LOG_INF("TX OK, first byte=0x%02x", payload[0]);
        } else {
            LOG_ERR("TX failed (%d)", ret);
        }

        k_sleep(K_SECONDS(1));
    }
}
