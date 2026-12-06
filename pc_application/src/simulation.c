#include <stdio.h> //Ham snprintf
#include <stdlib.h> //Ham rand, srand, malloc, free
#include <string.h> //Ham strlen, memcpy, strchr
#include "application_messages.h" //Ma thong diep WM_APP_SERIAL_LINE, ma timer
#include "protocol.h" //Phan tich lenh, kiem tra pham vi
#include "simulation.h" //Khai bao cac ham cua module nay

#define SIMULATION_LINE_LENGTH 192 //Do dai toi da 1 dong gia, du cho dong MESH voi so lon
#define DEFAULT_PERIOD_MILLISECONDS 2000 //Chu ky mac dinh giong firmware, tao du lieu moi 2 s
#define DEFAULT_ADVERTISING_MILLISECONDS 1000 //Chu ky quang ba mac dinh giong firmware
#define DEFAULT_FILTER_WINDOW 3 //So mau loc mac dinh giong firmware
#define SECOND_SENSOR_DELAY_MILLISECONDS 80 //AHT20 gui sau DHT22 80 ms vi phai cho do xong
#define SECOND_SENSOR_RETRY_MILLISECONDS 10000 //Mat AHT20 thi 10 s thu khoi tao lai 1 lan giong firmware
#define FIRST_SENSOR_NAME "DHT22" //Cam bien 1-Wire
#define SECOND_SENSOR_NAME "AHT20" //Cam bien I2C
#define FIRST_MESH_SENSOR_NAME "MESH_DHT22" //Ten DHT22 khi mesh_server chuyen tiep
#define SECOND_MESH_SENSOR_NAME "MESH_AHT20" //Ten AHT20 khi mesh_server chuyen tiep
#define MESH_REPORT_MILLISECONDS 10000 //mesh_server gui dong MESH moi 10 s
#define MESH_ROUND_TRIP_MINIMUM 30 //RTT gia nho nhat, ms
#define MESH_ROUND_TRIP_MAXIMUM 90 //RTT gia lon nhat, ms
#define REPLAY_SNAPSHOT_PACKETS 5 //Firmware can it nhat 5 goi ma hoa moi co goi cu de TEST REPLAY
#define TEMPERATURE_LOW 25.0 //Nhiet do gia nho nhat
#define TEMPERATURE_HIGH 30.0 //Nhiet do gia lon nhat
#define TEMPERATURE_START 27.5 //Nhiet do gia ban dau
#define TEMPERATURE_STEP 0.3 //Bien do dao dong nhiet do moi lan
#define HUMIDITY_LOW 55.0 //Do am gia nho nhat
#define HUMIDITY_HIGH 70.0 //Do am gia lon nhat
#define HUMIDITY_START 62.0 //Do am gia ban dau
#define HUMIDITY_STEP 1.0 //Bien do dao dong do am moi lan
#define TEMPERATURE_OFFSET_LOW 0.1 //AHT20 lech DHT22 it nhat 0.1 do C
#define TEMPERATURE_OFFSET_HIGH 0.8 //AHT20 lech DHT22 nhieu nhat 0.8 do C
#define TEMPERATURE_OFFSET_STEP 0.05 //Do lech nhiet do thay doi cham
#define HUMIDITY_OFFSET_LOW 1.0 //AHT20 lech DHT22 it nhat 1 %
#define HUMIDITY_OFFSET_HIGH 4.0 //AHT20 lech DHT22 nhieu nhat 4 %
#define HUMIDITY_OFFSET_STEP 0.2 //Do lech do am thay doi cham
#define CHANCE_FIRST_SENSOR_READ_FAILED 70 //Khoang 1 trong 70 chu ky DHT22 doc loi
#define CHANCE_MALFORMED_LINE 90 //Khoang 1 trong 90 chu ky gui dong DATA sai cu phap
#define CHANCE_DUPLICATE_LINE 30 //Khoang 1 trong 30 chu ky gui lap dong DATA de thu chong trung
#define CHANCE_SECOND_SENSOR_LOST 45 //Khoang 1 trong 45 chu ky AHT20 mat ket noi
#define CHANCE_SECOND_SENSOR_CRC_ERROR 60 //Khoang 1 trong 60 chu ky AHT20 sai CRC
#define CHANCE_ABSURD_VALUE 30 //Khoang 1 trong 30 chu ky AHT20 gui gia tri vo ly
#define CHANCE_SECOND_SENSOR_BACK 2 //Moi lan thu lai co 1/2 kha nang AHT20 da duoc cam lai
#define CHANCE_CHECKSUM_ERROR 40 //Khoang 1 trong 40 dong DATA bi hong 1 ky tu tren duong truyen, checksum khong con khop
#define CHANCE_SKIP_SEQUENCE 15 //Moi chu ky co 1/15 kha nang bo qua 1 sequence, chi xay ra 1 lan moi lan bat mo phong
#define CHANCE_COMMAND_CORRUPTED 8 //Khoang 1 trong 8 lenh coi nhu bi hong tren duong xuong, tra ERROR,CHECKSUM de PC gui lai
#define CHANCE_COMMAND_IGNORED 20 //Khoang 1 trong 20 lenh coi nhu bi mat, khong tra loi de PC bao "No response"
#define CHANCE_MESH_PACKET_LOST 25 //Khoang 1 trong 25 goi mesh bi mat tren duong sensor -> client -> server
#define CHANCE_MESH_PACKET_RELAYED 3 //Khoang 1 trong 3 goi mesh duoc node khac chuyen tiep
#define CHANCE_MESH_PING_UNANSWERED 10 //Khoang 1 trong 10 ping khong duoc tra loi

