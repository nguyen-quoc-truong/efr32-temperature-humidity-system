#ifndef BLE_ADVERTISING_H //Chong include file nay 2 lan
#define BLE_ADVERTISING_H
#include <stdbool.h> //Kieu bool
#include <stdint.h> //Kieu int16_t, uint16_t, uint32_t
#include "sl_status.h" //Kieu sl_status_t
#include "system_configuration.h" //Kieu advertising_mode_t
#define BLE_ADVERTISING_INTERVAL_MINIMUM_MILLISECONDS 20 //Chu ky quang ba nho nhat BLE cho phep
#define BLE_ADVERTISING_INTERVAL_MAXIMUM_MILLISECONDS 10240 //Chu ky quang ba lon nhat BLE cho phep
void ble_advertising_init(void); //Doc bo dem bao mat tu flash, goi trong app_init truoc khi quang ba
void ble_advertising_start(void); //Tao advertising set va bat dau quang ba, goi trong su kien boot
void ble_advertising_set_mode(advertising_mode_t mode); //Chon goi thuong hoac goi ma hoa, co hieu luc tu chu ky do tiep theo
void ble_advertising_set_dht22(bool valid, int16_t temperature_tenths, uint16_t humidity_tenths); //Ghi so do DHT22 vao goi (chua phat)
void ble_advertising_set_aht20(bool valid, int16_t temperature_tenths, uint16_t humidity_tenths); //Ghi so do AHT20 vao goi (chua phat)
void ble_advertising_commit(void); //Tang bo dem va nap goi moi vao stack, goi 1 lan moi chu ky do
sl_status_t ble_advertising_start_attack_test(bool forged); //Thu tan cong trong 3 chu ky do: forged = goi gia sai tag, nguoc lai phat lai goi cu
sl_status_t ble_advertising_set_interval(uint32_t interval_milliseconds); //Doi chu ky quang ba
uint32_t ble_advertising_get_interval(void); //Tra ve chu ky quang ba hien tai
#endif
