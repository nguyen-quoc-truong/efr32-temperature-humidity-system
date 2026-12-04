#include "em_common.h"
#include "app_assert.h"
#include "sl_bluetooth.h"
#include "app.h"
#include "app_log.h" //Ham app_log in ra UART
#include "sl_sleeptimer.h" //Timer dinh ky, doc tick
#include "dht22.h" //Driver cam bien DHT22 (1-Wire)
#include "aht20.h" //Driver cam bien AHT20 (I2C)
#include "display.h" //Hien thi LCD
#include "ble_advertising.h" //Quang ba BLE nhiet do, do am
#include "uart_protocol.h" //Giao thuc UART voi PC
#include "moving_average.h" //Bo loc trung binh truot

#define SENSOR_PERIOD_DEFAULT_MILLISECONDS 2000 //Chu ky doc mac dinh
#define SENSOR_PERIOD_MINIMUM_MILLISECONDS 2000 //DHT22 can toi thieu 2 s giua 2 lan doc
#define SENSOR_PERIOD_MAXIMUM_MILLISECONDS 60000 //Chu ky doc toi da 60 s
#define FILTER_WINDOW_DEFAULT 3 //Mac dinh lay trung binh 3 lan do gan nhat
#define AHT20_POWER_UP_MILLISECONDS 100 //AHT20 can it nhat 40 ms sau khi cap nguon
#define AHT20_RETRY_MILLISECONDS 10000 //Chua co AHT20 thi 10 s thu khoi tao lai 1 lan

static sl_sleeptimer_timer_handle_t sensor_timer; //Timer doc cam bien dinh ky
static volatile bool sensor_read_requested = false; //Co bao den luc doc, volatile vi bi sua trong ngat
static uint32_t sensor_period_milliseconds = SENSOR_PERIOD_DEFAULT_MILLISECONDS; //Chu ky doc hien tai, doi duoc qua UART
static uint32_t filter_window = FILTER_WINDOW_DEFAULT; //So mau loc hien tai, doi duoc qua UART
static moving_average_t dht22_temperature_filter; //Bo loc nhiet do DHT22
static moving_average_t dht22_humidity_filter; //Bo loc do am DHT22
static moving_average_t aht20_temperature_filter; //Bo loc nhiet do AHT20
static moving_average_t aht20_humidity_filter; //Bo loc do am AHT20
static bool aht20_available = false; //AHT20 da khoi tao thanh cong va dang tra loi
static uint32_t aht20_last_attempt_tick = 0; //Tick cua lan thu khoi tao AHT20 gan nhat
static display_values_t display_values; //Cac gia tri dang hien tren LCD

static void sensor_timer_callback(sl_sleeptimer_timer_handle_t *handle, void *data){ //Chay trong ngat moi chu ky
  (void)handle; //Khong dung, tranh canh bao
  (void)data; //Khong dung, tranh canh bao
  sensor_read_requested = true; //Chi bat co, viec doc lam trong app_process_action
} //Het ham sensor_timer_callback

static void reset_filters(void){ //Xoa ca 4 bo loc va dat lai so mau
  moving_average_init(&dht22_temperature_filter, filter_window);
  moving_average_init(&dht22_humidity_filter, filter_window);
  moving_average_init(&aht20_temperature_filter, filter_window);
  moving_average_init(&aht20_humidity_filter, filter_window);
} //Het ham reset_filters

static void try_initialize_aht20(void){ //Thu khoi tao AHT20 va bao ket qua len PC
  aht20_last_attempt_tick = sl_sleeptimer_get_tick_count(); //Ghi lai thoi diem thu
  if (aht20_init()==SL_STATUS_OK){ //Cam bien tra loi va da hieu chuan
    aht20_available = true;
    uart_protocol_send_status("AHT20 CONNECTED"); //Bao PC cam bien da san sang
  } else {
    aht20_available = false;
    display_values.aht20_valid = false; //LCD hien "Not available"
    uart_protocol_send_error("AHT20 NOT FOUND"); //Bao PC chua thay cam bien
  } //Het kiem tra khoi tao
} //Het ham try_initialize_aht20

static void handle_aht20_failure(sl_status_t status){ //Xu ly loi khi do AHT20
  if (status==SL_STATUS_FAIL){ //Sai CRC: du lieu bi nhieu, van giu ket noi, chu ky sau do lai
    uart_protocol_send_error("AHT20 CRC ERROR");
  } else if (status==SL_STATUS_BUSY){ //Cam bien chua do xong
    uart_protocol_send_error("AHT20 BUSY");
  } else { //NACK, timeout, loi bus: coi nhu mat ket noi, 10 s sau thu lai
    aht20_available = false;
    display_values.aht20_valid = false;
    uart_protocol_send_error("AHT20 NOT FOUND");
  } //Het phan loai loi
  ble_advertising_set_aht20(false, 0, 0); //Chu ky nay khong co so do AHT20
  ble_advertising_commit(); //Phat goi cua chu ky nay
  display_show_error("AHT20 error"); //Bao loi tren LCD
} //Het ham handle_aht20_failure

