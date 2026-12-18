#include "advertising_crypto.h" //Ma hoa AES-CCM cho goi quang ba (Cau 3)
#include "em_common.h"
#include "app_assert.h"
#include "sl_bluetooth.h"
#include "app.h"
#include "app_log.h" //Ham app_log in ra UART
#include "sl_sleeptimer.h" //Timer dinh ky, doc tick
#include "system_configuration.h" //Kieu system_configuration_t
#include "dht22.h" //Driver cam bien DHT22 (1-Wire)
#include "aht20.h" //Driver cam bien AHT20 (I2C)
#include "display.h" //Hien thi LCD
#include "ble_advertising.h" //Quang ba BLE nhiet do, do am
#include "uart_protocol.h" //Giao thuc UART voi PC
#include "moving_average.h" //Bo loc trung binh truot
#include "configuration_storage.h" //Luu cau hinh vao flash (NVM3)

#define AHT20_POWER_UP_MILLISECONDS 100 //AHT20 can it nhat 40 ms sau khi cap nguon
#define AHT20_RETRY_MILLISECONDS 10000 //Chua co AHT20 thi 10 s thu khoi tao lai 1 lan

static sl_sleeptimer_timer_handle_t sensor_timer; //Timer doc cam bien dinh ky
static volatile bool sensor_read_requested = false; //Co bao den luc doc, volatile vi bi sua trong ngat
static const system_configuration_t default_configuration = SYSTEM_CONFIGURATION_DEFAULT; //Cau hinh mac dinh, dung khi chua luu hoac khi RESET CONFIG
static system_configuration_t configuration = SYSTEM_CONFIGURATION_DEFAULT; //Cau hinh hien tai, PC doi duoc qua UART va luu vao flash
static uint32_t measurement_sequence = 0; //So thu tu chu ky do, gui kem dong DATA de PC phat hien mat dong
static moving_average_t dht22_temperature_filter; //Bo loc nhiet do DHT22
static moving_average_t dht22_humidity_filter; //Bo loc do am DHT22
static moving_average_t aht20_temperature_filter; //Bo loc nhiet do AHT20
static moving_average_t aht20_humidity_filter; //Bo loc do am AHT20
static bool aht20_available = false; //AHT20 da khoi tao thanh cong va dang tra loi
static uint32_t aht20_last_attempt_tick = 0; //Tick cua lan thu khoi tao AHT20 gan nhat
static display_values_t display_values; //So do dang hien tren LCD

static void sensor_timer_callback(sl_sleeptimer_timer_handle_t *handle, void *data){ //Chay trong ngat moi chu ky
  (void)handle; //Khong dung, tranh canh bao
  (void)data; //Khong dung, tranh canh bao
  sensor_read_requested = true; //Chi bat co, viec doc lam trong app_process_action
} //Het ham sensor_timer_callback

static bool dht22_enabled(void){ //DHT22 duoc do khi che do la ALL hoac DHT22
  return configuration.sensor_mode!=SENSOR_MODE_AHT20;
} //Het ham dht22_enabled

static bool aht20_enabled(void){ //AHT20 duoc do khi che do la ALL hoac AHT20
  return configuration.sensor_mode!=SENSOR_MODE_DHT22;
} //Het ham aht20_enabled

static void reset_filters(void){ //Xoa ca 4 bo loc va dat lai so mau
  moving_average_init(&dht22_temperature_filter, configuration.filter_window);
  moving_average_init(&dht22_humidity_filter, configuration.filter_window);
  moving_average_init(&aht20_temperature_filter, configuration.filter_window);
  moving_average_init(&aht20_humidity_filter, configuration.filter_window);
} //Het ham reset_filters

static void refresh_display(void){ //Ve lai LCD voi so do va cau hinh hien tai
  display_update(&display_values, &configuration);
} //Het ham refresh_display

static void save_configuration(void){ //Luu cau hinh vao flash, bao loi neu khong ghi duoc
  if (configuration_storage_save(&configuration)!=SL_STATUS_OK){ //Ghi NVM3 that bai
    uart_protocol_send_error("CONFIG SAVE FAILED");
  } //Het kiem tra ghi
} //Het ham save_configuration

static void apply_configuration(void){ //Ap dung toan bo cau hinh hien tai cho timer, BLE, bo loc va LCD
  sl_sleeptimer_stop_timer(&sensor_timer); //Dung timer cu (neu chua chay thi ham chi tra ve loi, khong sao)
  sl_sleeptimer_start_periodic_timer_ms(&sensor_timer, configuration.period_milliseconds, sensor_timer_callback, NULL, 0, 0); //Chay timer voi chu ky hien tai
  ble_advertising_set_interval(configuration.advertising_interval_milliseconds); //Chua quang ba thi chi luu, dang quang ba thi doi ngay
  ble_advertising_set_mode(configuration.advertising_mode); //Goi thuong hay ma hoa
  reset_filters(); //Bo loc theo so mau hien tai
  refresh_display(); //LCD hien cau hinh hien tai
} //Het ham apply_configuration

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