typedef struct{ //Cau hinh gia lap, giong system_configuration_t cua firmware
  uint32_t period_milliseconds; //Chu ky doc
  uint32_t advertising_interval_milliseconds; //Chu ky quang ba
  uint32_t filter_window; //So mau loc
  protocol_sensor_mode_t sensor_mode; //Cam bien dang doc
  protocol_display_mode_t display_mode; //Noi dung LCD
  protocol_advertising_mode_t advertising_mode; //Kieu goi BLE
} simulated_configuration_t; //1 bo cau hinh

typedef struct{ //Thong ke cua mesh_server gia, giong statistics trong mesh_gateway.c
  uint32_t received_count; //So goi nhan
  uint32_t lost_count; //So goi mat
  uint32_t duplicate_count; //So goi trung da bo
  uint32_t relayed_count; //So goi da duoc chuyen tiep
  uint32_t restart_count; //So lan sensor_node khoi dong lai
  uint32_t ping_received_count; //So ping duoc tra loi
  uint32_t ping_sent_count; //So ping da gui
  uint32_t last_round_trip_milliseconds; //RTT gan nhat
  uint32_t total_round_trip_milliseconds; //Tong RTT de tinh trung binh
} simulated_mesh_statistics_t; //Trang thai mesh_server gia

typedef struct{ //Bo loc trung binh truot cua 1 cam bien, giong moving_average.c cua firmware
  double temperature_samples[PROTOCOL_FILTER_MAXIMUM]; //Bo dem vong mau nhiet do
  double humidity_samples[PROTOCOL_FILTER_MAXIMUM]; //Bo dem vong mau do am
  uint32_t count; //So mau dang co
  uint32_t position; //Vi tri ghi mau tiep theo
} simulated_filter_t; //Trang thai bo loc

static const simulated_configuration_t DEFAULT_CONFIGURATION = {DEFAULT_PERIOD_MILLISECONDS, DEFAULT_ADVERTISING_MILLISECONDS, DEFAULT_FILTER_WINDOW, PROTOCOL_SENSOR_MODE_ALL, PROTOCOL_DISPLAY_MODE_ALL, PROTOCOL_ADVERTISING_MODE_PLAIN}; //Cau hinh mac dinh giong SYSTEM_CONFIGURATION_DEFAULT
static simulated_configuration_t saved_configuration; //Cau hinh "trong flash", giu qua cac lan bat tat mo phong trong 1 lan chay ung dung
static bool configuration_saved = false; //Da co cau hinh luu, false thi lan bat sau bao CONFIG DEFAULT
static HWND notify_window = NULL; //Cua so nhan dong gia
static bool running = false; //Dang mo phong
static uint32_t period_milliseconds = DEFAULT_PERIOD_MILLISECONDS; //Chu ky doc gia lap
static uint32_t advertising_interval_milliseconds = DEFAULT_ADVERTISING_MILLISECONDS; //Chu ky quang ba gia lap
static uint32_t filter_window = DEFAULT_FILTER_WINDOW; //So mau loc gia lap
static protocol_sensor_mode_t sensor_mode = PROTOCOL_SENSOR_MODE_ALL; //Cam bien dang doc, mac dinh ca 2 giong firmware
static protocol_display_mode_t display_mode = PROTOCOL_DISPLAY_MODE_ALL; //Noi dung LCD gia lap, chi de tra trong CONFIG
static protocol_advertising_mode_t advertising_mode = PROTOCOL_ADVERTISING_MODE_PLAIN; //Kieu goi BLE gia lap, mac dinh PLAIN giong firmware
static uint32_t secure_packet_count = 0; //So goi ma hoa da phat tu luc bat SECURE, TEST can it nhat 1, TEST REPLAY can 5
static bool mesh_server_enabled = false; //Nguoi dung tick "Simulate mesh server"
static simulated_mesh_statistics_t mesh_statistics; //Thong ke cua mesh_server gia
static uint32_t measurement_sequence = 0; //So thu tu chu ky do, tang 1 moi chu ky, chu ky dau la 1 giong firmware
static bool sequence_skipped = false; //Da gia lap bo qua 1 sequence trong lan mo phong nay
static double raw_temperature = TEMPERATURE_START; //Nhiet do tho DHT22 truoc khi loc
static double raw_humidity = HUMIDITY_START; //Do am tho DHT22 truoc khi loc
static double temperature_offset = TEMPERATURE_OFFSET_LOW; //Do lech nhiet do AHT20 so voi DHT22
static double humidity_offset = HUMIDITY_OFFSET_LOW; //Do lech do am AHT20 so voi DHT22
static simulated_filter_t first_filter; //Bo loc DHT22
static simulated_filter_t second_filter; //Bo loc AHT20
static bool second_sensor_available = true; //AHT20 dang tra loi
static DWORD second_sensor_last_attempt = 0; //GetTickCount lan thu khoi tao AHT20 gan nhat

static void post_line(const char *text){ //Gui 1 dong gia vao cung duong xu ly voi du lieu that
  size_t length = strlen(text); //Do dai dong
  char *copy = (char *)malloc(length + 1); //Ban sao, thread giao dien se free

  if (copy==NULL){ //Het bo nho
    return; //Bo dong nay
  } //Het kiem tra malloc
  memcpy(copy, text, length + 1); //Chep ca '\0'
  if (PostMessage(notify_window, WM_APP_SERIAL_LINE, LINE_SOURCE_SIMULATION, (LPARAM)copy)==FALSE){ //Gui khong duoc
    free(copy); //Tu giai phong
  } //Het kiem tra PostMessage
} //Het ham post_line

