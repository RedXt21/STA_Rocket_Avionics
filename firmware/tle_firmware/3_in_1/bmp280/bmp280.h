#ifndef BMP280_H
#define BMP280_H

#include <stdbool.h>
#include <stdint.h>
#include "hardware/i2c.h"

#define BMP280_ADDR_DEFAULT 0x76  // SDO low
#define BMP280_ADDR_ALT     0x77  // SDO high

typedef struct {
    uint16_t dig_t1;
    int16_t  dig_t2;
    int16_t  dig_t3;
    uint16_t dig_p1;
    int16_t  dig_p2;
    int16_t  dig_p3;
    int16_t  dig_p4;
    int16_t  dig_p5;
    int16_t  dig_p6;
    int16_t  dig_p7;
    int16_t  dig_p8;
    int16_t  dig_p9;
} bmp280_calib_t;

typedef struct {
    i2c_inst_t    *i2c;
    uint8_t        addr;
    bmp280_calib_t calib;
    int32_t        t_fine;
} bmp280_t;

// Returns false if the chip is not found or I2C fails.
bool bmp280_init(bmp280_t *dev, i2c_inst_t *i2c, uint8_t addr);

// Reads and compensates one sample. Temperature in C, pressure in Pa.
bool bmp280_read(bmp280_t *dev, float *temperature_c, float *pressure_pa);

float bmp280_altitude_m(float pressure_pa, float sea_level_pa);

#endif