#if SENSOR_SIMULATION_ENABLED
static uint32_t simulation_random_state = 12345; //Trang thai bo sinh so gia ngau nhien
static int32_t simulation_noise(void){ //So gia ngau nhien tu -2 den 2 (tuc -0.2 den 0.2), bo sinh dong du tuyen tinh
  simulation_random_state = simulation_random_state*1103515245u + 12345u; //Cong thuc LCG cua thu vien C
  return (int32_t)((simulation_random_state>>16)%5) - 2; //Lay bit cao vi bit thap kem ngau nhien
} //Het ham simulation_noise

static void simulation_read(int16_t *temperature_tenths, uint16_t *humidity_tenths, int16_t temperature_offset_tenths){ //Tao so do gia bien doi cham theo song tam giac
  uint32_t phase = measurement_sequence%SIMULATION_PERIOD_CYCLES; //Vi tri trong 1 chu ky gia lap
  int32_t wave; //Song tam giac di len roi di xuong
  if (phase<SIMULATION_PERIOD_CYCLES/2){ //Nua dau: tang dan
    wave = (int32_t)phase;
  } else { //Nua sau: giam dan
    wave = (int32_t)(SIMULATION_PERIOD_CYCLES - phase);
  } //Het tinh song tam giac
  *temperature_tenths = (int16_t)(SIMULATION_TEMPERATURE_BASE_TENTHS + wave*2 + temperature_offset_tenths + simulation_noise()); //Nhiet do tang tu 28.0 len khoang 34.0 C roi giam
  *humidity_tenths = (uint16_t)(SIMULATION_HUMIDITY_BASE_TENTHS - wave*3 + simulation_noise()); //Do am giam tu 65.0 xuong khoang 56.0 % roi tang
} //Het ham simulation_read
#endif
static void read_dht22(void){ //Doc DHT22, loc, gui len PC, cap nhat LCD va BLE
  dht22_data_t dht22_data; //Ket qua do
  int16_t temperature_filtered; //Nhiet do sau loc, x10
  uint16_t humidity_filtered; //Do am sau loc, x10

#if SENSOR_SIMULATION_ENABLED
  simulation_read(&dht22_data.temperature_tenths, &dht22_data.humidity_tenths, 0); //Che do gia lap: khong doc cam bien
#else
  if (dht22_read(&dht22_data)!=SL_STATUS_OK){ //Doc loi (khong tra loi hoac sai checksum)
    display_values.dht22_valid = false; //LCD hien "Not available"
    ble_advertising_set_dht22(false, 0, 0); //Bao ben nhan BLE la DHT22 loi
    uart_protocol_send_error("DHT22 READ FAILED");
    return;
  } //Het kiem tra doc
#endif
  temperature_filtered = (int16_t)moving_average_add(&dht22_temperature_filter, dht22_data.temperature_tenths); //Loc nhiet do
  humidity_filtered = (uint16_t)moving_average_add(&dht22_humidity_filter, dht22_data.humidity_tenths); //Loc do am
  uart_protocol_send_data(measurement_sequence, DHT22_SENSOR_NAME, temperature_filtered, humidity_filtered); //Gui gia tri da loc kem so thu tu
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

#if SENSOR_SIMULATION_ENABLED
  simulation_read(&aht20_data.temperature_tenths, &aht20_data.humidity_tenths, SIMULATION_AHT20_OFFSET_TENTHS); //Che do gia lap: khong dung I2C
  status = SL_STATUS_OK; //Gia lap luon thanh cong
#else
  status = aht20_read_result(&aht20_data); //Doc 7 byte, kiem tra CRC
#endif
  if (status!=SL_STATUS_OK){
    handle_aht20_failure(status);
    return;
  } //Het kiem tra doc
  temperature_filtered = (int16_t)moving_average_add(&aht20_temperature_filter, aht20_data.temperature_tenths); //Loc nhiet do
  humidity_filtered = (uint16_t)moving_average_add(&aht20_humidity_filter, aht20_data.humidity_tenths); //Loc do am
  uart_protocol_send_data(measurement_sequence, AHT20_SENSOR_NAME, temperature_filtered, humidity_filtered); //Cung so thu tu voi DHT22 cua chu ky nay
  ble_advertising_set_aht20(true, temperature_filtered, humidity_filtered); //Ghi vao goi
  ble_advertising_commit(); //Du 2 cam bien, phat goi cua chu ky nay
  display_values.aht20_valid = true; //Cap nhat gia tri cho LCD
  display_values.aht20_temperature_tenths = temperature_filtered;
  display_values.aht20_humidity_tenths = humidity_filtered;
  refresh_display(); //Ve lai LCD voi gia tri AHT20 moi
} //Het ham read_aht20_result

