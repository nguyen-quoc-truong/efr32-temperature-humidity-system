#ifndef DISPLAY_H //Chong include file nay 2 lan
#define DISPLAY_H
#include <stdbool.h> //Kieu bool
#include <stdint.h> //Kieu int16_t, uint16_t, uint32_t
typedef struct {
  bool dht22_valid; //DHT22 co du lieu hop le
  int16_t dht22_temperature_tenths; //Nhiet do DHT22 nhan 10
  uint16_t dht22_humidity_tenths; //Do am DHT22 nhan 10
  bool aht20_valid; //AHT20 co du lieu hop le
  int16_t aht20_temperature_tenths; //Nhiet do AHT20 nhan 10
  uint16_t aht20_humidity_tenths; //Do am AHT20 nhan 10
  uint32_t period_milliseconds; //Chu ky doc cam bien
  uint32_t filter_window; //So mau loc trung binh
} display_values_t; //Tat ca gia tri can hien tren LCD
void display_init(void); //Khoi tao LCD, hien man hinh cho
void display_update(const display_values_t *values); //Ve lai toan bo man hinh
void display_show_error(const char *message); //Hien thong bao loi o dong cuoi
#endif
