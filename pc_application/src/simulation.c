#include <stdio.h> //Ham snprintf
#include <stdlib.h> //Ham rand, srand, malloc, free
#include <string.h> //Ham strlen, memcpy
#include "application_messages.h" //Ma thong diep WM_APP_SERIAL_LINE, ma timer
#include "protocol.h" //Phan tich lenh, kiem tra pham vi
#include "simulation.h" //Khai bao cac ham cua module nay

#define SIMULATION_LINE_LENGTH 128 //Do dai toi da 1 dong gia
#define DEFAULT_PERIOD_MILLISECONDS 2000 //Chu ky mac dinh giong firmware, tao du lieu moi 2 s
#define DEFAULT_ADVERTISING_MILLISECONDS 1000 //Chu ky quang ba mac dinh giong firmware
#define DEFAULT_FILTER_WINDOW 3 //So mau loc mac dinh giong firmware
#define SECOND_SENSOR_DELAY_MILLISECONDS 80 //AHT20 gui sau DHT22 80 ms vi phai cho do xong
#define SECOND_SENSOR_RETRY_MILLISECONDS 10000 //Mat AHT20 thi 10 s thu khoi tao lai 1 lan giong firmware
#define FIRST_SENSOR_NAME "DHT22" //Cam bien 1-Wire
#define SECOND_SENSOR_NAME "AHT20" //Cam bien I2C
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

typedef struct{ //Bo loc trung binh truot cua 1 cam bien, giong moving_average.c cua firmware
  double temperature_samples[PROTOCOL_FILTER_MAXIMUM]; //Bo dem vong mau nhiet do
  double humidity_samples[PROTOCOL_FILTER_MAXIMUM]; //Bo dem vong mau do am
  uint32_t count; //So mau dang co
  uint32_t position; //Vi tri ghi mau tiep theo
} simulated_filter_t; //Trang thai bo loc

static HWND notify_window = NULL; //Cua so nhan dong gia
static bool running = false; //Dang mo phong
static uint32_t period_milliseconds = DEFAULT_PERIOD_MILLISECONDS; //Chu ky doc gia lap
static uint32_t advertising_interval_milliseconds = DEFAULT_ADVERTISING_MILLISECONDS; //Chu ky quang ba gia lap
static uint32_t filter_window = DEFAULT_FILTER_WINDOW; //So mau loc gia lap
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

static void post_configuration(void){ //Gui dong CONFIG giong uart_protocol_send_config
  char line[SIMULATION_LINE_LENGTH]; //Dong CONFIG

  snprintf(line, sizeof(line), "CONFIG,PERIOD=%lu,ADV=%lu,FILTER=%lu", (unsigned long)period_milliseconds, (unsigned long)advertising_interval_milliseconds, (unsigned long)filter_window); //Dinh dang giong firmware
  post_line(line); //Gui
} //Het ham post_configuration

static void post_measurement(const char *sensor_name, double temperature, double humidity){ //Gui 1 dong DATA giong uart_protocol_send_data
  char line[SIMULATION_LINE_LENGTH]; //Dong DATA

  snprintf(line, sizeof(line), "DATA,%s,%.1f,%.1f", sensor_name, temperature, humidity); //1 chu so thap phan giong firmware
  post_line(line); //Gui
  if ((rand()%CHANCE_DUPLICATE_LINE)==0){ //Thinh thoang gui lap ngay, cung giay nen DB phai bo qua
    post_line(line); //Gui lan 2
  } //Het kiem tra gui lap
} //Het ham post_measurement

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
    post_line("STATUS," SECOND_SENSOR_NAME " CONNECTED"); //Bao PC cam bien da san sang
  } else { //Van chua co
    post_line("ERROR," SECOND_SENSOR_NAME " NOT FOUND"); //Bao PC chua thay cam bien
  } //Het kiem tra khoi tao
} //Het ham try_initialize_second_sensor