static void run_measurement_cycle(void){ //1 chu ky do: DHT22 doc ngay, AHT20 ra lenh do
  uint32_t retry_ticks = sl_sleeptimer_ms_to_tick(AHT20_RETRY_MILLISECONDS); //10 s doi sang tick
  sl_status_t status; //Ket qua ra lenh do AHT20

  measurement_sequence++; //So thu tu moi cho chu ky nay
  if (dht22_enabled()){ //PC cho phep do DHT22
    read_dht22(); //DHT22 doc xong ngay (khoang 5 ms)
  } else {
    display_values.dht22_valid = false; //Khong do thi khong co so moi
    ble_advertising_set_dht22(false, 0, 0); //Bao ben nhan BLE la khong co DHT22
  } //Het xu ly DHT22
  if (!aht20_enabled()){ //PC tat AHT20
    ble_advertising_set_aht20(false, 0, 0);
    ble_advertising_commit(); //Phat goi ngay voi rieng DHT22
  } else if (SENSOR_SIMULATION_ENABLED){ //Che do gia lap: tao so do AHT20 ngay, khong ra lenh qua I2C
    read_aht20_result();
  } else if (aht20_available){ //AHT20 dang hoat dong
    status = aht20_start_measurement(); //Chi ra lenh do, 80 ms sau moi doc
    if (status!=SL_STATUS_OK){
      handle_aht20_failure(status); //Loi thi handle_aht20_failure tu phat goi
    } //Het kiem tra ra lenh do
  } else {
    ble_advertising_set_aht20(false, 0, 0); //Khong co AHT20
    ble_advertising_commit(); //Phat goi ngay voi rieng DHT22
    if ((sl_sleeptimer_get_tick_count() - aht20_last_attempt_tick)>=retry_ticks){ //Da qua 10 s ke tu lan thu truoc
      try_initialize_aht20(); //Thu lai, ho tro cam nong cam bien
    } //Het kiem tra thoi gian thu lai
  } //Het xu ly AHT20
  refresh_display(); //Ve lai LCD voi gia tri DHT22 moi
} //Het ham run_measurement_cycle

static void run_attack_test(bool forged){ //TEST FORGED / TEST REPLAY: chi dung de demo chong tan cong o Cau 3
  sl_status_t status = ble_advertising_start_attack_test(forged); //Bat dau phat goi tan cong tu chu ky do tiep theo

  if (status==SL_STATUS_OK){
    uart_protocol_send_ok(forged ? "TEST FORGED" : "TEST REPLAY");
  } else if (status==SL_STATUS_NOT_READY){
    uart_protocol_send_error("TEST NO OLD PACKET YET"); //Can it nhat 5 goi ma hoa
  } else {
    uart_protocol_send_error("TEST NEEDS BLE SECURE"); //Chi thu khi dang phat goi ma hoa
  } //Het kiem tra ket qua
} //Het ham run_attack_test