static void post_frame(const char *payload){ //Gui 1 ban tin co khung $<noi dung>*<XX> giong send_frame cua firmware
  char line[SIMULATION_LINE_LENGTH]; //Dong da them khung

  if (protocol_build_frame(payload, line, sizeof(line))){ //Tao khung thanh cong
    post_line(line); //Gui
  } //Het kiem tra tao khung
} //Het ham post_frame

static void post_configuration(void){ //Gui dong CONFIG giong uart_protocol_send_config
  char payload[SIMULATION_LINE_LENGTH]; //Noi dung CONFIG

  snprintf(payload, sizeof(payload), "CONFIG,PERIOD=%lu,ADV=%lu,FILTER=%lu,SENSOR=%s,DISPLAY=%s,BLE=%s", (unsigned long)period_milliseconds, (unsigned long)advertising_interval_milliseconds, (unsigned long)filter_window, protocol_sensor_mode_name(sensor_mode), protocol_display_mode_name(display_mode), protocol_advertising_mode_name(advertising_mode)); //Du 6 thong so giong firmware Cau 3
  post_frame(payload); //Gui co khung
} //Het ham post_configuration

static void save_configuration(void){ //Luu cau hinh hien tai vao "flash", giong save_configuration cua firmware
  saved_configuration.period_milliseconds = period_milliseconds; //Chu ky doc
  saved_configuration.advertising_interval_milliseconds = advertising_interval_milliseconds; //Chu ky quang ba
  saved_configuration.filter_window = filter_window; //So mau loc
  saved_configuration.sensor_mode = sensor_mode; //Cam bien dang doc
  saved_configuration.display_mode = display_mode; //Noi dung LCD
  saved_configuration.advertising_mode = advertising_mode; //Kieu goi BLE
  configuration_saved = true; //Lan bat sau bao CONFIG LOADED
} //Het ham save_configuration

static void load_configuration(const simulated_configuration_t *configuration){ //Ap dung 1 bo cau hinh vao bien dang chay
  period_milliseconds = configuration->period_milliseconds; //Chu ky doc
  advertising_interval_milliseconds = configuration->advertising_interval_milliseconds; //Chu ky quang ba
  filter_window = configuration->filter_window; //So mau loc
  sensor_mode = configuration->sensor_mode; //Cam bien dang doc
  display_mode = configuration->display_mode; //Noi dung LCD
  if (advertising_mode!=configuration->advertising_mode){ //Doi kieu goi BLE
    secure_packet_count = 0; //Goi ma hoa cu khong con dung cho TEST
  } //Het kiem tra doi kieu goi
  advertising_mode = configuration->advertising_mode; //Kieu goi BLE
} //Het ham load_configuration

static void post_sensor_event(const char *payload){ //Gui STATUS hoac ERROR cua 1 cam bien, mesh_server khong chuyen tiep cac dong nay
  if (mesh_server_enabled){ //PC noi voi mesh_server, chi nhan DATA cua cam bien doc duoc
    return; //Khong gui
  } //Het kiem tra mesh
  post_frame(payload); //Gui co khung
} //Het ham post_sensor_event

static void post_damaged_frame(const char *payload){ //Gui ban tin co 1 ky tu bi doi sau khi da tinh checksum, PC phai bao sai checksum
  char line[SIMULATION_LINE_LENGTH]; //Dong da them khung
  char *separator; //Vi tri dau '*'

  if (protocol_build_frame(payload, line, sizeof(line))==false){ //Tao khung loi
    return; //Khong gui
  } //Het kiem tra tao khung
  separator = strchr(line, PROTOCOL_FRAME_CHECKSUM_SEPARATOR); //Tim dau '*'
  if ((separator!=NULL) && (separator - line>1)){ //Co it nhat 1 ky tu noi dung
    separator[-1] ^= 0x01; //Doi 1 bit cua ky tu cuoi noi dung, chu so van la chu so, vi du '5' thanh '4'
  } //Het kiem tra vi tri
  post_line(line); //Gui dong hong
} //Het ham post_damaged_frame

static const char *first_sensor_name(void){ //Ten DHT22 trong dong DATA
  if (mesh_server_enabled){ //mesh_server chuyen tiep
    return FIRST_MESH_SENSOR_NAME; //"MESH_DHT22"
  } //Het kiem tra mesh
  return FIRST_SENSOR_NAME; //"DHT22"
} //Het ham first_sensor_name

static const char *second_sensor_name(void){ //Ten AHT20 trong dong DATA
  if (mesh_server_enabled){ //mesh_server chuyen tiep
    return SECOND_MESH_SENSOR_NAME; //"MESH_AHT20"
  } //Het kiem tra mesh
  return SECOND_SENSOR_NAME; //"AHT20"
} //Het ham second_sensor_name

static void post_measurement(const char *sensor_name, double temperature, double humidity){ //Gui 1 dong DATA giong uart_protocol_send_data
  char payload[SIMULATION_LINE_LENGTH]; //Noi dung DATA

  snprintf(payload, sizeof(payload), "DATA,%lu,%s,%.1f,%.1f", (unsigned long)measurement_sequence, sensor_name, temperature, humidity); //Sequence cua chu ky, 1 chu so thap phan giong firmware
  if ((rand()%CHANCE_CHECKSUM_ERROR)==0){ //Nhieu duong truyen lam doi 1 ky tu
    post_damaged_frame(payload); //PC luu vao rejected_measurements voi ly do checksum
    return; //Dong nay coi nhu mat
  } //Het kiem tra dong hong
  post_frame(payload); //Gui
  if ((rand()%CHANCE_DUPLICATE_LINE)==0){ //Thinh thoang gui lap ngay, cung giay nen DB phai bo qua
    if (mesh_server_enabled){ //mesh_server tu bo goi trung va chi dem
      mesh_statistics.duplicate_count++; //Dem goi trung
    } else { //Ket noi truc tiep sensor_node
      post_frame(payload); //Gui lan 2, cung sequence nen khong tinh mat dong
    } //Het kiem tra mesh
  } //Het kiem tra gui lap
} //Het ham post_measurement

