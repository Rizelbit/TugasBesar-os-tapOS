#include "header/driver/cmos.h"
#include "header/cpu/portio.h"
#include <stdbool.h>

#define TIMEZONE_OFFSET_HOURS 7  // WIB (UTC+7)

#define CMOS_ADDRESS 0x70
#define CMOS_DATA    0x71

int get_update_in_progress_flag() {
    out(CMOS_ADDRESS, 0x0A);
    return (in(CMOS_DATA) & 0x80);
}

uint8_t get_rtc_register(int reg) {
    out(CMOS_ADDRESS, reg);
    return in(CMOS_DATA);
}

static bool is_leap_year(uint16_t year) {
    return (year % 400 == 0) || ((year % 4 == 0) && (year % 100 != 0));
}

static uint8_t days_in_month(uint8_t month, uint16_t year) {
    switch (month) {
        case 1: case 3: case 5: case 7: case 8: case 10: case 12:
            return 31;
        case 4: case 6: case 9: case 11:
            return 30;
        case 2:
            return is_leap_year(year) ? 29 : 28;
        default:
            return 30;
    }
}

static void adjust_timezone(struct CMOSMessage *time_out, int8_t offset_hours) {
    int16_t hour = (int16_t) time_out->hour + offset_hours;

    while (hour >= 24) {
        hour -= 24;
        time_out->day++;
        if (time_out->day > days_in_month(time_out->month, time_out->year)) {
            time_out->day = 1;
            time_out->month++;
            if (time_out->month > 12) {
                time_out->month = 1;
                time_out->year++;
            }
        }
    }

    while (hour < 0) {
        hour += 24;
        if (time_out->day == 1) {
            if (time_out->month == 1) {
                time_out->month = 12;
                time_out->year--;
            } else {
                time_out->month--;
            }
            time_out->day = days_in_month(time_out->month, time_out->year);
        } else {
            time_out->day--;
        }
    }

    time_out->hour = (uint8_t) hour;
}

void cmos_read(struct CMOSMessage *time_out) {
    uint8_t last_second, last_minute, last_hour, last_day, last_month, last_year;
    uint8_t registerB;

    while (get_update_in_progress_flag());

    time_out->second = get_rtc_register(0x00);
    time_out->minute = get_rtc_register(0x02);
    time_out->hour   = get_rtc_register(0x04);
    time_out->day    = get_rtc_register(0x07);
    time_out->month  = get_rtc_register(0x08);
    time_out->year   = get_rtc_register(0x09);

    do {
        last_second = time_out->second;
        last_minute = time_out->minute;
        last_hour   = time_out->hour;
        last_day    = time_out->day;
        last_month  = time_out->month;
        last_year   = time_out->year;

        while (get_update_in_progress_flag());

        time_out->second = get_rtc_register(0x00);
        time_out->minute = get_rtc_register(0x02);
        time_out->hour   = get_rtc_register(0x04);
        time_out->day    = get_rtc_register(0x07);
        time_out->month  = get_rtc_register(0x08);
        time_out->year   = get_rtc_register(0x09);
    } while (
        (last_second != time_out->second) || (last_minute != time_out->minute) ||
        (last_hour   != time_out->hour)   || (last_day    != time_out->day)    ||
        (last_month  != time_out->month)  || (last_year   != time_out->year)
    );

    registerB = get_rtc_register(0x0B);

    // Convert BCD to Binary
    if (!(registerB & 0x04)) {
        time_out->second = (time_out->second & 0x0F) + ((time_out->second / 16) * 10);
        time_out->minute = (time_out->minute & 0x0F) + ((time_out->minute / 16) * 10);
        time_out->hour   = ((time_out->hour & 0x0F) + (((time_out->hour & 0x70) / 16) * 10)) | (time_out->hour & 0x80);
        time_out->day    = (time_out->day & 0x0F) + ((time_out->day / 16) * 10);
        time_out->month  = (time_out->month & 0x0F) + ((time_out->month / 16) * 10);
        time_out->year   = (time_out->year & 0x0F) + ((time_out->year / 16) * 10);
    }

    if (!(registerB & 0x02) && (time_out->hour & 0x80)) {
        time_out->hour = ((time_out->hour & 0x7F) + 12) % 24;
    }

    time_out->year += 2000;

    adjust_timezone(time_out, TIMEZONE_OFFSET_HOURS);
}