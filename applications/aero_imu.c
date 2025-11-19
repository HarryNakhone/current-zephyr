#include <zephyr/kernel.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/sys/byteorder.h>
#include <arm_math.h>

#define REG_BANK_SEL 0x7F
#define USER_BANK_0 0x00
#define USER_BANK_2 0x20
#define REG_ACCEL_XOUT_H 0x2D
#define REG_ACCEL_XOUT_L 0x2E

#define REG_ACCEL_YOUT_H 0x2F
#define REG_ACCEL_YOUT_L 0x30

#define REG_ACCEL_ZOUT_H 0x31
#define REG_ACCEL_ZOUT_L 0x32

#define REG_GYRO_XOUT_H 0x33
#define REG_GYRO_XOUT_L 0x34

#define REG_GYRO_YOUT_H 0x35
#define REG_GYRO_YOUT_L 0x36

#define REG_GYRO_ZOUT_H 0x37
#define REG_GYRO_ZOUT_L 0x38

#define GYRO_CONFIG_1 0x01
#define GYRO_SMPLRT_DIV 0x00

#define GYRO_SENSITIVITY 16.4f  // LSB/°/s at ±2000 dps

#define TAPS 10  //len of avg windows

#define N_SAMPLE 1  

q31_t coeffis[TAPS] = {0x0CCCCCCD, 0x0CCCCCCD, 0x0CCCCCCD, 0x0CCCCCCD, 0x0CCCCCCD,
			     0x0CCCCCCD, 0x0CCCCCCD, 0x0CCCCCCD, 0x0CCCCCCD, 0x0CCCCCCD};

arm_fir_instance_q31 sFIRx, sFIRy, sFIRz;

q31_t firState_x[TAPS + N_SAMPLE - 1];
q31_t firState_y[TAPS + N_SAMPLE - 1];
q31_t firState_z[TAPS + N_SAMPLE - 1];

static struct spi_dt_spec icm_spi = SPI_DT_SPEC_GET(DT_NODELABEL(icm20649), SPI_WORD_SET(8) | SPI_TRANSFER_MSB, 0);

// Forward declaration so static analysis is happy
static int icm_read_burst_raw(int16_t accel[3], int16_t *temp, int16_t gyro[3]);

struct gyr_data{
    int16_t valueX;
    int16_t valueY; 
    int16_t valueZ;
};

static struct gyr_data g_real_data = {0};

static int icm_spi_write(uint8_t reg, const uint8_t *buf, size_t len) {
    if (!device_is_ready(icm_spi.bus)) return -ENODEV;
    uint8_t addr = reg & 0x7F;    //write operation & 0111 1111
    struct spi_buf bufs[2] = {{.buf = &addr, .len = 1}, {.buf = (void *)buf, .len = len}};
    const struct spi_buf_set tx = {.buffers = bufs, .count = 2};
    return spi_write_dt(&icm_spi, &tx);
}

static int icm_spi_read(uint8_t reg, uint8_t *buf, size_t len) {
    if (!device_is_ready(icm_spi.bus)) return -ENODEV;
    uint8_t addr = reg | 0x80;   //read operation 1111 0000 
    struct spi_buf txb = {.buf = &addr, .len = 1};
    struct spi_buf rxb[2] = {{.buf = NULL, .len = 1}, {.buf = buf, .len = len}};
    const struct spi_buf_set tx = {.buffers = &txb, .count = 1};
    const struct spi_buf_set rx = {.buffers = rxb, .count = 2};
    return spi_transceive_dt(&icm_spi, &tx, &rx);
}

static int icm_set_bank(uint8_t bank) {
    return icm_spi_write(REG_BANK_SEL, &bank, 1);
}

// Bias storage (int32 for improved precision)
static int32_t gyro_bias[3] = {0, 0, 0};

// current configuration 119.5 hz, 2000 dps, and output rate is 281hz
static int icm_init(void) {
    int rc;
    uint8_t v;

    // Select User Bank 0
    v = USER_BANK_0;
    rc = icm_spi_write(REG_BANK_SEL, &v, 1);
    if (rc) return rc;

    // PWR_MGMT_1: enable PLL, wake device
    v = 0x01; 
    rc = icm_spi_write(0x06, &v, 1); 
    if (rc) return rc; 
    k_sleep(K_MSEC(10));
    v = 0x00; 
    rc = icm_spi_write(0x07, &v, 1); 
    if (rc) return rc;

    // Select User Bank 2, configure DLPF, sample rate
    v = USER_BANK_2; 
    rc = icm_spi_write(REG_BANK_SEL, &v, 1); 
    if (rc) return rc;

    // Gyro config register 
    uint8_t cur = 0;  // cur is the return 8 bit
    rc = icm_spi_read(GYRO_CONFIG_1, &cur, 1); 
    if (rc) return rc;

              // no changes to the cur | 3 bit [5:3] | 2000 dps  | enable
                // r 8 bit & 1100 0110 | 0001 000  | 0000 0100 | 0x01 
    uint8_t new_val = (cur & ~0x39) | 0x10 | 0x04 | 0x01;  
    rc = icm_spi_write(GYRO_CONFIG_1, &new_val, 1); 
    if (rc) return rc;


    v = 0x03; 
    rc = icm_spi_write(GYRO_SMPLRT_DIV, &v, 1); 
    if (rc) return rc;

    v = USER_BANK_0; 
    rc = icm_spi_write(REG_BANK_SEL, &v, 1); 
    if (rc) return rc;
    k_sleep(K_MSEC(5));
    return 0;
}

