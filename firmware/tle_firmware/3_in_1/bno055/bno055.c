#include <string.h>
#include "bno055.h"
#include "pico/stdlib.h"
#include "hardware/gpio.h"

/* Register map */
#define REG_CHIP_ID          0x00
#define REG_ACC_DATA         0x08
#define REG_GYR_DATA         0x14
#define REG_EUL_DATA         0x1A
#define REG_QUA_DATA         0x20
#define REG_TEMP             0x34
#define REG_CALIB_STAT       0x35
#define REG_ACC_OFFSET       0x55
#define REG_UNIT_SEL         0x3B
#define REG_TEMP_SOURCE      0x40
#define REG_AXIS_MAP_CONFIG  0x41
#define REG_AXIS_MAP_SIGN    0x42
#define REG_OPR_MODE         0x3D
#define REG_PWR_MODE         0x3E
#define REG_SYS_TRIGGER      0x3F

/* Return early on any failed step */
#define TRY(expr) do { bno055_status_t _s = (expr); if (_s != BNO055_OK) return _s; } while (0)

static bno055_status_t write_reg(bno055_t *dev, uint8_t reg, uint8_t val) {
    uint8_t buf[2] = { reg, val };
    return i2c_write_blocking(dev->i2c, dev->addr, buf, 2, false) == 2
           ? BNO055_OK : BNO055_ERR_I2C;
}

static bno055_status_t read_regs(bno055_t *dev, uint8_t reg, uint8_t *out, size_t len) {
    if (i2c_write_blocking(dev->i2c, dev->addr, &reg, 1, true) != 1)
        return BNO055_ERR_I2C;
    if (i2c_read_blocking(dev->i2c, dev->addr, out, len, false) != (int)len)
        return BNO055_ERR_I2C;
    return BNO055_OK;
}

/* Sensor values are little-endian signed 16-bit */
static int16_t le16(const uint8_t *p) {
    return (int16_t)((uint16_t)p[1] << 8 | p[0]);
}

bno055_status_t bno055_init(bno055_t *dev) {
    i2c_init(dev->i2c, dev->baudrate);
    gpio_set_function(dev->sda_pin, GPIO_FUNC_I2C);
    gpio_set_function(dev->scl_pin, GPIO_FUNC_I2C);
    gpio_pull_up(dev->sda_pin);
    gpio_pull_up(dev->scl_pin);

    sleep_ms(1000); /* boot time */

    TRY(bno055_set_mode(dev, BNO055_MODE_CONFIG));

    uint8_t id;
    TRY(read_regs(dev, REG_CHIP_ID, &id, 1));
    if (id != BNO055_CHIP_ID_VALUE)
        return BNO055_ERR_CHIP_ID;

    TRY(write_reg(dev, REG_SYS_TRIGGER, 0x00));     /* internal oscillator */
    TRY(write_reg(dev, REG_PWR_MODE, 0x00));        /* normal power mode */
    sleep_ms(50);

    TRY(write_reg(dev, REG_AXIS_MAP_CONFIG, 0x24)); /* default axis mapping */
    TRY(write_reg(dev, REG_AXIS_MAP_SIGN, 0x00));   /* default axis signs */
    TRY(write_reg(dev, REG_TEMP_SOURCE, 0x00));     /* gyro temperature source */
    TRY(write_reg(dev, REG_UNIT_SEL, 0x00));        /* m/s², °/s, degrees, °C */
    sleep_ms(30);

    return BNO055_OK;
}

bno055_status_t bno055_set_mode(bno055_t *dev, bno055_mode_t mode) {
    TRY(write_reg(dev, REG_OPR_MODE, (uint8_t)mode));
    sleep_ms(100); /* mode switch time per datasheet */
    dev->mode = mode;
    return BNO055_OK;
}

bno055_status_t bno055_get_calibration(bno055_t *dev, bno055_calib_t *calib) {
    uint8_t raw;
    TRY(read_regs(dev, REG_CALIB_STAT, &raw, 1));
    calib->sys   = (raw >> 6) & 0x03;
    calib->gyro  = (raw >> 4) & 0x03;
    calib->accel = (raw >> 2) & 0x03;
    calib->mag   =  raw       & 0x03;
    return BNO055_OK;
}

bno055_status_t bno055_read_calibration_profile(bno055_t *dev, uint8_t out[BNO055_CALIB_LEN]) {
    return read_regs(dev, REG_ACC_OFFSET, out, BNO055_CALIB_LEN);
}

bno055_status_t bno055_write_calibration_profile(bno055_t *dev, const uint8_t data[BNO055_CALIB_LEN]) {
    uint8_t buf[BNO055_CALIB_LEN + 1];
    buf[0] = REG_ACC_OFFSET;
    memcpy(&buf[1], data, BNO055_CALIB_LEN);

    bno055_mode_t prev = dev->mode;
    TRY(bno055_set_mode(dev, BNO055_MODE_CONFIG)); /* offsets are only writable in config mode */

    if (i2c_write_blocking(dev->i2c, dev->addr, buf, sizeof buf, false) != (int)sizeof buf)
        return BNO055_ERR_I2C;

    return bno055_set_mode(dev, prev);
}

bno055_status_t bno055_read_accel(bno055_t *dev, bno055_vec3_t *accel) {
    uint8_t r[6];
    TRY(read_regs(dev, REG_ACC_DATA, r, 6));
    accel->x = le16(&r[0]) / 100.0f;   /* 100 LSB per m/s² */
    accel->y = le16(&r[2]) / 100.0f;
    accel->z = le16(&r[4]) / 100.0f;
    return BNO055_OK;
}

bno055_status_t bno055_read_gyro(bno055_t *dev, bno055_vec3_t *gyro) {
    uint8_t r[6];
    TRY(read_regs(dev, REG_GYR_DATA, r, 6));
    gyro->x = le16(&r[0]) / 16.0f;     /* 16 LSB per °/s */
    gyro->y = le16(&r[2]) / 16.0f;
    gyro->z = le16(&r[4]) / 16.0f;
    return BNO055_OK;
}

bno055_status_t bno055_read_euler(bno055_t *dev, bno055_euler_t *euler) {
    uint8_t r[6];
    TRY(read_regs(dev, REG_EUL_DATA, r, 6));
    euler->heading = le16(&r[0]) / 16.0f;  /* 16 LSB per degree */
    euler->roll    = le16(&r[2]) / 16.0f;
    euler->pitch   = le16(&r[4]) / 16.0f;
    return BNO055_OK;
}

bno055_status_t bno055_read_quaternion(bno055_t *dev, bno055_quat_t *quat) {
    uint8_t r[8];
    TRY(read_regs(dev, REG_QUA_DATA, r, 8));
    quat->w = le16(&r[0]) / 16384.0f;     /* 2^14 LSB per unit */
    quat->x = le16(&r[2]) / 16384.0f;
    quat->y = le16(&r[4]) / 16384.0f;
    quat->z = le16(&r[6]) / 16384.0f;
    return BNO055_OK;
}

bno055_status_t bno055_read_temp(bno055_t *dev, int8_t *temp_c) {
    uint8_t r;
    TRY(read_regs(dev, REG_TEMP, &r, 1));
    *temp_c = (int8_t)r;
    return BNO055_OK;
}
