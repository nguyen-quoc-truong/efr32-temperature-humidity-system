/***************************************************************************//**
 * @file app.c
 * @brief Core application logic for the vendor server node.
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
 ******************************************************************************
 * # Experimental Quality
 * This code has not been formally tested and is provided as-is. It is not
 * suitable for production environments. In addition, this code will not be
 * maintained and there may be no bug maintenance planned for these resources.
 * Silicon Labs may update projects from time to time.
 ******************************************************************************/
#include <stdio.h>
#include "em_common.h"
#include "app_assert.h"
#include "app_log.h"
#include "sl_status.h"
#include "app.h"
#include "gatt_db.h"

#include "sl_btmesh_api.h"
#include "sl_bt_api.h"
#include "app_timer.h"

#include "em_cmu.h"
#include "em_gpio.h"
#include "em_rtcc.h"

#include "my_model_def.h"
#include "mesh_gateway.h" //Nhan so do qua mesh, dem mat goi, do do tre, gui len PC

#include "app_button_press.h"
#include "sl_simple_button.h"
#include "sl_simple_button_instances.h"

#define EX_B0_PRESS                                 ((1) << 5)
#define EX_B1_PRESS                                 ((1) << 6)

// Advertising Provisioning Bearer
#define PB_ADV                                      0x1
// GATT Provisioning Bearer
#define PB_GATT                                     0x2

/// Length of the display name buffer
#define NAME_BUF_LEN                   20

/// Length of device's uuid
#define BLE_MESH_UUID_LEN_BYTE (16)

#ifdef SL_CATALOG_BTMESH_WSTK_LCD_PRESENT
#include "sl_btmesh_wstk_lcd.h"
#endif // SL_CATALOG_BTMESH_WSTK_LCD_PRESENT

#ifdef SL_CATALOG_BTMESH_WSTK_LCD_PRESENT
#define lcd_print(...) sl_btmesh_LCD_write(__VA_ARGS__)
#else
#define lcd_print(...)
#endif // SL_CATALOG_BTMESH_WSTK_LCD_PRESENT

my_model_t my_model = {
  .elem_index = PRIMARY_ELEMENT,
  .vendor_id = VENDOR_ID,
  .model_id = MY_VENDOR_SERVER_ID,
  .publish = 1,
  .opcodes_len = NUMBER_OF_OPCODES,
  .opcodes_data = {sensor_status, student_id_status, uptime_status, led_status, secure_sensor_status, ping_request, ping_response}
};
static uint8_t cache_data[8] = {0, 0, 0, 0, 0, 0, 0, 0};
static uint16_t my_address = 0;
static uint64_t store_data[8] = {0, 0, 0, 0, 0, 0, 0, 0}; // Storing variable
uint8_t store_state = 0;

static void factory_reset(void);
static void delay_reset_ms(uint32_t ms);
static void initialize_server_settings(void);
static void send_vendor_message(uint8_t opcode, uint8_t length, const uint8_t *data); //Publish 1 ban tin vendor len dia chi da cau hinh (0xC001)
static void ping_timer_callback(app_timer_t *handle, void *data); //Moi 10 s ping client va bao thong ke
static app_timer_t ping_timer; //Timer ping
static void update_mesh_display(void); //Hien so do va thong ke mesh len LCD

/**************************************************************************//**
 * Application Init.
 *****************************************************************************/
SL_WEAK void app_init(void)
{
  app_log("=================\r\n");
  app_log("Server Device\r\n");
  app_button_press_enable();
  mesh_gateway_init(); //Xoa thong ke, gui $STATUS,MESH SERVER STARTED
}

/**************************************************************************//**
 * Application Process Action.
 *****************************************************************************/
SL_WEAK void app_process_action(void)
{
  /////////////////////////////////////////////////////////////////////////////
  // Put your additional application code here!                              //
  // This is called infinitely.                                              //
  // Do not call blocking functions from here!                               //
  /////////////////////////////////////////////////////////////////////////////
}

/***************************************************************************//**
 * Set device name in the GATT database. A unique name is generated using
 * the two last bytes from the Bluetooth address of this device. Name is also
 * displayed on the LCD.
 *
 * @param[in] addr  Pointer to Bluetooth address.
 ******************************************************************************/