static bool first_sensor_enabled(void){ //PC cho phep doc DHT22, giong dht22_enabled cua firmware
  return sensor_mode!=PROTOCOL_SENSOR_MODE_AHT20; //Moi che do tru chi AHT20
} //Het ham first_sensor_enabled

static bool second_sensor_enabled(void){ //PC cho phep doc AHT20, giong aht20_enabled cua firmware
  return sensor_mode!=PROTOCOL_SENSOR_MODE_DHT22; //Moi che do tru chi DHT22
} //Het ham second_sensor_enabled

static double random_step(double amplitude){ //So ngau nhien trong [-amplitude, amplitude]
  return ((double)rand()/RAND_MAX*2.0 - 1.0)*amplitude; //rand trong [0, RAND_MAX] doi sang [-1, 1]
} //Het ham random_step

static double random_walk(double value, double step, double low, double high){ //Dao dong nho, phan xa tai 2 bien
  value += random_step(step); //Them buoc ngau nhien
  if (value<low){ //Vuot bien duoi
    value = low + (low - value); //Phan xa vao trong
  } //Het kiem tra bien duoi
  if (value>high){ //Vuot bien tren
    value = high - (value - high); //Phan xa vao trong
  } //Het kiem tra bien tren
  return value; //Gia tri moi
} //Het ham random_walk

static void filter_reset(simulated_filter_t *filter){ //Xoa bo loc, giong moving_average_init cua firmware
  filter->count = 0; //Khong con mau
  filter->position = 0; //Ghi lai tu dau
} //Het ham filter_reset

static void filter_add(simulated_filter_t *filter, double temperature, double humidity, double *temperature_average, double *humidity_average){ //Them mau va tinh trung binh truot
  double temperature_sum = 0.0; //Tong nhiet do
  double humidity_sum = 0.0; //Tong do am
  uint32_t index; //Chi so mau

  filter->temperature_samples[filter->position] = temperature; //Ghi mau nhiet do
  filter->humidity_samples[filter->position] = humidity; //Ghi mau do am
  filter->position = (filter->position + 1)%filter_window; //Vi tri tiep theo, quay vong
  if (filter->count<filter_window){ //Bo dem chua day
    filter->count++; //Them 1 mau
  } //Het kiem tra bo dem day
  for (index = 0; index<filter->count; index++){ //Cong cac mau dang co
    temperature_sum += filter->temperature_samples[index]; //Cong nhiet do
    humidity_sum += filter->humidity_samples[index]; //Cong do am
  } //Het vong lap cong
  *temperature_average = temperature_sum/filter->count; //Trung binh nhiet do
  *humidity_average = humidity_sum/filter->count; //Trung binh do am
} //Het ham filter_add

static void reset_filters(void){ //Xoa ca 2 bo loc, firmware lam khi doi so mau loc
  filter_reset(&first_filter); //Bo loc DHT22
  filter_reset(&second_filter); //Bo loc AHT20
} //Het ham reset_filters

static bool start_period_timer(void){ //Dat timer chu ky do theo period_milliseconds
  return SetTimer(notify_window, TIMER_SIMULATION, period_milliseconds, NULL)!=0; //Cung ID thi thay timer cu
} //Het ham start_period_timer

static void try_initialize_second_sensor(void){ //Thu khoi tao AHT20 giong try_initialize_aht20 cua firmware
  second_sensor_last_attempt = GetTickCount(); //Ghi lai thoi diem thu
  if ((rand()%CHANCE_SECOND_SENSOR_BACK)==0){ //Cam bien da duoc cam lai
    second_sensor_available = true; //San sang do
    filter_reset(&second_filter); //Bo mau cu truoc khi mat ket noi
    post_sensor_event("STATUS," SECOND_SENSOR_NAME " CONNECTED"); //Bao PC cam bien da san sang
  } else { //Van chua co
    post_sensor_event("ERROR," SECOND_SENSOR_NAME " NOT FOUND"); //Bao PC chua thay cam bien
  } //Het kiem tra khoi tao
} //Het ham try_initialize_second_sensor

