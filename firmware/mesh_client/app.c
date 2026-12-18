/***************************************************************************//**
 * @file app.c
 * @brief Core application logic for the vendor client node.
 *******************************************************************************
 * # License
 * <b>Copyright 2022 Silicon Laboratories Inc. www.silabs.com</b>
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
#include "sl_sensor_rht.h"

#include "em_cmu.h"
#include "em_gpio.h"

#include "my_model_def.h"
#include "secure_receiver.h" //Giai ma va chong phat lai goi quang ba cua sensor node

#include "app_button_press.h"
#include "sl_simple_button.h"
#include "sl_simple_button_instances.h"
#include "sl_simple_led_instances.h"
#include "sl_sleeptimer.h"

#define EX_B0_PRESS                                 ((1) << 5)
#define EX_B0_LONG_PRESS                            ((1) << 6)
#define EX_B1_PRESS                                 ((1) << 7)
#define EX_B1_LONG_PRESS                            ((1) << 8)

// Timing
// Check section 4.2.2.2 of Mesh Profile Specification 1.0 for format
#define STEP_RES_100_MILLI                          0
#define STEP_RES_1_SEC                              ((1) << 6)
#define STEP_RES_10_SEC                             ((2) << 6)
#define STEP_RES_10_MIN                             ((3) << 6)

#define STEP_RES_BIT_MASK                           0xC0

// Max x is 63
#define SET_100_MILLI(x)                            (uint8_t)(STEP_RES_100_MILLI | ((x) & (0x3F)))
#define SET_1_SEC(x)                                (uint8_t)(STEP_RES_1_SEC | ((x) & (0x3F)))
#define SET_10_SEC(x)                               (uint8_t)(STEP_RES_10_SEC | ((x) & (0x3F)))
#define SET_10_MIN(x)                               (uint8_t)(STEP_RES_10_MIN | ((x) & (0x3F)))

/// Advertising Provisioning Bearer
#define PB_ADV                                      0x1
/// GATT Provisioning Bearer
#define PB_GATT                                     0x2

// Used button indexes
#define BUTTON_PRESS_BUTTON_0                       0
#define BUTTON_PRESS_BUTTON_1                       1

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

static uint8_t temperature[4] = {0, 0, 0, 0};
static uint8_t humidity[4] = {0, 0, 0, 0};
static uint8_t sensor_data[8];
static uint16_t my_address = 0;

static uint32_t periodic_timer_ms = 0;
bool select_update_mode = false;

static uint8_t period_idx = 0;
static uint8_t periods[] = {
  SET_100_MILLI(10),        /* 1s */
  SET_1_SEC(10),           /* 10s   */
  SET_10_SEC(6),          /* 1min  */
  SET_10_MIN(1),           /* 10min */
  0
};

static my_model_t my_model = {
  .elem_index = PRIMARY_ELEMENT,
  .vendor_id = VENDOR_ID,
  .model_id = MY_VENDOR_CLIENT_ID,
  .publish = 1,
  .opcodes_len = NUMBER_OF_OPCODES,
  .opcodes_data = {sensor_status, student_id_status, uptime_status, led_status, secure_sensor_status, ping_request, ping_response}
};
#define STUDENT_COUNT 4
static const uint32_t student_ids[STUDENT_COUNT]={0x20200359, 0x21200270, 0x22200172, 0x22200112};

#define LED_PERIOD_MS 5000
static uint8_t led_counter=0;
static app_timer_t led_timer;

static void factory_reset(void);
static void read_sensor_data(void);
static void setup_periodcal_update(uint8_t interval);
static void delay_reset_ms(uint32_t ms);
static void choose_period(uint8_t update_interval);
static void initialize_client_settings(void);
static void send_vendor_message(uint8_t opcode, uint8_t length, const uint8_t *data);
static void send_student_ids(void);
static void send_uptime(void);
static void send_led_state(void);
static void led_timer_callback(app_timer_t *handle, void *data);
static bool mesh_ready = false; //Da duoc cap phat va cau hinh, moi publish vao mesh duoc
static void handle_advertisement_report(sl_bt_evt_scanner_legacy_advertisement_report_t *report); //Xu ly 1 goi quang ba BLE quet duoc
static void update_security_display(uint32_t counter); //Hien bo dem va so goi bi chan len LCD

