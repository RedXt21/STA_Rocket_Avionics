#include <stdio.h>
#include "pico/stdlib.h"
#include "bno055.h"
#include "bmp280.h"
#include "ATGM336H.h"

#define I2C_PORT i2c1
#define I2C_SDA  10  // same pins as your original example
#define I2C_SCL  11

#define GPS_UART    uart0
#define GPS_BAUD    9600
#define GPS_TX_PIN  0
#define GPS_RX_PIN  1

#define LED_PIN 25

static void on_gps_update(const gps_fix_t *fix, void *user) {
    (void)user;
    if (!fix->valid) {
        printf("No fix yet (satellites: %d)\n", fix->satellites);
        return;
    }
    printf("Time %s  Date %s  Lat %.6f  Lon %.6f  Sats %d  HDOP %.2f  Alt %.1f m  Speed %.2f km/h  Course %.1f\n",
           fix->utc_time, fix->date,
           fix->latitude, fix->longitude,
           fix->satellites, fix->hdop, fix->altitude_m,
           fix->speed_kmh, fix->course_deg);
}


int main(void) {
    stdio_init_all();

    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);
    for (int i = 0; i < 5; i++) {
        printf("Code starts in %d second(s).\n", 5 - i);
        gpio_put(LED_PIN, 1);
        sleep_ms(400);
        gpio_put(LED_PIN, 0);
        sleep_ms(600);
    }

    bno055_t imu = {
        .i2c      = i2c0,
        .sda_pin  = 4,
        .scl_pin  = 5,
        .baudrate = 400 * 1000,
        .addr     = BNO055_DEFAULT_ADDR,
    };

    if (bno055_init(&imu) != BNO055_OK) {
        printf("BNO055 not found. Check connection!\n");
        while (1) {
            printf("ffff\n");
            sleep_ms(5000);
        }
    }

    uart_init(GPS_UART, GPS_BAUD);
    gpio_set_function(GPS_TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(GPS_RX_PIN, GPIO_FUNC_UART);

    static gps_parser_t gps;
    gps_init(&gps, on_gps_update, NULL);

    bno055_set_mode(&imu, BNO055_MODE_NDOF);

    i2c_init(I2C_PORT, 400 * 1000);
    gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA);
    gpio_pull_up(I2C_SCL);


    bmp280_t sensor;
    if (!bmp280_init(&sensor, I2C_PORT, BMP280_ADDR_DEFAULT)) {
        printf("BMP280 not found or init failed\n");
        while (1) {
            printf("ffff\n");
            tight_loop_contents();
        }
    }

    int timer_us_og = time_us_64();

    while (1) {
        bno055_calib_t cal;
        bno055_euler_t e;

        while (uart_is_readable(GPS_UART)) {
            gps_feed_char(&gps, (char)uart_getc(GPS_UART));
            //printf("rg\n");
        }

        int timer = time_us_64() - timer_us_og;
        //printf("kuy\n");
        while (timer > 400000) {
//////////

        if (bno055_get_calibration(&imu, &cal) == BNO055_OK &&
            bno055_read_euler(&imu, &e) == BNO055_OK) {
            printf("Yaw: %8.2f  Roll: %8.2f  Pitch: %8.2f | sys:%d gyro:%d accel:%d mag:%d\n",
                   e.heading, e.roll, e.pitch, cal.sys, cal.gyro, cal.accel, cal.mag);
        }

//////////

        float temp_c, press_pa;
        if (bmp280_read(&sensor, &temp_c, &press_pa)) {
            float alt = bmp280_altitude_m(press_pa, 101325.0f);
            printf("Temp = %.2f C, Pressure = %.3f kPa, Altitude = %.1f m\n",
                   temp_c, press_pa / 1000.0f, alt);
        } else {
            printf("Read failed\n");
        }
        timer_us_og = time_us_64();
        break;
    }

    
    }
}
