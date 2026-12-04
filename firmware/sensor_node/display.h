#ifndef DISPLAY_H //Chong include file nay 2 lan
#define DISPLAY_H

#include <stdint.h> //Kieu int16_t, uint16_t, uint32_t
#include <stdbool.h> //Kieu bool

void display_init(void); //Bat nguon va khoi tao LCD
void display_show_measurement(int16_t temperature_tenths, uint16_t humidity_tenths, uint32_t period_milliseconds, uint32_t filter_window);
void display_show_error(const char *message); //Hien thong bao loi o dong 11

#endif