static void generate_first_sensor(void){ //Chu ky do: DHT22 doc ngay, AHT20 hen 80 ms sau
  double temperature; //Nhiet do sau loc
  double humidity; //Do am sau loc

  raw_temperature = random_walk(raw_temperature, TEMPERATURE_STEP, TEMPERATURE_LOW, TEMPERATURE_HIGH); //Nhiet do dao dong quanh 25 den 30
  raw_humidity = random_walk(raw_humidity, HUMIDITY_STEP, HUMIDITY_LOW, HUMIDITY_HIGH); //Do am dao dong quanh 55 den 70
  temperature_offset = random_walk(temperature_offset, TEMPERATURE_OFFSET_STEP, TEMPERATURE_OFFSET_LOW, TEMPERATURE_OFFSET_HIGH); //Do lech AHT20 trong 0.1 den 0.8 do C
  humidity_offset = random_walk(humidity_offset, HUMIDITY_OFFSET_STEP, HUMIDITY_OFFSET_LOW, HUMIDITY_OFFSET_HIGH); //Do lech AHT20 trong 1 den 4 %
  if ((rand()%CHANCE_FIRST_SENSOR_READ_FAILED)==0){ //DHT22 khong tra loi hoac sai checksum
    post_line("ERROR," FIRST_SENSOR_NAME " READ FAILED"); //Bao loi giong firmware
  } else if ((rand()%CHANCE_MALFORMED_LINE)==0){ //Nhieu duong truyen lam hong dong
    post_line("DATA," FIRST_SENSOR_NAME ",2#.4,61.0"); //Dong DATA sai cu phap, PC phai luu vao rejected_measurements
  } else { //Doc thanh cong
    filter_add(&first_filter, raw_temperature, raw_humidity, &temperature, &humidity); //Loc trung binh truot nhu firmware
    post_measurement(FIRST_SENSOR_NAME, temperature, humidity); //Gui dong DATA
  } //Het kiem tra DHT22
  if (second_sensor_available){ //AHT20 dang hoat dong
    if (SetTimer(notify_window, TIMER_SIMULATION_SECOND_SENSOR, SECOND_SENSOR_DELAY_MILLISECONDS, NULL)==0){ //Hen doc ket qua sau 80 ms
      post_line("ERROR," SECOND_SENSOR_NAME " BUSY"); //Khong dat duoc timer thi bao ban, khong im lang
    } //Het kiem tra SetTimer
  } else if (GetTickCount() - second_sensor_last_attempt>=SECOND_SENSOR_RETRY_MILLISECONDS){ //Da qua 10 s ke tu lan thu truoc
    try_initialize_second_sensor(); //Thu lai, ho tro cam nong cam bien
  } //Het xu ly AHT20 trong chu ky
} //Het ham generate_first_sensor

static void generate_second_sensor(void){ //Doc ket qua AHT20 sau 80 ms
  double temperature; //Nhiet do sau loc
  double humidity; //Do am sau loc

  KillTimer(notify_window, TIMER_SIMULATION_SECOND_SENSOR); //Timer chi chay 1 lan moi chu ky
  if (second_sensor_available==false){ //Mat cam bien trong luc cho
    return; //Khong gui
  } //Het kiem tra cam bien
  if ((rand()%CHANCE_SECOND_SENSOR_LOST)==0){ //Rut cap I2C, firmware nhan NACK
    second_sensor_available = false; //Coi nhu mat ket noi
    second_sensor_last_attempt = GetTickCount(); //10 s sau moi thu lai
    post_line("ERROR," SECOND_SENSOR_NAME " NOT FOUND"); //Bao loi giong handle_aht20_failure
    return; //Chu ky nay khong co so do AHT20
  } //Het kiem tra mat ket noi
  if ((rand()%CHANCE_SECOND_SENSOR_CRC_ERROR)==0){ //Du lieu bi nhieu
    post_line("ERROR," SECOND_SENSOR_NAME " CRC ERROR"); //Van giu ket noi, chu ky sau do lai
    return; //Chu ky nay khong co so do AHT20
  } //Het kiem tra CRC
  filter_add(&second_filter, raw_temperature + temperature_offset + random_step(0.05), raw_humidity - humidity_offset + random_step(0.1), &temperature, &humidity); //AHT20 lech DHT22 0.1 den 0.8 do C va 1 den 4 %
  if ((rand()%CHANCE_ABSURD_VALUE)==0){ //Loi phan cung gia lap
    humidity = 150.0; //Do am vo ly, PC phai loai
  } //Het kiem tra gia tri vo ly
  post_measurement(SECOND_SENSOR_NAME, temperature, humidity); //Gui dong DATA
} //Het ham generate_second_sensor

