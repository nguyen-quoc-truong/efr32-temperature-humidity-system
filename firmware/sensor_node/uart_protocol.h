#ifndef UART_PROTOCOL_H //Chong include file nay 2 lan
#define UART_PROTOCOL_H
#include <stdbool.h> //Kieu bool
#include <stdint.h> //Kieu int16_t, uint16_t, uint32_t
typedef enum{
  UART_COMMAND_SET_PERIOD, //SET PERIOD <ms>: doi chu ky doc cam bien
  UART_COMMAND_SET_ADVERTISING, //SET ADV <ms>: doi chu ky quang ba BLE
  UART_COMMAND_SET_FILTER, //SET FILTER <so mau>: doi so mau loc trung binh
  UART_COMMAND_GET_CONFIG, //GET CONFIG: hoi cau hinh hien tai
  UART_COMMAND_UNKNOWN //Lenh sai cu phap
} uart_command_type_t; //Cac loai lenh PC gui xuong
typedef struct{
  uart_command_type_t type; //Loai lenh
  uint32_t value; //Gia tri di kem, chi dung cho lenh SET
} uart_command_t; //1 lenh da tach xong
bool uart_protocol_poll(uart_command_t *command); //Doc ky tu tu UART, tra ve true khi nhan du 1 dong lenh
void uart_protocol_send_data(const char *sensor_name, int16_t temperature_tenths, uint16_t humidity_tenths); //Gui DATA,<cam bien>,<nhiet do>,<do am>
void uart_protocol_send_config(uint32_t period_milliseconds, uint32_t advertising_interval_milliseconds, uint32_t filter_window); //Gui CONFIG,PERIOD=...,ADV=...,FILTER=...
void uart_protocol_send_ok(const char *message); //Gui OK,<noi dung>
void uart_protocol_send_error(const char *message); //Gui ERROR,<noi dung>
void uart_protocol_send_status(const char *message); //Gui STATUS,<noi dung>: thong bao trang thai, khong phai tra loi lenh
#endif
