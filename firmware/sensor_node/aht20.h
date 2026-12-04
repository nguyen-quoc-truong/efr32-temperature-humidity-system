#ifndef AHT20_H //Chong include file nay 2 lan
#define AHT20_H
#include <stdbool.h> //Kieu bool
#include <stdint.h> //Kieu int16_t, uint16_t
#include "sl_status.h" //Kieu sl_status_t
#define AHT20_ADDRESS 0x38 //Dia chi I2C 7 bit co dinh cua AHT20
#define AHT20_MEASUREMENT_TIME_MILLISECONDS 80 //Thoi gian do theo datasheet
typedef struct {
  int16_t temperature_tenths; //Nhiet do nhan 10
  uint16_t humidity_tenths; //Do am nhan 10
} aht20_data_t; //Ket qua 1 lan do
sl_status_t aht20_init(void); //Kiem tra cam bien, hieu chuan neu can
sl_status_t aht20_start_measurement(void); //Gui lenh do, khong cho; 80 ms sau moi doc ket qua
bool aht20_is_result_ready(void); //Da du 80 ms ke tu luc ra lenh do chua
sl_status_t aht20_read_result(aht20_data_t *data); //Doc 7 byte, kiem tra ban, CRC, doi don vi
#endif