static void generate_first_sensor(void){ //Chu ky do: DHT22 doc ngay, AHT20 hen 80 ms sau
  double temperature; //Nhiet do sau loc
  double humidity; //Do am sau loc
  char payload[SIMULATION_LINE_LENGTH]; //Noi dung dong DATA sai cu phap

  measurement_sequence++; //So thu tu moi cho chu ky nay, giong run_measurement_cycle
  if ((sequence_skipped==false) && (measurement_sequence>2) && ((rand()%CHANCE_SKIP_SEQUENCE)==0)){ //Gia lap 1 lan mat ca 1 chu ky tren duong truyen
    measurement_sequence++; //Bo qua 1 sequence, PC phai dem mat dong
    sequence_skipped = true; //Chi lam 1 lan
    if (mesh_server_enabled){ //mesh_server thay bo dem nhay
      mesh_statistics.lost_count++; //Dem goi mat
    } //Het kiem tra mesh
  } //Het kiem tra bo qua sequence
  if ((mesh_server_enabled) && (measurement_sequence>2) && ((rand()%CHANCE_MESH_PACKET_LOST)==0)){ //Thinh thoang mat 1 goi tren mang mesh
    measurement_sequence++; //Bo qua 1 sequence, PC cung dem mat dong
    mesh_statistics.lost_count++; //mesh_server dem goi mat
  } //Het kiem tra mat goi mesh
  if (mesh_server_enabled){ //Goi cua chu ky nay den duoc mesh_server
    mesh_statistics.received_count++; //Dem goi nhan
    if ((rand()%CHANCE_MESH_PACKET_RELAYED)==0){ //Goi di qua node trung gian
      mesh_statistics.relayed_count++; //Dem goi chuyen tiep
    } //Het kiem tra chuyen tiep
  } //Het kiem tra mesh
  if (advertising_mode==PROTOCOL_ADVERTISING_MODE_SECURE){ //Moi chu ky phat 1 goi ma hoa
    secure_packet_count++; //Dem goi ma hoa cho TEST
  } //Het kiem tra SECURE

  raw_temperature = random_walk(raw_temperature, TEMPERATURE_STEP, TEMPERATURE_LOW, TEMPERATURE_HIGH); //Nhiet do dao dong quanh 25 den 30
  raw_humidity = random_walk(raw_humidity, HUMIDITY_STEP, HUMIDITY_LOW, HUMIDITY_HIGH); //Do am dao dong quanh 55 den 70
  temperature_offset = random_walk(temperature_offset, TEMPERATURE_OFFSET_STEP, TEMPERATURE_OFFSET_LOW, TEMPERATURE_OFFSET_HIGH); //Do lech AHT20 trong 0.1 den 0.8 do C
  humidity_offset = random_walk(humidity_offset, HUMIDITY_OFFSET_STEP, HUMIDITY_OFFSET_LOW, HUMIDITY_OFFSET_HIGH); //Do lech AHT20 trong 1 den 4 %
  if (first_sensor_enabled()){ //PC cho phep doc DHT22, tat thi khong gui gi cho DHT22
    if ((rand()%CHANCE_FIRST_SENSOR_READ_FAILED)==0){ //DHT22 khong tra loi hoac sai checksum
      post_sensor_event("ERROR," FIRST_SENSOR_NAME " READ FAILED"); //Bao loi giong firmware
    } else if ((rand()%CHANCE_MALFORMED_LINE)==0){ //Firmware loi tao dong sai cu phap, checksum van dung
      snprintf(payload, sizeof(payload), "DATA,%lu,%s,2#.4,61.0", (unsigned long)measurement_sequence, first_sensor_name()); //Nhiet do khong phai so
      post_frame(payload); //PC phai luu vao rejected_measurements
    } else { //Doc thanh cong
      filter_add(&first_filter, raw_temperature, raw_humidity, &temperature, &humidity); //Loc trung binh truot nhu firmware
      post_measurement(first_sensor_name(), temperature, humidity); //Gui dong DATA, mesh thi ten MESH_DHT22
    } //Het kiem tra ket qua DHT22
  } //Het xu ly DHT22
  if (second_sensor_enabled()){ //PC cho phep doc AHT20
    if (second_sensor_available){ //AHT20 dang hoat dong
      if (SetTimer(notify_window, TIMER_SIMULATION_SECOND_SENSOR, SECOND_SENSOR_DELAY_MILLISECONDS, NULL)==0){ //Hen doc ket qua sau 80 ms
        post_sensor_event("ERROR," SECOND_SENSOR_NAME " BUSY"); //Khong dat duoc timer thi bao ban, khong im lang
      } //Het kiem tra SetTimer
    } else if (GetTickCount() - second_sensor_last_attempt>=SECOND_SENSOR_RETRY_MILLISECONDS){ //Da qua 10 s ke tu lan thu truoc
      try_initialize_second_sensor(); //Thu lai, ho tro cam nong cam bien
    } //Het kiem tra AHT20 con ket noi
  } //Het xu ly AHT20 trong chu ky
} //Het ham generate_first_sensor

static void generate_second_sensor(void){ //Doc ket qua AHT20 sau 80 ms
  double temperature; //Nhiet do sau loc
  double humidity; //Do am sau loc

  KillTimer(notify_window, TIMER_SIMULATION_SECOND_SENSOR); //Timer chi chay 1 lan moi chu ky
  if ((second_sensor_available==false) || (second_sensor_enabled()==false)){ //Mat cam bien hoac PC vua tat AHT20 trong luc cho
    return; //Khong gui
  } //Het kiem tra cam bien
  if ((rand()%CHANCE_SECOND_SENSOR_LOST)==0){ //Rut cap I2C, firmware nhan NACK
    second_sensor_available = false; //Coi nhu mat ket noi
    second_sensor_last_attempt = GetTickCount(); //10 s sau moi thu lai
    post_sensor_event("ERROR," SECOND_SENSOR_NAME " NOT FOUND"); //Bao loi giong handle_aht20_failure
    return; //Chu ky nay khong co so do AHT20
  } //Het kiem tra mat ket noi
  if ((rand()%CHANCE_SECOND_SENSOR_CRC_ERROR)==0){ //Du lieu bi nhieu
    post_sensor_event("ERROR," SECOND_SENSOR_NAME " CRC ERROR"); //Van giu ket noi, chu ky sau do lai
    return; //Chu ky nay khong co so do AHT20
  } //Het kiem tra CRC
  filter_add(&second_filter, raw_temperature + temperature_offset + random_step(0.05), raw_humidity - humidity_offset + random_step(0.1), &temperature, &humidity); //AHT20 lech DHT22 0.1 den 0.8 do C va 1 den 4 %
  if ((rand()%CHANCE_ABSURD_VALUE)==0){ //Loi phan cung gia lap
    humidity = 150.0; //Do am vo ly, PC phai loai
  } //Het kiem tra gia tri vo ly
  post_measurement(second_sensor_name(), temperature, humidity); //Gui dong DATA, mesh thi ten MESH_AHT20
} //Het ham generate_second_sensor

