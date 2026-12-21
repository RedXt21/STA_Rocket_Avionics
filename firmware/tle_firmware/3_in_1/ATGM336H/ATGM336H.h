#ifndef ATGM336H_H
#define ATGM336H_H

#include <stdbool.h>
#include <stddef.h>

#define GPS_LINE_MAX    128
#define GPS_MAX_FIELDS  20

typedef struct {
    bool   valid;          // true when GGA reports a fix (quality > 0)
    double latitude;       // decimal degrees, negative = south
    double longitude;      // decimal degrees, negative = west
    double altitude_m;     // metres above mean sea level
    double hdop;           // horizontal dilution of precision
    int    satellites;     // satellites used in the solution
    double speed_kmh;      // from RMC (only updated when status is 'A')
    double course_deg;     // true course over ground, from RMC
    char   utc_time[12];   // hhmmss.sss
    char   date[8];        // ddmmyy
} gps_fix_t;

// Called after each GGA or valid RMC sentence is processed
typedef void (*gps_callback_t)(const gps_fix_t *fix, void *user);

typedef struct {
    char           line[GPS_LINE_MAX];
    size_t         line_len;
    bool           overflow;     // true while discarding an over-long line
    gps_fix_t      fix;
    gps_callback_t on_update;
    void          *user;
} gps_parser_t;

// Setup
void gps_init(gps_parser_t *p, gps_callback_t on_update, void *user);

// Feed raw bytes from any source (UART, DMA buffer, file, test data)
void gps_feed_char(gps_parser_t *p, char c);
void gps_feed(gps_parser_t *p, const void *data, size_t len);

// Read the latest merged state
const gps_fix_t *gps_get_fix(const gps_parser_t *p);

// Utilities
bool   gps_checksum_ok(const char *sentence);
double gps_nmea_to_deg(const char *value, char hemisphere);

#endif // ATGM336H_H
