#include <stdio.h> //Ham snprintf
#include <stdlib.h> //Ham rand, srand, malloc, free
#include <string.h> //Ham strlen, memcpy
#include "application_messages.h" //Ma thong diep WM_APP_SERIAL_LINE
#include "protocol.h" //Phan tich lenh, kiem tra pham vi
#include "simulation.h" //Khai bao cac ham cua module nay

#define SIMULATION_LINE_LENGTH 128 //Do dai toi da 1 dong gia
#define DEFAULT_PERIOD_MILLISECONDS 2000 //Chu ky mac dinh giong firmware, tao du lieu moi 2 s
#define DEFAULT_ADVERTISING_MILLISECONDS 1000 //Chu ky quang ba mac dinh giong firmware
#define DEFAULT_FILTER_WINDOW 3 //So mau loc mac dinh giong firmware
#define TEMPERATURE_LOW 25.0 //Nhiet do gia nho nhat
#define TEMPERATURE_HIGH 30.0 //Nhiet do gia lon nhat
#define TEMPERATURE_START 27.5 //Nhiet do gia ban dau
#define TEMPERATURE_STEP 0.3 //Bien do dao dong nhiet do moi lan
#define HUMIDITY_LOW 55.0 //Do am gia nho nhat
#define HUMIDITY_HIGH 70.0 //Do am gia lon nhat
#define HUMIDITY_START 62.0 //Do am gia ban dau
#define HUMIDITY_STEP 1.0 //Bien do dao dong do am moi lan

static HWND notify_window = NULL; //Cua so nhan dong gia
static bool running = false; //Dang mo phong
static uint32_t period_milliseconds = DEFAULT_PERIOD_MILLISECONDS; //Chu ky doc gia lap
static uint32_t advertising_interval_milliseconds = DEFAULT_ADVERTISING_MILLISECONDS; //Chu ky quang ba gia lap
static uint32_t filter_window = DEFAULT_FILTER_WINDOW; //So mau loc gia lap
static double raw_temperature = TEMPERATURE_START; //Nhiet do tho truoc khi loc
static double raw_humidity = HUMIDITY_START; //Do am tho truoc khi loc
static double temperature_samples[PROTOCOL_FILTER_MAXIMUM]; //Bo dem vong mau nhiet do
static double humidity_samples[PROTOCOL_FILTER_MAXIMUM]; //Bo dem vong mau do am
static uint32_t sample_count = 0; //So mau dang co trong bo dem
static uint32_t sample_position = 0; //Vi tri ghi mau tiep theo

static void post_line(const char *text){ //Gui 1 dong gia vao cung duong xu ly voi du lieu that
  size_t length = strlen(text); //Do dai dong
  char *copy = (char *)malloc(length + 1); //Ban sao, thread giao dien se free

  if (copy==NULL){ //Het bo nho
    return; //Bo dong nay
  } //Het kiem tra malloc
  memcpy(copy, text, length + 1); //Chep ca '\0'
  if (PostMessage(notify_window, WM_APP_SERIAL_LINE, 0, (LPARAM)copy)==FALSE){ //Gui khong duoc
    free(copy); //Tu giai phong
  } //Het kiem tra PostMessage
} //Het ham post_line

static void post_configuration(void){ //Gui dong CONFIG giong uart_protocol_send_config
  char line[SIMULATION_LINE_LENGTH]; //Dong CONFIG

  snprintf(line, sizeof(line), "CONFIG,PERIOD=%lu,ADV=%lu,FILTER=%lu", (unsigned long)period_milliseconds, (unsigned long)advertising_interval_milliseconds, (unsigned long)filter_window); //Dinh dang giong firmware
  post_line(line); //Gui
} //Het ham post_configuration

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

static void filter_reset(void){ //Xoa bo loc, giong moving_average_init cua firmware
  sample_count = 0; //Khong con mau
  sample_position = 0; //Ghi lai tu dau
} //Het ham filter_reset

static void filter_add(double temperature, double humidity, double *temperature_average, double *humidity_average){ //Them mau va tinh trung binh truot
  double temperature_sum = 0.0; //Tong nhiet do
  double humidity_sum = 0.0; //Tong do am
  uint32_t index; //Chi so mau

  temperature_samples[sample_position] = temperature; //Ghi mau nhiet do
  humidity_samples[sample_position] = humidity; //Ghi mau do am
  sample_position = (sample_position + 1)%filter_window; //Vi tri tiep theo, quay vong
  if (sample_count<filter_window){ //Bo dem chua day
    sample_count++; //Them 1 mau
  } //Het kiem tra bo dem day
  for (index = 0; index<sample_count; index++){ //Cong cac mau dang co
    temperature_sum += temperature_samples[index]; //Cong nhiet do
    humidity_sum += humidity_samples[index]; //Cong do am
  } //Het vong lap cong
  *temperature_average = temperature_sum/sample_count; //Trung binh nhiet do
  *humidity_average = humidity_sum/sample_count; //Trung binh do am
} //Het ham filter_add