static void handle_command(const uart_command_t *command){ //Thuc hien lenh PC gui xuong
  switch (command->type){
    case UART_COMMAND_SET_PERIOD: //SET PERIOD <ms>
      if ((command->value<SENSOR_PERIOD_MINIMUM_MILLISECONDS) || (command->value>SENSOR_PERIOD_MAXIMUM_MILLISECONDS)){ //Ngoai pham vi
        uart_protocol_send_error("PERIOD OUT OF RANGE");
        break;
      } //Het kiem tra pham vi
      configuration.period_milliseconds = command->value; //Luu chu ky moi
      sl_sleeptimer_stop_timer(&sensor_timer); //Dung timer cu
      sl_sleeptimer_start_periodic_timer_ms(&sensor_timer, configuration.period_milliseconds, sensor_timer_callback, NULL, 0, 0); //Chay lai voi chu ky moi
      refresh_display(); //LCD hien chu ky moi ngay lap tuc
      save_configuration(); //Luu vao flash
      uart_protocol_send_ok("PERIOD");
      break;
    case UART_COMMAND_SET_ADVERTISING: //SET ADV <ms>
      if (ble_advertising_set_interval(command->value)!=SL_STATUS_OK){ //Ham tu kiem tra pham vi 20 den 10240 ms
        uart_protocol_send_error("ADV FAILED");
        break;
      } //Het kiem tra ket qua
      configuration.advertising_interval_milliseconds = command->value; //Luu chu ky quang ba moi
      save_configuration(); //Luu vao flash
      uart_protocol_send_ok("ADV");
      break;
    case UART_COMMAND_SET_FILTER: //SET FILTER <so mau>
      if ((command->value<1) || (command->value>MOVING_AVERAGE_MAXIMUM_WINDOW)){ //Ngoai pham vi 1 den 10
        uart_protocol_send_error("FILTER OUT OF RANGE");
        break;
      } //Het kiem tra pham vi
      configuration.filter_window = command->value; //Luu so mau moi
      reset_filters(); //Xoa bo loc cu, bat dau lai voi so mau moi
      refresh_display(); //LCD hien so mau moi ngay lap tuc
      save_configuration(); //Luu vao flash
      uart_protocol_send_ok("FILTER");
      break;
    case UART_COMMAND_SET_SENSOR: //SET SENSOR <ALL|DHT22|AHT20>
      configuration.sensor_mode = (sensor_mode_t)command->value; //uart_protocol da kiem tra ten hop le
      refresh_display(); //LCD hien "Disabled" cho cam bien bi tat
      save_configuration(); //Luu vao flash
      uart_protocol_send_ok("SENSOR");
      break;
    case UART_COMMAND_SET_DISPLAY: //SET DISPLAY <ALL|TEMPERATURE|HUMIDITY>
      configuration.display_mode = (display_mode_t)command->value; //uart_protocol da kiem tra ten hop le
      refresh_display(); //LCD doi che do hien thi ngay
      save_configuration(); //Luu vao flash
      uart_protocol_send_ok("DISPLAY");
      break;
    case UART_COMMAND_SET_BLE: //SET BLE <PLAIN|SECURE>
      configuration.advertising_mode = (advertising_mode_t)command->value; //uart_protocol da kiem tra ten hop le
      ble_advertising_set_mode(configuration.advertising_mode); //Co hieu luc tu chu ky do tiep theo
      save_configuration(); //Luu vao flash
      uart_protocol_send_ok("BLE");
      break;
    case UART_COMMAND_TEST_FORGED: //TEST FORGED
      run_attack_test(true);
      break;
    case UART_COMMAND_TEST_REPLAY: //TEST REPLAY
      run_attack_test(false);
      break;
    case UART_COMMAND_GET_CONFIG: //GET CONFIG
      uart_protocol_send_config(&configuration);
      break;
    case UART_COMMAND_RESET_CONFIG: //RESET CONFIG
      configuration = default_configuration; //Tra ve gia tri mac dinh
      apply_configuration(); //Ap dung ngay cho timer, BLE, bo loc, LCD
      save_configuration(); //Luu mac dinh vao flash
      uart_protocol_send_ok("RESET");
      uart_protocol_send_config(&configuration); //Bao PC cau hinh moi de dong bo giao dien
      break;
    case UART_COMMAND_CHECKSUM_ERROR: //Dong co khung nhung checksum sai
      uart_protocol_send_error("CHECKSUM"); //PC se gui lai lenh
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
  if (configuration_storage_load(&configuration)==SL_STATUS_OK){ //Co cau hinh hop le da luu tu lan truoc
    uart_protocol_send_status("CONFIG LOADED");
  } else { //Lan dau chay hoac du lieu hong
    configuration = default_configuration; //Dung mac dinh
    uart_protocol_send_status("CONFIG DEFAULT");
  } //Het kiem tra doc cau hinh
  if ((advertising_crypto_init()==SL_STATUS_OK) && advertising_crypto_self_test()){ //Nap khoa va kiem tra ma hoa bang vector mau
    uart_protocol_send_status("CRYPTO SELF TEST PASSED");
  } else {
    uart_protocol_send_error("CRYPTO SELF TEST FAILED"); //Thuong do chua cai component CCM
  } //Het kiem tra ma hoa
#if SENSOR_SIMULATION_ENABLED
  uart_protocol_send_status("SENSOR SIMULATION ENABLED"); //Bao PC so do la gia
#endif
  ble_advertising_init(); //Doc bo dem bao mat tu flash
  sl_sleeptimer_delay_millisecond(AHT20_POWER_UP_MILLISECONDS); //Cho AHT20 on dinh sau khi cap nguon
  try_initialize_aht20(); //Thu khoi tao AHT20, chua cam thi van chay tiep voi DHT22
  apply_configuration(); //Bo loc, chu ky quang ba, che do BLE, timer, LCD theo cau hinh vua doc
  uart_protocol_send_config(&configuration); //Bao cau hinh ban dau cho PC
} //Het ham app_init

SL_WEAK void app_process_action(void){ //Duoc goi lien tuc trong vong lap chinh
  uart_command_t command; //Lenh tu PC

  if (uart_protocol_poll(&command)){ //Nhan du 1 dong lenh
    handle_command(&command);
  } //Het kiem tra lenh
  if (sensor_read_requested){ //Timer bao da den luc doc
    sensor_read_requested = false; //Ha co
    run_measurement_cycle();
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
