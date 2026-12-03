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
#include "uart_protocol.h" //Giao thuc UART voi PC

#define SENSOR_PERIOD_DEFAULT_MILLISECONDS 2000 //Chu ky doc mac dinh
#define SENSOR_PERIOD_MINIMUM_MILLISECONDS 2000 //DHT22 can toi thieu 2 s giua 2 lan doc
#define SENSOR_PERIOD_MAXIMUM_MILLISECONDS 60000 //Chu ky doc toi da 60 s

static sl_sleeptimer_timer_handle_t sensor_timer; //Timer doc cam bien dinh ky
static volatile bool sensor_read_requested = false; //Co bao den luc doc, volatile vi bi sua trong ngat
static uint32_t sensor_period_milliseconds = SENSOR_PERIOD_DEFAULT_MILLISECONDS; //Chu ky doc hien tai, doi duoc qua UART

static void sensor_timer_callback(sl_sleeptimer_timer_handle_t *handle, void *data){ //Chay trong ngat moi chu ky
  (void)handle; //Khong dung, tranh canh bao
  (void)data; //Khong dung, tranh canh bao
  sensor_read_requested = true; //Chi bat co, viec doc lam trong app_process_action
}
static void handle_command(const uart_command_t *command){ //Thuc hien lenh PC gui xuong
  switch (command->type){
    case UART_COMMAND_SET_PERIOD: //SET PERIOD <ms>
      if ((command->value<SENSOR_PERIOD_MINIMUM_MILLISECONDS) || (command->value>SENSOR_PERIOD_MAXIMUM_MILLISECONDS)) { //Ngoai pham vi
        uart_protocol_send_error("PERIOD OUT OF RANGE");
      } else{
        sensor_period_milliseconds = command->value; //Luu chu ky moi
        sl_sleeptimer_stop_timer(&sensor_timer); //Dung timer cu
        sl_sleeptimer_start_periodic_timer_ms(&sensor_timer, sensor_period_milliseconds, sensor_timer_callback, NULL, 0, 0); //Chay lai voi chu ky moi
        uart_protocol_send_ok("PERIOD");
      }
      break;
    case UART_COMMAND_SET_ADVERTISING: //SET ADV <ms>
      if (ble_advertising_set_interval(command->value)==SL_STATUS_OK) { //Ham tu kiem tra pham vi 20 den 10240 ms
        uart_protocol_send_ok("ADV");
      } else {
        uart_protocol_send_error("ADV FAILED");
      }
      break;
    case UART_COMMAND_GET_CONFIG: //GET CONFIG
      uart_protocol_send_config(sensor_period_milliseconds, ble_advertising_get_interval());
      break;
    default: //Lenh sai cu phap
      uart_protocol_send_error("UNKNOWN COMMAND");
      break;
  }
}
SL_WEAK void app_init(void){
  app_log("Sensor node started\r\n"); //Bao board da khoi dong
  display_init(); //Khoi tao LCD
  dht22_init(); //Khoi tao cam bien DHT22
  sl_sleeptimer_start_periodic_timer_ms(&sensor_timer, sensor_period_milliseconds, sensor_timer_callback, NULL, 0, 0); //Goi callback moi chu ky
  uart_protocol_send_config(sensor_period_milliseconds, ble_advertising_get_interval()); //Bao cau hinh ban dau cho PC
}

SL_WEAK void app_process_action(void){ //Duoc goi lien tuc trong vong lap chinh
  dht22_data_t dht22_data; //Ket qua do
  sl_status_t status; //Ket qua doc
  uart_command_t command; //Lenh tu PC

  if (uart_protocol_poll(&command)){ //Nhan du 1 dong lenh
    handle_command(&command);
  }
  if (sensor_read_requested){ //Timer bao da den luc doc
    sensor_read_requested = false; //Ha co
    status = dht22_read(&dht22_data); //Doc cam bien
    if (status==SL_STATUS_OK){ //Doc thanh cong
      uart_protocol_send_data("DHT22", dht22_data.temperature_tenths, dht22_data.humidity_tenths); //Gui len PC
      display_show_measurement(dht22_data.temperature_tenths, dht22_data.humidity_tenths, sensor_period_milliseconds); //Hien len LCD
      ble_advertising_update(dht22_data.temperature_tenths, dht22_data.humidity_tenths); //Dua so do moi vao goi quang ba
    } else{ //Doc loi
      uart_protocol_send_error("DHT22 READ FAILED"); //Bao loi len PC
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
  switch (SL_BT_MSG_ID(evt->header)){
    case sl_bt_evt_system_boot_id: //Stack BLE da san sang, chi duoc goi lenh BLE sau su kien nay
      ble_advertising_start(); //Bat dau quang ba goi nhiet do, do am
      break;
    default:
      break;
  }
}