bool simulation_start(HWND window){ //Bat mo phong
  notify_window = window; //Cua so nhan dong gia
  srand((unsigned int)GetTickCount()); //Moi lan chay ra chuoi ngau nhien khac
  period_milliseconds = DEFAULT_PERIOD_MILLISECONDS; //Cau hinh mac dinh nhu board vua khoi dong
  advertising_interval_milliseconds = DEFAULT_ADVERTISING_MILLISECONDS; //Chu ky quang ba mac dinh
  filter_window = DEFAULT_FILTER_WINDOW; //So mau loc mac dinh
  raw_temperature = TEMPERATURE_START; //Nhiet do ban dau
  raw_humidity = HUMIDITY_START; //Do am ban dau
  temperature_offset = TEMPERATURE_OFFSET_LOW + (TEMPERATURE_OFFSET_HIGH - TEMPERATURE_OFFSET_LOW)*rand()/RAND_MAX; //Do lech ban dau ngau nhien
  humidity_offset = HUMIDITY_OFFSET_LOW + (HUMIDITY_OFFSET_HIGH - HUMIDITY_OFFSET_LOW)*rand()/RAND_MAX; //Do lech ban dau ngau nhien
  reset_filters(); //Xoa bo loc
  if (start_period_timer()==false){ //Khong tao duoc timer
    return false; //Khong bat mo phong
  } //Het kiem tra SetTimer
  running = true; //Danh dau dang chay
  post_line("Simulation started"); //Dong log giong "Sensor node started" cua firmware
  second_sensor_available = true; //Luc khoi dong coi nhu AHT20 da cam, mat ket noi se gia lap sau
  second_sensor_last_attempt = GetTickCount(); //Lan khoi tao dau tien
  post_line("STATUS," SECOND_SENSOR_NAME " CONNECTED"); //try_initialize_aht20 thanh cong trong app_init
  post_configuration(); //Board gui CONFIG cuoi app_init
  return true; //Thanh cong
} //Het ham simulation_start

void simulation_stop(void){ //Tat mo phong
  running = false; //Khong tao du lieu nua
  if (notify_window!=NULL){ //Da tung bat
    KillTimer(notify_window, TIMER_SIMULATION); //Dung chu ky do
    KillTimer(notify_window, TIMER_SIMULATION_SECOND_SENSOR); //Dung lan doc AHT20 dang hen
  } //Het kiem tra cua so
} //Het ham simulation_stop

bool simulation_is_running(void){ //Kiem tra dang mo phong
  return running; //Tra trang thai
} //Het ham simulation_is_running

bool simulation_handles_timer(UINT_PTR timer_identifier){ //Timer co thuoc bo mo phong khong
  return (timer_identifier==TIMER_SIMULATION) || (timer_identifier==TIMER_SIMULATION_SECOND_SENSOR); //2 timer cua module nay
} //Het ham simulation_handles_timer

void simulation_handle_timer(UINT_PTR timer_identifier){ //Xu ly WM_TIMER cua bo mo phong
  if (running==false){ //Da tat, timer con sot trong hang doi
    return; //Khong lam gi
  } //Het kiem tra trang thai
  if (timer_identifier==TIMER_SIMULATION){ //Den chu ky do
    generate_first_sensor(); //DHT22 va hen AHT20
  } else if (timer_identifier==TIMER_SIMULATION_SECOND_SENSOR){ //Du 80 ms
    generate_second_sensor(); //AHT20
  } //Het chon timer
} //Het ham simulation_handle_timer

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
        if (start_period_timer()){ //Chay lai timer voi chu ky moi giong sl_sleeptimer_start_periodic_timer_ms
          post_line("OK,PERIOD"); //Bao thanh cong
        } else { //Khong dat duoc timer
          post_line("ERROR,PERIOD TIMER FAILED"); //Bao loi thay vi gia vo thanh cong
        } //Het kiem tra SetTimer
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
        reset_filters(); //Firmware khoi tao lai ca 4 bo loc khi doi so mau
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