void simulation_start(HWND window){ //Bat mo phong
  notify_window = window; //Cua so nhan dong gia
  srand((unsigned int)GetTickCount()); //Moi lan chay ra chuoi ngau nhien khac
  period_milliseconds = DEFAULT_PERIOD_MILLISECONDS; //Cau hinh mac dinh nhu board vua khoi dong
  advertising_interval_milliseconds = DEFAULT_ADVERTISING_MILLISECONDS; //Chu ky quang ba mac dinh
  filter_window = DEFAULT_FILTER_WINDOW; //So mau loc mac dinh
  raw_temperature = TEMPERATURE_START; //Nhiet do ban dau
  raw_humidity = HUMIDITY_START; //Do am ban dau
  filter_reset(); //Xoa bo loc
  running = true; //Danh dau dang chay
  post_line("Simulation started"); //Dong log giong "Sensor node started" cua firmware
  post_configuration(); //Board gui CONFIG khi khoi dong
} //Het ham simulation_start

void simulation_stop(void){ //Tat mo phong
  running = false; //Khong tao du lieu nua
} //Het ham simulation_stop

bool simulation_is_running(void){ //Kiem tra dang mo phong
  return running; //Tra trang thai
} //Het ham simulation_is_running

uint32_t simulation_period_milliseconds(void){ //Chu ky tao du lieu
  return period_milliseconds; //Doi duoc bang SET PERIOD
} //Het ham simulation_period_milliseconds

void simulation_generate_measurement(void){ //Tao 1 dong DATA gia
  char line[SIMULATION_LINE_LENGTH]; //Dong DATA
  double temperature; //Nhiet do sau loc
  double humidity; //Do am sau loc

  if (running==false){ //Khong mo phong
    return; //Khong lam gi
  } //Het kiem tra trang thai
  raw_temperature = random_walk(raw_temperature, TEMPERATURE_STEP, TEMPERATURE_LOW, TEMPERATURE_HIGH); //Nhiet do dao dong quanh 25 den 30
  raw_humidity = random_walk(raw_humidity, HUMIDITY_STEP, HUMIDITY_LOW, HUMIDITY_HIGH); //Do am dao dong quanh 55 den 70
  filter_add(raw_temperature, raw_humidity, &temperature, &humidity); //Loc trung binh truot nhu firmware
  snprintf(line, sizeof(line), "DATA,%s,%.1f,%.1f", SIMULATION_SENSOR_NAME, temperature, humidity); //1 chu so thap phan giong firmware
  post_line(line); //Gui vao duong xu ly chung
} //Het ham simulation_generate_measurement

void simulation_handle_command(const char *command){ //Tra loi lenh giong handle_command cua firmware
  protocol_command_t parsed; //Lenh da phan tich

  if (running==false){ //Khong mo phong
    return; //Khong tra loi
  } //Het kiem tra trang thai
  (void)protocol_parse_command(command, &parsed); //Lenh sai thi parsed.type la PROTOCOL_COMMAND_UNKNOWN, xu ly o default
  switch (parsed.type){ //Chon theo loai lenh
    case PROTOCOL_COMMAND_SET_PERIOD: //Lenh SET PERIOD <ms>
      if (protocol_check_range(PROTOCOL_PARAMETER_PERIOD, parsed.value)==false){ //Ngoai 2000 den 60000
        post_line("ERROR,PERIOD OUT OF RANGE"); //Bao loi giong firmware
      } else { //Hop le
        period_milliseconds = parsed.value; //Luu chu ky moi
        post_line("OK,PERIOD"); //Bao thanh cong
      } //Het kiem tra pham vi
      break; //Het lenh SET PERIOD
    case PROTOCOL_COMMAND_SET_ADVERTISING: //Lenh SET ADV <ms>
      if (protocol_check_range(PROTOCOL_PARAMETER_ADVERTISING, parsed.value)==false){ //Ngoai 20 den 10240
        post_line("ERROR,ADV FAILED"); //Firmware bao ADV FAILED khi ble_advertising_set_interval loi
      } else { //Hop le
        advertising_interval_milliseconds = parsed.value; //Luu chu ky quang ba moi
        post_line("OK,ADV"); //Bao thanh cong
      } //Het kiem tra pham vi
      break; //Het lenh SET ADV
    case PROTOCOL_COMMAND_SET_FILTER: //Lenh SET FILTER <n>
      if (protocol_check_range(PROTOCOL_PARAMETER_FILTER, parsed.value)==false){ //Ngoai 1 den 10
        post_line("ERROR,FILTER OUT OF RANGE"); //Bao loi giong firmware
      } else { //Hop le
        filter_window = parsed.value; //Luu so mau moi
        filter_reset(); //Firmware khoi tao lai bo loc khi doi so mau
        post_line("OK,FILTER"); //Bao thanh cong
      } //Het kiem tra pham vi
      break; //Het lenh SET FILTER
    case PROTOCOL_COMMAND_GET_CONFIGURATION: //Lenh GET CONFIG
      post_configuration(); //Gui cau hinh hien tai
      break; //Het lenh GET CONFIG
    default: //Lenh sai cu phap
      post_line("ERROR,UNKNOWN COMMAND"); //Bao lenh sai giong firmware
      break; //Het lenh sai
  } //Het switch loai lenh
} //Het ham simulation_handle_command
