#ifndef DISPLAY_H //Chong include file nay 2 lan
#define DISPLAY_H
#include <stdbool.h> //Kieu bool
#include <stdint.h> //Kieu int16_t, uint16_t
#include "system_configuration.h" //Kieu system_configuration_t
typedef struct{
  bool dht22_valid; //DHT22 co du lieu hop le
  int16_t dht22_temperature_tenths; //Nhiet do DHT22 nhan 10
  uint16_t dht22_humidity_tenths; //Do am DHT22 nhan 10
  bool aht20_valid; //AHT20 co du lieu hop le
  int16_t aht20_temperature_tenths; //Nhiet do AHT20 nhan 10
  uint16_t aht20_humidity_tenths; //Do am AHT20 nhan 10
} display_values_t; //So do moi nhat cua 2 cam bien
void display_init(void); //Khoi tao LCD, hien man hinh cho
void display_update(const display_values_t *values, const system_configuration_t *configuration); //Ve lai toan bo man hinh theo cau hinh
void display_show_error(const char *message); //Hien thong bao loi o dong cuoi
#endif
