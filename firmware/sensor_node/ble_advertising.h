#ifndef BLE_ADVERTISING_H //Chong include file nay 2 lan
#define BLE_ADVERTISING_H
#include <stdint.h> //Kieu int16_t, uint16_t, uint32_t
#include "sl_status.h" //Kieu sl_status_t
#define BLE_ADVERTISING_INTERVAL_MINIMUM_MILLISECONDS 20 //Chu ky quang ba nho nhat BLE cho phep
#define BLE_ADVERTISING_INTERVAL_MAXIMUM_MILLISECONDS 10240 //Chu ky quang ba lon nhat BLE cho phep
void ble_advertising_start(void); //Tao advertising set va bat dau quang ba, goi trong su kien boot
void ble_advertising_update(int16_t temperature_tenths, uint16_t humidity_tenths); //Cap nhat nhiet do, do am vao goi quang ba
sl_status_t ble_advertising_set_interval(uint32_t interval_milliseconds); //Doi chu ky quang ba
uint32_t ble_advertising_get_interval(void); //Tra ve chu ky quang ba hien tai
#endif
