#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>

#ifdef _WIN32
#include <windows.h>
static void sleep_ms_host(unsigned int ms) { Sleep(ms); }
#else
#include <unistd.h>
static void sleep_ms_host(unsigned int ms) { usleep(ms * 1000); }
#endif

typedef struct {
    bool valid;
    const char *utc_time;
    const char *date;
    double latitude;
    double longitude;
    int satellites;
    double hdop;
    double altitude_m;
    double speed_kmh;
    double course_deg;
} gps_fix_t;

static void on_gps_update(const gps_fix_t *fix) {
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
    for (int i = 0; i < 5; i++) {
        printf("Code starts in %d second(s).\n", 5 - i);
        fflush(stdout);
        sleep_ms_host(1000);
    }

    const int total_ticks = 30; // ~12 seconds at 400 ms per tick
    for (int tick = 0; tick < total_ticks; tick++) {
        double t = tick * 0.4;

        // GPS: no lock for the first ~2 seconds, then a drifting outdoor fix
        gps_fix_t fix = {0};
        if (tick < 5) {
            fix.valid = false;
            fix.satellites = 3 + (tick % 3);
        } else {
            fix.valid = true;
            fix.utc_time = "084912.00";
            fix.date = "211226";
            fix.latitude = 13.651234 + 0.00015 * sin(t * 0.25);
            fix.longitude = 100.495678 + 0.00015 * cos(t * 0.25);
            fix.satellites = 7 + (tick % 3);
            fix.hdop = 1.15;
            fix.altitude_m = 38.2 + 0.8 * sin(t * 0.4);
            fix.speed_kmh = 1.2 + 0.6 * fabs(sin(t * 0.5));
            fix.course_deg = fmod(118.4 + t * 4.0, 360.0);
        }
        on_gps_update(&fix);

        // BNO055 Euler + calibration ramp-up
        double yaw = fmod(142.35 + t * 3.2, 360.0);
        double roll = -1.1 + 1.4 * sin(t * 0.7);
        double pitch = 3.5 + 1.1 * cos(t * 0.6);
        int sys = (tick < 3) ? 1 : 3;
        int gyro = 3;
        int accel = 3;
        int mag = (tick < 6) ? 2 : 3;

        printf("Yaw: %8.2f  Roll: %8.2f  Pitch: %8.2f | sys:%d gyro:%d accel:%d mag:%d\n",
               yaw, roll, pitch, sys, gyro, accel, mag);

        // BMP280 environmental telemetry
        double temp_c = 29.8 + 0.25 * sin(t * 0.3);
        double press_kpa = 100.91 + 0.015 * cos(t * 0.2);
        double alt_m = 35.4 + 0.6 * sin(t * 0.4);

        printf("Temp = %.2f C, Pressure = %.3f kPa, Altitude = %.1f m\n",
               temp_c, press_kpa, alt_m);

        fflush(stdout);
        sleep_ms_host(400);
    }

    return 0;
}