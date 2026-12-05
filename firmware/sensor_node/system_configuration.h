#ifndef SYSTEM_CONFIGURATION_H //Chong include file nay 2 lan
#define SYSTEM_CONFIGURATION_H
#include <stdint.h> //Kieu uint32_t
typedef enum{
  SENSOR_MODE_ALL, //Do ca 2 cam bien
  SENSOR_MODE_DHT22, //Chi do DHT22
  SENSOR_MODE_AHT20 //Chi do AHT20
} sensor_mode_t; //Thong tin can lay: cam bien nao duoc do
typedef enum{
  DISPLAY_MODE_ALL, //LCD hien ca nhiet do va do am
  DISPLAY_MODE_TEMPERATURE, //LCD chi hien nhiet do
  DISPLAY_MODE_HUMIDITY //LCD chi hien do am
} display_mode_t; //Che do hien thi tren LCD
typedef struct{
  uint32_t period_milliseconds; //Chu ky doc cam bien
  uint32_t advertising_interval_milliseconds; //Chu ky quang ba BLE
  uint32_t filter_window; //So mau loc trung binh
  sensor_mode_t sensor_mode; //Cam bien nao duoc do
  display_mode_t display_mode; //LCD hien dai luong nao
} system_configuration_t; //Toan bo cau hinh PC co the doi
#endif