void app_button_press_select_period_update_cb(uint8_t button, uint8_t duration);

/**************************************************************************//**
 * Application Init.
 *****************************************************************************/
SL_WEAK void app_init(void)
{
  app_log("=================\r\n");
  app_log("Client Device\r\n");
  app_button_press_enable();
  sl_led_turn_off(&sl_led_led0);
  sl_led_turn_off(&sl_led_led1);
  app_timer_start(&led_timer, LED_PERIOD_MS, led_timer_callback, NULL, true);
  if (secure_receiver_init()){ //Nap khoa AES va kiem tra bang vector mau
    app_log("Crypto self test passed\r\n");
  } else {
    app_log("Crypto self test FAILED\r\n");
  } //Het kiem tra ma hoa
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
  snprintf(name, NAME_BUF_LEN, "Client %02x:%02x",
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
      // Button 0 short press: send uptime
      if (evt->data.evt_system_external_signal.extsignals&EX_B0_PRESS) {
        send_uptime();
      }
      // Button 1 short press: send LED state
      if (evt->data.evt_system_external_signal.extsignals&EX_B1_PRESS) {
        send_led_state();
      }
      // Button 0 long press: send student IDs
      if (evt->data.evt_system_external_signal.extsignals&EX_B0_LONG_PRESS) {
        send_student_ids();
      }
      if (evt->data.evt_system_external_signal.extsignals&EX_B1_LONG_PRESS){ //Giu BTN1 1-5 s: xoa bo dem chong phat lai, van giu cap phat mesh
        secure_receiver_clear_saved_state(); //Goi hop le tiep theo duoc nhan lam moc moi
        app_log("Replay state cleared\r\n"); //Bao trong log
        lcd_print("Replay state reset", 5); //Bao tren LCD
      } //Het kiem tra BTN1 giu lau
      break;
    }
    case sl_bt_evt_scanner_legacy_advertisement_report_id: //Goi quang ba BLE quet duoc, stack mesh luon quet nen ung dung nhan duoc
      handle_advertisement_report(&evt->data.evt_scanner_legacy_advertisement_report);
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
  switch (SL_BT_MSG_ID(evt->header)) {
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
        initialize_client_settings();
        lcd_print("Node ready", SL_BTMESH_WSTK_LCD_ROW_STATUS_CFG_VAL);
      } else {
        app_log("Node unprovisioned\r\n");
        // Start unprovisioned Beaconing using PB-ADV and PB-GATT Bearers (done automatically now)
        app_log("Send unprovisioned beacons.\r\n");
        lcd_print("Node unprovisioned", SL_BTMESH_WSTK_LCD_ROW_STATUS_CFG_VAL);
      }
      break;

    // -------------------------------
    // Provisioning Events
    case sl_btmesh_evt_node_provisioned_id:
      app_log("Provisioning done. Address: 0x%04x, IV Index: 0x%lx\r\n",
              evt->data.evt_node_provisioned.address,
              evt->data.evt_node_provisioned.iv_index);
      initialize_client_settings();
      lcd_print("Provisioning done.", SL_BTMESH_WSTK_LCD_ROW_STATUS_CFG_VAL);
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
              evt->data.evt_node_key_added.type == 0 ? "Network" : "Application",
              evt->data.evt_node_key_added.index);
      break;

    case sl_btmesh_evt_node_config_set_id:
      app_log("Evt_node_config_set_id\r\n\t");
      break;

    case sl_btmesh_evt_node_model_config_changed_id:
      app_log("Model config changed, type: %d, elem_addr: %x, model_id: %x, vendor_id: %x\r\n",
              evt->data.evt_node_model_config_changed.node_config_state,
              evt->data.evt_node_model_config_changed.element_address,
              evt->data.evt_node_model_config_changed.model_id,
              evt->data.evt_node_model_config_changed.vendor_id);
      break;
    case sl_btmesh_evt_vendor_model_receive_id: { //Server gui xuong (Client subscribe 0xC001)
      sl_btmesh_evt_vendor_model_receive_t *receive_event = &evt->data.evt_vendor_model_receive; //Du lieu nhan duoc
      if ((receive_event->opcode==ping_request) && (receive_event->payload.len==2)){ //Lenh ping 2 byte
        send_vendor_message(ping_response, 2, receive_event->payload.data); //Tra lai ngay de server tinh thoi gian khu hoi
      } //Het kiem tra ping
      break;
    }
    // -------------------------------
    // Default event handler.
    default:
      break;
  }
}

