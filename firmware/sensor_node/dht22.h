#ifndef DHT22_H //Chong include file nay 2 lan
#define DHT22_H
#include <stdint.h> //Kieu int16_t, uint16_t
#include "sl_status.h" //Kieu sl_status_t va cac ma loi SL_STATUS_...

typedef struct {
  int16_t temperature_tenths; //Nhiet do nhan 10, vi du 253 la 25.3 do C
  uint16_t humidity_tenths; //Do am nhan 10, vi du 605 la 60.5 %
} dht22_data_t; //Kieu du lieu chua 1 lan do
void dht22_init(void); //Khoi tao chan DATA va bo dem micro giay
sl_status_t dht22_read(dht22_data_t *data); //Doc cam bien, tra ve SL_STATUS_OK neu thanh cong

#endif