static void read_dht22(void){ //Doc DHT22, loc, gui len PC, cap nhat LCD va BLE
  dht22_data_t dht22_data; //Ket qua do
  int16_t temperature_filtered; //Nhiet do sau loc, x10
  uint16_t humidity_filtered; //Do am sau loc, x10

  if (dht22_read(&dht22_data)!=SL_STATUS_OK){ //Doc loi (khong tra loi hoac sai checksum)
    display_values.dht22_valid = false; //LCD hien "Not available"
    ble_advertising_set_dht22(false, 0, 0); //Bao ben nhan BLE la DHT22 loi
    uart_protocol_send_error("DHT22 READ FAILED");
    return;
  } //Het kiem tra doc
  temperature_filtered = (int16_t)moving_average_add(&dht22_temperature_filter, dht22_data.temperature_tenths); //Loc nhiet do
  humidity_filtered = (uint16_t)moving_average_add(&dht22_humidity_filter, dht22_data.humidity_tenths); //Loc do am
  uart_protocol_send_data("DHT22", temperature_filtered, humidity_filtered); //Gui gia tri da loc len PC
  ble_advertising_set_dht22(true, temperature_filtered, humidity_filtered); //Ghi vao goi, chua phat, cho AHT20 xong moi phat
  display_values.dht22_valid = true; //Cap nhat gia tri cho LCD
  display_values.dht22_temperature_tenths = temperature_filtered;
  display_values.dht22_humidity_tenths = humidity_filtered;
} //Het ham read_dht22

static void read_aht20_result(void){ //Doc ket qua AHT20 sau khi du 80 ms
  aht20_data_t aht20_data; //Ket qua do
  sl_status_t status; //Ket qua doc
  int16_t temperature_filtered; //Nhiet do sau loc, x10
  uint16_t humidity_filtered; //Do am sau loc, x10

  status = aht20_read_result(&aht20_data); //Doc 7 byte, kiem tra CRC
  if (status!=SL_STATUS_OK){
    handle_aht20_failure(status);
    return;
  } //Het kiem tra doc
  temperature_filtered = (int16_t)moving_average_add(&aht20_temperature_filter, aht20_data.temperature_tenths); //Loc nhiet do
  humidity_filtered = (uint16_t)moving_average_add(&aht20_humidity_filter, aht20_data.humidity_tenths); //Loc do am
  uart_protocol_send_data("AHT20", temperature_filtered, humidity_filtered); //Gui len PC
  ble_advertising_set_aht20(true, temperature_filtered, humidity_filtered); //Ghi vao goi
  ble_advertising_commit(); //Du 2 cam bien, phat goi cua chu ky nay
  display_values.aht20_valid = true; //Cap nhat gia tri cho LCD
  display_values.aht20_temperature_tenths = temperature_filtered;
  display_values.aht20_humidity_tenths = humidity_filtered;
  display_update(&display_values); //Ve lai LCD voi gia tri AHT20 moi
} //Het ham read_aht20_result