static void post_mesh_statistics(void){ //Gui dong MESH giong mesh_gateway_send_statistics, truoc do gia lap 1 lan ping
  char payload[SIMULATION_LINE_LENGTH]; //Noi dung MESH
  uint32_t expected; //Tong so goi le ra phai nhan
  uint32_t loss_tenths = 0; //Ty le mat goi nhan 10
  uint32_t average_round_trip = 0; //RTT trung binh

  mesh_statistics.ping_sent_count++; //Gui 1 ping moi lan bao cao
  if ((rand()%CHANCE_MESH_PING_UNANSWERED)!=0){ //Ping duoc tra loi
    mesh_statistics.ping_received_count++; //Dem ping tra loi
    mesh_statistics.last_round_trip_milliseconds = MESH_ROUND_TRIP_MINIMUM + (uint32_t)(rand()%(MESH_ROUND_TRIP_MAXIMUM - MESH_ROUND_TRIP_MINIMUM + 1)); //RTT ngau nhien 30 den 90 ms
    mesh_statistics.total_round_trip_milliseconds += mesh_statistics.last_round_trip_milliseconds; //Cong don
  } //Het kiem tra ping
  expected = mesh_statistics.received_count + mesh_statistics.lost_count; //Tong so goi
  if (expected>0){ //Tranh chia 0
    loss_tenths = (uint32_t)((uint64_t)mesh_statistics.lost_count*1000/expected); //Giong firmware, vi du 25 la 2.5 %
  } //Het kiem tra chia 0
  if (mesh_statistics.ping_received_count>0){ //Da co ping tra loi
    average_round_trip = mesh_statistics.total_round_trip_milliseconds/mesh_statistics.ping_received_count; //Trung binh
  } //Het kiem tra ping
  snprintf(payload, sizeof(payload), "MESH,RECEIVED=%lu,LOST=%lu,LOSS=%lu.%lu,DUPLICATE=%lu,RELAYED=%lu,RESTART=%lu,PING=%lu/%lu,RTT=%lu,AVERAGE_RTT=%lu", (unsigned long)mesh_statistics.received_count, (unsigned long)mesh_statistics.lost_count, (unsigned long)(loss_tenths/10), (unsigned long)(loss_tenths%10), (unsigned long)mesh_statistics.duplicate_count, (unsigned long)mesh_statistics.relayed_count, (unsigned long)mesh_statistics.restart_count, (unsigned long)mesh_statistics.ping_received_count, (unsigned long)mesh_statistics.ping_sent_count, (unsigned long)mesh_statistics.last_round_trip_milliseconds, (unsigned long)average_round_trip); //Cung dinh dang firmware mesh_server
  post_frame(payload); //Gui co khung
} //Het ham post_mesh_statistics

static bool start_mesh_server(void){ //mesh_server gia khoi dong: xoa thong ke, bao STATUS, hen bao cao 10 s
  memset(&mesh_statistics, 0, sizeof(mesh_statistics)); //Xoa thong ke giong mesh_gateway_init
  if (SetTimer(notify_window, TIMER_SIMULATION_MESH, MESH_REPORT_MILLISECONDS, NULL)==0){ //Khong tao duoc timer
    return false; //That bai
  } //Het kiem tra SetTimer
  post_frame("STATUS," PROTOCOL_STATUS_MESH_SERVER_STARTED); //PC hien o thanh trang thai
  return true; //Thanh cong
} //Het ham start_mesh_server

bool simulation_set_mesh_server(bool enabled){ //Bat tat gia lap mesh_server
  mesh_server_enabled = enabled; //Nho lua chon, lan bat mo phong sau van dung
  if ((running==false) || (notify_window==NULL)){ //Chua mo phong, simulation_start se bat sau
    return true; //Khong co gi de lam
  } //Het kiem tra trang thai
  if (enabled==false){ //Tat
    KillTimer(notify_window, TIMER_SIMULATION_MESH); //Dung bao cao MESH
    return true; //Xong
  } //Het kiem tra tat
  if (start_mesh_server()==false){ //Tao timer loi
    mesh_server_enabled = false; //Khong bat duoc
    return false; //Bao loi
  } //Het kiem tra bat
  return true; //Thanh cong
} //Het ham simulation_set_mesh_server

