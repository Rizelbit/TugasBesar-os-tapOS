#include "header/driver/cmos.h"
#include "header/cpu/portio.h"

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
}