static void set_device_name(bd_addr *addr)
{
  char name[NAME_BUF_LEN];
  sl_status_t result;

  // Create unique device name using the last two bytes of the Bluetooth address
  snprintf(name, NAME_BUF_LEN, "Server %02x:%02x",
           addr->addr[1], addr->addr[0]);

  app_log("Device name: '%s'\r\n", name);

  result = sl_bt_gatt_server_write_attribute_value(gattdb_device_name,
                                                   0,
                                                   strlen(name),
                                                   (uint8_t *)name);
  if(result) {
    app_log("sl_bt_gatt_server_write_attribute_value() failed, code %lx\r\n", result);
  }

  // Show device name on the LCD
  lcd_print(name, SL_BTMESH_WSTK_LCD_ROW_NAME_CFG_VAL);
}

/**************************************************************************//**
 * Bluetooth stack event handler.
 * This overrides the dummy weak implementation.
 *
 * @param[in] evt Event coming from the Bluetooth stack.
 *****************************************************************************/
void sl_bt_on_event(struct sl_bt_msg *evt)
{
  sl_status_t sc;
  switch (SL_BT_MSG_ID(evt->header)) {
    case sl_bt_evt_system_boot_id:
      // Factory reset the device if Button 0 or 1 is being pressed during reset
      if((sl_simple_button_get_state(&sl_button_btn0) == SL_SIMPLE_BUTTON_PRESSED) || (sl_simple_button_get_state(&sl_button_btn1) == SL_SIMPLE_BUTTON_PRESSED)) {
          factory_reset();
          break;
      }
      // Initialize Mesh stack in Node operation mode,
      // wait for initialized event
      app_log("Node init\r\n");
      sc = sl_btmesh_node_init();

      switch (sc) {
        case 0x00: break;
        case 0x02: app_log("Node already initialized\r\n"); break;
        default: app_assert_status_f(sc, "Failed to init node\r\n");
      }
      break;

    // -------------------------------
    // Handle Button Presses
    case sl_bt_evt_system_external_signal_id: {
    }
    break;

    // -------------------------------
    // Default event handler.
    default:
      break;
  }
}

/**************************************************************************//**
 * Bluetooth Mesh stack event handler.
 * This overrides the dummy weak implementation.
 *
 * @param[in] evt Event coming from the Bluetooth Mesh stack.
 *****************************************************************************/