void app_button_press_cb(uint8_t button, uint8_t duration)
{
  if(select_update_mode) {
      app_button_press_select_period_update_cb(button, duration);
      return;
  }
  // Selecting action by duration
  switch (duration) {
    case APP_BUTTON_PRESS_DURATION_SHORT:
      // Handling of button press less than 0.25s
    case APP_BUTTON_PRESS_DURATION_MEDIUM:
      // Handling of button press greater than 0.25s and less than 1s
      if (button == BUTTON_PRESS_BUTTON_0) {
        sl_bt_external_signal(EX_B0_PRESS);
      } else {
        sl_bt_external_signal(EX_B1_PRESS);
      }
      break;
    case APP_BUTTON_PRESS_DURATION_LONG:
      // Handling of button press greater than 1s and less than 5s
      if (button == BUTTON_PRESS_BUTTON_0) {
        sl_bt_external_signal(EX_B0_LONG_PRESS);
      } else {
        sl_bt_external_signal(EX_B1_LONG_PRESS);
      }
      break;
    case APP_BUTTON_PRESS_DURATION_VERYLONG:
      break;
    default:
      break;
  }
}

/// Temperature and Humidity
static void read_sensor_data(void)
{
//  float temp;
  if(sl_sensor_rht_get((uint32_t *)humidity, (int32_t *)temperature) != SL_STATUS_OK) {
    app_log("Error while reading temperature and humidity sensor. Clear the buffer.\r\n");
    memset(temperature, 0, sizeof(temperature));
    memset(humidity, 0, sizeof(humidity));
  }
//  app_log("Temp: %ld.%ld Celsius\r\n", (*(int32_t *)temperature) / 1000,(*(int32_t *)temperature) % 1000);
//  app_log("Hum: %ld %%\r\n", (*(uint32_t *)humidity) / 1000);

  for (int i = 0; i < 4; i ++) {
      sensor_data[i] = humidity[i];
      sensor_data[i + 4] = temperature[i];
  }
}


/// Reset
static void factory_reset(void)
{
  app_log("Factory reset\r\n");
  secure_receiver_clear_saved_state(); //Xoa ca bo dem chong phat lai, tranh chan nham khi Kit A bi xoa flash
  sl_btmesh_node_reset();
  delay_reset_ms(100);
}

static void app_reset_timer_cb(app_timer_t *handle, void *data)
{
  (void)handle;
  (void)data;
  sl_bt_system_reboot();
}

static app_timer_t app_reset_timer;
static void delay_reset_ms(uint32_t ms)
{
  if(ms < 10) {
      ms = 10;
  }
  app_timer_start(&app_reset_timer,
                  ms,
                  app_reset_timer_cb,
                  NULL,
                  false);

}

/// Update Interval
static void periodic_update_timer_cb(app_timer_t *handle, void *data)
{
  (void)handle;
  (void)data;
  sl_status_t sc;
  app_log("New data update\r\n");
  read_sensor_data();
  sc = sl_btmesh_vendor_model_set_publication(my_model.elem_index,
                                              my_model.vendor_id,
                                              my_model.model_id,
                                              my_model.opcodes_data[0],
                                              1,
                                              DATA_LENGTH,
                                              sensor_data);
  if(sc != SL_STATUS_OK) {
    app_log("Set publication error: 0x%04lX\r\n", sc);
  } else {
    app_log("Set publication done. Publishing...\r\n");
    sc = sl_btmesh_vendor_model_publish(my_model.elem_index,
                                        my_model.vendor_id,
                                        my_model.model_id);
    if (sc != SL_STATUS_OK) {
      app_log("Publish error: 0x%04lX\r\n", sc);
    } else {
      app_log("Publish done.\r\n");
    }
  }
}