static int icm_read_burst_raw(int16_t accel[3], int16_t *temp, int16_t gyro[3]) {
    int rc = icm_set_bank(USER_BANK_0); if (rc) return rc;
    uint8_t buf[14]; 
    rc = icm_spi_read(REG_ACCEL_XOUT_H, buf, sizeof(buf)); if (rc) return rc;

    if (accel) {
        accel[0] = (int16_t)sys_get_be16(&buf[0]);
        accel[1] = (int16_t)sys_get_be16(&buf[2]);
        accel[2] = (int16_t)sys_get_be16(&buf[4]);
    }
    if (gyro) {
        gyro[0] = (int16_t)sys_get_be16(&buf[6]);
        gyro[1] = (int16_t)sys_get_be16(&buf[8]);
        gyro[2] = (int16_t)sys_get_be16(&buf[10]);


    }

     if (temp) {
        *temp = (int16_t)sys_get_be16(&buf[12]);
    }
    return 0;
}
static void mov_avg_function(q31_t * inX, q31_t * inY, q31_t * inZ, q31_t * ouX, q31_t * ouY, q31_t * ouZ, struct gyr_data * gyr){

    float norm_x = gyr->valueX / 32768.0f; // need range between [-1.0, 1.0)
    float norm_y = gyr->valueY / 32768.0f;
    float norm_z = gyr->valueZ / 32768.0f;

    norm_x = (norm_x > 1.0f) ? 1.0f : (norm_x < -1.0f) ? -1.0f : norm_x;
    norm_y = (norm_y > 1.0f) ? 1.0f : (norm_y < -1.0f) ? -1.0f : norm_y;
    norm_z = (norm_z > 1.0f) ? 1.0f : (norm_z < -1.0f) ? -1.0f : norm_z;

    // convert back to Q31
    *inX = (q31_t)(norm_x * 2147483647.0f);
    *inY = (q31_t)(norm_y * 2147483647.0f);
    *inZ = (q31_t)(norm_z * 2147483647.0f);

    arm_fir_q31(&sFIRx, inX, ouX, 1);
    arm_fir_q31(&sFIRy, inY, ouY, 1);
    arm_fir_q31(&sFIRz, inZ, ouZ, 1);
            ///  convert to [-1.0, 1.0)     then back to raw 16bit int
    // float fx = ((float)*ouX / 2147483648.0f) * 32768.0f;
    // float fy = ((float)*ouY / 2147483648.0f) * 32768.0f;
    // float fz = ((float)*ouZ / 2147483648.0f) * 32768.0f;

    float fx = ((float)*ouX / 2147483648.0f) * 16.4f;
    float fy = ((float)*ouY / 2147483648.0f) * 16.4f;
    float fz = ((float)*ouZ / 2147483648.0f) * 16.4f;

    printf("Filtered Gyro. X=%.3f Y=%.3f Z=%.3f d\n",
               (double)fx, (double)fy, (double)fz);

}

int main(void) {
    int rc = icm_init();
    if (rc != 0) { 
        printk("Init failed: %d\n", rc);
     return 0;
     }

    //************  CALIBRATION ******************/
    int64_t bias_x = 0, bias_y = 0, bias_z = 0;
    int16_t raw[3];

    printk("Calibrating");
    for (size_t i = 0; i < 1024; i++){
        
        rc = icm_read_burst_raw(NULL, NULL, raw);
        if (rc) 
        { printk("Read failed: %d\n", rc); 
            k_sleep(K_MSEC(100)); 
            continue; 
        }

        bias_x += raw[1];
        bias_y += -raw[0];
        bias_z += raw[2];

        k_msleep(4);

    }
    float fx = (float)bias_x / 1024.0f;
    float fy = (float)bias_y / 1024.0f;
    float fz = (float)bias_z / 1024.0f;

    printk("Calibrating complete");


     //************  MOVING AVERAGE FILTER ******************/
    arm_fir_init_q31(&sFIRx, TAPS, coeffis, firState_x, N_SAMPLE);
    arm_fir_init_q31(&sFIRy, TAPS, coeffis, firState_y, N_SAMPLE);
    arm_fir_init_q31(&sFIRz, TAPS, coeffis, firState_z, N_SAMPLE);

    q31_t in_x, in_y, in_z;
    q31_t ou_x, ou_y, ou_z;

    while (1) {
        int16_t gyro_raw[3];
        rc = icm_read_burst_raw(NULL, NULL, gyro_raw);
        if (rc) 
        { printk("Read failed: %d\n", rc); 
            k_sleep(K_MSEC(100)); 
            continue; 
        }
        /// Subtract with bias
        g_real_data.valueX =  gyro_raw[1] - fx;
        g_real_data.valueY = -gyro_raw[0] - fy;
        g_real_data.valueZ =  gyro_raw[2] - fz;

        // Moving avg funct to remove noise
        mov_avg_function(&in_x, &in_y,&in_z, &ou_x, &ou_y, &ou_z, &g_real_data);
        // printf("Gyro. X=%.3f Y=%.3f Z=%.3f d\n",
        //        (double)g_real_data.valueX, (double)g_real_data.valueY, (double)g_real_data.valueZ);

        k_sleep(K_MSEC(70));  
    }
    return 0;
}