static void handle_command(const uart_command_t *command){ //Thuc hien lenh PC gui xuong
  switch (command->type){
    case UART_COMMAND_SET_PERIOD: //SET PERIOD <ms>
      if ((command->value<SENSOR_PERIOD_MINIMUM_MILLISECONDS) || (command->value>SENSOR_PERIOD_MAXIMUM_MILLISECONDS)){ //Ngoai pham vi
        uart_protocol_send_error("PERIOD OUT OF RANGE");
      } else {
        sensor_period_milliseconds = command->value; //Luu chu ky moi
        sl_sleeptimer_stop_timer(&sensor_timer); //Dung timer cu
        sl_sleeptimer_start_periodic_timer_ms(&sensor_timer, sensor_period_milliseconds, sensor_timer_callback, NULL, 0, 0); //Chay lai voi chu ky moi
        display_values.period_milliseconds = sensor_period_milliseconds; //LCD hien chu ky moi ngay lap tuc
        display_update(&display_values);
        uart_protocol_send_ok("PERIOD");
      } //Het kiem tra pham vi
      break;
    case UART_COMMAND_SET_ADVERTISING: //SET ADV <ms>
      if (ble_advertising_set_interval(command->value)==SL_STATUS_OK){ //Ham tu kiem tra pham vi 20 den 10240 ms
        uart_protocol_send_ok("ADV");
      } else {
        uart_protocol_send_error("ADV FAILED");
      } //Het kiem tra ket qua
      break;
    case UART_COMMAND_SET_FILTER: //SET FILTER <so mau>
      if ((command->value<1) || (command->value>MOVING_AVERAGE_MAXIMUM_WINDOW)){ //Ngoai pham vi 1 den 10
        uart_protocol_send_error("FILTER OUT OF RANGE");
      } else {
        filter_window = command->value; //Luu so mau moi
        reset_filters(); //Xoa bo loc cu, bat dau lai voi so mau moi
        display_values.filter_window = filter_window; //LCD hien so mau moi ngay lap tuc
        display_update(&display_values);
        uart_protocol_send_ok("FILTER");
      } //Het kiem tra pham vi
      break;
    case UART_COMMAND_GET_CONFIG: //GET CONFIG
      uart_protocol_send_config(sensor_period_milliseconds, ble_advertising_get_interval(), filter_window);
      break;
    default: //Lenh sai cu phap
      uart_protocol_send_error("UNKNOWN COMMAND");
      break;
  } //Het switch loai lenh
} //Het ham handle_command

SL_WEAK void app_init(void){
  app_log("Sensor node started\r\n"); //Bao board da khoi dong
  display_init(); //Khoi tao LCD
  dht22_init(); //Khoi tao cam bien DHT22
  reset_filters(); //Khoi tao 4 bo loc
  display_values.period_milliseconds = sensor_period_milliseconds; //Gia tri ban dau cho LCD
  display_values.filter_window = filter_window;
  sl_sleeptimer_delay_millisecond(AHT20_POWER_UP_MILLISECONDS); //Cho AHT20 on dinh sau khi cap nguon
  try_initialize_aht20(); //Thu khoi tao AHT20, chua cam thi van chay tiep voi DHT22
  sl_sleeptimer_start_periodic_timer_ms(&sensor_timer, sensor_period_milliseconds, sensor_timer_callback, NULL, 0, 0); //Goi callback moi chu ky
  uart_protocol_send_config(sensor_period_milliseconds, ble_advertising_get_interval(), filter_window); //Bao cau hinh ban dau cho PC
} //Het ham app_init

SL_WEAK void app_process_action(void){ //Duoc goi lien tuc trong vong lap chinh
  uart_command_t command; //Lenh tu PC
  sl_status_t status; //Ket qua ra lenh do AHT20
  uint32_t retry_ticks = sl_sleeptimer_ms_to_tick(AHT20_RETRY_MILLISECONDS); //10 s doi sang tick

  if (uart_protocol_poll(&command)){ //Nhan du 1 dong lenh
    handle_command(&command);
  } //Het kiem tra lenh
  if (sensor_read_requested){ //Timer bao da den luc doc
    sensor_read_requested = false; //Ha co
    read_dht22(); //DHT22 doc xong ngay (khoang 5 ms)
    if (aht20_available){ //AHT20 dang hoat dong
      status = aht20_start_measurement(); //Chi ra lenh do, 80 ms sau moi doc
      if (status!=SL_STATUS_OK){
        handle_aht20_failure(status);
      } //Het kiem tra ra lenh do
    } else {
      ble_advertising_set_aht20(false, 0, 0); //Khong co AHT20
      ble_advertising_commit(); //Phat goi ngay voi rieng DHT22
      if ((sl_sleeptimer_get_tick_count() - aht20_last_attempt_tick)>=retry_ticks){ //Da qua 10 s ke tu lan thu truoc
        try_initialize_aht20(); //Thu lai, ho tro cam nong cam bien
      } //Het kiem tra thoi gian thu lai
    } //Het xu ly AHT20 trong chu ky
    display_update(&display_values); //Ve lai LCD voi gia tri DHT22 moi
  } //Het xu ly chu ky doc
  if (aht20_available && aht20_is_result_ready()){ //Da du 80 ms tu luc ra lenh do
    read_aht20_result();
  } //Het kiem tra ket qua AHT20
} //Het ham app_process_action

void sl_bt_on_event(sl_bt_msg_t *evt){
  switch (SL_BT_MSG_ID(evt->header)){
    case sl_bt_evt_system_boot_id: //Stack BLE da san sang
      ble_advertising_start(); //Bat dau quang ba
      break;
    default:
      break;
  } //Het switch su kien
} //Het ham sl_bt_on_event
