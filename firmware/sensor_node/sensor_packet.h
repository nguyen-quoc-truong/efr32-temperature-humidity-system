#ifndef SENSOR_PACKET_H //Chong include file nay 2 lan
#define SENSOR_PACKET_H
#include <stdbool.h> //Kieu bool
#include <stdint.h> //Kieu int16_t, uint16_t, uint8_t
#define SENSOR_PACKET_PACKED_LENGTH 6 //So byte sau khi nen (48 bit)
#define SENSOR_PACKET_FORMAT_VERSION 1 //Phien ban dinh dang nen, nam o 4 bit dau
typedef struct{
  bool dht22_valid; //DHT22 co so do hop le
  int16_t dht22_temperature_tenths; //Nhiet do DHT22 nhan 10
  uint16_t dht22_humidity_tenths; //Do am DHT22 nhan 10
  bool aht20_valid; //AHT20 co so do hop le
  int16_t aht20_temperature_tenths; //Nhiet do AHT20 nhan 10
  uint16_t aht20_humidity_tenths; //Do am AHT20 nhan 10
} sensor_readings_t; //So do cua 2 cam bien trong 1 chu ky
void sensor_packet_pack(const sensor_readings_t *readings, uint8_t packed[SENSOR_PACKET_PACKED_LENGTH]); //Nen 9 byte du lieu thanh 6 byte
bool sensor_packet_unpack(const uint8_t packed[SENSOR_PACKET_PACKED_LENGTH], sensor_readings_t *readings); //Giai nen, sai phien ban thi tra ve false
#endif
