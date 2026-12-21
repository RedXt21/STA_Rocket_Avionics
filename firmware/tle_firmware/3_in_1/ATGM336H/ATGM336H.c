#include "ATGM336H.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// XOR of all characters between '$' and '*'
static uint8_t nmea_checksum_calc(const char *s) {
    uint8_t c = 0;
    while (*s && *s != '*') c ^= (uint8_t)*s++;
    return c;
}

bool gps_checksum_ok(const char *s) {
    if (s[0] != '$') return false;
    const char *star = strchr(s, '*');
    if (!star || strlen(star) < 3) return false;
    uint8_t given = (uint8_t)strtol(star + 1, NULL, 16);
    return nmea_checksum_calc(s + 1) == given;
}

double gps_nmea_to_deg(const char *value, char hemisphere) {
    if (value[0] == '\0') return 0.0;
    double raw = atof(value);             // ddmm.mmmm or dddmm.mmmm
    int    deg = (int)(raw / 100.0);
    double min = raw - deg * 100.0;
    double dec = deg + min / 60.0;
    if (hemisphere == 'S' || hemisphere == 'W') dec = -dec;
    return dec;
}

static void copy_str(char *dst, size_t dst_size, const char *src) {
    strncpy(dst, src, dst_size - 1);
    dst[dst_size - 1] = '\0';
}

// Splits in place. Empty fields are kept as "".
static size_t split_fields(char *s, char *fields[], size_t max) {
    size_t n = 0;
    fields[n++] = s;
    for (char *p = s; *p; p++) {
        if (*p == ',') {
            *p = '\0';
            if (n < max) fields[n++] = p + 1;
        }
    }
    return n;
}

static void notify(gps_parser_t *p) {
    if (p->on_update) p->on_update(&p->fix, p->user);
}

// $GNGGA,time,lat,N/S,lon,E/W,fix,sats,hdop,alt,M,...
static void handle_gga(gps_parser_t *p, char *f[], size_t n) {
    if (n < 10) return;

    copy_str(p->fix.utc_time, sizeof p->fix.utc_time, f[1]);
    p->fix.satellites = atoi(f[7]);
    p->fix.valid      = atoi(f[6]) > 0;

    if (p->fix.valid) {
        p->fix.latitude  = gps_nmea_to_deg(f[2], f[3][0]);
        p->fix.longitude = gps_nmea_to_deg(f[4], f[5][0]);
        p->fix.hdop      = atof(f[8]);
        p->fix.altitude_m = atof(f[9]);
    }
    notify(p);
}

// $GNRMC,time,status,lat,N/S,lon,E/W,speed(knots),course,date,...
static void handle_rmc(gps_parser_t *p, char *f[], size_t n) {
    if (n < 10) return;
    if (f[2][0] != 'A') return;   // 'A' = valid, 'V' = void

    copy_str(p->fix.utc_time, sizeof p->fix.utc_time, f[1]);
    copy_str(p->fix.date,     sizeof p->fix.date,     f[9]);
    p->fix.speed_kmh  = atof(f[7]) * 1.852;   // knots -> km/h
    p->fix.course_deg = atof(f[8]);
    notify(p);
}

static void process_sentence(gps_parser_t *p, const char *sentence) {
    if (!gps_checksum_ok(sentence)) return;

    // split_fields modifies the buffer, so work on a copy
    char buf[GPS_LINE_MAX];
    copy_str(buf, sizeof buf, sentence);

    char *star = strchr(buf, '*');
    if (star) *star = '\0';       // drop checksum

    char *fields[GPS_MAX_FIELDS];
    size_t n = split_fields(buf, fields, GPS_MAX_FIELDS);

    // sentence[1..2] = talker ID (GP, GN, GB...), sentence[3..5] = type
    if (strncmp(sentence + 3, "GGA", 3) == 0)      handle_gga(p, fields, n);
    else if (strncmp(sentence + 3, "RMC", 3) == 0) handle_rmc(p, fields, n);
}

void gps_init(gps_parser_t *p, gps_callback_t on_update, void *user) {
    memset(p, 0, sizeof *p);
    p->on_update = on_update;
    p->user      = user;
}

void gps_feed_char(gps_parser_t *p, char c) {
    if (c == '\r') return;

    if (c == '\n') {
        if (!p->overflow && p->line_len > 0) {
            p->line[p->line_len] = '\0';
            process_sentence(p, p->line);
        }
        p->line_len = 0;
        p->overflow = false;
        return;
    }

    if (p->overflow) return;      // discard until the next newline

    if (p->line_len < GPS_LINE_MAX - 1) {
        p->line[p->line_len++] = c;
    } else {
        p->overflow = true;
        p->line_len = 0;
    }
}

void gps_feed(gps_parser_t *p, const void *data, size_t len) {
    const char *b = data;
    for (size_t i = 0; i < len; i++) gps_feed_char(p, b[i]);
}

const gps_fix_t *gps_get_fix(const gps_parser_t *p) {
    return &p->fix;
}
