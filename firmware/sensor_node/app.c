/***************************************************************************//**
 * @file
 * @brief Core application logic.
 *******************************************************************************
 * # License
 * <b>Copyright 2020 Silicon Laboratories Inc. www.silabs.com</b>
 *******************************************************************************
 *
 * SPDX-License-Identifier: Zlib
 *
 * The licensor of this software is Silicon Laboratories Inc.
 *
 * This software is provided 'as-is', without any express or implied
 * warranty. In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 *
 ******************************************************************************/
#include "em_common.h"
#include "app_assert.h"
#include "sl_bluetooth.h"
#include "app.h"
#include "app_log.h" //Ham app_log in ra UART (MobaXterm)
#include "sl_sleeptimer.h" //Timer dinh ky
#include "dht22.h" //Driver cam bien DHT22
#include "display.h" //Hien thi LCD
#include "ble_advertising.h" //Quang ba BLE nhiet do, do am

#define SENSOR_PERIOD_MILLISECONDS 2000 //Chu ky doc, DHT22 can toi thieu 2 s giua 2 lan doc

static sl_sleeptimer_timer_handle_t sensor_timer; //Timer doc cam bien dinh ky
static volatile bool sensor_read_requested = false; //Co bao den luc doc, volatile vi bi sua trong ngat

static void sensor_timer_callback(sl_sleeptimer_timer_handle_t *handle, void *data) //Chay trong ngat moi chu ky
{
  (void)handle; //Khong dung, tranh canh bao
  (void)data; //Khong dung, tranh canh bao
  sensor_read_requested = true; //Chi bat co, viec doc lam trong app_process_action
}

static void print_tenths(const char *label, int32_t value, const char *unit) //In so nhan 10 dang thap phan ra UART
{
  int32_t magnitude = value; //Gia tri tuyet doi
  const char *sign = ""; //Dau, mac dinh khong co

  if (value<0) { //So am
    sign = "-";
    magnitude = -value;
  }
  app_log("%s: %s%ld.%ld %s", label, sign, (long)(magnitude/10), (long)(magnitude%10), unit); //Vi du "Temperature: 25.3 C"
}

SL_WEAK void app_init(void)
{
  app_log("Sensor node started\r\n"); //Bao board da khoi dong
  display_init(); //Khoi tao LCD
  dht22_init(); //Khoi tao cam bien DHT22
  sl_sleeptimer_start_periodic_timer_ms(&sensor_timer, SENSOR_PERIOD_MILLISECONDS, sensor_timer_callback, NULL, 0, 0); //Goi callback moi 2 s
}

SL_WEAK void app_process_action(void) //Duoc goi lien tuc trong vong lap chinh
{
  dht22_data_t dht22_data; //Ket qua do
  sl_status_t status; //Ket qua doc

  if (sensor_read_requested) { //Timer bao da den luc doc
    sensor_read_requested = false; //Ha co
    status = dht22_read(&dht22_data); //Doc cam bien
    if (status==SL_STATUS_OK) { //Doc thanh cong
      print_tenths("Temperature", dht22_data.temperature_tenths, "C, "); //In nhiet do ra UART
      print_tenths("Humidity", dht22_data.humidity_tenths, "%\r\n"); //In do am ra UART
      display_show_measurement(dht22_data.temperature_tenths, dht22_data.humidity_tenths, SENSOR_PERIOD_MILLISECONDS); //Hien len LCD
      ble_advertising_update(dht22_data.temperature_tenths, dht22_data.humidity_tenths); //Dua so do moi vao goi quang ba
    } else { //Doc loi
      app_log("DHT22 read error: 0x%04lX\r\n", (unsigned long)status); //In ma loi ra UART
      display_show_error("Sensor error"); //Bao loi tren LCD
    }
  }
}

/**************************************************************************//**
 * Bluetooth stack event handler.
 * This overrides the dummy weak implementation.
 *
 * @param[in] evt Event coming from the Bluetooth stack.
 *****************************************************************************/
void sl_bt_on_event(sl_bt_msg_t *evt){
  switch (SL_BT_MSG_ID(evt->header)) {
    case sl_bt_evt_system_boot_id: //Stack BLE da san sang, chi duoc goi lenh BLE sau su kien nay
      ble_advertising_start(); //Bat dau quang ba goi nhiet do, do am
      break;
    default:
      break;
  }
}
