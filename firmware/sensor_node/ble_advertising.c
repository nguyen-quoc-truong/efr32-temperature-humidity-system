#include <stdbool.h> //Kieu bool
#include "sl_bt_api.h" //Cac ham sl_bt_advertiser_..., sl_bt_legacy_advertiser_...
#include "app_assert.h" //Macro app_assert_status
#include "ble_advertising.h"

#define COMPANY_IDENTIFIER 0xFFFF //Ma cong ty dung cho thu nghiem (khong thuoc cong ty nao)
#define TEMPERATURE_INDEX 20 //Vi tri byte thap cua nhiet do trong goi
#define HUMIDITY_INDEX 22 //Vi tri byte thap cua do am trong goi
#define COUNT_INDEX 24 //Vi tri byte thap cua bo dem goi

static uint8_t advertising_set_handle = 0xFF; //Handle cua advertising set, 0xFF la chua tao
static bool advertising_started = false; //Da bat dau quang ba chua
static uint32_t advertising_interval_milliseconds = 1000; //Chu ky quang ba mac dinh 1 s
static uint16_t packet_count = 0; //Dem so lan cap nhat du lieu, dung de tinh mat goi

static uint8_t advertising_data[] = { //Goi quang ba 26 byte, toi da 31 byte
  0x02, 0x01, 0x06, //Flags: dai 2, loai 0x01, gia tri 0x06 (LE General Discoverable, khong ho tro BR/EDR)
  0x0C, 0x09, 'S', 'e', 'n', 's', 'o', 'r', ' ', 'N', 'o', 'd', 'e', //Ten day du: dai 12, loai 0x09, 11 ky tu
  0x09, 0xFF, //Manufacturer data: dai 9, loai 0xFF
  (uint8_t)(COMPANY_IDENTIFIER&0xFF), (uint8_t)(COMPANY_IDENTIFIER>>8), //Ma cong ty, byte thap truoc (little-endian)
  0x00, 0x00, //Nhiet do x10, int16 little-endian
  0x00, 0x00, //Do am x10, uint16 little-endian
  0x00, 0x00 //Bo dem goi, uint16 little-endian
};
static void put_uint16(uint32_t index, uint16_t value){ //Ghi so 16 bit vao goi theo kieu little-endian
  advertising_data[index] = (uint8_t)(value&0xFF); //Byte thap
  advertising_data[index + 1] = (uint8_t)(value>>8); //Byte cao
}

static uint32_t milliseconds_to_units(uint32_t interval_milliseconds){ //Doi ms sang don vi 0.625 ms cua BLE
  return interval_milliseconds*8/5; //1 ms = 1.6 don vi = 8/5
}
void ble_advertising_start(void){
  sl_status_t status; //Ket qua goi ham BLE
  uint32_t interval_units = milliseconds_to_units(advertising_interval_milliseconds); //Chu ky theo don vi 0.625 ms

  status = sl_bt_advertiser_create_set(&advertising_set_handle); //Tao advertising set
  app_assert_status(status);
  status = sl_bt_advertiser_set_timing(advertising_set_handle, interval_units, interval_units, 0, 0); //min = max = chu ky, quang ba mai mai
  app_assert_status(status);
  status = sl_bt_legacy_advertiser_set_data(advertising_set_handle, sl_bt_advertiser_advertising_data_packet, sizeof(advertising_data), advertising_data); //Nap goi tu tao
  app_assert_status(status);
  status = sl_bt_legacy_advertiser_start(advertising_set_handle, sl_bt_legacy_advertiser_non_connectable); //Chi quang ba, khong cho ket noi
  app_assert_status(status);
  advertising_started = true; //Danh dau da quang ba
}
void ble_advertising_update(int16_t temperature_tenths, uint16_t humidity_tenths){
  sl_status_t status; //Ket qua goi ham BLE

  packet_count++; //Tang bo dem moi lan co du lieu moi
  put_uint16(TEMPERATURE_INDEX, (uint16_t)temperature_tenths); //Ghi nhiet do, so am giu nguyen dang bu 2
  put_uint16(HUMIDITY_INDEX, humidity_tenths); //Ghi do am
  put_uint16(COUNT_INDEX, packet_count); //Ghi bo dem
  if (advertising_started) { //Chi nap lai khi stack da boot va set da tao
    status = sl_bt_legacy_advertiser_set_data(advertising_set_handle, sl_bt_advertiser_advertising_data_packet, sizeof(advertising_data), advertising_data); //Nap goi moi, dang quang ba van nap duoc
    app_assert_status(status);
  }
}
sl_status_t ble_advertising_set_interval(uint32_t interval_milliseconds){
  sl_status_t status; //Ket qua goi ham BLE
  uint32_t interval_units; //Chu ky theo don vi 0.625 ms

  if ((interval_milliseconds<BLE_ADVERTISING_INTERVAL_MINIMUM_MILLISECONDS) || (interval_milliseconds>BLE_ADVERTISING_INTERVAL_MAXIMUM_MILLISECONDS)) { //Ngoai pham vi cho phep
    return SL_STATUS_INVALID_PARAMETER;
  }
  advertising_interval_milliseconds = interval_milliseconds; //Luu chu ky moi
  if (!advertising_started) { //Chua quang ba thi ble_advertising_start se dung gia tri moi
    return SL_STATUS_OK;
  }
  interval_units = milliseconds_to_units(interval_milliseconds);
  status = sl_bt_advertiser_stop(advertising_set_handle); //Phai dung quang ba, timing moi chi co hieu luc khi start lai
  if (status!=SL_STATUS_OK) {
    return status;
  }
  status = sl_bt_advertiser_set_timing(advertising_set_handle, interval_units, interval_units, 0, 0); //Dat chu ky moi
  if (status!=SL_STATUS_OK) {
    return status;
  }
  return sl_bt_legacy_advertiser_start(advertising_set_handle, sl_bt_legacy_advertiser_non_connectable); //Quang ba lai voi chu ky moi
}
uint32_t ble_advertising_get_interval(void){
  return advertising_interval_milliseconds;
}