void sl_btmesh_on_event(sl_btmesh_msg_t *evt)
{
  sl_status_t sc;
  switch (SL_BT_MSG_ID(evt->header)){
    case sl_btmesh_evt_node_initialized_id:
      app_log("Node initialized ...\r\n");
      sc = sl_btmesh_vendor_model_init(my_model.elem_index,
                                       my_model.vendor_id,
                                       my_model.model_id,
                                       my_model.publish,
                                       my_model.opcodes_len,
                                       my_model.opcodes_data);
      app_assert_status_f(sc, "Failed to initialize vendor model\r\n");
      bd_addr address;
      uint8_t address_type;
      sc = sl_bt_system_get_identity_address(&address, &address_type);
      app_assert_status_f(sc, "Failed to get Bluetooth address\r\n");
      set_device_name(&address);

      if(evt->data.evt_node_initialized.provisioned) {
        app_log("Node already provisioned.\r\n");
        initialize_server_settings();
        lcd_print("Node ready", SL_BTMESH_WSTK_LCD_ROW_STATUS_CFG_VAL);
      } else {
        app_log("Node unprovisioned\r\n");
        // Start unprovisioned Beaconing using PB-ADV and PB-GATT Bearers
        app_log("Send unprovisioned beacons.\r\n");
        lcd_print("Node unprovisioned", SL_BTMESH_WSTK_LCD_ROW_STATUS_CFG_VAL);
//        sc = sl_btmesh_node_start_unprov_beaconing(PB_ADV | PB_GATT);
//        app_assert_status_f(sc, "Failed to start unprovisioned beaconing\r\n");
      }
      break;

    // -------------------------------
    // Provisioning Events
    case sl_btmesh_evt_node_provisioned_id:
      app_log("Provisioning done. Address: 0x%04x, IV Index: 0x%lx\r\n",
              evt->data.evt_node_provisioned.address,
              evt->data.evt_node_provisioned.iv_index);
      initialize_server_settings();
      lcd_print("Provisioning done", SL_BTMESH_WSTK_LCD_ROW_STATUS_CFG_VAL);
      break;

    case sl_btmesh_evt_node_provisioning_failed_id:
      app_log("Provisioning failed. Result = 0x%04x\r\n",
              evt->data.evt_node_provisioning_failed.result);
      lcd_print("Provisioning failed", SL_BTMESH_WSTK_LCD_ROW_STATUS_CFG_VAL);
      break;

    case sl_btmesh_evt_node_provisioning_started_id:
      app_log("Provisioning started.\r\n");
      lcd_print("Provisioning...", SL_BTMESH_WSTK_LCD_ROW_STATUS_CFG_VAL);
      break;

    case sl_btmesh_evt_node_key_added_id:
      app_log("Got new %s key with index %x\r\n",
              evt->data.evt_node_key_added.type == 0 ? "network " : "application ",
              evt->data.evt_node_key_added.index);
      break;

    case sl_btmesh_evt_node_config_set_id:
      app_log("evt_node_config_set_id\r\n\t");
      break;

    case sl_btmesh_evt_node_model_config_changed_id:
      app_log("Model config changed, type: %d, elem_addr: %x, model_id: %x, vendor_id: %x\r\n",
              evt->data.evt_node_model_config_changed.node_config_state,
              evt->data.evt_node_model_config_changed.element_address,
              evt->data.evt_node_model_config_changed.model_id,
              evt->data.evt_node_model_config_changed.vendor_id);
      break;

    // -------------------------------
    // Handle vendor model messages
    case sl_btmesh_evt_vendor_model_receive_id:{
      sl_btmesh_evt_vendor_model_receive_t *rx_evt = (sl_btmesh_evt_vendor_model_receive_t *)&evt->data;
      if (mesh_gateway_handle_message(rx_evt->opcode, rx_evt->payload.data, rx_evt->payload.len, rx_evt->nonrelayed)){ //Ban tin Cau 3: so do hoac tra loi ping
        update_mesh_display(); //Cap nhat LCD
        break; //Da xu ly, khong chay code Lab 6 ben duoi (tranh in log dai lam roi ung dung PC)
      } //Het kiem tra ban tin Cau 3
        // Check if payload is duplicate
        bool is_duplicate = true;
        if (rx_evt->payload.len == 8) {
            for (int i = 0; i < 8; i++) {
                if (rx_evt->payload.data[i] != cache_data[i]) {
                    is_duplicate = false;
                    break;
                }
            }
        } else {
            is_duplicate = false;
        }

        if (is_duplicate) {
            app_log("Duplicate payload detected, skipping processing.\r\n");
            break;
        }

        // Update cache with new payload
        if (rx_evt->payload.len == 8) {
            for (int i = 0; i < 8; i++) {
                cache_data[i] = rx_evt->payload.data[i];
            }
        }
        // Store data
        uint64_t data_value = 0;
        for (int i = 0; i < 8; i++) {
            data_value = (data_value << 8) | cache_data[i];
        }
        store_data[store_state] = data_value;
        if (store_state < 7) store_state++;
        else store_state = 0;
        app_log("New data stored.\r\n");

        app_log("Vendor model data received.\r\n\t"
                "Element index = %d\r\n\t"
                "Vendor id = 0x%04X\r\n\t"
                "Model id = 0x%04X\r\n\t"
                "Source address = 0x%04X\r\n\t"
                "Destination address = 0x%04X\r\n\t"
                "Destination label UUID index = 0x%02X\r\n\t"
                "App key index = 0x%04X\r\n\t"
                "Non-relayed = 0x%02X\r\n\t"
                "Opcode = 0x%02X\r\n\t"
                "Final = 0x%04X\r\n\t"
                "Payload: ",
                rx_evt->elem_index,
                rx_evt->vendor_id,
                rx_evt->model_id,
                rx_evt->source_address,
                rx_evt->destination_address,
                rx_evt->va_index,
                rx_evt->appkey_index,
                rx_evt->nonrelayed,
                rx_evt->opcode,
                rx_evt->final);
        for(int i = 0; i < rx_evt->payload.len; i++) {
            app_log("%x ", rx_evt->payload.data[i]);
        }
        app_log("\r\n");

        switch (rx_evt->opcode) {
          case sensor_status:
            int32_t temperature = 0;
            uint32_t humidity = 0;
            for (int8_t i = 7; i >= 4; i--) {
                uint8_t temp = rx_evt->payload.data[i];
                temperature = (temperature << 8) | temp;
            }
            for (int8_t i = 3; i >= 0; i--) {
                uint8_t temp = rx_evt->payload.data[i];
                humidity = (humidity << 8) | temp;
            }
            app_log("Temperature = %ld.%1ld Celsius\r\n",
                    temperature / 1000,
                    temperature % 1000);

            float temp = (float) (temperature / 1000);
            temp = temp * 1.8 + 32;
            temperature = (int32_t) (temp * 1000);
            app_log("Temperature = %ld.%1ld Fahrenheit\r\n",
                    temperature / 1000,
                    temperature % 1000);

            app_log("Humidity = %ld %%\r\n",
                    humidity / 1000);
            break;
            case student_id_status: {
              uint8_t count=rx_evt->payload.data[0];
              uint8_t k;
                if (rx_evt->payload.len<1 + 4*count) {
                    app_log("Student ID message too short\r\n");
                break;
                }
                app_log("Received %u student IDs:\r\n", count);
                for (k=0; k<count; k++) {
                    app_log("Student %u: %02X%02X%02X%02X\r\n", k + 1, rx_evt->payload.data[1 + 4*k], rx_evt->payload.data[2 + 4*k], rx_evt->payload.data[3 + 4*k], rx_evt->payload.data[4 + 4*k]);
                }
                break;
            }
            case uptime_status: {
              uint32_t seconds;
              char text[22];
              seconds=(uint32_t)rx_evt->payload.data[0] | ((uint32_t)rx_evt->payload.data[1]<<8) | ((uint32_t)rx_evt->payload.data[2]<<16) | ((uint32_t)rx_evt->payload.data[3]<<24);
              snprintf(text, sizeof(text), "Uptime %02lu:%02lu:%02lu", (unsigned long)(seconds/3600), (unsigned long)((seconds/60)%60), (unsigned long)(seconds%60));
              app_log("%s\r\n", text);
              lcd_print(text, 3);
            break;
            }
            case led_status: {
              uint8_t state=rx_evt->payload.data[0]&0x03;
              char text[22];
              snprintf(text, sizeof(text), "LED[0]: %s", ((state>>1)&1) ? "ON" : "OFF");
              app_log("%u%u -> %s, ", (state>>1)&1, state&1, text);
              lcd_print(text, 4);
              snprintf(text, sizeof(text), "LED[1]: %s", (state&1) ? "ON" : "OFF");
              app_log("%s\r\n", text);
              lcd_print(text, 5);
            break;
            }
          default:
            break;
        }
      break;
    }

    // -------------------------------
    // Default event handler.
    default:
      break;
  }
}