static void parse_period(uint8_t interval)
{
  switch (interval & STEP_RES_BIT_MASK) {
    case STEP_RES_100_MILLI:
      periodic_timer_ms = 100 * (interval & (~STEP_RES_BIT_MASK));
      break;
    case STEP_RES_1_SEC:
      periodic_timer_ms = 1000 * (interval & (~STEP_RES_BIT_MASK));
      break;
    case STEP_RES_10_SEC:
      periodic_timer_ms = 10000 * (interval & (~STEP_RES_BIT_MASK));
      break;
    case STEP_RES_10_MIN:
      // 10 min = 600000ms
      periodic_timer_ms = 600000 * (interval & (~STEP_RES_BIT_MASK));
      break;
    default:
      // Set to 0 for "No update" case or invalid interval
      periodic_timer_ms = 0;
      break;
  }
}

static app_timer_t periodic_update_timer;
static void setup_periodcal_update(uint8_t interval)
{
  // Stop existing timer first
  app_timer_stop(&periodic_update_timer);
  
  parse_period(interval);
  
  // Only start timer if periodic_timer_ms is not 0
  if (periodic_timer_ms > 0) {
    app_timer_start(&periodic_update_timer,
                    periodic_timer_ms,
                    periodic_update_timer_cb,
                    NULL,
                    true);
  } else {
    app_log("Periodic update stopped.\r\n");
  }
}
void choose_period(uint8_t choose)
{
  lcd_print("Hold PB0 to choose", 3);
  lcd_print("Choose your period update: ", 4);
  switch (choose) {
    case 0:
      lcd_print("1 second", 5);
      break;
    case 1:
      lcd_print("10 seconds", 5);
      break;
    case 2:
      lcd_print("1 minute", 5);
      break;
    case 3:
      lcd_print("10 minutes", 5);
      break;
    default:
      lcd_print("No update", 5);
      break;
  }
}

void print_update_time(uint8_t choose)
{
  switch (choose) {
    case 0:
      app_log("1s\r\n");
      break;
    case 1:
      app_log("10s\r\n");
      break;
    case 2:
      app_log("1m\r\n");
      break;
    case 3:
      app_log("10m\r\n");
      break;
    default:
      app_log("No update\r\n");
      break;
  }
}

void app_button_press_select_period_update_cb(uint8_t button, uint8_t duration)
{
  // Selecting action by duration
  switch (duration) {
    case APP_BUTTON_PRESS_DURATION_SHORT:
      // Handling of button press less than 0.25s
      if(button == BUTTON_PRESS_BUTTON_0) {
        if(period_idx < sizeof(periods) - 1)
          period_idx++;
        else
          period_idx = 0;
      } else {
        if(period_idx > 0)
          period_idx--;
        else
          period_idx = sizeof(periods) - 1;
      }
      choose_period(period_idx);

      break;
    case APP_BUTTON_PRESS_DURATION_LONG:
      // Handling of button press greater than 1s and less than 5s
      if (button == BUTTON_PRESS_BUTTON_0) {
        select_update_mode = false;
        app_log("Mode %1d selected.\r\n", period_idx);
        app_log("Period update time: ");
        print_update_time(period_idx);
        setup_periodcal_update(periods[period_idx]);
        lcd_print("PB0: Public data", 3);
        lcd_print("PB1: Set period", 4);
        app_log("B1 Pressed. Set periodic update done.\r\n");
      }
      break;
    default:
      break;
  }
}

/**************************************************************************//**
 * Initialize client settings for the node.
 * This function is called both for newly provisioned nodes and already provisioned nodes.
 *****************************************************************************/
