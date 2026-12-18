#ifndef SYSTEM_CONFIGURATION_H //Chong include file nay 2 lan
#define SYSTEM_CONFIGURATION_H
#include <stdint.h> //Kieu uint32_t
#define SENSOR_PERIOD_DEFAULT_MILLISECONDS 2000 //Chu ky doc mac dinh
#define SENSOR_PERIOD_MINIMUM_MILLISECONDS 2000 //DHT22 can toi thieu 2 s giua 2 lan doc
#define SENSOR_PERIOD_MAXIMUM_MILLISECONDS 60000 //Chu ky doc toi da 60 s
#define ADVERTISING_INTERVAL_DEFAULT_MILLISECONDS 1000 //Chu ky quang ba mac dinh
#define FILTER_WINDOW_DEFAULT 3 //Mac dinh lay trung binh 3 lan do gan nhat
#define SENSOR_SIMULATION_ENABLED 0 //1: khong co cam bien, tao so do gia de thu BLE va mesh; 0: doc cam bien that
#define SIMULATION_PERIOD_CYCLES 60 //So do gia lap lai sau 60 chu ky do (2 phut voi chu ky 2 s)
#define SIMULATION_TEMPERATURE_BASE_TENTHS 280 //Nhiet do gia thap nhat 28.0 C
#define SIMULATION_HUMIDITY_BASE_TENTHS 650 //Do am gia cao nhat 65.0 %
#define SIMULATION_AHT20_OFFSET_TENTHS -13 //AHT20 gia thap hon DHT22 1.3 C, giong khi do that
#if SENSOR_SIMULATION_ENABLED
#define DHT22_SENSOR_NAME "SIMULATION_DHT22" //Ten gui len PC, de khong lan voi du lieu that trong database
#define AHT20_SENSOR_NAME "SIMULATION_AHT20"
#else
#define DHT22_SENSOR_NAME "DHT22" //Ten that
#define AHT20_SENSOR_NAME "AHT20"
#endif
typedef enum{
  SENSOR_MODE_ALL, //Do ca 2 cam bien
  SENSOR_MODE_DHT22, //Chi do DHT22
  SENSOR_MODE_AHT20, //Chi do AHT20
  SENSOR_MODE_COUNT //So che do, dung de kiem tra gia tri hop le
} sensor_mode_t; //Thong tin can lay: cam bien nao duoc do
typedef enum{
  DISPLAY_MODE_ALL, //LCD hien ca nhiet do va do am
  DISPLAY_MODE_TEMPERATURE, //LCD chi hien nhiet do
  DISPLAY_MODE_HUMIDITY, //LCD chi hien do am
  DISPLAY_MODE_COUNT //So che do, dung de kiem tra gia tri hop le
} display_mode_t; //Che do hien thi tren LCD
typedef enum{
  ADVERTISING_MODE_PLAIN, //Goi quang ba thuong, doc truc tiep duoc (Cau 1, app Android)
  ADVERTISING_MODE_SECURE, //Goi quang ba nen va ma hoa AES-CCM (Cau 3, client node giai ma)
  ADVERTISING_MODE_COUNT //So che do, dung de kiem tra gia tri hop le
} advertising_mode_t; //Che do goi quang ba BLE
typedef struct{
  uint32_t period_milliseconds; //Chu ky doc cam bien
  uint32_t advertising_interval_milliseconds; //Chu ky quang ba BLE
  uint32_t filter_window; //So mau loc trung binh
  sensor_mode_t sensor_mode; //Cam bien nao duoc do
  display_mode_t display_mode; //LCD hien dai luong nao
  advertising_mode_t advertising_mode; //Goi quang ba thuong hay ma hoa
} system_configuration_t; //Toan bo cau hinh PC co the doi
#define SYSTEM_CONFIGURATION_DEFAULT {SENSOR_PERIOD_DEFAULT_MILLISECONDS, ADVERTISING_INTERVAL_DEFAULT_MILLISECONDS, FILTER_WINDOW_DEFAULT, SENSOR_MODE_ALL, DISPLAY_MODE_ALL, ADVERTISING_MODE_PLAIN} //Gia tri khoi tao cau hinh mac dinh
#endif
