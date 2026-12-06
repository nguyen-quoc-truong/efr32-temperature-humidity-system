#ifndef UART_PROTOCOL_H //Chong include file nay 2 lan
#define UART_PROTOCOL_H
#include <stdbool.h> //Kieu bool
#include <stdint.h> //Kieu int16_t, uint16_t, uint32_t
#include "system_configuration.h" //Kieu system_configuration_t, sensor_mode_t, display_mode_t
typedef enum{
  UART_COMMAND_SET_PERIOD, //SET PERIOD <ms>: doi chu ky doc cam bien
  UART_COMMAND_SET_ADVERTISING, //SET ADV <ms>: doi chu ky quang ba BLE
  UART_COMMAND_SET_FILTER, //SET FILTER <so mau>: doi so mau loc trung binh
  UART_COMMAND_SET_SENSOR, //SET SENSOR <ALL|DHT22|AHT20>: chon cam bien can do
  UART_COMMAND_SET_DISPLAY, //SET DISPLAY <ALL|TEMPERATURE|HUMIDITY>: chon dai luong hien tren LCD
  UART_COMMAND_SET_BLE, //SET BLE <PLAIN|SECURE>: chon goi quang ba thuong hay ma hoa
  UART_COMMAND_TEST_FORGED, //TEST FORGED: phat goi gia sai tag trong 3 chu ky do (demo Cau 3)
  UART_COMMAND_TEST_REPLAY, //TEST REPLAY: phat lai 1 goi cu trong 3 chu ky do (demo Cau 3)
  UART_COMMAND_GET_CONFIG, //GET CONFIG: hoi cau hinh hien tai
  UART_COMMAND_RESET_CONFIG, //RESET CONFIG: tra ve cau hinh mac dinh
  UART_COMMAND_CHECKSUM_ERROR, //Dong co khung $...*XX nhung checksum sai
  UART_COMMAND_UNKNOWN //Lenh sai cu phap
} uart_command_type_t; //Cac loai lenh PC gui xuong
typedef struct{
  uart_command_type_t type; //Loai lenh
  uint32_t value; //Gia tri di kem: so (PERIOD, ADV, FILTER) hoac gia tri enum (SENSOR, DISPLAY)
} uart_command_t; //1 lenh da tach xong
bool uart_protocol_poll(uart_command_t *command); //Doc ky tu tu UART, tra ve true khi nhan du 1 dong lenh
void uart_protocol_send_data(uint32_t sequence, const char *sensor_name, int16_t temperature_tenths, uint16_t humidity_tenths); //Gui $DATA,<so thu tu>,<cam bien>,<nhiet do>,<do am>*XX
void uart_protocol_send_config(const system_configuration_t *configuration); //Gui $CONFIG,PERIOD=...,ADV=...,FILTER=...,SENSOR=...,DISPLAY=...*XX
void uart_protocol_send_ok(const char *message); //Gui $OK,<noi dung>*XX
void uart_protocol_send_error(const char *message); //Gui $ERROR,<noi dung>*XX
void uart_protocol_send_status(const char *message); //Gui $STATUS,<noi dung>*XX: thong bao trang thai, khong phai tra loi lenh
#endif
