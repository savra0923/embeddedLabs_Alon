#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <linux/i2c.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

#define I2C_DEV "/dev/i2c-1"
#define BME280_ADDR 0x76

static int read_regs(int fd, uint8_t reg, uint8_t *data, uint16_t len)
{
    struct i2c_msg msgs[2] = {
        {.addr = BME280_ADDR, .flags = 0, .len = 1, .buf = &reg },
        {.addr = BME280_ADDR, .flags = I2C_M_RD, .len = len, .buf = data }
    };
    struct i2c_rdwr_ioctl_data transfer = {.msgs = msgs, .nmsgs = 2};

    return ioctl(fd, I2C_RDWR, &transfer);
}

static int write_reg(int fd, uint8_t reg, uint8_t value)
{
    uint8_t data[2] = {reg, value};

    if(write(fd, data, sizeof(data)) != (ssize_t)sizeof(data))
        return -1;
    return 0;
}

static uint16_t u16_le(const uint8_t *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static int16_t s16_le(const uint8_t *p)
{
    return (int16_t)u16_le(p);
}

int main(void)
{
    int fd = open(I2C_DEV, O_RDWR);
    if(fd < 0) 
    {
        perror("open " I2C_DEV);
        return EXIT_FAILURE;
    }

    if(ioctl(fd, I2C_SLAVE, BME280_ADDR) < 0) 
    {
        perror("select BME280 I2C address");
        close(fd);
        return EXIT_FAILURE;
    }

    uint8_t chip_id;
    if(read_regs(fd, 0xD0, &chip_id, 1) < 0) 
    {
        perror("read BME280 chip ID");
        close(fd);
        return EXIT_FAILURE;
    }
    if(chip_id != 0x60) 
    {
        fprintf(stderr, "Unexpected chip ID 0x%02X (expected 0x60). Check that this is a BME280 and its I2C address.\n", chip_id);
        close(fd);
        return EXIT_FAILURE;
    }

    uint8_t calib[6];
    if(read_regs(fd, 0x88, calib, sizeof(calib)) < 0) 
    {
        perror("read temperature calibration");
        close(fd);
        return EXIT_FAILURE;
    }
    uint16_t dig_T1 = u16_le(&calib[0]);
    int16_t dig_T2 = s16_le(&calib[2]);
    int16_t dig_T3 = s16_le(&calib[4]);

    if(write_reg(fd, 0xF4, 0x21) < 0) 
    {
        perror("start BME280 temperature measurement");
        close(fd);
        return EXIT_FAILURE;
    }

    struct timespec pause = {.tv_sec = 0, .tv_nsec = 10000000L};
    uint8_t status = 0;
    int ready = 0;
    for(int attempt = 0; attempt < 100; ++attempt) 
    {
        if(read_regs(fd, 0xF3, &status, 1) < 0) 
        {
            perror("read BME280 status");
            close(fd);
            return EXIT_FAILURE;
        }
        if((status & 0x08) == 0)
        {
            ready = 1;
            break;
        }
        (void)nanosleep(&pause, NULL);
    }
    if(!ready) 
    {
        fprintf(stderr, "Timed out waiting for BME280 measurement\n");
        close(fd);
        return EXIT_FAILURE;
    }
    uint8_t raw[3];
    if (read_regs(fd, 0xFA, raw, sizeof(raw)) < 0) 
    {
        perror("read BME280 temperature");
        close(fd);
        return EXIT_FAILURE;
    }
    int32_t adc_T = ((int32_t)raw[0] << 12) | ((int32_t)raw[1] << 4) | ((int32_t)raw[2] >> 4);

    int32_t var1 = ((((adc_T >> 3) - ((int32_t)dig_T1 << 1))) * (int32_t)dig_T2) >> 11;
    int32_t delta = (adc_T >> 4) - (int32_t)dig_T1;
    int32_t var2 = (((delta * delta) >> 12) * (int32_t)dig_T3) >> 14;
    int32_t t_fine = var1 + var2;
    int32_t temp_c_x100 = (t_fine * 5 + 128) >> 8;

    printf("BME280 chip ID: 0x%02X\n", chip_id);
    printf("Temperature: %d.%02d C\n", temp_c_x100 / 100, abs(temp_c_x100 % 100));

    close(fd);
    return EXIT_SUCCESS;
}