static void initialize_client_settings(void)
{
  sl_status_t sc;
  
  app_log("Setting up client functionality...\r\n");
  
  // Enable relay functionality
  sc=sl_btmesh_test_set_relay(1, 0, 0);
  if (sc!=SL_STATUS_OK) {
    app_log("Relay not supported (0x%04lX), continue without relay\r\n", sc);
  } else {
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

  mesh_ready = true; //Tu day goi hop le duoc chuyen vao mesh
  app_log("Client initialization complete\r\n");
  lcd_print("PB0: Public data", 3);
  lcd_print("PB1: Set period", 4);
}
static void send_vendor_message(uint8_t opcode, uint8_t length, const uint8_t *data){
  sl_status_t sc;
  sc=sl_btmesh_vendor_model_set_publication(my_model.elem_index, my_model.vendor_id, my_model.model_id, opcode, 1, length, data);
  if (sc!=SL_STATUS_OK) {
    app_log("Set publication error: 0x%04lX\r\n", sc);
    return;
  }
  sc=sl_btmesh_vendor_model_publish(my_model.elem_index, my_model.vendor_id, my_model.model_id);
  if (sc!=SL_STATUS_OK) {
    app_log("Publish error: 0x%04lX\r\n", sc);
  } else {
    app_log("Publish done (opcode 0x%02X, %u bytes).\r\n", opcode, length);
  }
}
/* Exercise 1: payload = [count][ID 1: 4 bytes][ID 2: 4 bytes]..., most significant byte first */
static void send_student_ids(void){
  uint8_t payload[1 + 4*STUDENT_COUNT];
  uint8_t i;
  payload[0]=STUDENT_COUNT;
  for (i=0; i<STUDENT_COUNT; i++) {
    payload[1 + 4*i]=(student_ids[i]>>24)&0xFF;
    payload[2 + 4*i]=(student_ids[i]>>16)&0xFF;
    payload[3 + 4*i]=(student_ids[i]>>8)&0xFF;
    payload[4 + 4*i]=student_ids[i]&0xFF;
    app_log("Student ID %u: %08lX\r\n", i + 1, (unsigned long)student_ids[i]);
  }
  send_vendor_message(student_id_status, sizeof(payload), payload);
}
/* Exercise 2, Button 0: payload = uptime in seconds, 4 bytes, little-endian */
static void send_uptime(void){
  uint64_t milliseconds;
  uint32_t seconds;
  uint8_t payload[4];
  sl_sleeptimer_tick64_to_ms(sl_sleeptimer_get_tick_count64(), &milliseconds);
  seconds=(uint32_t)(milliseconds/1000);
  payload[0]=seconds&0xFF;
  payload[1]=(seconds>>8)&0xFF;
  payload[2]=(seconds>>16)&0xFF;
  payload[3]=(seconds>>24)&0xFF;
  app_log("Uptime: %lu s\r\n", (unsigned long)seconds);
  send_vendor_message(uptime_status, sizeof(payload), payload);
}
/* Exercise 2, Button 1: payload = 1 byte, bit 1 = LED[0], bit 0 = LED[1] */
static void send_led_state(void){
  app_log("LED state: %u%u\r\n", (led_counter>>1)&1, led_counter&1);
  send_vendor_message(led_status, 1, &led_counter);
}
/* Every 5 s: count up 00 -> 01 -> 10 -> 11 -> 00 and show it on the LEDs */
static void led_timer_callback(app_timer_t *handle, void *data){
  (void)handle;
  (void)data;
  led_counter=(led_counter + 1)&0x03;
  if ((led_counter>>1)&1) {
    sl_led_turn_on(&sl_led_led0);
  } else {
    sl_led_turn_off(&sl_led_led0);
  }
  if (led_counter&1) {
    sl_led_turn_on(&sl_led_led1);
  } else {
    sl_led_turn_off(&sl_led_led1);
  }
}

static void format_tenths(char *buffer, size_t size, int32_t value){ //Doi so nhan 10 thanh chuoi, vi du -53 thanh "-5.3"
  const char *sign = ""; //Dau, mac dinh khong co

  if (value<0){ //So am
    sign = "-";
    value = -value;
  } //Het kiem tra so am
  snprintf(buffer, size, "%s%ld.%ld", sign, (long)(value/10), (long)(value%10));
} //Het ham format_tenths

static void handle_advertisement_report(sl_bt_evt_scanner_legacy_advertisement_report_t *report){
  uint8_t packed[SENSOR_PACKET_PACKED_LENGTH]; //So do da nen sau khi giai ma
  uint8_t payload[SECURE_SENSOR_PAYLOAD_LENGTH]; //Goi gui vao mesh
  uint32_t counter; //Bo dem cua sensor node
  sensor_readings_t readings; //So do giai nen de in log
  const secure_receiver_statistics_t *statistics = secure_receiver_get_statistics(); //Thong ke goi
  char temperature_text[8]; //Vi du "-40.0"
  char humidity_text[8]; //Vi du "100.0"

  switch (secure_receiver_process(report->address.addr, report->data.data, report->data.len, packed, &counter)){ //Tim, giai ma, kiem tra
    case SECURE_RECEIVER_ACCEPTED: //Goi hop le, xu ly tiep ben duoi
      break;
    case SECURE_RECEIVER_REPLAY: //Goi that nhung cu
      app_log("REPLAY blocked: counter %lu (total %lu)\r\n", (unsigned long)counter, (unsigned long)statistics->replay_count);
      update_security_display(counter); //Cap nhat LCD
      return;
    case SECURE_RECEIVER_FORGED: //Sai tag
      app_log("FORGED packet blocked (total %lu)\r\n", (unsigned long)statistics->forged_count);
      update_security_display(counter); //Cap nhat LCD
      return;
    default: //Thiet bi khac hoac goi trung: bo qua im lang
      return;
  } //Het switch ket qua
  app_log("Sensor packet %lu accepted, RSSI %d dBm\r\n", (unsigned long)counter, report->rssi);
  update_security_display(counter); //Cap nhat LCD
  if (sensor_packet_unpack(packed, &readings)){ //Giai nen de in log kiem tra
    if (readings.dht22_valid){
      format_tenths(temperature_text, sizeof(temperature_text), readings.dht22_temperature_tenths);
      format_tenths(humidity_text, sizeof(humidity_text), readings.dht22_humidity_tenths);
      app_log("  DHT22 %s C, %s %%\r\n", temperature_text, humidity_text);
    } //Het kiem tra DHT22
    if (readings.aht20_valid){
      format_tenths(temperature_text, sizeof(temperature_text), readings.aht20_temperature_tenths);
      format_tenths(humidity_text, sizeof(humidity_text), readings.aht20_humidity_tenths);
      app_log("  AHT20 %s C, %s %%\r\n", temperature_text, humidity_text);
    } //Het kiem tra AHT20
  } //Het kiem tra giai nen
  if (!mesh_ready){ //Chua cap phat thi chua co khoa mesh va dia chi publish
    app_log("  Not provisioned, packet not forwarded\r\n");
    return;
  } //Het kiem tra mesh
  memcpy(payload, packed, SENSOR_PACKET_PACKED_LENGTH); //Byte 0-5: so do nen (mesh tu ma hoa bang appkey)
  payload[6] = (uint8_t)(counter&0xFF); //Byte 6-7: 2 byte thap bo dem, server dung de tinh ti le mat goi
  payload[7] = (uint8_t)((counter>>8)&0xFF);
  send_vendor_message(secure_sensor_status, sizeof(payload), payload); //Publish len 0xC002, server subscribe
} //Het ham handle_advertisement_report

static void update_security_display(uint32_t counter){
  const secure_receiver_statistics_t *statistics = secure_receiver_get_statistics(); //Thong ke goi
  char text[24]; //1 dong LCD

  snprintf(text, sizeof(text), "Counter %lu", (unsigned long)counter); //Bo dem goi vua nhan
  lcd_print(text, 5);
  snprintf(text, sizeof(text), "Replay %lu", (unsigned long)statistics->replay_count); //So lan chan phat lai
  lcd_print(text, 6);
  snprintf(text, sizeof(text), "Forged %lu", (unsigned long)statistics->forged_count); //So lan chan goi gia
  lcd_print(text, 7);
} //Het ham update_security_display