/// Reset
static void factory_reset(void){
  app_log("factory reset\r\n");
  sl_btmesh_node_reset();
  delay_reset_ms(100);
}

static void app_reset_timer_cb(app_timer_t *handle, void *data){
  (void)handle;
  (void)data;
  sl_bt_system_reboot();
}

static app_timer_t app_reset_timer;
static void delay_reset_ms(uint32_t ms){
  if(ms < 10) {
      ms = 10;
  }
  app_timer_start(&app_reset_timer,
                  ms,
                  app_reset_timer_cb,
                  NULL,
                  false);
}

/**************************************************************************//**
 * Initialize server settings for the node.
 * This function is called both for newly provisioned nodes and already provisioned nodes.
 *****************************************************************************/
static void initialize_server_settings(void){
  sl_status_t sc;
  
  app_log("Setting up server functionality...\r\n");
  
  // Enable relay functionality
  sc = sl_btmesh_test_set_relay(1, 0, 0);
  if (sc!=SL_STATUS_OK){
      app_log("Relay not supported (0x%04lX), continute without relay\r\n", sc);
  }
  else{
      app_log("Relay enabled\r\n");
  }
  
  // Set network transmission state
  sc = sl_btmesh_test_set_nettx(2, 1); //Phat moi goi mesh 3 lan (2 lan phat lai), cach nhau 20 ms
  app_assert_status_f(sc, "Failed to set network tx state\r\n");
  app_log("Network tx state set\r\n");
  
  // If my_address is not set yet (for already provisioned nodes), get it
  if (my_address == 0) {
    uint16_t node_address;
    sc = sl_btmesh_node_get_element_address(my_model.elem_index, &node_address);
    if (sc == SL_STATUS_OK) {
      my_address = node_address;
      app_log("Got node address: 0x%04x\r\n", my_address);
    } else {
      app_log("Failed to get node address, error: 0x%lx\r\n", sc);
    }
  }

  app_timer_start(&ping_timer, MESH_GATEWAY_PING_PERIOD_MILLISECONDS, ping_timer_callback, NULL, true); //Chi ping khi da duoc cap phat
  app_log("Server initialization complete\r\n");
}

