#include "bmp280.h"

#include <math.h>
#include <stddef.h>
#include "pico/stdlib.h"

#define REG_ID           0xD0
#define REG_RESET        0xE0
#define REG_CONFIG       0xF5
#define REG_CTRL_MEAS    0xF4
#define REG_PRESS_MSB    0xF7
#define REG_CALIB_START  0x88

#define BMP280_CHIP_ID   0x58
#define BMP280_RESET_CMD 0xB6

static bool reg_write(bmp280_t *dev, uint8_t reg, uint8_t val) {
    uint8_t buf[2] = { reg, val };
    return i2c_write_blocking(dev->i2c, dev->addr, buf, 2, false) == 2;
}

static bool reg_read(bmp280_t *dev, uint8_t reg, uint8_t *dst, size_t len) {
    // keep master control between the register pointer write and the read
    if (i2c_write_blocking(dev->i2c, dev->addr, &reg, 1, true) != 1) {
        return false;
    }
    return i2c_read_blocking(dev->i2c, dev->addr, dst, len, false) == (int)len;
}

static int32_t compensate_temp(bmp280_t *dev, int32_t adc_t) {
    const bmp280_calib_t *k = &dev->calib;
    int32_t var1 = (((adc_t >> 3) - ((int32_t)k->dig_t1 << 1)) * k->dig_t2) >> 11;
    int32_t var2 = ((((adc_t >> 4) - k->dig_t1) * ((adc_t >> 4) - k->dig_t1)) >> 12)
                   * k->dig_t3 >> 14;
    dev->t_fine = var1 + var2;
    return (dev->t_fine * 5 + 128) >> 8;  // hundredths of a degree C
}

static uint32_t compensate_pressure(const bmp280_t *dev, int32_t adc_p) {
    const bmp280_calib_t *k = &dev->calib;

    int32_t var1 = (dev->t_fine >> 1) - 64000;
    int32_t var2 = (((var1 >> 2) * (var1 >> 2)) >> 11) * k->dig_p6;
    var2 += (var1 * k->dig_p5) << 1;
    var2 = (var2 >> 2) + ((int32_t)k->dig_p4 << 16);
    var1 = (((k->dig_p3 * (((var1 >> 2) * (var1 >> 2)) >> 13)) >> 3)
            + ((k->dig_p2 * var1) >> 1)) >> 18;
    var1 = ((32768 + var1) * k->dig_p1) >> 15;
    if (var1 == 0) {
        return 0;  // avoid division by zero
    }

    uint32_t p = ((uint32_t)(1048576 - adc_p) - (uint32_t)(var2 >> 12)) * 3125u;
    if (p < 0x80000000u) {
        p = (p << 1) / (uint32_t)var1;
    } else {
        p = (p / (uint32_t)var1) * 2u;
    }

    var1 = (k->dig_p9 * (int32_t)(((p >> 3) * (p >> 3)) >> 13)) >> 12;
    var2 = ((int32_t)(p >> 2) * k->dig_p8) >> 13;
    return (uint32_t)((int32_t)p + ((var1 + var2 + k->dig_p7) >> 4));
}

bool bmp280_init(bmp280_t *dev, i2c_inst_t *i2c, uint8_t addr) {
    dev->i2c = i2c;
    dev->addr = addr;
    dev->t_fine = 0;

    uint8_t id = 0;
    if (!reg_read(dev, REG_ID, &id, 1) || id != BMP280_CHIP_ID) {
        return false;
    }

    // power-on-reset, then wait for the NVM copy to finish
    if (!reg_write(dev, REG_RESET, BMP280_RESET_CMD)) {
        return false;
    }
    sleep_ms(10);

    // read 24 bytes of calibration data (0x88..0x9F)
    uint8_t c[24];
    if (!reg_read(dev, REG_CALIB_START, c, sizeof c)) {
        return false;
    }

    bmp280_calib_t *k = &dev->calib;
    k->dig_t1 = (uint16_t)((c[1] << 8) | c[0]);
    k->dig_t2 = (int16_t) ((c[3] << 8) | c[2]);
    k->dig_t3 = (int16_t) ((c[5] << 8) | c[4]);
    k->dig_p1 = (uint16_t)((c[7] << 8) | c[6]);
    k->dig_p2 = (int16_t) ((c[9] << 8) | c[8]);
    k->dig_p3 = (int16_t) ((c[11] << 8) | c[10]);
    k->dig_p4 = (int16_t) ((c[13] << 8) | c[12]);
    k->dig_p5 = (int16_t) ((c[15] << 8) | c[14]);
    k->dig_p6 = (int16_t) ((c[17] << 8) | c[16]);
    k->dig_p7 = (int16_t) ((c[19] << 8) | c[18]);
    k->dig_p8 = (int16_t) ((c[21] << 8) | c[20]);
    k->dig_p9 = (int16_t) ((c[23] << 8) | c[22]);

    // standby 500 ms, IIR filter x16
    uint8_t config = (0x04 << 5) | (0x05 << 2);
    // temp oversampling x1, pressure oversampling x4, normal mode
    uint8_t ctrl_meas = (0x01 << 5) | (0x03 << 2) | 0x03;

    return reg_write(dev, REG_CONFIG, config) &&
           reg_write(dev, REG_CTRL_MEAS, ctrl_meas);
}

bool bmp280_read(bmp280_t *dev, float *temperature_c, float *pressure_pa) {
    uint8_t b[6];
    if (!reg_read(dev, REG_PRESS_MSB, b, sizeof b)) {
        return false;
    }

    int32_t raw_p = (b[0] << 12) | (b[1] << 4) | (b[2] >> 4);
    int32_t raw_t = (b[3] << 12) | (b[4] << 4) | (b[5] >> 4);

    // temperature must be compensated first, it sets t_fine for pressure
    int32_t t = compensate_temp(dev, raw_t);
    *temperature_c = t / 100.0f;
    *pressure_pa = (float)compensate_pressure(dev, raw_p);
    return true;
}

float bmp280_altitude_m(float pressure_pa, float sea_level_pa) {
    return 44330.0f * (1.0f - powf(pressure_pa / sea_level_pa, 0.1903f));
}