bool simulation_start(HWND window){ //Bat mo phong
  notify_window = window; //Cua so nhan dong gia
  srand((unsigned int)GetTickCount()); //Moi lan chay ra chuoi ngau nhien khac
  if (configuration_saved){ //Lan bat truoc da doi cau hinh, giong configuration_storage_load thanh cong
    load_configuration(&saved_configuration); //Dung cau hinh da luu
  } else { //Lan dau chay
    load_configuration(&DEFAULT_CONFIGURATION); //Dung mac dinh
  } //Het kiem tra cau hinh luu
  secure_packet_count = 0; //Board vua khoi dong, chua phat goi ma hoa nao
  measurement_sequence = 0; //Board vua khoi dong, chu ky dau co sequence 1
  sequence_skipped = false; //Chua gia lap bo qua sequence
  raw_temperature = TEMPERATURE_START; //Nhiet do ban dau
  raw_humidity = HUMIDITY_START; //Do am ban dau
  temperature_offset = TEMPERATURE_OFFSET_LOW + (TEMPERATURE_OFFSET_HIGH - TEMPERATURE_OFFSET_LOW)*rand()/RAND_MAX; //Do lech ban dau ngau nhien
  humidity_offset = HUMIDITY_OFFSET_LOW + (HUMIDITY_OFFSET_HIGH - HUMIDITY_OFFSET_LOW)*rand()/RAND_MAX; //Do lech ban dau ngau nhien
  reset_filters(); //Xoa bo loc
  if (start_period_timer()==false){ //Khong tao duoc timer
    return false; //Khong bat mo phong
  } //Het kiem tra SetTimer
  running = true; //Danh dau dang chay
  post_line("Simulation started"); //Dong khong khung giong "Sensor node started" cua firmware, PC chi hien trong log
  if (configuration_saved){ //Giong app_init cua firmware
    post_frame("STATUS," PROTOCOL_STATUS_CONFIGURATION_LOADED); //Doc duoc cau hinh da luu
  } else { //Chua luu lan nao
    post_frame("STATUS," PROTOCOL_STATUS_CONFIGURATION_DEFAULT); //Dung mac dinh
  } //Het kiem tra cau hinh luu
  second_sensor_available = true; //Luc khoi dong coi nhu AHT20 da cam, mat ket noi se gia lap sau
  second_sensor_last_attempt = GetTickCount(); //Lan khoi tao dau tien
  post_sensor_event("STATUS," SECOND_SENSOR_NAME " CONNECTED"); //try_initialize_aht20 thanh cong trong app_init
  post_configuration(); //Board gui CONFIG cuoi app_init
  if ((mesh_server_enabled) && (start_mesh_server()==false)){ //Bat ca mesh_server gia
    mesh_server_enabled = false; //Khong bat duoc
    post_frame("ERROR,MESH TIMER FAILED"); //Bao loi thay vi im lang
  } //Het kiem tra mesh
  return true; //Thanh cong
} //Het ham simulation_start

void simulation_stop(void){ //Tat mo phong
  running = false; //Khong tao du lieu nua
  if (notify_window!=NULL){ //Da tung bat
    KillTimer(notify_window, TIMER_SIMULATION); //Dung chu ky do
    KillTimer(notify_window, TIMER_SIMULATION_SECOND_SENSOR); //Dung lan doc AHT20 dang hen
    KillTimer(notify_window, TIMER_SIMULATION_MESH); //Dung bao cao MESH
  } //Het kiem tra cua so
} //Het ham simulation_stop

bool simulation_is_running(void){ //Kiem tra dang mo phong
  return running; //Tra trang thai
} //Het ham simulation_is_running

bool simulation_handles_timer(UINT_PTR timer_identifier){ //Timer co thuoc bo mo phong khong
  return (timer_identifier==TIMER_SIMULATION) || (timer_identifier==TIMER_SIMULATION_SECOND_SENSOR) || (timer_identifier==TIMER_SIMULATION_MESH); //3 timer cua module nay
} //Het ham simulation_handles_timer

void simulation_handle_timer(UINT_PTR timer_identifier){ //Xu ly WM_TIMER cua bo mo phong
  if (running==false){ //Da tat, timer con sot trong hang doi
    return; //Khong lam gi
  } //Het kiem tra trang thai
  if (timer_identifier==TIMER_SIMULATION){ //Den chu ky do
    generate_first_sensor(); //DHT22 va hen AHT20
  } else if (timer_identifier==TIMER_SIMULATION_SECOND_SENSOR){ //Du 80 ms
    generate_second_sensor(); //AHT20
  } else if ((timer_identifier==TIMER_SIMULATION_MESH) && (mesh_server_enabled)){ //Du 10 s
    post_mesh_statistics(); //Dong MESH
  } //Het chon timer
} //Het ham simulation_handle_timer