static void send_vendor_message(uint8_t opcode, uint8_t length, const uint8_t *data){
  sl_status_t status; //Ket qua goi ham mesh

  status = sl_btmesh_vendor_model_set_publication(my_model.elem_index, my_model.vendor_id, my_model.model_id, opcode, 1, length, data); //Nap noi dung can publish
  if (status!=SL_STATUS_OK){
    app_log("Set publication error: 0x%04lX\r\n", status);
    return;
  } //Het kiem tra nap noi dung
  status = sl_btmesh_vendor_model_publish(my_model.elem_index, my_model.vendor_id, my_model.model_id); //Gui len dia chi publish provisioner da cau hinh (0xC001)
  if (status!=SL_STATUS_OK){
    app_log("Publish error: 0x%04lX\r\n", status);
  } //Het kiem tra publish
} //Het ham send_vendor_message

static void ping_timer_callback(app_timer_t *handle, void *data){
  uint8_t payload[MESH_GATEWAY_PING_LENGTH]; //So thu tu ping

  (void)handle; //Khong dung
  (void)data; //Khong dung
  mesh_gateway_prepare_ping(payload); //Tao so thu tu moi, bat dau do thoi gian
  send_vendor_message(ping_request, sizeof(payload), payload); //Client subscribe 0xC001 se tra loi ngay
  mesh_gateway_send_statistics(); //Gui $MESH,... len PC moi 10 s
  update_mesh_display(); //Cap nhat ca khi khong co goi moi (RTT, so goi mat)
} //Het ham ping_timer_callback

static void format_tenths(char *buffer, size_t size, int32_t value){ //Doi so nhan 10 thanh chuoi, vi du -53 thanh "-5.3"
  const char *sign = ""; //Dau, mac dinh khong co

  if (value<0){ //So am
    sign = "-";
    value = -value;
  } //Het kiem tra so am
  snprintf(buffer, size, "%s%ld.%ld", sign, (long)(value/10), (long)(value%10));
} //Het ham format_tenths

static void update_mesh_display(void){
  const mesh_gateway_statistics_t *statistics = mesh_gateway_get_statistics(); //Thong ke hien tai
  uint32_t loss_tenths = mesh_gateway_get_loss_tenths(); //Ti le mat goi nhan 10
  sensor_readings_t readings; //So do moi nhat
  char temperature_text[8]; //Vi du "-40.0"
  char humidity_text[8]; //Vi du "100.0"
  char text[24]; //1 dong LCD

  if (mesh_gateway_get_latest_readings(&readings)){ //Da co so do qua mesh
    if (readings.dht22_valid){
      format_tenths(temperature_text, sizeof(temperature_text), readings.dht22_temperature_tenths);
      format_tenths(humidity_text, sizeof(humidity_text), readings.dht22_humidity_tenths);
      snprintf(text, sizeof(text), "DHT22 %s %s", temperature_text, humidity_text); //Vi du "DHT22 28.3 64.7"
    } else {
      snprintf(text, sizeof(text), "DHT22 no data");
    } //Het kiem tra DHT22
    lcd_print(text, 3);
    if (readings.aht20_valid){
      format_tenths(temperature_text, sizeof(temperature_text), readings.aht20_temperature_tenths);
      format_tenths(humidity_text, sizeof(humidity_text), readings.aht20_humidity_tenths);
      snprintf(text, sizeof(text), "AHT20 %s %s", temperature_text, humidity_text);
    } else {
      snprintf(text, sizeof(text), "AHT20 no data");
    } //Het kiem tra AHT20
    lcd_print(text, 4);
  } //Het kiem tra co so do
  snprintf(text, sizeof(text), "Received %lu", (unsigned long)statistics->received_count); //So goi nhan qua mesh
  lcd_print(text, 5);
  snprintf(text, sizeof(text), "Lost %lu %lu.%lu%%", (unsigned long)statistics->lost_count, (unsigned long)(loss_tenths/10), (unsigned long)(loss_tenths%10)); //Vi du "Lost 3 2.4%"
  lcd_print(text, 6);
  snprintf(text, sizeof(text), "RTT %lu ms", (unsigned long)statistics->last_round_trip_milliseconds); //Thoi gian khu hoi ping gan nhat
  lcd_print(text, 7);
} //Het ham update_mesh_display

