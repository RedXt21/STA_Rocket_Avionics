#ifndef BNO055_H
#define BNO055_H

#include <stdint.h>
#include "hardware/i2c.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BNO055_DEFAULT_ADDR   0x28
#define BNO055_CHIP_ID_VALUE  0xA0
#define BNO055_CALIB_LEN      22

typedef enum {
    BNO055_OK = 0,
    BNO055_ERR_I2C,
    BNO055_ERR_CHIP_ID,
} bno055_status_t;

typedef enum {
    BNO055_MODE_CONFIG  = 0x00,
    BNO055_MODE_GYRONLY = 0x03,
    BNO055_MODE_NDOF    = 0x0C,
} bno055_mode_t;

typedef struct {
    i2c_inst_t *i2c;
    uint        sda_pin;
    uint        scl_pin;
    uint        baudrate;
    uint8_t     addr;       /* usually BNO055_DEFAULT_ADDR */
    bno055_mode_t mode;     /* tracked internally, set by init/set_mode */
} bno055_t;

typedef struct { uint8_t sys, gyro, accel, mag; } bno055_calib_t;
typedef struct { float x, y, z; } bno055_vec3_t;
typedef struct { float w, x, y, z; } bno055_quat_t;
typedef struct { float heading, roll, pitch; } bno055_euler_t;

bno055_status_t bno055_init(bno055_t *dev);
bno055_status_t bno055_set_mode(bno055_t *dev, bno055_mode_t mode);

bno055_status_t bno055_get_calibration(bno055_t *dev, bno055_calib_t *calib);
bno055_status_t bno055_read_calibration_profile(bno055_t *dev, uint8_t out[BNO055_CALIB_LEN]);
bno055_status_t bno055_write_calibration_profile(bno055_t *dev, const uint8_t data[BNO055_CALIB_LEN]);

bno055_status_t bno055_read_accel(bno055_t *dev, bno055_vec3_t *accel);
bno055_status_t bno055_read_gyro(bno055_t *dev, bno055_vec3_t *gyro);
bno055_status_t bno055_read_euler(bno055_t *dev, bno055_euler_t *euler);
bno055_status_t bno055_read_quaternion(bno055_t *dev, bno055_quat_t *quat);
bno055_status_t bno055_read_temp(bno055_t *dev, int8_t *temp_c);

#ifdef __cplusplus
}
#endif

#endif /* BNO055_H */