void simulation_handle_command(const char *command){ //Tra loi lenh co khung giong handle_command cua firmware
  protocol_command_t parsed; //Lenh da phan tich

  if (running==false){ //Khong mo phong
    return; //Khong tra loi
  } //Het kiem tra trang thai
  if ((rand()%CHANCE_COMMAND_IGNORED)==0){ //Gia lap lenh bi mat tren duong xuong
    return; //Khong tra loi, PC het 1 s se bao "No response"
  } //Het kiem tra mat lenh
  (void)protocol_parse_command(command, &parsed); //Bo khung, kiem checksum; lenh sai thi parsed.type la PROTOCOL_COMMAND_UNKNOWN hoac PROTOCOL_COMMAND_CHECKSUM_ERROR
  if ((rand()%CHANCE_COMMAND_CORRUPTED)==0){ //Gia lap lenh bi nhieu tren duong xuong
    parsed.type = PROTOCOL_COMMAND_CHECKSUM_ERROR; //Board tinh lai checksum khong khop
  } //Het kiem tra lenh hong
  switch (parsed.type){ //Chon theo loai lenh
    case PROTOCOL_COMMAND_SET_PERIOD: //Lenh SET PERIOD <ms>
      if (protocol_check_range(PROTOCOL_PARAMETER_PERIOD, parsed.value)==false){ //Ngoai 2000 den 60000
        post_frame("ERROR,PERIOD OUT OF RANGE"); //Bao loi giong firmware
      } else { //Hop le
        period_milliseconds = parsed.value; //Luu chu ky moi
        if (start_period_timer()){ //Chay lai timer voi chu ky moi giong sl_sleeptimer_start_periodic_timer_ms
          save_configuration(); //Luu vao "flash"
          post_frame("OK,PERIOD"); //Bao thanh cong
        } else { //Khong dat duoc timer
          post_frame("ERROR,PERIOD TIMER FAILED"); //Bao loi thay vi gia vo thanh cong
        } //Het kiem tra SetTimer
      } //Het kiem tra pham vi
      break; //Het lenh SET PERIOD
    case PROTOCOL_COMMAND_SET_ADVERTISING: //Lenh SET ADV <ms>
      if (protocol_check_range(PROTOCOL_PARAMETER_ADVERTISING, parsed.value)==false){ //Ngoai 20 den 10240
        post_frame("ERROR,ADV FAILED"); //Firmware bao ADV FAILED khi ble_advertising_set_interval loi
      } else { //Hop le
        advertising_interval_milliseconds = parsed.value; //Luu chu ky quang ba moi
        save_configuration(); //Luu vao "flash"
        post_frame("OK,ADV"); //Bao thanh cong
      } //Het kiem tra pham vi
      break; //Het lenh SET ADV
    case PROTOCOL_COMMAND_SET_FILTER: //Lenh SET FILTER <n>
      if (protocol_check_range(PROTOCOL_PARAMETER_FILTER, parsed.value)==false){ //Ngoai 1 den 10
        post_frame("ERROR,FILTER OUT OF RANGE"); //Bao loi giong firmware
      } else { //Hop le
        filter_window = parsed.value; //Luu so mau moi
        reset_filters(); //Firmware khoi tao lai ca 4 bo loc khi doi so mau
        save_configuration(); //Luu vao "flash"
        post_frame("OK,FILTER"); //Bao thanh cong
      } //Het kiem tra pham vi
      break; //Het lenh SET FILTER
    case PROTOCOL_COMMAND_SET_SENSOR: //Lenh SET SENSOR <ALL|DHT22|AHT20>
      sensor_mode = (protocol_sensor_mode_t)parsed.value; //protocol_parse_command da kiem tra ten hop le
      save_configuration(); //Luu vao "flash"
      post_frame("OK,SENSOR"); //Bao thanh cong
      break; //Het lenh SET SENSOR
    case PROTOCOL_COMMAND_SET_DISPLAY: //Lenh SET DISPLAY <ALL|TEMPERATURE|HUMIDITY>
      display_mode = (protocol_display_mode_t)parsed.value; //Mo phong khong co LCD, chi nho de tra trong CONFIG
      save_configuration(); //Luu vao "flash"
      post_frame("OK,DISPLAY"); //Bao thanh cong
      break; //Het lenh SET DISPLAY
    case PROTOCOL_COMMAND_GET_CONFIGURATION: //Lenh GET CONFIG
      post_configuration(); //Gui cau hinh hien tai
      break; //Het lenh GET CONFIG
    case PROTOCOL_COMMAND_RESET_CONFIGURATION: //Lenh RESET CONFIG
      load_configuration(&DEFAULT_CONFIGURATION); //Tra ve gia tri mac dinh
      reset_filters(); //apply_configuration cua firmware khoi tao lai bo loc
      if (start_period_timer()==false){ //Timer chu ky theo chu ky mac dinh
        post_frame("ERROR,PERIOD TIMER FAILED"); //Bao loi thay vi gia vo thanh cong
        break; //Khong bao OK
      } //Het kiem tra SetTimer
      save_configuration(); //Luu mac dinh vao "flash", lan bat sau bao CONFIG LOADED
      post_frame("OK," PROTOCOL_RESET_ACCEPTED_TEXT); //Bao thanh cong
      post_configuration(); //Firmware gui CONFIG ngay sau OK,RESET
      break; //Het lenh RESET CONFIG
    case PROTOCOL_COMMAND_SET_BLE: //Lenh SET BLE <PLAIN|SECURE>
      if (advertising_mode!=(protocol_advertising_mode_t)parsed.value){ //Doi kieu goi
        secure_packet_count = 0; //Goi ma hoa cu khong con dung cho TEST
      } //Het kiem tra doi kieu goi
      advertising_mode = (protocol_advertising_mode_t)parsed.value; //protocol_parse_command da kiem tra ten hop le
      save_configuration(); //Luu vao "flash"
      post_frame("OK," PROTOCOL_ADVERTISING_ACCEPTED_TEXT); //Bao thanh cong
      break; //Het lenh SET BLE
    case PROTOCOL_COMMAND_TEST_FORGED: //Lenh TEST FORGED
    case PROTOCOL_COMMAND_TEST_REPLAY: //Lenh TEST REPLAY
      if ((advertising_mode!=PROTOCOL_ADVERTISING_MODE_SECURE) || (secure_packet_count==0)){ //Chua phat goi ma hoa nao, giong ble_advertising_start_attack_test
        post_frame("ERROR,TEST NEEDS BLE SECURE"); //Bao loi giong firmware
      } else if ((parsed.type==PROTOCOL_COMMAND_TEST_REPLAY) && (secure_packet_count<REPLAY_SNAPSHOT_PACKETS)){ //Chua co goi cu de phat lai
        post_frame("ERROR,TEST NO OLD PACKET YET"); //Bao loi giong firmware
      } else if (parsed.type==PROTOCOL_COMMAND_TEST_FORGED){ //Goi gia mao
        post_frame("OK," PROTOCOL_TEST_FORGED_TEXT); //Bao thanh cong
      } else { //Phat lai
        post_frame("OK," PROTOCOL_TEST_REPLAY_TEXT); //Bao thanh cong
      } //Het kiem tra dieu kien thu
      break; //Het lenh TEST
    case PROTOCOL_COMMAND_CHECKSUM_ERROR: //Lenh sai checksum hoac sai khung
      post_frame("ERROR,CHECKSUM"); //PC se gui lai lenh
      break; //Het lenh sai checksum
    default: //Lenh sai cu phap
      post_frame("ERROR,UNKNOWN COMMAND"); //Bao lenh sai giong firmware
      break; //Het lenh sai
  } //Het switch loai lenh
} //Het ham simulation_handle_command
