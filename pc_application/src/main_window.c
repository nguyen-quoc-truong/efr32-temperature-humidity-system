#include <stdio.h> //Ham snprintf
#include <stdlib.h> //Ham malloc, free
#include <string.h> //Ham strcmp, memset, strlen, memchr
#include <windows.h> //Ham Win32
#include <commctrl.h> //Control ListView va thanh trang thai
#include <commdlg.h> //Hop thoai GetSaveFileName
#include "application_messages.h" //Ma thong diep WM_APP_SERIAL_LINE va ma so control
#include "chart.h" //Control do thi
#include "cloud_dialogs.h" //Hop thoai Cloud settings, Verify, Download
#include "cloud_settings.h" //Doc ghi cloud_settings.ini
#include "cloud_sync.h" //Thread dong bo Supabase
#include "database.h" //Luu va truy van SQLite
#include "main_window.h" //Khai bao cac ham cua module nay
#include "protocol.h" //Phan tich dong, tao lenh
#include "serial_port.h" //Cong COM
#include "simulation.h" //Che do mo phong

#define WINDOW_WIDTH 1260 //Chieu rong cua so ban dau, don vi 96 DPI
#define WINDOW_HEIGHT 880 //Chieu cao cua so ban dau, them cho khung Mesh network va hang BLE
#define WINDOW_MINIMUM_WIDTH 1160 //Chieu rong nho nhat de cac control khong de len nhau
#define WINDOW_MINIMUM_HEIGHT 780 //Chieu cao nho nhat, khung log van con khoang 8 dong
#define BASE_DPI 96 //Toa do trong code tinh theo 96 DPI roi nhan ti le
#define MARGIN 8 //Le ngoai
#define LEFT_COLUMN_WIDTH 400 //Chieu rong cot trai, du cho bang cam bien 5 cot
#define RIGHT_COLUMN_LEFT 420 //Vi tri bat dau cot phai
#define MEASUREMENT_GROUP_TOP 42 //Dinh khung Latest measurement
#define MEASUREMENT_GROUP_HEIGHT 128 //Du cho dong tieu de va 4 dong cam bien
#define SENSOR_ROW_COUNT 4 //So cam bien toi da trong khung Latest measurement
#define SENSOR_COLUMN_COUNT 5 //Ten, nhiet do, do am, thoi diem, trang thai
#define SENSOR_ROW_HEIGHT 18 //Chieu cao 1 dong cam bien
#define SENSOR_HEADER_TOP (MEASUREMENT_GROUP_TOP + 20) //Dong tieu de cot
#define SENSOR_FIRST_ROW_TOP (SENSOR_HEADER_TOP + 20) //Dong cam bien dau tien
#define SENSOR_STALE_PERIODS 3 //Qua 3 chu ky do khong co du lieu thi hien "No data"
#define SENSOR_STATE_CHECK_MILLISECONDS 1000 //Moi giay kiem tra cam bien con du lieu khong
#define BOARD_GROUP_TOP (MEASUREMENT_GROUP_TOP + MEASUREMENT_GROUP_HEIGHT + 6) //Dinh khung Board configuration
#define BOARD_GROUP_HEIGHT 148 //6 dong: Period, Advertising, Filter, Sensor mode, Display mode, BLE
#define CONFIGURE_GROUP_TOP (BOARD_GROUP_TOP + BOARD_GROUP_HEIGHT + 6) //Dinh khung Configure board
#define CONFIGURE_GROUP_HEIGHT 236 //3 dong o nhap, 3 dong ComboBox va hang 4 nut Get config, Reset config, Test forged, Test replay
#define LOG_GROUP_TOP (CONFIGURE_GROUP_TOP + CONFIGURE_GROUP_HEIGHT + 6) //Dinh khung log tho
#define STATISTICS_TOP 74 //Dinh khung thong ke va khung so sanh
#define STATISTICS_HEIGHT 96 //Chieu cao khung thong ke, 4 dong
#define STATISTICS_ROW_HEIGHT 18 //Chieu cao 1 dong thong ke
#define STATISTICS_GAP 8 //Khoang cach giua khung thong ke va khung so sanh
#define CLOUD_GROUP_TOP (STATISTICS_TOP + STATISTICS_HEIGHT + 6) //Dinh khung Cloud, ngay duoi khung thong ke
#define CLOUD_GROUP_HEIGHT 96 //4 dong chu va 2 hang nut
#define CLOUD_BUTTON_WIDTH 130 //Chieu rong nut trong khung Cloud
#define CLOUD_BUTTON_HEIGHT 26 //Chieu cao nut trong khung Cloud
#define CLOUD_BUTTON_GAP 8 //Khoang cach giua 2 cot nut
#define MESH_GROUP_TOP (CLOUD_GROUP_TOP + CLOUD_GROUP_HEIGHT + 6) //Dinh khung Mesh network, ngay duoi khung Cloud
#define MESH_GROUP_HEIGHT 96 //4 dong chu va nut Export mesh CSV
#define MESH_LINE_COUNT 4 //So dong chu trong khung Mesh network
#define MESH_STALE_MILLISECONDS 30000 //Qua 30 s khong co dong MESH thi chu xam va bao "Mesh data stale"
#define CHART_TOP (MESH_GROUP_TOP + MESH_GROUP_HEIGHT + 6) //Dinh do thi, ngay duoi khung Mesh network
#define CHART_HEIGHT_PERCENT 55 //Do thi chiem 55% phan con lai, bang lich su chiem phan duoi
#define TABLE_SELECTOR_HEIGHT 24 //Hang nut chon bang Measurements hoac Rejected lines
#define REJECTED_MAXIMUM_ROWS 100 //So dong bi loai moi nhat hien trong bang Rejected lines
#define RECONNECT_INTERVAL_MILLISECONDS 2000 //Mat ket noi thi 2 s thu mo lai cong 1 lan
#define COMMAND_RESPONSE_TIMEOUT_MILLISECONDS 1000 //Qua 1 s khong co OK hoac ERROR thi bao "No response"
#define COMMAND_MAXIMUM_RETRIES 2 //Board bao ERROR,CHECKSUM thi gui lai lenh toi da 2 lan
#define CHECKSUM_REJECTED_REASON "checksum" //Ly do luu vao rejected_measurements khi dong sai checksum
#define BOARD_CHECKSUM_ERROR_TEXT "CHECKSUM" //Noi dung dong ERROR,CHECKSUM board gui khi nhan lenh sai checksum
#define SEQUENCE_TRACKER_COUNT 8 //So cam bien toi da duoc theo doi sequence
#define DEFAULT_PERIOD_MILLISECONDS 2000 //Chu ky do mac dinh khi chua nhan CONFIG
#define COMPARISON_FIRST_SENSOR "DHT22" //Cam bien 1 trong khung so sanh, chenh lech = cam bien 1 tru cam bien 2
#define COMPARISON_SECOND_SENSOR "AHT20" //Cam bien 2 trong khung so sanh
#define SENSOR_COLUMN_NAME 0 //Cot ten cam bien
#define SENSOR_COLUMN_TEMPERATURE 1 //Cot nhiet do
#define SENSOR_COLUMN_HUMIDITY 2 //Cot do am
#define SENSOR_COLUMN_TIME 3 //Cot thoi diem nhan
#define SENSOR_COLUMN_STATUS 4 //Cot trang thai
#define LOG_MAXIMUM_LINES 500 //So dong log toi da
#define LOG_REMOVE_LINES 100 //Dat toi da thi xoa 100 dong cu nhat 1 lan, do phai xoa moi dong
#define LOG_TEXT_LIMIT (256*1024) //Gioi han ky tu khung log, mac dinh 30000 la qua it
#define LOG_LINE_LENGTH (PROTOCOL_LINE_MAXIMUM_LENGTH + 400) //1 dong log gom thoi gian, chieu va noi dung
#define LIVE_MAXIMUM_POINTS 200 //So diem do thi Live, khoang 100 diem moi cam bien khi co 2 cam bien
#define HISTORY_MAXIMUM_ROWS 1000 //So dong toi da bang lich su
#define SENSOR_MAXIMUM_COUNT 64 //So ten cam bien toi da trong ComboBox
#define STATUS_TEXT_LENGTH 512 //Do dai toi da chuoi trang thai
#define VALUE_TEXT_LENGTH 128 //Do dai toi da chuoi gia tri hien thi
#define CLOCK_TEXT_LENGTH 32 //Du cho 'HH:MM:SS', du phong vi trinh bien dich coi moi truong SYSTEMTIME co the toi 5 chu so
#define INPUT_TEXT_LENGTH 16 //Do dai toi da o nhap so
#define INPUT_MAXIMUM_DIGITS 6 //Cho go 6 chu so de nguoi dung thay loi khi nhap qua lon
#define STATUS_PART_CONNECTION 0 //O trang thai ket noi
#define STATUS_PART_RECORDS 1 //O so ban ghi
#define STATUS_PART_BOARD 2 //O STATUS hoac ERROR gan nhat cua board
#define STATUS_PART_MESSAGE 3 //O thong bao, loi gan nhat cua ung dung
#define STATUS_PART_COUNT 4 //So o thanh trang thai
#define COLOR_STALE_TEXT RGB(150, 150, 150) //Chu xam cho cam bien khong co du lieu
#define COLOR_ERROR_TEXT RGB(200, 0, 0) //Chu do cho trang thai loi cua cam bien
#define DIRECTION_RECEIVE "RX" //Chieu nhan
#define DIRECTION_TRANSMIT "TX" //Chieu gui
#define DIRECTION_INFORMATION "--" //Dong thong tin cua ung dung
#define DIRECTION_CLOUD "CL" //Dong log cua thread dong bo cloud
#define COLOR_CLOUD_ONLINE RGB(0, 128, 0) //Chu xanh khi Online
#define COLOR_CLOUD_PROBLEM RGB(200, 0, 0) //Chu do khi Offline hoac Login required
#define ALL_SENSORS_TEXT "All sensors" //Muc dau ComboBox cam bien
#define RANGE_DEFAULT_INDEX 1 //Mac dinh Last 1 hour
#define LIVE_SEED_RANGE "-10 minutes" //Mo ung dung chi nap diem 10 phut gan nhat vao do thi Live, du lieu cu xem o History
#define GROUP_TITLE_LENGTH 160 //Do dai toi da tieu de khung so sanh

typedef struct{ //1 lua chon khoang thoi gian
  const char *label; //Chu hien thi
  const char *modifier; //Bo dieu chinh datetime cua SQLite, NULL la tat ca
  long seconds; //Cung khoang tinh bang giay cho truy van cloud, 0 la tat ca
} range_option_t; //Muc ComboBox khoang thoi gian

typedef enum{ //Trang thai cam bien theo ERROR, STATUS gan nhat
  SENSOR_STATE_OK, //Co du lieu hoac vua bao CONNECTED
  SENSOR_STATE_NOT_FOUND, //ERROR,<cam bien> NOT FOUND
  SENSOR_STATE_READ_ERROR, //ERROR,<cam bien> READ FAILED hoac BUSY
  SENSOR_STATE_CRC_ERROR //ERROR,<cam bien> CRC ERROR
} sensor_state_t; //Trang thai 1 dong cam bien

typedef struct{ //1 dong trong khung Latest measurement
  bool used; //Dong dang gan cho 1 cam bien
  char name[DATABASE_SENSOR_NAME_LENGTH]; //Ten cam bien da kem tien to mo phong
  sensor_state_t state; //Trang thai theo ERROR, STATUS gan nhat
  DWORD reference_tick; //GetTickCount lan nhan DATA gan nhat, hoac luc tao dong
  bool stale; //Qua 3 chu ky khong co DATA, chu hien mau xam
  HWND cells[SENSOR_COLUMN_COUNT]; //Cac o chu cua dong
} sensor_row_t; //Dong cam bien

static const range_option_t RANGE_OPTIONS[] = { //Cac khoang thoi gian
  {"Last 10 minutes", "-10 minutes", 600}, //10 phut gan nhat
  {"Last 1 hour", "-1 hours", 3600}, //1 gio gan nhat
  {"Last 24 hours", "-24 hours", 86400}, //24 gio gan nhat
  {"All", NULL, 0} //Tat ca
}; //Het mang RANGE_OPTIONS
#define RANGE_OPTION_COUNT ((int)(sizeof(RANGE_OPTIONS)/sizeof(RANGE_OPTIONS[0]))) //So lua chon

static HINSTANCE application_instance = NULL; //Chuong trinh so huu cua so
static HWND main_window = NULL; //Cua so chinh
static int screen_dpi = BASE_DPI; //DPI man hinh, dung de co gian toa do
static bool control_creation_failed = false; //Co control tao loi
static HFONT font_normal = NULL; //Font chung
static HFONT font_bold = NULL; //Font dam cho gia tri
static HFONT font_log = NULL; //Font do rong co dinh cho log
static HWND combo_port = NULL; //Chon cong COM
static HWND button_refresh_ports = NULL; //Nut Refresh cong
static HWND button_connect = NULL; //Nut Connect/Disconnect
static HWND check_simulation = NULL; //Checkbox mo phong
static HWND check_auto_reconnect = NULL; //Checkbox tu ket noi lai
static sensor_row_t sensor_rows[SENSOR_ROW_COUNT]; //Cac dong khung Latest measurement
static HWND value_period = NULL; //PERIOD hien tai cua board
static HWND value_advertising = NULL; //ADV hien tai cua board
static HWND value_filter = NULL; //FILTER hien tai cua board
static HWND value_sensor_mode = NULL; //SENSOR hien tai cua board
static HWND value_display_mode = NULL; //DISPLAY hien tai cua board
static HWND edit_period = NULL; //O nhap chu ky doc
static HWND edit_advertising = NULL; //O nhap chu ky quang ba
static HWND edit_filter = NULL; //O nhap so mau loc
static HWND button_set_period = NULL; //Nut Set chu ky doc
static HWND button_set_advertising = NULL; //Nut Set chu ky quang ba
static HWND button_set_filter = NULL; //Nut Set so mau loc
static HWND button_get_configuration = NULL; //Nut Get config
static HWND button_reset_configuration = NULL; //Nut Reset config
static HWND combo_sensor_mode = NULL; //Chon cam bien board doc: All, DHT22, AHT20
static HWND combo_display_mode = NULL; //Chon noi dung LCD: All, Temperature, Humidity
static HWND button_set_sensor_mode = NULL; //Nut Set cam bien
static HWND button_set_display_mode = NULL; //Nut Set man hinh LCD
static HWND check_simulate_mesh = NULL; //Checkbox mo phong them mesh_server
static HWND value_advertising_mode = NULL; //BLE hien tai cua board
static HWND combo_advertising_mode = NULL; //Chon kieu goi BLE: PLAIN, SECURE
static HWND button_set_advertising_mode = NULL; //Nut Apply gui SET BLE
static HWND button_test_forged = NULL; //Nut gui TEST FORGED
static HWND button_test_replay = NULL; //Nut gui TEST REPLAY
static HWND group_mesh = NULL; //Khung Mesh network
static HWND value_mesh_lines[MESH_LINE_COUNT] = {NULL}; //4 dong chu cua khung Mesh network
static HWND button_export_mesh = NULL; //Nut Export mesh CSV
static HWND group_log = NULL; //Khung log tho
static HWND edit_log = NULL; //O log tho
static HWND combo_range = NULL; //Chon khoang thoi gian
static HWND combo_sensor = NULL; //Chon cam bien
static HWND radio_live = NULL; //Do thi Live
static HWND radio_history = NULL; //Do thi History
static HWND group_statistics = NULL; //Khung thong ke
static HWND value_statistics_samples = NULL; //Dong so mau
static HWND value_statistics_temperature = NULL; //Dong thong ke nhiet do
static HWND value_statistics_humidity = NULL; //Dong thong ke do am
static HWND value_statistics_session = NULL; //Dong so dong mat va so dong sai checksum tu luc mo ung dung
static HWND group_comparison = NULL; //Khung so sanh 2 cam bien
static HWND value_comparison_pairs = NULL; //Dong so cap ghep duoc
static HWND value_comparison_temperature = NULL; //Dong chenh lech nhiet do
static HWND value_comparison_humidity = NULL; //Dong chenh lech do am
static HWND group_cloud = NULL; //Khung Cloud
static HWND value_cloud_status = NULL; //Dong trang thai dong bo
static HWND value_cloud_account = NULL; //Dong email va DeviceId
static HWND value_cloud_counts = NULL; //Dong Pending, Synced, Rejected by cloud
static HWND value_cloud_last_sync = NULL; //Dong thoi diem dong bo cuoi
static HWND button_cloud_settings = NULL; //Nut Cloud settings
static HWND button_cloud_sync = NULL; //Nut Sync now
static HWND button_cloud_verify = NULL; //Nut Verify cloud
static HWND button_cloud_download = NULL; //Nut Download from cloud
static HWND chart_window = NULL; //Control do thi
static HWND radio_table_measurements = NULL; //Chon bang ban ghi do
static HWND radio_table_rejected = NULL; //Chon bang dong bi loai
static HWND list_history = NULL; //Bang lich su
static HWND list_rejected = NULL; //Bang dong bi loai
static HWND status_bar = NULL; //Thanh trang thai
static int log_line_count = 0; //So dong dang co trong log
static bool configuration_requested_by_user = false; //Nguoi dung bam Get config, cho CONFIG de bao len thanh trang thai
static unsigned long current_period_milliseconds = DEFAULT_PERIOD_MILLISECONDS; //Chu ky do theo CONFIG gan nhat
static char connected_port_name[SERIAL_PORT_NAME_MAXIMUM_LENGTH] = ""; //Cong dang ket noi, dung de ket noi lai
static bool reconnect_active = false; //Dang thu ket noi lai sau khi mat cong
static char reconnect_port_name[SERIAL_PORT_NAME_MAXIMUM_LENGTH] = ""; //Cong dang thu ket noi lai
static int reconnect_attempt = 0; //So lan da thu ket noi lai
static chart_point_t live_points[LIVE_MAXIMUM_POINTS]; //Bo dem vong cac diem Live, moi diem co ten cam bien
static int live_start = 0; //Vi tri diem cu nhat
static int live_count = 0; //So diem dang co
static database_measurement_t history_rows[HISTORY_MAXIMUM_ROWS]; //Ket qua truy van lich su gan nhat, moi nhat truoc
static database_rejected_t rejected_rows[REJECTED_MAXIMUM_ROWS]; //Ket qua truy van dong bi loai
static int history_row_count = 0; //So dong trong history_rows
static chart_point_t chart_points[HISTORY_MAXIMUM_ROWS]; //Bo dem dung chung de dua du lieu vao do thi
static char pending_command[PROTOCOL_COMMAND_MAXIMUM_LENGTH] = ""; //Lenh vua gui dang cho OK hoac ERROR (chua co khung), rong la khong cho
static int pending_retry_count = 0; //So lan da gui lai lenh dang cho vi board bao ERROR,CHECKSUM
static bool configuration_reset_pending = false; //Vua gui RESET CONFIG, CONFIG tiep theo ghi de o nhap va ComboBox
static char database_file_path[DATABASE_PATH_MAXIMUM_LENGTH] = ""; //Duong dan measurements.db, thread dong bo mo ket noi rieng
static cloud_settings_t cloud_settings_current; //Cau hinh cloud dang dung, khong co mat khau
static cloud_status_t cloud_last_status; //Trang thai gan nhat thread dong bo bao
static ULONGLONG cloud_retry_deadline = 0; //GetTickCount64 luc thread thu lai khi Offline, dung de dem nguoc
static bool cloud_thread_running = false; //Da tao thread dong bo
static bool cloud_dialog_open = false; //Dang mo hop thoai cloud, ket qua den luc nay chi ghi log
static bool cloud_was_offline = false; //Da vao Offline tu lan Online truoc, de bao khi co mang lai

typedef struct{ //Theo doi sequence cua 1 cam bien de phat hien mat dong
  bool used; //Da nhan it nhat 1 dong DATA cua cam bien
  char name[DATABASE_SENSOR_NAME_LENGTH]; //Ten cam bien da kem tien to mo phong
  uint32_t last_sequence; //Sequence cua dong DATA gan nhat
} sequence_tracker_t; //Trang thai sequence 1 cam bien

static sequence_tracker_t sequence_trackers[SEQUENCE_TRACKER_COUNT]; //Sequence gan nhat cua tung cam bien
static long long lost_line_count = 0; //Tong so dong DATA bi mat (sequence nhay qua) tu luc mo ung dung
static long long checksum_error_count = 0; //Tong so dong sai checksum tu luc mo ung dung
static protocol_sensor_mode_t known_sensor_mode = PROTOCOL_SENSOR_MODE_COUNT; //SENSOR trong CONFIG gan nhat, COUNT la chua biet
static bool advertising_mode_known = false; //CONFIG gan nhat co truong BLE, firmware cu thi false
static protocol_advertising_mode_t known_advertising_mode = PROTOCOL_ADVERTISING_MODE_PLAIN; //BLE trong CONFIG gan nhat, chi co nghia khi advertising_mode_known
static bool mesh_data_received = false; //Da nhan it nhat 1 dong MESH
static bool mesh_data_stale = false; //Qua 30 s khong co dong MESH moi
static DWORD mesh_last_tick = 0; //GetTickCount luc nhan dong MESH gan nhat
static char mesh_last_update[CLOCK_TEXT_LENGTH] = ""; //Gio 'HH:MM:SS' nhan dong MESH gan nhat

static int scale(int value){ //Doi toa do 96 DPI sang DPI that
  return MulDiv(value, screen_dpi, BASE_DPI); //Nhan ti le co lam tron
} //Het ham scale

static void format_timestamp(char *buffer, size_t size){ //Thoi gian dia phuong 'YYYY-MM-DD HH:MM:SS'
  SYSTEMTIME now; //Thoi gian hien tai

  GetLocalTime(&now); //Lay gio dia phuong
  snprintf(buffer, size, "%04u-%02u-%02u %02u:%02u:%02u", (unsigned int)now.wYear, (unsigned int)now.wMonth, (unsigned int)now.wDay, (unsigned int)now.wHour, (unsigned int)now.wMinute, (unsigned int)now.wSecond); //Dinh dang so sanh chuoi duoc trong SQL
} //Het ham format_timestamp

static void format_clock(char *buffer, size_t size){ //Gio 'HH:MM:SS' cho log
  SYSTEMTIME now; //Thoi gian hien tai

  GetLocalTime(&now); //Lay gio dia phuong
  snprintf(buffer, size, "%02u:%02u:%02u", (unsigned int)now.wHour, (unsigned int)now.wMinute, (unsigned int)now.wSecond); //Gio phut giay
} //Het ham format_clock

static void set_status_text(int part, const char *text){ //Ghi chu vao 1 o cua thanh trang thai
  SendMessage(status_bar, SB_SETTEXT, (WPARAM)part, (LPARAM)text); //Status bar tu chep chuoi
} //Het ham set_status_text

static void set_status_message(const char *text){ //Thong bao hoac loi gan nhat
  set_status_text(STATUS_PART_MESSAGE, text); //O thu 3
} //Het ham set_status_message

static void set_status_error(const char *text){ //Bao loi tren thanh trang thai
  char message[STATUS_TEXT_LENGTH]; //Chuoi kem tien to

  snprintf(message, sizeof(message), "Error: %.*s", (int)sizeof(message) - 8, text); //Them tien to, gioi han do dai noi dung de vua bo dem
  set_status_message(message); //Hien len
} //Het ham set_status_error

static void update_status_records(void){ //Dem lai so ban ghi trong bang measurements va hien len o thu 2
  char text[VALUE_TEXT_LENGTH]; //Chuoi hien thi
  long long record_count = 0; //So ban ghi, 0 khi DB khong mo

  if ((database_is_open()) && (database_count_measurements(&record_count)==false)){ //DB mo ma dem loi
    set_status_error(database_last_error()); //Bao loi, van hien so 0
  } //Het kiem tra dem
  snprintf(text, sizeof(text), "Records: %lld", record_count); //So ban ghi trong bang measurements
  set_status_text(STATUS_PART_RECORDS, text); //O thu 2
} //Het ham update_status_records

static LRESULT find_log_line_start(int line_number){ //Vi tri ky tu dau dong log that thu line_number, khong tinh dong ngat do tu xuong dong
  char *text; //Ban sao noi dung khung log
  char *position; //Vi tri dang tim
  LRESULT result = -1; //-1 khi khong tim thay
  int length = GetWindowTextLength(edit_log); //So ky tu hien co
  int found = 0; //So ky tu xuong dong da gap

  if (length<=0){ //Log trong
    return -1; //Khong tim thay
  } //Het kiem tra log trong
  text = (char *)malloc((size_t)length + 1); //Bo dem tam
  if (text==NULL){ //Het bo nho
    return -1; //Khong tim thay
  } //Het kiem tra malloc
  length = GetWindowText(edit_log, text, length + 1); //Chep noi dung, tra ve so ky tu that
  position = text; //Bat dau tu dau
  while ((found<line_number) && (position<text + length)){ //Dem ky tu LF cuoi moi dong log
    position = (char *)memchr(position, '\n', (size_t)(text + length - position)); //Ky tu xuong dong tiep theo
    if (position==NULL){ //Het van ban
      break; //Dung tim
    } //Het kiem tra tim thay
    position++; //Qua ky tu xuong dong
    found++; //Them 1 dong
  } //Het vong lap dem dong
  if ((found==line_number) && (position!=NULL)){ //Du so dong
    result = (LRESULT)(position - text); //Vi tri dau dong tiep theo
  } //Het kiem tra so dong
  free(text); //Giai phong bo dem
  return result; //Tra vi tri
} //Het ham find_log_line_start

static void log_append(const char *direction, const char *text){ //Them 1 dong vao log tho kem gio va chieu
  char clock_text[CLOCK_TEXT_LENGTH]; //Gio hien tai
  char line[LOG_LINE_LENGTH]; //Dong log day du
  LRESULT remove_end; //Vi tri ky tu dau dong thu LOG_REMOVE_LINES
  int length; //Do dai van ban hien co

  format_clock(clock_text, sizeof(clock_text)); //Lay gio
  snprintf(line, sizeof(line), "[%s] %s %s\r\n", clock_text, direction, text); //Vi du "[10:21:05] RX DATA,DHT22,25.3,60.5"
  if (log_line_count>=LOG_MAXIMUM_LINES){ //Log day
    remove_end = find_log_line_start(LOG_REMOVE_LINES); //Vi tri bat dau dong giu lai dau tien, EM_LINEINDEX dem ca dong tu xuong dong nen khong dung
    if (remove_end>0){ //Tim duoc vi tri
      SendMessage(edit_log, EM_SETSEL, 0, remove_end); //Chon cac dong cu
      SendMessage(edit_log, EM_REPLACESEL, FALSE, (LPARAM)""); //Xoa cac dong cu
      log_line_count -= LOG_REMOVE_LINES; //Cap nhat so dong
    } //Het kiem tra vi tri
  } //Het kiem tra log day
  length = GetWindowTextLength(edit_log); //Cuoi van ban
  SendMessage(edit_log, EM_SETSEL, (WPARAM)length, (LPARAM)length); //Dat con tro cuoi
  SendMessage(edit_log, EM_REPLACESEL, FALSE, (LPARAM)line); //Chen dong moi
  SendMessage(edit_log, EM_SCROLLCARET, 0, 0); //Tu cuon xuong cuoi
  log_line_count++; //Them 1 dong
} //Het ham log_append

static void save_event(const char *direction, const char *message){ //Luu su kien vao bang events
  char timestamp[DATABASE_TIMESTAMP_LENGTH]; //Thoi diem su kien

  if (database_is_open()==false){ //DB khong mo, loi da bao khi mo
    return; //Bo qua
  } //Het kiem tra DB
  format_timestamp(timestamp, sizeof(timestamp)); //Lay thoi gian
  if (database_insert_event(timestamp, direction, message)==false){ //Ghi DB loi
    set_status_error(database_last_error()); //Bao loi, khong crash
  } //Het kiem tra ghi DB
} //Het ham save_event

static HWND create_control(DWORD extended_style, const char *class_name, const char *text, DWORD style, int x, int y, int width, int height, int identifier, HFONT font){ //Tao 1 control con, toa do theo 96 DPI
  HWND control; //Control vua tao

  control = CreateWindowEx(extended_style, class_name, text, WS_CHILD | WS_VISIBLE | style, scale(x), scale(y), scale(width), scale(height), main_window, (HMENU)(INT_PTR)identifier, application_instance, NULL); //Tao control
  if (control==NULL){ //Tao loi
    control_creation_failed = true; //Ghi nhan de WM_CREATE bao loi
    return NULL; //Tra NULL
  } //Het kiem tra tao
  SendMessage(control, WM_SETFONT, (WPARAM)font, FALSE); //Dat font, mac dinh la font he thong cu
  return control; //Tra control
} //Het ham create_control

static HWND create_label(const char *text, int x, int y, int width){ //Tao nhan chu tinh 1 dong
  return create_control(0, "STATIC", text, SS_LEFT | SS_NOPREFIX, x, y, width, 18, 0, font_normal); //Nhan khong can ID
} //Het ham create_label

static HWND create_value(int x, int y, int width){ //Tao o hien gia tri, chu dam
  return create_control(0, "STATIC", "-", SS_LEFT | SS_NOPREFIX | SS_ENDELLIPSIS, x, y, width, 18, 0, font_bold); //Chua co gia tri thi hien "-"
} //Het ham create_value

static HWND create_button(const char *text, int x, int y, int width, int height, int identifier){ //Tao nut bam
  return create_control(0, "BUTTON", text, BS_PUSHBUTTON | WS_TABSTOP, x, y, width, height, identifier, font_normal); //Nut thuong
} //Het ham create_button

static HWND create_group(const char *text, int x, int y, int width, int height){ //Tao khung nhom
  return create_control(0, "BUTTON", text, BS_GROUPBOX, x, y, width, height, 0, font_normal); //Groupbox la 1 kieu BUTTON
} //Het ham create_group

static HWND create_number_edit(int x, int y, int identifier){ //Tao o nhap chi nhan chu so
  HWND edit = create_control(WS_EX_CLIENTEDGE, "EDIT", "", ES_NUMBER | ES_AUTOHSCROLL | WS_TABSTOP, x, y, 70, 23, identifier, font_normal); //ES_NUMBER chan ky tu khong phai so

  if (edit!=NULL){ //Tao thanh cong
    SendMessage(edit, EM_LIMITTEXT, INPUT_MAXIMUM_DIGITS, 0); //Gioi han so chu so
  } //Het kiem tra tao
  return edit; //Tra o nhap
} //Het ham create_number_edit

static HWND create_combo(int x, int y, int width, int identifier){ //Tao ComboBox chi chon, khong go
  return create_control(0, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, x, y, width, 240, identifier, font_normal); //Chieu cao gom ca danh sach tha xuong
} //Het ham create_combo

static bool add_list_column(HWND list, int index, const char *title, int width, int format){ //Them 1 cot cho ListView
  LVCOLUMN column; //Mo ta cot

  memset(&column, 0, sizeof(column)); //Xoa cau truc
  column.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM | LVCF_FMT; //Cac truong co nghia
  column.fmt = format; //Can trai hoac phai
  column.cx = scale(width); //Chieu rong theo DPI
  column.pszText = (char *)title; //Win32 khai bao khong const nhung khong sua chuoi
  column.iSubItem = index; //Chi so cot
  return ListView_InsertColumn(list, index, &column)!=-1; //-1 la loi
} //Het ham add_list_column

static bool create_fonts(void){ //Tao font giao dien theo font he thong
  NONCLIENTMETRICS metrics; //Font he thong
  LOGFONT bold_font; //Ban dam cua font chung

  memset(&metrics, 0, sizeof(metrics)); //Xoa cau truc
  metrics.cbSize = sizeof(metrics); //Windows bat buoc dien kich thuoc
  if (SystemParametersInfo(SPI_GETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0)==FALSE){ //Lay font hop thoai cua Windows
    return false; //That bai
  } //Het kiem tra SystemParametersInfo
  font_normal = CreateFontIndirect(&metrics.lfMessageFont); //Font chung giong hop thoai Windows
  bold_font = metrics.lfMessageFont; //Chep thong so
  bold_font.lfWeight = FW_BOLD; //Doi sang dam
  font_bold = CreateFontIndirect(&bold_font); //Font dam
  font_log = CreateFont(-MulDiv(9, screen_dpi, 72), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, "Consolas"); //Font 9 pt rong co dinh cho log
  return (font_normal!=NULL) && (font_bold!=NULL) && (font_log!=NULL); //Ca 3 font phai tao duoc
} //Het ham create_fonts

static void delete_fonts(void){ //Xoa font khi dong ung dung
  if (font_normal!=NULL){ //Da tao
    DeleteObject(font_normal); //Xoa font
    font_normal = NULL; //Danh dau da xoa
  } //Het xoa font chung
  if (font_bold!=NULL){ //Da tao
    DeleteObject(font_bold); //Xoa font
    font_bold = NULL; //Danh dau da xoa
  } //Het xoa font dam
  if (font_log!=NULL){ //Da tao
    DeleteObject(font_log); //Xoa font
    font_log = NULL; //Danh dau da xoa
  } //Het xoa font log
} //Het ham delete_fonts

static void create_connection_controls(void){ //Hang tren cung: cong COM, Connect, mo phong
  create_label("COM port:", MARGIN, 13, 62); //Nhan
  combo_port = create_combo(72, 9, 110, CONTROL_COMBO_PORT); //Danh sach cong
  button_refresh_ports = create_button("Refresh", 188, 8, 72, 26, CONTROL_BUTTON_REFRESH_PORTS); //Doc lai cong
  button_connect = create_button("Connect", 266, 8, 100, 26, CONTROL_BUTTON_CONNECT); //Ket noi
  check_auto_reconnect = create_control(0, "BUTTON", "Auto reconnect", BS_AUTOCHECKBOX | WS_TABSTOP, 376, 10, 120, 22, CONTROL_CHECK_AUTO_RECONNECT, font_normal); //Checkbox tu ket noi lai
  SendMessage(check_auto_reconnect, BM_SETCHECK, BST_CHECKED, 0); //Mac dinh bat
  check_simulation = create_control(0, "BUTTON", "Simulation mode", BS_AUTOCHECKBOX | WS_TABSTOP, RIGHT_COLUMN_LEFT + 90, 10, 140, 22, CONTROL_CHECK_SIMULATION, font_normal); //Checkbox mo phong
  check_simulate_mesh = create_control(0, "BUTTON", "Simulate mesh server", BS_AUTOCHECKBOX | WS_TABSTOP, RIGHT_COLUMN_LEFT + 240, 10, 170, 22, CONTROL_CHECK_SIMULATE_MESH, font_normal); //Checkbox mo phong them mesh_server
} //Het ham create_connection_controls

static void create_measurement_controls(void){ //Khung Latest measurement dang bang va khung Board configuration
  static const char *const HEADERS[SENSOR_COLUMN_COUNT] = {"Sensor", "Temperature", "Humidity", "Received", "Status"}; //Tieu de cot
  static const int COLUMN_LEFT[SENSOR_COLUMN_COUNT] = {20, 140, 210, 268, 332}; //Vi tri ngang tung cot
  static const int COLUMN_WIDTH[SENSOR_COLUMN_COUNT] = {118, 68, 56, 62, 70}; //Chieu rong tung cot
  int row; //Chi so dong
  int column; //Chi so cot

  create_group("Latest measurement", MARGIN, MEASUREMENT_GROUP_TOP, LEFT_COLUMN_WIDTH, MEASUREMENT_GROUP_HEIGHT); //Khung gia tri moi nhat, 1 dong moi cam bien
  for (column = 0; column<SENSOR_COLUMN_COUNT; column++){ //Dong tieu de
    create_label(HEADERS[column], COLUMN_LEFT[column], SENSOR_HEADER_TOP, COLUMN_WIDTH[column]); //Nhan cot
  } //Het vong lap tieu de
  for (row = 0; row<SENSOR_ROW_COUNT; row++){ //Tao san 4 dong trong, gan ten khi nhan du lieu
    for (column = 0; column<SENSOR_COLUMN_COUNT; column++){ //Moi o trong dong
      sensor_rows[row].cells[column] = create_value(COLUMN_LEFT[column], SENSOR_FIRST_ROW_TOP + row*SENSOR_ROW_HEIGHT, COLUMN_WIDTH[column]); //O chu dam
      SetWindowText(sensor_rows[row].cells[column], ""); //Dong chua dung thi de trong
    } //Het vong lap o
  } //Het vong lap dong
  create_group("Board configuration", MARGIN, BOARD_GROUP_TOP, LEFT_COLUMN_WIDTH, BOARD_GROUP_HEIGHT); //Khung cau hinh hien tai
  create_label("Period:", 20, BOARD_GROUP_TOP + 20, 100); //Nhan chu ky doc
  value_period = create_value(124, BOARD_GROUP_TOP + 20, 276); //Gia tri chu ky doc
  create_label("Advertising:", 20, BOARD_GROUP_TOP + 40, 100); //Nhan chu ky quang ba
  value_advertising = create_value(124, BOARD_GROUP_TOP + 40, 276); //Gia tri chu ky quang ba
  create_label("Filter window:", 20, BOARD_GROUP_TOP + 60, 100); //Nhan so mau loc
  value_filter = create_value(124, BOARD_GROUP_TOP + 60, 276); //Gia tri so mau loc
  create_label("Sensor mode:", 20, BOARD_GROUP_TOP + 80, 100); //Nhan cam bien dang doc
  value_sensor_mode = create_value(124, BOARD_GROUP_TOP + 80, 276); //Gia tri SENSOR
  create_label("Display mode:", 20, BOARD_GROUP_TOP + 100, 100); //Nhan noi dung LCD
  value_display_mode = create_value(124, BOARD_GROUP_TOP + 100, 276); //Gia tri DISPLAY
  create_label("BLE:", 20, BOARD_GROUP_TOP + 120, 100); //Nhan kieu goi BLE
  value_advertising_mode = create_value(124, BOARD_GROUP_TOP + 120, 276); //Gia tri BLE, firmware cu hien "-"
} //Het ham create_measurement_controls

static void create_configuration_controls(void){ //Khung Configure board
  char range_text[VALUE_TEXT_LENGTH]; //Chuoi ghi chu pham vi

  create_group("Configure board", MARGIN, CONFIGURE_GROUP_TOP, LEFT_COLUMN_WIDTH, CONFIGURE_GROUP_HEIGHT); //Khung cau hinh
  create_label("Period (ms):", 20, CONFIGURE_GROUP_TOP + 25, 108); //Nhan
  edit_period = create_number_edit(130, CONFIGURE_GROUP_TOP + 22, CONTROL_EDIT_PERIOD); //O nhap
  button_set_period = create_button("Set", 206, CONFIGURE_GROUP_TOP + 21, 48, 25, CONTROL_BUTTON_SET_PERIOD); //Nut gui
  snprintf(range_text, sizeof(range_text), "%u - %u", PROTOCOL_PERIOD_MINIMUM_MILLISECONDS, PROTOCOL_PERIOD_MAXIMUM_MILLISECONDS); //Lay pham vi tu protocol.h de khong lech
  create_label(range_text, 262, CONFIGURE_GROUP_TOP + 25, 130); //Ghi chu pham vi
  create_label("Advertising (ms):", 20, CONFIGURE_GROUP_TOP + 55, 108); //Nhan
  edit_advertising = create_number_edit(130, CONFIGURE_GROUP_TOP + 52, CONTROL_EDIT_ADVERTISING); //O nhap
  button_set_advertising = create_button("Set", 206, CONFIGURE_GROUP_TOP + 51, 48, 25, CONTROL_BUTTON_SET_ADVERTISING); //Nut gui
  snprintf(range_text, sizeof(range_text), "%u - %u", PROTOCOL_ADVERTISING_MINIMUM_MILLISECONDS, PROTOCOL_ADVERTISING_MAXIMUM_MILLISECONDS); //Pham vi quang ba
  create_label(range_text, 262, CONFIGURE_GROUP_TOP + 55, 130); //Ghi chu pham vi
  create_label("Filter window:", 20, CONFIGURE_GROUP_TOP + 85, 108); //Nhan
  edit_filter = create_number_edit(130, CONFIGURE_GROUP_TOP + 82, CONTROL_EDIT_FILTER); //O nhap
  button_set_filter = create_button("Set", 206, CONFIGURE_GROUP_TOP + 81, 48, 25, CONTROL_BUTTON_SET_FILTER); //Nut gui
  snprintf(range_text, sizeof(range_text), "%u - %u (1 = off)", PROTOCOL_FILTER_MINIMUM, PROTOCOL_FILTER_MAXIMUM); //Pham vi so mau loc
  create_label(range_text, 262, CONFIGURE_GROUP_TOP + 85, 130); //Ghi chu pham vi
  create_label("Sensors:", 20, CONFIGURE_GROUP_TOP + 115, 108); //Nhan
  combo_sensor_mode = create_combo(130, CONFIGURE_GROUP_TOP + 112, 120, CONTROL_COMBO_SENSOR_MODE); //Chon cam bien, chua chon cho den khi nhan CONFIG
  SendMessage(combo_sensor_mode, CB_ADDSTRING, 0, (LPARAM)"All"); //Vi tri 0 la PROTOCOL_SENSOR_MODE_ALL
  SendMessage(combo_sensor_mode, CB_ADDSTRING, 0, (LPARAM)"DHT22"); //Vi tri 1 la PROTOCOL_SENSOR_MODE_DHT22
  SendMessage(combo_sensor_mode, CB_ADDSTRING, 0, (LPARAM)"AHT20"); //Vi tri 2 la PROTOCOL_SENSOR_MODE_AHT20
  button_set_sensor_mode = create_button("Set", 256, CONFIGURE_GROUP_TOP + 111, 48, 25, CONTROL_BUTTON_SET_SENSOR_MODE); //Nut gui SET SENSOR
  create_label("LCD display:", 20, CONFIGURE_GROUP_TOP + 145, 108); //Nhan
  combo_display_mode = create_combo(130, CONFIGURE_GROUP_TOP + 142, 120, CONTROL_COMBO_DISPLAY_MODE); //Chon noi dung LCD
  SendMessage(combo_display_mode, CB_ADDSTRING, 0, (LPARAM)"All"); //Vi tri 0 la PROTOCOL_DISPLAY_MODE_ALL
  SendMessage(combo_display_mode, CB_ADDSTRING, 0, (LPARAM)"Temperature"); //Vi tri 1 la PROTOCOL_DISPLAY_MODE_TEMPERATURE
  SendMessage(combo_display_mode, CB_ADDSTRING, 0, (LPARAM)"Humidity"); //Vi tri 2 la PROTOCOL_DISPLAY_MODE_HUMIDITY
  button_set_display_mode = create_button("Set", 256, CONFIGURE_GROUP_TOP + 141, 48, 25, CONTROL_BUTTON_SET_DISPLAY_MODE); //Nut gui SET DISPLAY
  create_label("BLE mode:", 20, CONFIGURE_GROUP_TOP + 175, 108); //Nhan
  combo_advertising_mode = create_combo(130, CONFIGURE_GROUP_TOP + 172, 120, CONTROL_COMBO_ADVERTISING_MODE); //Chon kieu goi BLE
  SendMessage(combo_advertising_mode, CB_ADDSTRING, 0, (LPARAM)"PLAIN"); //Vi tri 0 la PROTOCOL_ADVERTISING_MODE_PLAIN
  SendMessage(combo_advertising_mode, CB_ADDSTRING, 0, (LPARAM)"SECURE"); //Vi tri 1 la PROTOCOL_ADVERTISING_MODE_SECURE
  button_set_advertising_mode = create_button("Apply", 256, CONFIGURE_GROUP_TOP + 171, 60, 25, CONTROL_BUTTON_SET_ADVERTISING_MODE); //Nut gui SET BLE
  button_get_configuration = create_button("Get config", 20, CONFIGURE_GROUP_TOP + 202, 88, 26, CONTROL_BUTTON_GET_CONFIGURATION); //Nut hoi cau hinh
  button_reset_configuration = create_button("Reset config", 114, CONFIGURE_GROUP_TOP + 202, 88, 26, CONTROL_BUTTON_RESET_CONFIGURATION); //Nut tra cau hinh board ve mac dinh
  button_test_forged = create_button("Test forged", 208, CONFIGURE_GROUP_TOP + 202, 88, 26, CONTROL_BUTTON_TEST_FORGED); //Nut gui TEST FORGED, chi bat khi BLE=SECURE
  button_test_replay = create_button("Test replay", 302, CONFIGURE_GROUP_TOP + 202, 88, 26, CONTROL_BUTTON_TEST_REPLAY); //Nut gui TEST REPLAY, chi bat khi BLE=SECURE
  group_log = create_group("Raw log", MARGIN, LOG_GROUP_TOP, LEFT_COLUMN_WIDTH, 200); //Khung log, kich thuoc that dat trong WM_SIZE
  edit_log = create_control(WS_EX_CLIENTEDGE, "EDIT", "", ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL, MARGIN + 8, LOG_GROUP_TOP + 20, LEFT_COLUMN_WIDTH - 16, 170, CONTROL_EDIT_LOG, font_log); //Khong co ES_AUTOHSCROLL va WS_HSCROLL nen dong dai tu xuong dong, khong co thanh cuon ngang
  if (edit_log!=NULL){ //Tao thanh cong
    SendMessage(edit_log, EM_SETLIMITTEXT, LOG_TEXT_LIMIT, 0); //Tang gioi han ky tu
  } //Het kiem tra tao
} //Het ham create_configuration_controls

static void create_cloud_controls(void){ //Khung Cloud duoi khung thong ke, vi tri that dat trong layout_controls
  int text_left = RIGHT_COLUMN_LEFT + 12; //Bien trai cac dong chu

  group_cloud = create_group("Cloud (Supabase)", RIGHT_COLUMN_LEFT, CLOUD_GROUP_TOP, 400, CLOUD_GROUP_HEIGHT); //Khung
  value_cloud_status = create_value(text_left, CLOUD_GROUP_TOP + 18, 300); //Trang thai
  value_cloud_account = create_value(text_left, CLOUD_GROUP_TOP + 18 + STATISTICS_ROW_HEIGHT, 300); //Email va DeviceId
  value_cloud_counts = create_value(text_left, CLOUD_GROUP_TOP + 18 + STATISTICS_ROW_HEIGHT*2, 300); //So ban ghi theo trang thai
  value_cloud_last_sync = create_value(text_left, CLOUD_GROUP_TOP + 18 + STATISTICS_ROW_HEIGHT*3, 300); //Lan dong bo cuoi
  button_cloud_settings = create_button("Cloud settings", RIGHT_COLUMN_LEFT + 120, CLOUD_GROUP_TOP + 20, CLOUD_BUTTON_WIDTH, CLOUD_BUTTON_HEIGHT, CONTROL_BUTTON_CLOUD_SETTINGS); //Mo hop thoai cau hinh
  button_cloud_sync = create_button("Sync now", RIGHT_COLUMN_LEFT + 260, CLOUD_GROUP_TOP + 20, CLOUD_BUTTON_WIDTH, CLOUD_BUTTON_HEIGHT, CONTROL_BUTTON_CLOUD_SYNC); //Gui ngay
  button_cloud_verify = create_button("Verify cloud", RIGHT_COLUMN_LEFT + 120, CLOUD_GROUP_TOP + 54, CLOUD_BUTTON_WIDTH, CLOUD_BUTTON_HEIGHT, CONTROL_BUTTON_CLOUD_VERIFY); //So sanh SQLite va cloud
  button_cloud_download = create_button("Download from cloud", RIGHT_COLUMN_LEFT + 260, CLOUD_GROUP_TOP + 54, CLOUD_BUTTON_WIDTH, CLOUD_BUTTON_HEIGHT, CONTROL_BUTTON_CLOUD_DOWNLOAD); //Tai 100 ban ghi theo bo loc
} //Het ham create_cloud_controls

static void create_mesh_controls(void){ //Khung Mesh network duoi khung Cloud, vi tri that dat trong layout_controls
  int line; //Chi so dong chu

  group_mesh = create_group("Mesh network", RIGHT_COLUMN_LEFT, MESH_GROUP_TOP, 400, MESH_GROUP_HEIGHT); //Khung
  for (line = 0; line<MESH_LINE_COUNT; line++){ //4 dong chu
    value_mesh_lines[line] = create_value(RIGHT_COLUMN_LEFT + 12, MESH_GROUP_TOP + 18 + STATISTICS_ROW_HEIGHT*line, 300); //Dong chu dam
    SetWindowText(value_mesh_lines[line], ""); //Chua co du lieu
  } //Het vong lap dong
  SetWindowText(value_mesh_lines[0], "No mesh data"); //Chua nhan dong MESH nao
  button_export_mesh = create_button("Export mesh CSV", RIGHT_COLUMN_LEFT + 260, MESH_GROUP_TOP + 20, CLOUD_BUTTON_WIDTH, CLOUD_BUTTON_HEIGHT, CONTROL_BUTTON_EXPORT_MESH); //Xuat bang mesh_statistics theo Range
} //Het ham create_mesh_controls

static void create_history_controls(void){ //Cot phai: bo loc, thong ke, do thi, bang lich su
  char temperature_title[VALUE_TEXT_LENGTH]; //Tieu de cot nhiet do
  int index; //Chi so lua chon

  create_label("Range:", RIGHT_COLUMN_LEFT, 46, 44); //Nhan khoang thoi gian
  combo_range = create_combo(RIGHT_COLUMN_LEFT + 46, 42, 128, CONTROL_COMBO_RANGE); //Chon khoang
  for (index = 0; index<RANGE_OPTION_COUNT; index++){ //Them tung lua chon
    SendMessage(combo_range, CB_ADDSTRING, 0, (LPARAM)RANGE_OPTIONS[index].label); //Them chu hien thi
  } //Het vong lap lua chon
  SendMessage(combo_range, CB_SETCURSEL, RANGE_DEFAULT_INDEX, 0); //Mac dinh 1 gio
  create_label("Sensor:", RIGHT_COLUMN_LEFT + 184, 46, 48); //Nhan cam bien
  combo_sensor = create_combo(RIGHT_COLUMN_LEFT + 234, 42, 150, CONTROL_COMBO_SENSOR); //Chon cam bien, noi dung nap tu DB, du rong cho "SIMULATION DHT22"
  create_button("Refresh", RIGHT_COLUMN_LEFT + 392, 41, 72, 26, CONTROL_BUTTON_REFRESH_HISTORY); //Truy van lai
  create_button("Export CSV", RIGHT_COLUMN_LEFT + 470, 41, 90, 26, CONTROL_BUTTON_EXPORT); //Xuat CSV
  radio_live = create_control(0, "BUTTON", "Live", BS_AUTORADIOBUTTON | WS_GROUP | WS_TABSTOP, RIGHT_COLUMN_LEFT + 576, 44, 54, 22, CONTROL_RADIO_LIVE, font_normal); //WS_GROUP bat dau nhom radio
  radio_history = create_control(0, "BUTTON", "History", BS_AUTORADIOBUTTON, RIGHT_COLUMN_LEFT + 632, 44, 72, 22, CONTROL_RADIO_HISTORY, font_normal); //Cung nhom voi Live
  SendMessage(radio_live, BM_SETCHECK, BST_CHECKED, 0); //Mac dinh Live
  group_statistics = create_group("Statistics (selected range and sensor)", RIGHT_COLUMN_LEFT, STATISTICS_TOP, 400, STATISTICS_HEIGHT); //Khung thong ke, chieu rong dat trong WM_SIZE
  value_statistics_samples = create_value(RIGHT_COLUMN_LEFT + 12, STATISTICS_TOP + 18, 380); //Dong so mau, so dong bi loai, so ban ghi trung
  value_statistics_temperature = create_value(RIGHT_COLUMN_LEFT + 12, STATISTICS_TOP + 18 + STATISTICS_ROW_HEIGHT, 380); //Dong nhiet do
  value_statistics_humidity = create_value(RIGHT_COLUMN_LEFT + 12, STATISTICS_TOP + 18 + STATISTICS_ROW_HEIGHT*2, 380); //Dong do am
  value_statistics_session = create_value(RIGHT_COLUMN_LEFT + 12, STATISTICS_TOP + 18 + STATISTICS_ROW_HEIGHT*3, 380); //Dong mat dong va sai checksum
  group_comparison = create_group("Sensor comparison (" COMPARISON_FIRST_SENSOR " - " COMPARISON_SECOND_SENSOR ")", RIGHT_COLUMN_LEFT + 410, STATISTICS_TOP, 400, STATISTICS_HEIGHT); //Khung so sanh canh khung thong ke
  value_comparison_pairs = create_value(RIGHT_COLUMN_LEFT + 422, STATISTICS_TOP + 18, 380); //Dong so cap
  value_comparison_temperature = create_value(RIGHT_COLUMN_LEFT + 422, STATISTICS_TOP + 18 + STATISTICS_ROW_HEIGHT, 380); //Dong chenh lech nhiet do
  value_comparison_humidity = create_value(RIGHT_COLUMN_LEFT + 422, STATISTICS_TOP + 18 + STATISTICS_ROW_HEIGHT*2, 380); //Dong chenh lech do am
  create_cloud_controls(); //Khung Cloud
  create_mesh_controls(); //Khung Mesh network
  chart_window = create_control(0, CHART_CLASS_NAME, "", 0, RIGHT_COLUMN_LEFT, CHART_TOP, 400, 300, CONTROL_CHART, font_normal); //Control do thi tu ve
  radio_table_measurements = create_control(0, "BUTTON", "Measurements", BS_AUTORADIOBUTTON | WS_GROUP | WS_TABSTOP, RIGHT_COLUMN_LEFT, CHART_TOP + 304, 110, 22, CONTROL_RADIO_TABLE_MEASUREMENTS, font_normal); //Nhom radio thu 2: bang ban ghi do
  radio_table_rejected = create_control(0, "BUTTON", "Rejected lines (latest 100)", BS_AUTORADIOBUTTON, RIGHT_COLUMN_LEFT + 116, CHART_TOP + 304, 200, 22, CONTROL_RADIO_TABLE_REJECTED, font_normal); //Bang dong bi loai
  SendMessage(radio_table_measurements, BM_SETCHECK, BST_CHECKED, 0); //Mac dinh bang ban ghi do
  list_history = create_control(WS_EX_CLIENTEDGE, WC_LISTVIEW, "", LVS_REPORT | LVS_SHOWSELALWAYS | LVS_SINGLESEL | WS_TABSTOP | WS_GROUP, RIGHT_COLUMN_LEFT, CHART_TOP + 330, 400, 200, CONTROL_LIST_HISTORY, font_normal); //Bang lich su, WS_GROUP ket thuc nhom radio
  if (list_history!=NULL){ //Tao thanh cong
    ListView_SetExtendedListViewStyle(list_history, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER); //Chon ca dong, ke luoi, khong nhap nhay
    snprintf(temperature_title, sizeof(temperature_title), "Temperature (%s)", chart_celsius_unit()); //Tieu de cot kem don vi do C
    if ((add_list_column(list_history, 0, "Time", 160, LVCFMT_LEFT)==false) || (add_list_column(list_history, 1, "Sensor", 140, LVCFMT_LEFT)==false) || (add_list_column(list_history, 2, temperature_title, 120, LVCFMT_RIGHT)==false) || (add_list_column(list_history, 3, "Humidity (%)", 110, LVCFMT_RIGHT)==false)){ //Them 4 cot
      control_creation_failed = true; //Bao loi
    } //Het kiem tra them cot
  } //Het kiem tra tao ListView
  list_rejected = create_control(WS_EX_CLIENTEDGE, WC_LISTVIEW, "", LVS_REPORT | LVS_SHOWSELALWAYS | LVS_SINGLESEL | WS_TABSTOP, RIGHT_COLUMN_LEFT, CHART_TOP + 330, 400, 200, CONTROL_LIST_REJECTED, font_normal); //Bang dong bi loai, an cho den khi chon
  if (list_rejected!=NULL){ //Tao thanh cong
    ShowWindow(list_rejected, SW_HIDE); //Mac dinh hien bang ban ghi do
    ListView_SetExtendedListViewStyle(list_rejected, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER); //Chon ca dong, ke luoi, khong nhap nhay
    if ((add_list_column(list_rejected, 0, "Time", 160, LVCFMT_LEFT)==false) || (add_list_column(list_rejected, 1, "Raw line", 280, LVCFMT_LEFT)==false) || (add_list_column(list_rejected, 2, "Reason", 300, LVCFMT_LEFT)==false)){ //Them 3 cot
      control_creation_failed = true; //Bao loi
    } //Het kiem tra them cot
  } //Het kiem tra tao ListView
} //Het ham create_history_controls

static bool create_controls(void){ //Tao toan bo control
  int status_parts[STATUS_PART_COUNT]; //Bien phai cua cac o trang thai

  control_creation_failed = false; //Xoa co loi
  create_connection_controls(); //Hang ket noi
  create_measurement_controls(); //Khung gia tri
  create_configuration_controls(); //Khung cau hinh va log
  create_history_controls(); //Cot phai
  status_bar = CreateWindowEx(0, STATUSCLASSNAME, NULL, WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP, 0, 0, 0, 0, main_window, (HMENU)(INT_PTR)CONTROL_STATUS_BAR, application_instance, NULL); //Thanh trang thai tu dat vi tri o day cua so
  if (status_bar==NULL){ //Tao loi
    control_creation_failed = true; //Bao loi
  } else { //Tao thanh cong
    status_parts[STATUS_PART_CONNECTION] = scale(280); //O ket noi
    status_parts[STATUS_PART_RECORDS] = scale(400); //O so ban ghi
    status_parts[STATUS_PART_BOARD] = scale(640); //O STATUS, ERROR cua board
    status_parts[STATUS_PART_MESSAGE] = -1; //O thong bao keo den het
    SendMessage(status_bar, SB_SETPARTS, STATUS_PART_COUNT, (LPARAM)status_parts); //Chia o ngay khi tao, WM_SIZE den sau WM_CREATE nen chu ghi luc khoi dong khong bi mat
  } //Het kiem tra status bar
  return control_creation_failed==false; //true neu tat ca tao duoc
} //Het ham create_controls

static void layout_cloud_controls(int right_left, int right_width){ //Khung Cloud: chu ben trai, 2 cot nut ben phai
  int text_width; //Chieu rong vung chu
  int second_column; //Bien trai cot nut thu 2
  int first_column; //Bien trai cot nut thu 1
  int row; //Chi so dong chu
  HWND rows[4]; //4 dong chu

  rows[0] = value_cloud_status; //Trang thai
  rows[1] = value_cloud_account; //Tai khoan
  rows[2] = value_cloud_counts; //So ban ghi
  rows[3] = value_cloud_last_sync; //Lan dong bo cuoi
  second_column = right_left + right_width - scale(12 + CLOUD_BUTTON_WIDTH); //Cot nut ben phai
  first_column = second_column - scale(CLOUD_BUTTON_GAP + CLOUD_BUTTON_WIDTH); //Cot nut ben trai
  text_width = first_column - right_left - scale(24); //Chu khong de len nut
  MoveWindow(group_cloud, right_left, scale(CLOUD_GROUP_TOP), right_width, scale(CLOUD_GROUP_HEIGHT), TRUE); //Khung
  for (row = 0; row<4; row++){ //Moi dong chu
    MoveWindow(rows[row], right_left + scale(12), scale(CLOUD_GROUP_TOP + 18 + STATISTICS_ROW_HEIGHT*row), text_width, scale(STATISTICS_ROW_HEIGHT), TRUE); //Dong chu
  } //Het vong lap dong
  MoveWindow(button_cloud_settings, first_column, scale(CLOUD_GROUP_TOP + 20), scale(CLOUD_BUTTON_WIDTH), scale(CLOUD_BUTTON_HEIGHT), TRUE); //Hang nut tren
  MoveWindow(button_cloud_sync, second_column, scale(CLOUD_GROUP_TOP + 20), scale(CLOUD_BUTTON_WIDTH), scale(CLOUD_BUTTON_HEIGHT), TRUE); //Hang nut tren
  MoveWindow(button_cloud_verify, first_column, scale(CLOUD_GROUP_TOP + 54), scale(CLOUD_BUTTON_WIDTH), scale(CLOUD_BUTTON_HEIGHT), TRUE); //Hang nut duoi
  MoveWindow(button_cloud_download, second_column, scale(CLOUD_GROUP_TOP + 54), scale(CLOUD_BUTTON_WIDTH), scale(CLOUD_BUTTON_HEIGHT), TRUE); //Hang nut duoi
} //Het ham layout_cloud_controls

static void layout_mesh_controls(int right_left, int right_width){ //Khung Mesh network: chu ben trai, nut Export mesh CSV ben phai
  int button_left = right_left + right_width - scale(12 + CLOUD_BUTTON_WIDTH); //Nut sat bien phai giong cot nut khung Cloud
  int text_width = button_left - right_left - scale(24); //Chu khong de len nut
  int line; //Chi so dong chu

  MoveWindow(group_mesh, right_left, scale(MESH_GROUP_TOP), right_width, scale(MESH_GROUP_HEIGHT), TRUE); //Khung
  for (line = 0; line<MESH_LINE_COUNT; line++){ //Moi dong chu
    MoveWindow(value_mesh_lines[line], right_left + scale(12), scale(MESH_GROUP_TOP + 18 + STATISTICS_ROW_HEIGHT*line), text_width, scale(STATISTICS_ROW_HEIGHT), TRUE); //Dong chu
  } //Het vong lap dong
  MoveWindow(button_export_mesh, button_left, scale(MESH_GROUP_TOP + 20), scale(CLOUD_BUTTON_WIDTH), scale(CLOUD_BUTTON_HEIGHT), TRUE); //Nut xuat CSV
} //Het ham layout_mesh_controls

static void layout_controls(int client_width, int client_height){ //Bo tri lai cac control phu thuoc kich thuoc cua so
  RECT status_rectangle; //Vi tri thanh trang thai
  int status_height; //Chieu cao thanh trang thai
  int bottom; //Day vung noi dung
  int right_left = scale(RIGHT_COLUMN_LEFT); //Bien trai cot phai
  int right_width; //Chieu rong cot phai
  int chart_top = scale(CHART_TOP); //Dinh do thi
  int chart_height; //Chieu cao do thi
  int list_top; //Dinh bang lich su
  int statistics_width; //Chieu rong khung thong ke, bang khung so sanh
  int comparison_left; //Bien trai khung so sanh

  SendMessage(status_bar, WM_SIZE, 0, 0); //Status bar tu dat lai vi tri, cac o da chia luc tao
  GetWindowRect(status_bar, &status_rectangle); //Lay chieu cao
  status_height = status_rectangle.bottom - status_rectangle.top; //Chieu cao thanh trang thai
  bottom = client_height - status_height - scale(MARGIN); //Day vung noi dung
  MoveWindow(group_log, scale(MARGIN), scale(LOG_GROUP_TOP), scale(LEFT_COLUMN_WIDTH), bottom - scale(LOG_GROUP_TOP), TRUE); //Khung log keo den day
  MoveWindow(edit_log, scale(MARGIN + 8), scale(LOG_GROUP_TOP + 20), scale(LEFT_COLUMN_WIDTH - 16), bottom - scale(LOG_GROUP_TOP + 28), TRUE); //O log nam trong khung
  right_width = client_width - right_left - scale(MARGIN); //Cot phai keo den bien phai
  statistics_width = (right_width - scale(STATISTICS_GAP))/2; //Chia doi cot phai
  comparison_left = right_left + statistics_width + scale(STATISTICS_GAP); //Khung so sanh ben phai khung thong ke
  MoveWindow(group_statistics, right_left, scale(STATISTICS_TOP), statistics_width, scale(STATISTICS_HEIGHT), TRUE); //Khung thong ke
  MoveWindow(value_statistics_samples, right_left + scale(12), scale(STATISTICS_TOP + 18), statistics_width - scale(24), scale(STATISTICS_ROW_HEIGHT), TRUE); //Dong so mau
  MoveWindow(value_statistics_temperature, right_left + scale(12), scale(STATISTICS_TOP + 18 + STATISTICS_ROW_HEIGHT), statistics_width - scale(24), scale(STATISTICS_ROW_HEIGHT), TRUE); //Dong nhiet do
  MoveWindow(value_statistics_humidity, right_left + scale(12), scale(STATISTICS_TOP + 18 + STATISTICS_ROW_HEIGHT*2), statistics_width - scale(24), scale(STATISTICS_ROW_HEIGHT), TRUE); //Dong do am
  MoveWindow(value_statistics_session, right_left + scale(12), scale(STATISTICS_TOP + 18 + STATISTICS_ROW_HEIGHT*3), statistics_width - scale(24), scale(STATISTICS_ROW_HEIGHT), TRUE); //Dong mat dong va sai checksum
  MoveWindow(group_comparison, comparison_left, scale(STATISTICS_TOP), right_left + right_width - comparison_left, scale(STATISTICS_HEIGHT), TRUE); //Khung so sanh keo den bien phai
  MoveWindow(value_comparison_pairs, comparison_left + scale(12), scale(STATISTICS_TOP + 18), right_left + right_width - comparison_left - scale(24), scale(STATISTICS_ROW_HEIGHT), TRUE); //Dong so cap
  MoveWindow(value_comparison_temperature, comparison_left + scale(12), scale(STATISTICS_TOP + 18 + STATISTICS_ROW_HEIGHT), right_left + right_width - comparison_left - scale(24), scale(STATISTICS_ROW_HEIGHT), TRUE); //Dong chenh lech nhiet do
  MoveWindow(value_comparison_humidity, comparison_left + scale(12), scale(STATISTICS_TOP + 18 + STATISTICS_ROW_HEIGHT*2), right_left + right_width - comparison_left - scale(24), scale(STATISTICS_ROW_HEIGHT), TRUE); //Dong chenh lech do am
  layout_cloud_controls(right_left, right_width); //Khung Cloud keo theo chieu rong cot phai
  layout_mesh_controls(right_left, right_width); //Khung Mesh network keo theo chieu rong cot phai
  chart_height = (bottom - chart_top)*CHART_HEIGHT_PERCENT/100; //Do thi chiem phan tren
  MoveWindow(chart_window, right_left, chart_top, right_width, chart_height, TRUE); //Do thi
  list_top = chart_top + chart_height + scale(4); //Hang chon bang nam ngay duoi do thi
  MoveWindow(radio_table_measurements, right_left, list_top, scale(110), scale(22), TRUE); //Nut chon bang ban ghi do
  MoveWindow(radio_table_rejected, right_left + scale(116), list_top, scale(200), scale(22), TRUE); //Nut chon bang dong bi loai
  list_top += scale(TABLE_SELECTOR_HEIGHT); //Bang nam duoi hang chon
  MoveWindow(list_history, right_left, list_top, right_width, bottom - list_top, TRUE); //Bang lich su
  MoveWindow(list_rejected, right_left, list_top, right_width, bottom - list_top, TRUE); //Bang dong bi loai cung vi tri
} //Het ham layout_controls

static bool get_combo_text(HWND combo, char *buffer, size_t size){ //Lay chu cua muc dang chon trong ComboBox
  LRESULT index = SendMessage(combo, CB_GETCURSEL, 0, 0); //Muc dang chon
  LRESULT length; //Do dai chu

  buffer[0] = '\0'; //Mac dinh rong
  if (index==CB_ERR){ //Chua chon
    return false; //Khong co chu
  } //Het kiem tra chon
  length = SendMessage(combo, CB_GETLBTEXTLEN, (WPARAM)index, 0); //Do dai chu cua muc
  if ((length==CB_ERR) || ((size_t)length>=size)){ //Loi hoac khong vua bo dem
    return false; //Khong lay
  } //Het kiem tra do dai
  return SendMessage(combo, CB_GETLBTEXT, (WPARAM)index, (LPARAM)buffer)!=CB_ERR; //Chep chu
} //Het ham get_combo_text

static const char *selected_range_modifier(void){ //Bo dieu chinh thoi gian cua khoang dang chon
  LRESULT index = SendMessage(combo_range, CB_GETCURSEL, 0, 0); //Muc dang chon

  if ((index<0) || (index>=RANGE_OPTION_COUNT)){ //Chua chon
    return RANGE_OPTIONS[RANGE_DEFAULT_INDEX].modifier; //Dung mac dinh
  } //Het kiem tra chon
  return RANGE_OPTIONS[index].modifier; //NULL la tat ca
} //Het ham selected_range_modifier

static const char *selected_range_label(void){ //Chu cua khoang dang chon
  LRESULT index = SendMessage(combo_range, CB_GETCURSEL, 0, 0); //Muc dang chon

  if ((index<0) || (index>=RANGE_OPTION_COUNT)){ //Chua chon
    return RANGE_OPTIONS[RANGE_DEFAULT_INDEX].label; //Dung mac dinh
  } //Het kiem tra chon
  return RANGE_OPTIONS[index].label; //Chu hien thi
} //Het ham selected_range_label

static const char *selected_sensor(char *buffer, size_t size){ //Ten cam bien dang chon, NULL la tat ca
  LRESULT index = SendMessage(combo_sensor, CB_GETCURSEL, 0, 0); //Muc dang chon

  if (index<=0){ //Muc "All sensors" hoac chua chon
    return NULL; //Khong loc
  } //Het kiem tra muc dau
  if (get_combo_text(combo_sensor, buffer, size)==false){ //Khong lay duoc chu
    return NULL; //Khong loc
  } //Het kiem tra lay chu
  return buffer; //Ten cam bien
} //Het ham selected_sensor

static bool is_live_mode(void){ //Do thi dang o che do Live
  return SendMessage(radio_live, BM_GETCHECK, 0, 0)==BST_CHECKED; //Radio Live duoc chon
} //Het ham is_live_mode

static void refresh_sensor_list(void){ //Nap lai danh sach cam bien tu DB, giu lua chon cu
  char names[SENSOR_MAXIMUM_COUNT][DATABASE_SENSOR_NAME_LENGTH]; //Ten doc tu DB
  char previous[DATABASE_SENSOR_NAME_LENGTH]; //Ten dang chon truoc khi nap lai
  const char *previous_sensor = selected_sensor(previous, sizeof(previous)); //NULL neu dang chon tat ca
  LRESULT found; //Vi tri ten cu trong danh sach moi
  int count; //So ten
  int index; //Chi so ten

  SendMessage(combo_sensor, CB_RESETCONTENT, 0, 0); //Xoa danh sach
  SendMessage(combo_sensor, CB_ADDSTRING, 0, (LPARAM)ALL_SENSORS_TEXT); //Muc dau la tat ca
  count = database_query_sensors(names, SENSOR_MAXIMUM_COUNT); //Doc ten tu DB
  if ((count<0) && (database_is_open())){ //Truy van loi
    set_status_error(database_last_error()); //Bao loi
  } //Het kiem tra loi
  for (index = 0; index<count; index++){ //Them tung ten
    SendMessage(combo_sensor, CB_ADDSTRING, 0, (LPARAM)names[index]); //Them ten
  } //Het vong lap ten
  found = CB_ERR; //Mac dinh khong tim thay
  if (previous_sensor!=NULL){ //Truoc do chon 1 cam bien
    found = SendMessage(combo_sensor, CB_FINDSTRINGEXACT, (WPARAM)(-1), (LPARAM)previous_sensor); //Tim lai ten cu
  } //Het kiem tra ten cu
  if (found==CB_ERR){ //Khong co ten cu
    found = 0; //Chon tat ca
  } //Het kiem tra tim thay
  SendMessage(combo_sensor, CB_SETCURSEL, (WPARAM)found, 0); //Chon lai
} //Het ham refresh_sensor_list

static void ensure_sensor_listed(const char *name){ //Them ten cam bien moi vao ComboBox neu chua co
  if (SendMessage(combo_sensor, CB_FINDSTRINGEXACT, (WPARAM)(-1), (LPARAM)name)==CB_ERR){ //Chua co
    SendMessage(combo_sensor, CB_ADDSTRING, 0, (LPARAM)name); //Them vao cuoi
  } //Het kiem tra ton tai
} //Het ham ensure_sensor_listed

static const char *time_part(const char *timestamp){ //Phan 'HH:MM:SS' cua 'YYYY-MM-DD HH:MM:SS'
  if (strlen(timestamp)>=19){ //Dung dinh dang
    return timestamp + 11; //Bo phan ngay
  } //Het kiem tra dinh dang
  return timestamp; //Dang la thi tra nguyen van
} //Het ham time_part

static const char *sensor_state_text(const sensor_row_t *row){ //Chu cot Status cua 1 dong cam bien
  switch (row->state){ //Loi gan nhat uu tien hon "No data"
    case SENSOR_STATE_NOT_FOUND: //ERROR,<cam bien> NOT FOUND
      return "Not found"; //Chua cam hoac rut cam bien
    case SENSOR_STATE_READ_ERROR: //ERROR,<cam bien> READ FAILED hoac BUSY
      return "Read error"; //Doc loi
    case SENSOR_STATE_CRC_ERROR: //ERROR,<cam bien> CRC ERROR
      return "CRC error"; //Sai CRC
    default: //Khong co loi
      break; //Xet tiep du lieu
  } //Het switch trang thai
  if (row->stale){ //Qua 3 chu ky khong co DATA
    return "No data"; //Hien mau xam
  } //Het kiem tra du lieu cu
  return "OK"; //Dang nhan du lieu deu
} //Het ham sensor_state_text

static void update_sensor_row(sensor_row_t *row, bool force){ //Tinh lai "No data", ghi cot Status, ve lai mau chu khi co thay doi
  char current[VALUE_TEXT_LENGTH]; //Chu dang hien o cot Status
  const char *text; //Chu moi
  bool stale = (GetTickCount() - row->reference_tick)>SENSOR_STALE_PERIODS*current_period_milliseconds; //Qua 3 chu ky do, phep tru DWORD van dung khi GetTickCount quay vong
  int column; //Chi so cot

  if ((force==false) && (stale==row->stale)){ //Khong co gi thay doi
    return; //Khong ve lai de khong nhap nhay
  } //Het kiem tra thay doi
  row->stale = stale; //Luu trang thai moi
  text = sensor_state_text(row); //Chu cot Status
  GetWindowText(row->cells[SENSOR_COLUMN_STATUS], current, sizeof(current)); //Chu cu
  if (strcmp(current, text)!=0){ //Khac chu cu
    SetWindowText(row->cells[SENSOR_COLUMN_STATUS], text); //Cap nhat
  } //Het kiem tra chu
  for (column = 0; column<SENSOR_COLUMN_COUNT; column++){ //Ve lai ca dong de doi mau chu
    InvalidateRect(row->cells[column], NULL, TRUE); //WM_CTLCOLORSTATIC chon mau moi
  } //Het vong lap cot
} //Het ham update_sensor_row

static sensor_row_t *find_sensor_row(const char *name, bool create){ //Tim dong cua cam bien, create true thi them dong moi neu con cho
  sensor_row_t *free_row = NULL; //Dong trong dau tien
  int row; //Chi so dong
  int column; //Chi so cot

  for (row = 0; row<SENSOR_ROW_COUNT; row++){ //Duyet 4 dong
    if ((sensor_rows[row].used) && (strcmp(sensor_rows[row].name, name)==0)){ //Dung cam bien
      return &sensor_rows[row]; //Tra dong da co
    } //Het kiem tra ten
    if ((sensor_rows[row].used==false) && (free_row==NULL)){ //Dong trong dau tien
      free_row = &sensor_rows[row]; //Nho lai
    } //Het kiem tra dong trong
  } //Het vong lap dong
  if ((create==false) || (free_row==NULL)){ //Khong them hoac da du 4 cam bien
    return NULL; //Cam bien thu 5 khong hien, van luu DB
  } //Het kiem tra them
  free_row->used = true; //Gan dong cho cam bien
  snprintf(free_row->name, sizeof(free_row->name), "%s", name); //Chep ten
  free_row->state = SENSOR_STATE_OK; //Chua co loi
  free_row->reference_tick = GetTickCount(); //Cho 3 chu ky truoc khi bao "No data"
  free_row->stale = false; //Chua cu
  SetWindowText(free_row->cells[SENSOR_COLUMN_NAME], name); //Ten cam bien
  for (column = SENSOR_COLUMN_NAME + 1; column<SENSOR_COLUMN_COUNT; column++){ //Cac o con lai
    SetWindowText(free_row->cells[column], "-"); //Chua co gia tri
  } //Het vong lap cot
  return free_row; //Tra dong moi
} //Het ham find_sensor_row

static void clear_sensor_rows(void){ //Xoa khung Latest measurement, dung khi bat tat mo phong
  int row; //Chi so dong
  int column; //Chi so cot

  for (row = 0; row<SENSOR_ROW_COUNT; row++){ //Moi dong
    sensor_rows[row].used = false; //Tra dong
    sensor_rows[row].stale = false; //Bo mau xam
    sensor_rows[row].state = SENSOR_STATE_OK; //Bo mau do
    for (column = 0; column<SENSOR_COLUMN_COUNT; column++){ //Moi o
      SetWindowText(sensor_rows[row].cells[column], ""); //De trong
    } //Het vong lap cot
  } //Het vong lap dong
} //Het ham clear_sensor_rows

static void show_sensor_measurement(const char *sensor, double temperature, double humidity, const char *timestamp){ //Ghi so do moi vao dong cua cam bien
  sensor_row_t *row = find_sensor_row(sensor, true); //Dong cua cam bien, tao neu chua co
  char text[VALUE_TEXT_LENGTH]; //Chuoi hien thi

  if (row==NULL){ //Da du 4 cam bien
    return; //Khong hien
  } //Het kiem tra dong
  snprintf(text, sizeof(text), "%.1f %s", temperature, chart_celsius_unit()); //Nhiet do kem don vi
  SetWindowText(row->cells[SENSOR_COLUMN_TEMPERATURE], text); //Cap nhat
  snprintf(text, sizeof(text), "%.1f %%", humidity); //Do am kem don vi
  SetWindowText(row->cells[SENSOR_COLUMN_HUMIDITY], text); //Cap nhat
  SetWindowText(row->cells[SENSOR_COLUMN_TIME], time_part(timestamp)); //Chi hien 'HH:MM:SS' cho vua cot
  row->state = SENSOR_STATE_OK; //Co du lieu nghia la cam bien dang tot
  row->reference_tick = GetTickCount(); //Moc tinh 3 chu ky
  update_sensor_row(row, true); //Cap nhat Status va mau
} //Het ham show_sensor_measurement

static void apply_sensor_event(const char *sensor, protocol_sensor_event_t event){ //Doi trang thai dong theo STATUS, ERROR cua cam bien
  sensor_row_t *row = find_sensor_row(sensor, true); //Cam bien chua co du lieu van hien dong, vi du AHT20 NOT FOUND luc khoi dong

  if (row==NULL){ //Da du 4 cam bien
    return; //Khong hien
  } //Het kiem tra dong
  switch (event){ //Chon theo su kien
    case PROTOCOL_SENSOR_EVENT_CONNECTED: //Cam bien vua khoi tao duoc
      row->state = SENSOR_STATE_OK; //Het loi
      row->reference_tick = GetTickCount(); //Cho 3 chu ky de DATA dau tien den
      break; //Het CONNECTED
    case PROTOCOL_SENSOR_EVENT_NOT_FOUND: //Khong thay cam bien
      row->state = SENSOR_STATE_NOT_FOUND; //Hien "Not found"
      break; //Het NOT FOUND
    case PROTOCOL_SENSOR_EVENT_CRC_ERROR: //Sai CRC
      row->state = SENSOR_STATE_CRC_ERROR; //Hien "CRC error"
      break; //Het CRC ERROR
    default: //READ FAILED, BUSY
      row->state = SENSOR_STATE_READ_ERROR; //Hien "Read error"
      break; //Het loi doc
  } //Het switch su kien
  update_sensor_row(row, true); //Cap nhat Status va mau
} //Het ham apply_sensor_event

static void refresh_sensor_states(void){ //Goi moi giay boi TIMER_SENSOR_STATE
  int row; //Chi so dong

  for (row = 0; row<SENSOR_ROW_COUNT; row++){ //Moi dong dang dung
    if (sensor_rows[row].used){ //Co cam bien
      update_sensor_row(&sensor_rows[row], false); //Chi ve lai khi vua qua 3 chu ky
    } //Het kiem tra dong
  } //Het vong lap dong
} //Het ham refresh_sensor_states

static bool sensor_cell_color(HWND control, COLORREF *color){ //Chon mau chu cho o cua bang cam bien, false neu dung mau mac dinh
  int row; //Chi so dong
  int column; //Chi so cot

  for (row = 0; row<SENSOR_ROW_COUNT; row++){ //Tim o trong 4 dong
    for (column = 0; column<SENSOR_COLUMN_COUNT; column++){ //Moi o
      if ((sensor_rows[row].cells[column]!=control) || (sensor_rows[row].used==false)){ //Khong phai o nay hoac dong trong
        continue; //Xet o tiep
      } //Het kiem tra o
      if ((column==SENSOR_COLUMN_STATUS) && (sensor_rows[row].state!=SENSOR_STATE_OK)){ //Cot Status dang bao loi
        *color = COLOR_ERROR_TEXT; //Chu do
        return true; //Dung mau rieng
      } //Het kiem tra loi
      if (sensor_rows[row].stale){ //Qua 3 chu ky khong co du lieu
        *color = COLOR_STALE_TEXT; //Chu xam
        return true; //Dung mau rieng
      } //Het kiem tra du lieu cu
      return false; //Mau mac dinh
    } //Het vong lap cot
  } //Het vong lap dong
  return false; //Khong phai o cua bang cam bien
} //Het ham sensor_cell_color

static void build_sensor_name(bool from_simulation, const char *name, char *buffer, size_t size){ //Ten luu DB, mo phong thi them tien to "SIMULATION "
  if (from_simulation){ //Dong do bo mo phong gui
    snprintf(buffer, size, "%s%s", SIMULATION_SENSOR_PREFIX, name); //Vi du "SIMULATION DHT22"
  } else { //Dong tu board that
    snprintf(buffer, size, "%s", name); //Giu nguyen ten
  } //Het kiem tra nguon
} //Het ham build_sensor_name

static void set_statistics_text(HWND control, const char *name, const char *unit, long long count, double minimum, double average, double maximum){ //Hien 1 dong thong ke
  char text[VALUE_TEXT_LENGTH]; //Chuoi hien thi

  if (count==0){ //Khong co mau
    snprintf(text, sizeof(text), "%s (%s):   -", name, unit); //Hien dau gach
  } else { //Co mau
    snprintf(text, sizeof(text), "%s (%s):   min %.1f    avg %.2f    max %.1f", name, unit, minimum, average, maximum); //Gia tri nho nhat, trung binh, lon nhat
  } //Het kiem tra so mau
  SetWindowText(control, text); //Cap nhat
} //Het ham set_statistics_text

static bool text_has_suffix(const char *text, const char *suffix, size_t *prefix_length){ //Kiem tra text ket thuc bang suffix, tra do dai phan truoc
  size_t text_length = strlen(text); //Do dai text
  size_t suffix_length = strlen(suffix); //Do dai suffix

  if ((text_length<suffix_length) || (strcmp(text + text_length - suffix_length, suffix)!=0)){ //Ngan hon hoac khac duoi
    return false; //Khong khop
  } //Het kiem tra duoi
  *prefix_length = text_length - suffix_length; //Phan truoc duoi, vi du "SIMULATION "
  return true; //Khop
} //Het ham text_has_suffix

static void comparison_sensor_names(char *first, char *second, size_t size){ //Ten 2 cam bien can so sanh, cung tien to voi cam bien dang chon
  char selected_buffer[DATABASE_SENSOR_NAME_LENGTH]; //Ten cam bien dang chon
  char prefix[DATABASE_SENSOR_NAME_LENGTH]; //Tien to chung
  const char *selected = selected_sensor(selected_buffer, sizeof(selected_buffer)); //NULL la tat ca
  size_t prefix_length = 0; //Do dai tien to

  prefix[0] = '\0'; //Mac dinh khong tien to, du lieu board that
  if ((selected!=NULL) && ((text_has_suffix(selected, COMPARISON_FIRST_SENSOR, &prefix_length)) || (text_has_suffix(selected, COMPARISON_SECOND_SENSOR, &prefix_length)))){ //Dang chon 1 trong 2 cam bien
    snprintf(prefix, sizeof(prefix), "%.*s", (int)prefix_length, selected); //Lay tien to cua cam bien dang chon
  } else if (simulation_is_running()){ //Dang mo phong
    snprintf(prefix, sizeof(prefix), "%s", SIMULATION_SENSOR_PREFIX); //So sanh 2 cam bien gia
  } //Het chon tien to
  snprintf(first, size, "%s%s", prefix, COMPARISON_FIRST_SENSOR); //Vi du "DHT22" hoac "SIMULATION DHT22"
  snprintf(second, size, "%s%s", prefix, COMPARISON_SECOND_SENSOR); //Vi du "AHT20" hoac "SIMULATION AHT20"
} //Het ham comparison_sensor_names

static void refresh_comparison(void){ //Tinh lai khung so sanh bang SQL JOIN cho khoang da chon
  database_comparison_t comparison; //Ket qua
  char first[DATABASE_SENSOR_NAME_LENGTH]; //Cam bien 1
  char second[DATABASE_SENSOR_NAME_LENGTH]; //Cam bien 2
  char title[GROUP_TITLE_LENGTH]; //Tieu de khung kem ten 2 cam bien
  char current_title[GROUP_TITLE_LENGTH]; //Tieu de dang hien
  char text[STATUS_TEXT_LENGTH]; //Chuoi hien thi

  comparison_sensor_names(first, second, sizeof(first)); //Chon 2 cam bien
  snprintf(title, sizeof(title), "Sensor comparison (%s - %s)", first, second); //Vi du "Sensor comparison (DHT22 - AHT20)"
  GetWindowText(group_comparison, current_title, sizeof(current_title)); //Tieu de cu
  if (strcmp(current_title, title)!=0){ //Doi cap cam bien
    SetWindowText(group_comparison, title); //Chi doi khi khac de khung khong nhap nhay moi 2 s
  } //Het kiem tra tieu de
  if (database_query_comparison(selected_range_modifier(), first, second, &comparison)==false){ //Truy van loi
    SetWindowText(value_comparison_pairs, "Pairs: -"); //Khong co so lieu
    SetWindowText(value_comparison_temperature, ""); //Xoa dong
    SetWindowText(value_comparison_humidity, ""); //Xoa dong
    if (database_is_open()){ //DB mo ma van loi
      set_status_error(database_last_error()); //Bao loi
    } //Het kiem tra DB
    return; //Xong
  } //Het kiem tra truy van
  if (comparison.pair_count==0){ //Khong co cap nao lech duoi 1 s
    SetWindowText(value_comparison_pairs, "Pairs within 1 s: 0"); //Bao chua co cap
    snprintf(text, sizeof(text), "Temperature (%s):   -", chart_celsius_unit()); //Dau gach
    SetWindowText(value_comparison_temperature, text); //Cap nhat
    SetWindowText(value_comparison_humidity, "Humidity (%):   -"); //Dau gach
    return; //Xong
  } //Het kiem tra so cap
  snprintf(text, sizeof(text), "Pairs within 1 s: %lld    latest pair at %s", comparison.pair_count, time_part(comparison.latest_timestamp)); //So cap va thoi diem cap moi nhat
  SetWindowText(value_comparison_pairs, text); //Cap nhat
  snprintf(text, sizeof(text), "Temperature (%s):   latest %+.2f    average %+.2f", chart_celsius_unit(), comparison.latest_temperature_difference, comparison.average_temperature_difference); //Chenh lech nhiet do
  SetWindowText(value_comparison_temperature, text); //Cap nhat
  snprintf(text, sizeof(text), "Humidity (%%):   latest %+.2f    average %+.2f", comparison.latest_humidity_difference, comparison.average_humidity_difference); //Chenh lech do am
  SetWindowText(value_comparison_humidity, text); //Cap nhat
} //Het ham refresh_comparison

static void refresh_statistics(void){ //Tinh lai thong ke va so sanh bang SQL cho khoang da chon
  database_statistics_t statistics; //Ket qua
  char sensor_buffer[DATABASE_SENSOR_NAME_LENGTH]; //Ten cam bien dang chon
  char text[VALUE_TEXT_LENGTH]; //Chuoi hien thi
  const char *sensor = selected_sensor(sensor_buffer, sizeof(sensor_buffer)); //NULL la tat ca
  long long rejected_count = 0; //So dong bi loai trong khoang

  if ((database_query_statistics(selected_range_modifier(), sensor, &statistics)==false) || (database_count_rejected(selected_range_modifier(), &rejected_count)==false)){ //Truy van loi
    snprintf(text, sizeof(text), "Samples: -    Duplicates ignored: %lld", database_duplicate_count()); //Khong co so lieu DB, bo dem trung van dung
    SetWindowText(value_statistics_samples, text); //Cap nhat
    if (database_is_open()){ //DB mo ma van loi
      set_status_error(database_last_error()); //Bao loi
    } //Het kiem tra DB
  } else { //Thanh cong
    snprintf(text, sizeof(text), "Samples: %lld    Rejected: %lld    Duplicates ignored: %lld", statistics.sample_count, rejected_count, database_duplicate_count()); //So mau, so dong bi loai trong khoang, so ban ghi trung tu luc mo chuong trinh
    SetWindowText(value_statistics_samples, text); //Cap nhat
  } //Het kiem tra truy van
  set_statistics_text(value_statistics_temperature, "Temperature", chart_celsius_unit(), statistics.sample_count, statistics.temperature_minimum, statistics.temperature_average, statistics.temperature_maximum); //Dong nhiet do
  set_statistics_text(value_statistics_humidity, "Humidity", "%", statistics.sample_count, statistics.humidity_minimum, statistics.humidity_average, statistics.humidity_maximum); //Dong do am
  snprintf(text, sizeof(text), "Lost lines: %lld    Checksum errors: %lld    (since start)", lost_line_count, checksum_error_count); //Dem theo phien, khong phu thuoc khoang thoi gian
  SetWindowText(value_statistics_session, text); //Cap nhat
  refresh_comparison(); //Khung so sanh cung khoang
} //Het ham refresh_statistics

static void list_insert_row(int row, const char *timestamp, const char *sensor, double temperature, double humidity){ //Chen 1 dong vao bang lich su
  LVITEM item; //Mo ta dong
  char text[VALUE_TEXT_LENGTH]; //Chuoi so

  memset(&item, 0, sizeof(item)); //Xoa cau truc
  item.mask = LVIF_TEXT; //Chi co chu
  item.iItem = row; //Vi tri chen
  item.pszText = (char *)timestamp; //Cot dau, Win32 khai bao khong const nhung chi doc
  row = ListView_InsertItem(list_history, &item); //Chen, tra ve vi tri that
  if (row<0){ //Chen loi
    return; //Bo dong nay
  } //Het kiem tra chen
  ListView_SetItemText(list_history, row, 1, (char *)sensor); //Cot cam bien
  snprintf(text, sizeof(text), "%.1f", temperature); //Nhiet do 1 chu so le
  ListView_SetItemText(list_history, row, 2, text); //Cot nhiet do
  snprintf(text, sizeof(text), "%.1f", humidity); //Do am 1 chu so le
  ListView_SetItemText(list_history, row, 3, text); //Cot do am
} //Het ham list_insert_row

static bool is_rejected_table_selected(void){ //Bang duoi do thi dang hien dong bi loai
  return SendMessage(radio_table_rejected, BM_GETCHECK, 0, 0)==BST_CHECKED; //Radio Rejected lines duoc chon
} //Het ham is_rejected_table_selected

static void refresh_rejected_list(void){ //Nap 100 dong bi loai moi nhat vao bang
  LVITEM item; //Mo ta dong
  int count = database_query_rejected(rejected_rows, REJECTED_MAXIMUM_ROWS); //Moi nhat truoc
  int index; //Chi so dong
  int row; //Vi tri that sau khi chen

  if (count<0){ //Truy van loi
    if (database_is_open()){ //DB mo ma van loi
      set_status_error(database_last_error()); //Bao loi
    } //Het kiem tra DB
    count = 0; //Coi nhu khong co dong
  } //Het kiem tra loi
  SendMessage(list_rejected, WM_SETREDRAW, FALSE, 0); //Tam dung ve de chen nhanh
  ListView_DeleteAllItems(list_rejected); //Xoa dong cu
  for (index = 0; index<count; index++){ //Chen tung dong
    memset(&item, 0, sizeof(item)); //Xoa cau truc
    item.mask = LVIF_TEXT; //Chi co chu
    item.iItem = index; //Chen cuoi bang
    item.pszText = rejected_rows[index].timestamp; //Cot thoi gian
    row = ListView_InsertItem(list_rejected, &item); //Chen
    if (row>=0){ //Chen duoc
      ListView_SetItemText(list_rejected, row, 1, rejected_rows[index].raw_line); //Cot dong goc
      ListView_SetItemText(list_rejected, row, 2, rejected_rows[index].reason); //Cot ly do
    } //Het kiem tra chen
  } //Het vong lap chen
  SendMessage(list_rejected, WM_SETREDRAW, TRUE, 0); //Ve lai binh thuong
  InvalidateRect(list_rejected, NULL, TRUE); //Ve lai bang
} //Het ham refresh_rejected_list

static void show_selected_table(void){ //Hien bang Measurements hoac Rejected lines theo radio
  if (is_rejected_table_selected()){ //Chon dong bi loai
    refresh_rejected_list(); //Nap du lieu moi nhat
    ShowWindow(list_history, SW_HIDE); //An bang ban ghi do
    ShowWindow(list_rejected, SW_SHOW); //Hien bang dong bi loai
  } else { //Chon ban ghi do
    ShowWindow(list_rejected, SW_HIDE); //An bang dong bi loai
    ShowWindow(list_history, SW_SHOW); //Hien bang ban ghi do
  } //Het chon bang
} //Het ham show_selected_table

static void show_live_chart(void){ //Ve do thi Live tu bo dem, loc theo cam bien dang chon
  char sensor_buffer[DATABASE_SENSOR_NAME_LENGTH]; //Ten cam bien dang chon
  char title[CHART_TITLE_LENGTH]; //Tieu de do thi
  const char *sensor = selected_sensor(sensor_buffer, sizeof(sensor_buffer)); //NULL la tat ca
  const chart_point_t *live_point; //Diem dang xet
  int count = 0; //So diem dua vao do thi
  int index; //Chi so trong bo dem

  for (index = 0; index<live_count; index++){ //Duyet tu cu den moi
    live_point = &live_points[(live_start + index)%LIVE_MAXIMUM_POINTS]; //Vi tri trong bo dem vong
    if ((sensor==NULL) || (strcmp(live_point->sensor, sensor)==0)){ //Chon 1 cam bien thi chi ve cam bien do
      chart_points[count] = *live_point; //Chep diem kem ten cam bien
      count++; //Them 1 diem
    } //Het kiem tra cam bien
  } //Het vong lap bo dem
  if (sensor==NULL){ //Tat ca cam bien
    sensor = ALL_SENSORS_TEXT; //Chu cho tieu de
  } //Het kiem tra ten
  snprintf(title, sizeof(title), "Live: last %d points, %s", count, sensor); //Tieu de
  chart_set_title(chart_window, title); //Doi tieu de
  chart_set_points(chart_window, chart_points, count); //Ve lai
} //Het ham show_live_chart

static void show_history_chart(void){ //Ve do thi History tu ket qua truy van gan nhat
  char sensor_buffer[DATABASE_SENSOR_NAME_LENGTH]; //Ten cam bien dang chon
  char title[CHART_TITLE_LENGTH]; //Tieu de do thi
  const char *sensor = selected_sensor(sensor_buffer, sizeof(sensor_buffer)); //NULL la tat ca
  const database_measurement_t *row; //Dong dang xet
  int index; //Chi so diem

  for (index = 0; index<history_row_count; index++){ //history_rows moi nhat truoc, do thi can cu nhat truoc
    row = &history_rows[history_row_count - 1 - index]; //Dao thu tu
    snprintf(chart_points[index].timestamp, sizeof(chart_points[index].timestamp), "%s", row->timestamp); //Chep thoi diem
    snprintf(chart_points[index].sensor, sizeof(chart_points[index].sensor), "%s", row->sensor); //Chep ten cam bien, moi ten 1 cap duong
    chart_points[index].temperature = row->temperature; //Chep nhiet do
    chart_points[index].humidity = row->humidity; //Chep do am
  } //Het vong lap dao thu tu
  if (sensor==NULL){ //Tat ca cam bien
    sensor = ALL_SENSORS_TEXT; //Chu cho tieu de
  } //Het kiem tra ten
  if (history_row_count>=HISTORY_MAXIMUM_ROWS){ //Bi gioi han so dong
    snprintf(title, sizeof(title), "History: %s, %s (latest %d points)", selected_range_label(), sensor, history_row_count); //Bao chi hien phan moi nhat
  } else { //Du het
    snprintf(title, sizeof(title), "History: %s, %s (%d points)", selected_range_label(), sensor, history_row_count); //Tieu de
  } //Het kiem tra gioi han
  chart_set_title(chart_window, title); //Doi tieu de
  chart_set_points(chart_window, chart_points, history_row_count); //Ve lai
} //Het ham show_history_chart

static void show_chart(void){ //Ve do thi theo che do dang chon
  if (is_live_mode()){ //Che do Live
    show_live_chart(); //Ve tu bo dem
  } else { //Che do History
    show_history_chart(); //Ve tu ket qua truy van
  } //Het chon che do
} //Het ham show_chart

static void refresh_history(void){ //Truy van lai bang lich su, bang dong bi loai, thong ke va do thi
  char sensor_buffer[DATABASE_SENSOR_NAME_LENGTH]; //Ten cam bien dang chon
  const char *sensor = selected_sensor(sensor_buffer, sizeof(sensor_buffer)); //NULL la tat ca
  int index; //Chi so dong

  history_row_count = database_query_history(selected_range_modifier(), sensor, history_rows, HISTORY_MAXIMUM_ROWS); //Toi da 1000 dong moi nhat
  if (history_row_count<0){ //Truy van loi
    if (database_is_open()){ //DB mo ma van loi
      set_status_error(database_last_error()); //Bao loi
    } //Het kiem tra DB
    history_row_count = 0; //Coi nhu khong co dong
  } //Het kiem tra loi
  SendMessage(list_history, WM_SETREDRAW, FALSE, 0); //Tam dung ve de chen nhanh
  ListView_DeleteAllItems(list_history); //Xoa dong cu
  for (index = 0; index<history_row_count; index++){ //Chen tung dong, moi nhat o tren
    list_insert_row(index, history_rows[index].timestamp, history_rows[index].sensor, history_rows[index].temperature, history_rows[index].humidity); //Chen cuoi bang
  } //Het vong lap chen
  SendMessage(list_history, WM_SETREDRAW, TRUE, 0); //Ve lai binh thuong
  InvalidateRect(list_history, NULL, TRUE); //Ve lai bang
  if (is_rejected_table_selected()){ //Dang xem dong bi loai
    refresh_rejected_list(); //Nap lai
  } //Het kiem tra bang
  refresh_statistics(); //Thong ke cung khoang
  show_chart(); //Do thi theo che do
} //Het ham refresh_history

static void live_append(const char *timestamp, const char *sensor, double temperature, double humidity){ //Them 1 diem vao bo dem Live
  chart_point_t *live_point; //O se ghi

  if (live_count<LIVE_MAXIMUM_POINTS){ //Chua day
    live_point = &live_points[(live_start + live_count)%LIVE_MAXIMUM_POINTS]; //O trong tiep theo
    live_count++; //Them 1 diem
  } else { //Da day
    live_point = &live_points[live_start]; //Ghi de diem cu nhat
    live_start = (live_start + 1)%LIVE_MAXIMUM_POINTS; //Diem cu nhat dich sang
  } //Het kiem tra day
  snprintf(live_point->timestamp, sizeof(live_point->timestamp), "%s", timestamp); //Chep thoi diem
  snprintf(live_point->sensor, sizeof(live_point->sensor), "%s", sensor); //Chep ten cam bien
  live_point->temperature = temperature; //Chep nhiet do
  live_point->humidity = humidity; //Chep do am
} //Het ham live_append

static void history_prepend(const char *timestamp, const char *sensor, double temperature, double humidity){ //Them ban ghi moi vao dau ket qua lich su da truy van, giu bang, do thi va thong ke khop nhau
  int moved_count = history_row_count; //So dong can doi xuong

  if (moved_count>=HISTORY_MAXIMUM_ROWS){ //Bo dem day
    moved_count = HISTORY_MAXIMUM_ROWS - 1; //Bo dong cu nhat o cuoi
  } //Het kiem tra day
  memmove(&history_rows[1], &history_rows[0], sizeof(history_rows[0])*(size_t)moved_count); //Doi cac dong xuong 1 o, vung nho chong nhau nen dung memmove
  snprintf(history_rows[0].timestamp, sizeof(history_rows[0].timestamp), "%s", timestamp); //Dong moi nhat o dau
  snprintf(history_rows[0].sensor, sizeof(history_rows[0].sensor), "%s", sensor); //Ten cam bien
  history_rows[0].temperature = temperature; //Nhiet do
  history_rows[0].humidity = humidity; //Do am
  history_row_count = moved_count + 1; //So dong moi
} //Het ham history_prepend

static void seed_live_points(void){ //Nap cac diem moi nhat tu DB de do thi Live khong trong khi mo ung dung
  int count = database_query_history(LIVE_SEED_RANGE, NULL, history_rows, LIVE_MAXIMUM_POINTS); //Moi nhat truoc, chi 10 phut gan nhat de truc thoi gian khong bi keo dai boi du lieu cu
  int index; //Chi so dong

  for (index = count - 1; index>=0; index--){ //Them tu cu den moi, count -1 thi khong chay
    live_append(history_rows[index].timestamp, history_rows[index].sensor, history_rows[index].temperature, history_rows[index].humidity); //Them vao bo dem
  } //Het vong lap nap
} //Het ham seed_live_points

static bool is_auto_reconnect_enabled(void){ //Checkbox Auto reconnect dang duoc tick
  return SendMessage(check_auto_reconnect, BM_GETCHECK, 0, 0)==BST_CHECKED; //Mac dinh bat
} //Het ham is_auto_reconnect_enabled

static void update_connection_controls(void){ //Bat tat control theo trang thai ket noi
  bool connected = serial_port_is_open(); //Dang ket noi cong COM
  bool simulating = simulation_is_running(); //Dang mo phong
  BOOL can_send = (connected) || (simulating); //Co the gui lenh
  BOOL can_test = (can_send) && (advertising_mode_known) && (known_advertising_mode==PROTOCOL_ADVERTISING_MODE_SECURE); //Lenh TEST chi co nghia khi board dang phat goi ma hoa

  if ((connected) || (reconnect_active)){ //Dang ket noi hoac dang thu ket noi lai
    SetWindowText(button_connect, "Disconnect"); //Bam de ngat hoac dung thu lai
  } else { //Chua ket noi
    SetWindowText(button_connect, "Connect"); //Nut doi chu
  } //Het doi chu nut
  EnableWindow(button_connect, simulating==false); //Mo phong thi khong ket noi cong that
  EnableWindow(combo_port, (connected==false) && (simulating==false)); //Luc thu ket noi lai van doi cong duoc, doi cong thi dung thu
  EnableWindow(button_refresh_ports, (connected==false) && (simulating==false) && (reconnect_active==false)); //Khong doc lai cong khi dang dung
  EnableWindow(check_simulation, (connected==false) && (reconnect_active==false)); //Phai ngat cong that truoc khi mo phong
  EnableWindow(button_set_period, can_send); //Nut Set chi dung khi co noi nhan
  EnableWindow(button_set_advertising, can_send); //Nut Set
  EnableWindow(button_set_filter, can_send); //Nut Set
  EnableWindow(button_get_configuration, can_send); //Nut Get config
  EnableWindow(button_reset_configuration, can_send); //Nut Reset config
  EnableWindow(button_set_sensor_mode, can_send); //Nut Set cam bien
  EnableWindow(button_set_display_mode, can_send); //Nut Set man hinh LCD
  EnableWindow(button_set_advertising_mode, can_send); //Nut Apply kieu goi BLE
  EnableWindow(button_test_forged, can_test); //Nut Test forged
  EnableWindow(button_test_replay, can_test); //Nut Test replay
  EnableWindow(check_simulate_mesh, (connected==false) && (reconnect_active==false)); //Chi dung voi bo mo phong, tick truoc khi bat mo phong cung duoc
} //Het ham update_connection_controls

static void forget_advertising_mode(void){ //Nguon moi, chua biet BLE cho den khi nhan CONFIG
  advertising_mode_known = false; //Chua biet
  SetWindowText(value_advertising_mode, "-"); //Hien chua biet
  update_connection_controls(); //Tat nut Test
} //Het ham forget_advertising_mode

static void refresh_port_list(void){ //Doc lai danh sach cong COM, giu cong dang chon
  char names[SERIAL_PORT_MAXIMUM_COUNT][SERIAL_PORT_NAME_MAXIMUM_LENGTH]; //Ten cong
  char previous[SERIAL_PORT_NAME_MAXIMUM_LENGTH]; //Cong dang chon truoc do
  char text[STATUS_TEXT_LENGTH]; //Chuoi thong bao
  LRESULT found = CB_ERR; //Vi tri cong cu
  int count; //So cong
  int index; //Chi so cong

  get_combo_text(combo_port, previous, sizeof(previous)); //Rong neu chua chon
  SendMessage(combo_port, CB_RESETCONTENT, 0, 0); //Xoa danh sach
  count = serial_port_list(names, SERIAL_PORT_MAXIMUM_COUNT); //Doc registry
  for (index = 0; index<count; index++){ //Them tung cong
    SendMessage(combo_port, CB_ADDSTRING, 0, (LPARAM)names[index]); //Them ten
  } //Het vong lap cong
  if (previous[0]!='\0'){ //Co cong cu
    found = SendMessage(combo_port, CB_FINDSTRINGEXACT, (WPARAM)(-1), (LPARAM)previous); //Tim lai
  } //Het kiem tra cong cu
  if ((found==CB_ERR) && (count>0)){ //Khong con cong cu
    found = 0; //Chon cong dau
  } //Het kiem tra tim thay
  SendMessage(combo_port, CB_SETCURSEL, (WPARAM)found, 0); //CB_ERR (-1) thi bo chon
  snprintf(text, sizeof(text), "Found %d COM port(s)", count); //Thong bao
  set_status_message(text); //Hien len
} //Het ham refresh_port_list

static bool transmit_command(const char *command){ //Them khung $..*XX roi gui xuong board hoac bo mo phong, ghi log va DB dong da co khung
  char framed[PROTOCOL_FRAMED_COMMAND_MAXIMUM_LENGTH]; //Lenh da them khung
  char error_text[STATUS_TEXT_LENGTH]; //Chuoi loi
  char log_text[STATUS_TEXT_LENGTH]; //Dong log khi loi

  if (protocol_build_frame(command, framed, sizeof(framed))==false){ //Lenh qua dai so voi bo dem firmware
    set_status_error("Command too long for the board line buffer"); //Bao loi
    return false; //That bai
  } //Het kiem tra tao khung
  if (simulation_is_running()){ //Dang mo phong
    log_append(DIRECTION_TRANSMIT, framed); //Ghi log dung chuoi gui di
    save_event(DIRECTION_TRANSMIT, framed); //Ghi DB
    simulation_handle_command(framed); //Bo mo phong kiem checksum va tra loi qua WM_APP_SERIAL_LINE
    return true; //Thanh cong
  } //Het truong hop mo phong
  if (serial_port_is_open()==false){ //Chua ket noi
    set_status_error("Not connected. Connect to a COM port or enable Simulation mode"); //Bao loi
    return false; //That bai
  } //Het kiem tra ket noi
  if (serial_port_write_line(framed, error_text, sizeof(error_text))==false){ //Gui loi, serial_port tu them \r\n
    snprintf(log_text, sizeof(log_text), "Cannot send \"%.40s\": %.400s", framed, error_text); //Mo ta loi, gioi han do dai tung phan de vua bo dem
    log_append(DIRECTION_INFORMATION, log_text); //Ghi log
    set_status_error(log_text); //Bao loi
    return false; //That bai
  } //Het kiem tra gui
  log_append(DIRECTION_TRANSMIT, framed); //Ghi log dung chuoi gui di
  save_event(DIRECTION_TRANSMIT, framed); //Ghi DB
  return true; //Thanh cong
} //Het ham transmit_command

static void start_waiting_for_response(const char *command){ //Nho lenh vua gui va dat timer 1 s cho OK hoac ERROR
  if (command!=pending_command){ //Lenh moi, khong phai gui lai chinh lenh dang cho
    snprintf(pending_command, sizeof(pending_command), "%s", command); //Nho lenh de gui lai khi board bao ERROR,CHECKSUM
  } //Het kiem tra lenh moi
  if (SetTimer(main_window, TIMER_COMMAND_RESPONSE, COMMAND_RESPONSE_TIMEOUT_MILLISECONDS, NULL)==0){ //Cung ID thi dat lai tu dau
    log_append(DIRECTION_INFORMATION, "SetTimer failed, response timeout disabled for this command"); //Van gui duoc lenh
  } //Het kiem tra SetTimer
} //Het ham start_waiting_for_response

static void stop_waiting_for_response(void){ //Da co tra loi hoac khong con cho nua
  KillTimer(main_window, TIMER_COMMAND_RESPONSE); //Dung timer 1 s
  pending_command[0] = '\0'; //Khong con lenh dang cho
  pending_retry_count = 0; //Lenh sau dem lai tu dau
} //Het ham stop_waiting_for_response

static bool send_command(const char *command){ //Gui 1 lenh moi co khung va bat dau cho tra loi
  stop_waiting_for_response(); //Bo lenh dang cho truoc do, chi cho lenh moi nhat
  if (transmit_command(command)==false){ //Gui loi
    return false; //That bai, khong cho tra loi
  } //Het kiem tra gui
  start_waiting_for_response(command); //Dat timer "No response"
  return true; //Thanh cong
} //Het ham send_command

static bool retry_after_checksum_error(void){ //Board bao ERROR,CHECKSUM ngay sau lenh vua gui, gui lai toi da 2 lan, tra ve true neu da xu ly
  char text[STATUS_TEXT_LENGTH]; //Thong bao

  if (pending_command[0]=='\0'){ //Khong co lenh dang cho, ERROR,CHECKSUM khong gan voi lenh nao
    return false; //De handle_board_message bao loi binh thuong
  } //Het kiem tra lenh dang cho
  if (pending_retry_count>=COMMAND_MAXIMUM_RETRIES){ //Da gui lai du 2 lan
    snprintf(text, sizeof(text), "Board reported checksum error for \"%s\" %d times, giving up", pending_command, COMMAND_MAXIMUM_RETRIES + 1); //Thong bao
    log_append(DIRECTION_INFORMATION, text); //Ghi log
    set_status_error(text); //Bao loi
    set_status_text(STATUS_PART_BOARD, "Board error: CHECKSUM"); //O trang thai board
    stop_waiting_for_response(); //Khong cho nua
    return true; //Da xu ly
  } //Het kiem tra so lan gui lai
  pending_retry_count++; //Them 1 lan gui lai
  snprintf(text, sizeof(text), "Board reported checksum error, resending \"%s\" (retry %d of %d)", pending_command, pending_retry_count, COMMAND_MAXIMUM_RETRIES); //Thong bao
  log_append(DIRECTION_INFORMATION, text); //Ghi log
  set_status_message(text); //Hien len
  if (transmit_command(pending_command)==false){ //Gui lai loi, vi du vua mat cong
    stop_waiting_for_response(); //Khong cho nua
    return true; //Da xu ly, transmit_command da bao loi
  } //Het kiem tra gui lai
  start_waiting_for_response(pending_command); //Dat lai timer 1 s, giu so lan gui lai
  return true; //Da xu ly
} //Het ham retry_after_checksum_error

static void command_response_timeout(void){ //TIMER_COMMAND_RESPONSE het han ma chua co OK hoac ERROR
  char text[STATUS_TEXT_LENGTH]; //Thong bao

  KillTimer(main_window, TIMER_COMMAND_RESPONSE); //Timer chi chay 1 lan
  if (pending_command[0]=='\0'){ //Tra loi da den truoc khi timer xu ly
    return; //Khong bao
  } //Het kiem tra lenh dang cho
  snprintf(text, sizeof(text), "No response from board to \"%s\" within %d ms", pending_command, COMMAND_RESPONSE_TIMEOUT_MILLISECONDS); //Thong bao
  log_append(DIRECTION_INFORMATION, text); //Ghi log
  set_status_message(text); //Thanh trang thai bat dau bang "No response"
  stop_waiting_for_response(); //Khong cho nua
} //Het ham command_response_timeout

static void show_input_error(HWND edit, const char *message){ //Bao nhap sai ngay tren giao dien
  set_status_error(message); //Thanh trang thai
  MessageBox(main_window, message, "Invalid value", MB_OK | MB_ICONWARNING); //Hop thoai de nguoi dung chac chan thay
  SetFocus(edit); //Dua con tro ve o nhap
  SendMessage(edit, EM_SETSEL, 0, -1); //Chon het chu de go lai
} //Het ham show_input_error

static void send_set_command(protocol_parameter_t parameter, HWND edit, const char *display_name){ //Doc o nhap, kiem tra pham vi roi gui SET
  char text[INPUT_TEXT_LENGTH]; //Chu trong o nhap
  char command[PROTOCOL_COMMAND_MAXIMUM_LENGTH]; //Lenh SET
  char message[STATUS_TEXT_LENGTH]; //Thong bao
  uint32_t value = 0; //Gia tri nhap

  GetWindowText(edit, text, sizeof(text)); //Lay chu
  if (text[0]=='\0'){ //O trong
    snprintf(message, sizeof(message), "Please enter a value for %s", display_name); //Thong bao
    show_input_error(edit, message); //Bao loi
    return; //Khong gui
  } //Het kiem tra o trong
  if ((protocol_parse_unsigned(text, &value)==false) || (protocol_build_set_command(parameter, value, command, sizeof(command))==false)){ //Sai so hoac ngoai pham vi
    snprintf(message, sizeof(message), "%s must be between %lu and %lu", display_name, (unsigned long)protocol_parameter_minimum(parameter), (unsigned long)protocol_parameter_maximum(parameter)); //Thong bao pham vi
    show_input_error(edit, message); //Bao loi
    return; //Khong gui
  } //Het kiem tra pham vi
  if (send_command(command)){ //Gui thanh cong
    snprintf(message, sizeof(message), "Sent: %s, waiting for reply", command); //Thong bao
    set_status_message(message); //Hien len
  } //Het kiem tra gui
} //Het ham send_set_command

static void send_mode_command(bool sensor_command){ //Doc ComboBox Sensors hoac LCD display roi gui SET SENSOR hoac SET DISPLAY
  HWND combo = combo_display_mode; //ComboBox can doc, mac dinh LCD display
  const char *display_name = "LCD display"; //Ten hien thi trong thong bao
  char command[PROTOCOL_COMMAND_MAXIMUM_LENGTH]; //Lenh SET
  char message[STATUS_TEXT_LENGTH]; //Thong bao
  LRESULT selection; //Vi tri dang chon, bang gia tri enum
  bool built; //Tao lenh thanh cong

  if (sensor_command){ //Nut Set cua Sensors
    combo = combo_sensor_mode; //Doc ComboBox Sensors
    display_name = "Sensors"; //Ten hien thi
  } //Het chon ComboBox
  selection = SendMessage(combo, CB_GETCURSEL, 0, 0); //Vi tri dang chon
  if (selection==CB_ERR){ //Chua chon gi
    snprintf(message, sizeof(message), "Please choose a value for %s", display_name); //Thong bao
    set_status_error(message); //Bao loi
    SetFocus(combo); //Dua con tro ve ComboBox
    return; //Khong gui
  } //Het kiem tra lua chon
  if (sensor_command){ //Lenh SET SENSOR
    built = protocol_build_sensor_command((protocol_sensor_mode_t)selection, command, sizeof(command)); //Vi tri trong ComboBox trung thu tu enum
  } else { //Lenh SET DISPLAY
    built = protocol_build_display_command((protocol_display_mode_t)selection, command, sizeof(command)); //Vi tri trong ComboBox trung thu tu enum
  } //Het chon loai lenh
  if (built==false){ //Vi tri khong hop le
    set_status_error("Invalid selection"); //Khong xay ra
    return; //Khong gui
  } //Het kiem tra tao lenh
  if (send_command(command)){ //Gui thanh cong
    snprintf(message, sizeof(message), "Sent: %s, waiting for reply", command); //Thong bao
    set_status_message(message); //Hien len
  } //Het kiem tra gui
} //Het ham send_mode_command

static void send_advertising_mode_command(void){ //Doc ComboBox BLE mode roi gui SET BLE
  char command[PROTOCOL_COMMAND_MAXIMUM_LENGTH]; //Lenh SET BLE
  char message[STATUS_TEXT_LENGTH]; //Thong bao
  LRESULT selection = SendMessage(combo_advertising_mode, CB_GETCURSEL, 0, 0); //Vi tri dang chon, bang gia tri enum

  if (selection==CB_ERR){ //Chua chon gi
    set_status_error("Please choose a value for BLE mode"); //Bao loi
    SetFocus(combo_advertising_mode); //Dua con tro ve ComboBox
    return; //Khong gui
  } //Het kiem tra lua chon
  if (protocol_build_advertising_command((protocol_advertising_mode_t)selection, command, sizeof(command))==false){ //Vi tri khong hop le
    set_status_error("Invalid selection"); //Khong xay ra
    return; //Khong gui
  } //Het kiem tra tao lenh
  if (send_command(command)){ //Gui qua khung, cho tra loi va gui lai khi ERROR,CHECKSUM nhu lenh khac
    snprintf(message, sizeof(message), "Sent: %s, waiting for reply", command); //Thong bao
    set_status_message(message); //Hien len
  } //Het kiem tra gui
} //Het ham send_advertising_mode_command

static void send_attack_test_command(const char *command){ //Nut Test forged hoac Test replay
  char message[STATUS_TEXT_LENGTH]; //Thong bao

  if (send_command(command)){ //Gui qua khung, cho tra loi va gui lai khi ERROR,CHECKSUM nhu lenh khac
    snprintf(message, sizeof(message), "Sent: %s, waiting for reply", command); //Thong bao
    set_status_message(message); //Hien len
  } //Het kiem tra gui
} //Het ham send_attack_test_command

static void reset_sequence_tracking(void){ //Quen sequence cua moi cam bien, dong DATA tiep theo chi dung lam moc
  memset(sequence_trackers, 0, sizeof(sequence_trackers)); //Tat ca tracker chua dung
} //Het ham reset_sequence_tracking

static sequence_tracker_t *find_sequence_tracker(const char *sensor, bool create){ //Tim tracker cua cam bien, create true thi lay tracker trong neu chua co
  int index; //Chi so tracker

  for (index = 0; index<SEQUENCE_TRACKER_COUNT; index++){ //Tim tracker da gan ten
    if ((sequence_trackers[index].used) && (strcmp(sequence_trackers[index].name, sensor)==0)){ //Dung ten
      return &sequence_trackers[index]; //Tra tracker
    } //Het so sanh ten
  } //Het vong lap tim
  if (create==false){ //Chi tim
    return NULL; //Khong co
  } //Het kiem tra create
  for (index = 0; index<SEQUENCE_TRACKER_COUNT; index++){ //Tim tracker trong
    if (sequence_trackers[index].used==false){ //Con trong
      return &sequence_trackers[index]; //Nguoi goi gan ten
    } //Het kiem tra trong
  } //Het vong lap tracker trong
  return NULL; //Qua nhieu cam bien, khong theo doi them
} //Het ham find_sequence_tracker

static void forget_sensor_sequence(const char *sensor){ //Cam bien bao loi hoac vua ket noi lai: chu ky khong co DATA khong phai mat dong
  sequence_tracker_t *tracker = find_sequence_tracker(sensor, false); //Tracker cua cam bien

  if (tracker!=NULL){ //Dang theo doi
    tracker->used = false; //Dong DATA tiep theo lam moc moi
  } //Het kiem tra tracker
} //Het ham forget_sensor_sequence

static void track_sequence(const char *sensor, uint32_t sequence){ //So sequence voi dong truoc cua cung cam bien, dem mat dong, phat hien board reset
  sequence_tracker_t *tracker = find_sequence_tracker(sensor, true); //Tracker cua cam bien
  char text[STATUS_TEXT_LENGTH]; //Thong bao
  uint32_t missing; //So dong bi mat

  if (tracker==NULL){ //Het cho theo doi
    return; //Bo qua
  } //Het kiem tra tracker
  if (tracker->used==false){ //Dong dau tien cua cam bien
    tracker->used = true; //Bat dau theo doi
    snprintf(tracker->name, sizeof(tracker->name), "%s", sensor); //Gan ten
    tracker->last_sequence = sequence; //Lam moc
    return; //Chua so sanh duoc
  } //Het truong hop dong dau tien
  if (sequence==tracker->last_sequence){ //Dong lap, cung chu ky do
    return; //Khong mat, DB tu bo ban ghi trung
  } //Het kiem tra dong lap
  if (sequence<tracker->last_sequence){ //Sequence lui lai: board vua reset, dem lai tu 1
    snprintf(text, sizeof(text), "Board restarted: %s sequence %lu after %lu, not counted as lost lines", sensor, (unsigned long)sequence, (unsigned long)tracker->last_sequence); //Thong bao
    log_append(DIRECTION_INFORMATION, text); //Ghi log
    set_status_text(STATUS_PART_BOARD, "Board restarted"); //O trang thai board
    reset_sequence_tracking(); //Moi cam bien bat dau lai tu moc moi
    tracker = find_sequence_tracker(sensor, true); //Lay lai tracker sau khi xoa
    tracker->used = true; //Bat dau theo doi
    snprintf(tracker->name, sizeof(tracker->name), "%s", sensor); //Gan ten
    tracker->last_sequence = sequence; //Lam moc
    return; //Khong tinh mat dong
  } //Het truong hop board reset
  missing = sequence - tracker->last_sequence - 1; //Buoc nhay lon hon 1 la co dong bi mat
  if (missing>0){ //Co dong bi mat
    lost_line_count += missing; //Cong vao tong so dong mat, refresh_statistics se hien len
    snprintf(text, sizeof(text), "Lost %lu line(s) from %s: sequence %lu -> %lu", (unsigned long)missing, sensor, (unsigned long)tracker->last_sequence, (unsigned long)sequence); //Thong bao
    log_append(DIRECTION_INFORMATION, text); //Ghi log
  } //Het kiem tra mat dong
  tracker->last_sequence = sequence; //Moc cho dong sau
} //Het ham track_sequence

static void record_rejected(const char *timestamp, const char *raw_line, const char *reason){ //Luu dong bi loai, ghi log, cap nhat bang Rejected lines
  char text[STATUS_TEXT_LENGTH]; //Thong bao

  if ((database_is_open()) && (database_insert_rejected(timestamp, raw_line, reason)==false)){ //Ghi DB loi
    set_status_error(database_last_error()); //Bao loi, khong crash
  } //Het kiem tra ghi DB
  snprintf(text, sizeof(text), "Rejected \"%.200s\": %.200s", raw_line, reason); //Dong goc va ly do, gioi han do dai de vua bo dem
  log_append(DIRECTION_INFORMATION, text); //Ghi log
  set_status_message(text); //Hien len thanh trang thai
  if (is_rejected_table_selected()){ //Dang xem bang dong bi loai
    refresh_rejected_list(); //Them dong moi
  } //Het kiem tra bang
  refresh_statistics(); //So dong bi loai thay doi
} //Het ham record_rejected

static void handle_measurement(const protocol_measurement_t *measurement, const char *sensor, const char *timestamp, const char *raw_line){ //Xu ly 1 dong DATA dung cu phap, sensor la ten da kem tien to mo phong
  char reason[DATABASE_REASON_LENGTH]; //Ly do loai
  char text[STATUS_TEXT_LENGTH]; //Thong bao
  char sensor_buffer[DATABASE_SENSOR_NAME_LENGTH]; //Ten cam bien dang loc
  const char *sensor_filter; //NULL la tat ca
  database_insert_result_t result; //Ket qua ghi DB

  if (database_validate_measurement(measurement->temperature, measurement->humidity, reason, sizeof(reason))==false){ //Nhiet do ngoai [-40, 85] hoac do am ngoai [0, 100]
    record_rejected(timestamp, raw_line, reason); //Khong luu vao measurements, khong ve
    return; //Xong
  } //Het kiem tra pham vi
  if (database_is_open()){ //DB dang mo
    result = database_insert_measurement(timestamp, sensor, measurement->temperature, measurement->humidity, measurement->sequence); //INSERT OR IGNORE, luu ca sequence
    if (result==DATABASE_INSERT_DUPLICATE){ //Trung (sensor, timestamp)
      snprintf(text, sizeof(text), "Duplicate ignored: %s at %s", sensor, timestamp); //Thong bao
      log_append(DIRECTION_INFORMATION, text); //Ghi log
      refresh_statistics(); //Cap nhat "Duplicates ignored"
      return; //Cung 1 lan do, khong ve them diem
    } //Het kiem tra trung
    if (result==DATABASE_INSERT_FAILED){ //Ghi loi
      set_status_error(database_last_error()); //Bao loi, van hien so do
    } else { //Da luu
      update_status_records(); //Dem lai bang measurements, cap nhat thanh trang thai
    } //Het kiem tra ghi DB
  } //Het kiem tra DB
  show_sensor_measurement(sensor, measurement->temperature, measurement->humidity, timestamp); //Dong cua cam bien trong khung Latest measurement
  ensure_sensor_listed(sensor); //Cam bien moi thi them vao bo loc
  live_append(timestamp, sensor, measurement->temperature, measurement->humidity); //Them vao bo dem Live
  sensor_filter = selected_sensor(sensor_buffer, sizeof(sensor_buffer)); //Cam bien dang loc
  if ((sensor_filter==NULL) || (strcmp(sensor_filter, sensor)==0)){ //Dong moi thuoc bo loc
    history_prepend(timestamp, sensor, measurement->temperature, measurement->humidity); //Ban ghi moi luon thuoc khoang "Last ..." hoac "All"
    list_insert_row(0, timestamp, sensor, measurement->temperature, measurement->humidity); //Chen len dau bang
    if (ListView_GetItemCount(list_history)>HISTORY_MAXIMUM_ROWS){ //Qua 1000 dong
      ListView_DeleteItem(list_history, ListView_GetItemCount(list_history) - 1); //Xoa dong cu nhat o cuoi
    } //Het kiem tra gioi han
  } //Het kiem tra bo loc
  show_chart(); //Ve lai do thi theo che do dang chon, ca Live va History deu co diem moi
  refresh_statistics(); //Thong ke va so sanh co them mau moi
} //Het ham handle_measurement

static const char *sensor_mode_text(protocol_sensor_mode_t mode){ //Chu hien thi cho SENSOR trong CONFIG
  switch (mode){ //Chon theo che do
    case PROTOCOL_SENSOR_MODE_ALL: //Ca 2 cam bien
      return "All (DHT22 and AHT20)"; //Mac dinh
    case PROTOCOL_SENSOR_MODE_DHT22: //Chi DHT22
      return "DHT22 only"; //AHT20 tat
    case PROTOCOL_SENSOR_MODE_AHT20: //Chi AHT20
      return "AHT20 only"; //DHT22 tat
    default: //Gia tri la
      return "-"; //Khong xay ra
  } //Het switch che do
} //Het ham sensor_mode_text

static const char *display_mode_text(protocol_display_mode_t mode){ //Chu hien thi cho DISPLAY trong CONFIG
  switch (mode){ //Chon theo che do
    case PROTOCOL_DISPLAY_MODE_ALL: //Ca nhiet do va do am
      return "All (temperature and humidity)"; //Mac dinh
    case PROTOCOL_DISPLAY_MODE_TEMPERATURE: //Chi nhiet do
      return "Temperature only"; //LCD chi hien nhiet do
    case PROTOCOL_DISPLAY_MODE_HUMIDITY: //Chi do am
      return "Humidity only"; //LCD chi hien do am
    default: //Gia tri la
      return "-"; //Khong xay ra
  } //Het switch che do
} //Het ham display_mode_text

static void redraw_mesh_lines(void){ //Ve lai 4 dong chu de WM_CTLCOLORSTATIC chon mau moi
  int line; //Chi so dong

  for (line = 0; line<MESH_LINE_COUNT; line++){ //Moi dong
    InvalidateRect(value_mesh_lines[line], NULL, TRUE); //Ve lai
  } //Het vong lap dong
} //Het ham redraw_mesh_lines

static void reset_mesh_panel(void){ //Nguon du lieu moi, khung Mesh network quay ve "No mesh data"
  int line; //Chi so dong

  mesh_data_received = false; //Chua co dong MESH
  mesh_data_stale = false; //Khong xam
  for (line = 0; line<MESH_LINE_COUNT; line++){ //Moi dong
    SetWindowText(value_mesh_lines[line], ""); //Xoa chu
  } //Het vong lap dong
  SetWindowText(value_mesh_lines[0], "No mesh data"); //Chua nhan dong MESH nao
  redraw_mesh_lines(); //Bo mau xam
} //Het ham reset_mesh_panel

static void show_mesh_update_line(void){ //Dong cuoi: gio cap nhat, kem canh bao khi qua 30 s
  char text[VALUE_TEXT_LENGTH]; //Chuoi hien thi

  if (mesh_data_stale){ //Qua 30 s khong co dong MESH
    snprintf(text, sizeof(text), "Last update: %s - Mesh data stale (no MESH line for over %d s)", mesh_last_update, MESH_STALE_MILLISECONDS/1000); //Canh bao
  } else { //Du lieu moi
    snprintf(text, sizeof(text), "Last update: %s", mesh_last_update); //Gio cap nhat
  } //Het kiem tra du lieu cu
  SetWindowText(value_mesh_lines[3], text); //Dong thu 4
} //Het ham show_mesh_update_line

static void show_mesh_statistics(const protocol_mesh_statistics_t *statistics){ //Hien 1 dong MESH len khung Mesh network
  char text[VALUE_TEXT_LENGTH]; //Chuoi hien thi
  uint32_t average = statistics->average_round_trip_milliseconds; //RTT trung binh

  snprintf(text, sizeof(text), "Received: %lu   Lost: %lu   Loss (%%): %lu.%lu   Duplicates: %lu", (unsigned long)statistics->received_count, (unsigned long)statistics->lost_count, (unsigned long)(statistics->loss_tenths/10), (unsigned long)(statistics->loss_tenths%10), (unsigned long)statistics->duplicate_count); //Dong 1: goi nhan, mat, trung
  SetWindowText(value_mesh_lines[0], text); //Hien len
  snprintf(text, sizeof(text), "Relayed: %lu   Sensor restarts: %lu   Ping (received/sent): %lu/%lu", (unsigned long)statistics->relayed_count, (unsigned long)statistics->restart_count, (unsigned long)statistics->ping_received_count, (unsigned long)statistics->ping_sent_count); //Dong 2: chuyen tiep, khoi dong lai, ping
  SetWindowText(value_mesh_lines[1], text); //Hien len
  snprintf(text, sizeof(text), "RTT last (ms): %lu   RTT average (ms): %lu   One-way delay estimate (ms): %lu.%lu", (unsigned long)statistics->round_trip_milliseconds, (unsigned long)average, (unsigned long)(average/2), (unsigned long)((average%2)*5)); //Dong 3: do tre 1 chieu xap xi RTT trung binh / 2
  SetWindowText(value_mesh_lines[2], text); //Hien len
  format_clock(mesh_last_update, sizeof(mesh_last_update)); //Gio nhan
  mesh_last_tick = GetTickCount(); //Moc tinh 30 s
  mesh_data_received = true; //Da co du lieu
  if (mesh_data_stale){ //Truoc do dang xam
    mesh_data_stale = false; //Het xam
    redraw_mesh_lines(); //Ve lai mau mac dinh
  } //Het kiem tra du lieu cu
  show_mesh_update_line(); //Dong 4
} //Het ham show_mesh_statistics

static void refresh_mesh_state(void){ //Goi moi giay boi TIMER_SENSOR_STATE, qua 30 s khong co dong MESH thi chu xam
  if ((mesh_data_received==false) || (mesh_data_stale) || (GetTickCount() - mesh_last_tick<=MESH_STALE_MILLISECONDS)){ //Chua co du lieu, da xam, hoac van con moi
    return; //Khong doi
  } //Het kiem tra thoi gian
  mesh_data_stale = true; //Danh dau du lieu cu
  show_mesh_update_line(); //Hien "Mesh data stale"
  redraw_mesh_lines(); //Ve lai mau xam
  log_append(DIRECTION_INFORMATION, "Mesh data stale: no MESH line for over 30 s"); //Ghi log 1 lan
} //Het ham refresh_mesh_state

static bool mesh_text_color(HWND control, COLORREF *color){ //Mau chu khung Mesh network, false neu dung mau mac dinh
  int line; //Chi so dong

  if (mesh_data_stale==false){ //Du lieu con moi
    return false; //Mau mac dinh
  } //Het kiem tra du lieu cu
  for (line = 0; line<MESH_LINE_COUNT; line++){ //Tim dong
    if (value_mesh_lines[line]==control){ //Dung dong cua khung Mesh network
      *color = COLOR_STALE_TEXT; //Chu xam
      return true; //Dung mau rieng
    } //Het kiem tra dong
  } //Het vong lap dong
  return false; //Control khac
} //Het ham mesh_text_color

static void handle_mesh_statistics(const protocol_mesh_statistics_t *statistics, const char *timestamp){ //Xu ly dong MESH hop le: luu DB, hien len khung
  if ((database_is_open()) && (database_insert_mesh_statistics(timestamp, statistics)==false)){ //Moi dong MESH 1 ban ghi trong mesh_statistics
    set_status_error(database_last_error()); //Bao loi, van hien len khung
  } //Het kiem tra ghi DB
  show_mesh_statistics(statistics); //Cap nhat khung Mesh network
} //Het ham handle_mesh_statistics

static void handle_configuration(const protocol_configuration_t *configuration){ //Xu ly dong CONFIG
  char text[VALUE_TEXT_LENGTH]; //Chuoi hien thi

  snprintf(text, sizeof(text), "%lu ms", (unsigned long)configuration->period_milliseconds); //Chu ky doc
  SetWindowText(value_period, text); //Cap nhat
  current_period_milliseconds = (unsigned long)configuration->period_milliseconds; //Nguong "No data" la 3 lan chu ky nay
  if (current_period_milliseconds==0){ //Gia tri sai
    current_period_milliseconds = DEFAULT_PERIOD_MILLISECONDS; //Dung mac dinh
  } //Het kiem tra chu ky
  chart_set_period(chart_window, current_period_milliseconds); //Do thi ngat duong khi khoang trong qua 3 lan chu ky
  snprintf(text, sizeof(text), "%lu ms", (unsigned long)configuration->advertising_interval_milliseconds); //Chu ky quang ba
  SetWindowText(value_advertising, text); //Cap nhat
  if (configuration->filter_window<=1){ //1 mau la khong loc
    snprintf(text, sizeof(text), "%lu (no filtering)", (unsigned long)configuration->filter_window); //Ghi ro khong loc
  } else { //Co loc
    snprintf(text, sizeof(text), "%lu samples", (unsigned long)configuration->filter_window); //So mau
  } //Het kiem tra loc
  SetWindowText(value_filter, text); //Cap nhat
  SetWindowText(value_sensor_mode, sensor_mode_text(configuration->sensor_mode)); //Cam bien dang doc
  SetWindowText(value_display_mode, display_mode_text(configuration->display_mode)); //Noi dung LCD
  advertising_mode_known = configuration->has_advertising_mode; //Firmware cu gui CONFIG 5 thong so, khong co BLE
  if (advertising_mode_known){ //Co truong BLE
    known_advertising_mode = configuration->advertising_mode; //Nho de bat tat nut Test
    SetWindowText(value_advertising_mode, protocol_advertising_mode_name(configuration->advertising_mode)); //"PLAIN" hoac "SECURE"
  } else { //Firmware cu
    SetWindowText(value_advertising_mode, "-"); //Khong biet
  } //Het kiem tra BLE
  update_connection_controls(); //Nut Test forged va Test replay chi bat khi BLE=SECURE
  if ((known_sensor_mode!=PROTOCOL_SENSOR_MODE_COUNT) && (known_sensor_mode!=configuration->sensor_mode)){ //Che do cam bien doi ngoai ung dung, vi du lenh go tu MobaXterm
    reset_sequence_tracking(); //Cam bien vua bat lai se nhay sequence ma khong phai mat dong
  } //Het kiem tra doi che do
  known_sensor_mode = configuration->sensor_mode; //Nho che do moi
  if (configuration_reset_pending){ //CONFIG ngay sau OK,RESET: o nhap va ComboBox phai hien gia tri mac dinh moi
    configuration_reset_pending = false; //Ha co
    SendMessage(combo_sensor_mode, CB_SETCURSEL, (WPARAM)(-1), 0); //Bo chon de dong ben duoi dien lai
    SendMessage(combo_display_mode, CB_SETCURSEL, (WPARAM)(-1), 0); //Bo chon
    SendMessage(combo_advertising_mode, CB_SETCURSEL, (WPARAM)(-1), 0); //Bo chon
    SetWindowText(edit_period, ""); //Xoa de dong ben duoi dien lai
    SetWindowText(edit_advertising, ""); //Xoa
    SetWindowText(edit_filter, ""); //Xoa
    set_status_message("Board configuration reset to defaults"); //Thong bao
  } //Het kiem tra reset
  if (SendMessage(combo_sensor_mode, CB_GETCURSEL, 0, 0)==CB_ERR){ //ComboBox chua chon
    SendMessage(combo_sensor_mode, CB_SETCURSEL, (WPARAM)configuration->sensor_mode, 0); //Goi y gia tri hien tai, vi tri trung thu tu enum
  } //Het kiem tra ComboBox cam bien
  if (SendMessage(combo_display_mode, CB_GETCURSEL, 0, 0)==CB_ERR){ //ComboBox chua chon
    SendMessage(combo_display_mode, CB_SETCURSEL, (WPARAM)configuration->display_mode, 0); //Goi y gia tri hien tai
  } //Het kiem tra ComboBox man hinh
  if ((advertising_mode_known) && (SendMessage(combo_advertising_mode, CB_GETCURSEL, 0, 0)==CB_ERR)){ //ComboBox chua chon va board co BLE
    SendMessage(combo_advertising_mode, CB_SETCURSEL, (WPARAM)configuration->advertising_mode, 0); //Goi y gia tri hien tai
  } //Het kiem tra ComboBox BLE
  if (GetWindowTextLength(edit_period)==0){ //O nhap dang trong
    snprintf(text, sizeof(text), "%lu", (unsigned long)configuration->period_milliseconds); //Goi y gia tri hien tai
    SetWindowText(edit_period, text); //Dien vao o nhap
  } //Het kiem tra o chu ky doc
  if (GetWindowTextLength(edit_advertising)==0){ //O nhap dang trong
    snprintf(text, sizeof(text), "%lu", (unsigned long)configuration->advertising_interval_milliseconds); //Goi y gia tri hien tai
    SetWindowText(edit_advertising, text); //Dien vao o nhap
  } //Het kiem tra o quang ba
  if (GetWindowTextLength(edit_filter)==0){ //O nhap dang trong
    snprintf(text, sizeof(text), "%lu", (unsigned long)configuration->filter_window); //Goi y gia tri hien tai
    SetWindowText(edit_filter, text); //Dien vao o nhap
  } //Het kiem tra o so mau loc
  if (configuration_requested_by_user){ //Nguoi dung vua bam Get config
    configuration_requested_by_user = false; //Ha co
    set_status_message("Configuration received"); //Bao da nhan
  } //Het kiem tra yeu cau
} //Het ham handle_configuration

static void handle_board_message(const protocol_line_t *parsed, const char *line, bool from_simulation){ //Xu ly dong STATUS va ERROR
  char sensor_name[PROTOCOL_SENSOR_NAME_MAXIMUM_LENGTH]; //Ten cam bien trong noi dung
  char sensor[DATABASE_SENSOR_NAME_LENGTH]; //Ten da kem tien to mo phong
  char text[STATUS_TEXT_LENGTH]; //Thong bao
  protocol_sensor_event_t event; //Su kien cam bien

  save_event(DIRECTION_RECEIVE, line); //Luu su kien
  if (protocol_parse_sensor_event(parsed, sensor_name, sizeof(sensor_name), &event)){ //Su kien cua 1 cam bien, vi du "AHT20 NOT FOUND"
    build_sensor_name(from_simulation, sensor_name, sensor, sizeof(sensor)); //Cung ten voi dong DATA
    apply_sensor_event(sensor, event); //Doi cot Status cua cam bien
    forget_sensor_sequence(sensor); //Cac chu ky khong co DATA do loi cam bien khong tinh la mat dong
    snprintf(text, sizeof(text), "%s %s", sensor, protocol_sensor_event_text(event)); //Vi du "AHT20 connected", "AHT20 not found"
    set_status_text(STATUS_PART_BOARD, text); //O trang thai board
    return; //Xong, khong ghi de o thong bao cua nguoi dung
  } //Het kiem tra su kien cam bien
  if ((parsed->type==PROTOCOL_LINE_STATUS) && (strcmp(parsed->message, PROTOCOL_STATUS_CONFIGURATION_LOADED)==0)){ //Board khoi dong va doc duoc cau hinh da luu
    set_status_text(STATUS_PART_BOARD, "Board started: configuration loaded from flash"); //O trang thai board
    log_append(DIRECTION_INFORMATION, "Board started with the configuration saved in flash (NVM3)"); //Ghi log
    return; //Xong
  } //Het kiem tra CONFIG LOADED
  if ((parsed->type==PROTOCOL_LINE_STATUS) && (strcmp(parsed->message, PROTOCOL_STATUS_CONFIGURATION_DEFAULT)==0)){ //Board khoi dong ma chua co cau hinh luu
    set_status_text(STATUS_PART_BOARD, "Board started: default configuration"); //O trang thai board
    log_append(DIRECTION_INFORMATION, "Board started with the default configuration (nothing saved in flash yet)"); //Ghi log
    return; //Xong
  } //Het kiem tra CONFIG DEFAULT
  if ((parsed->type==PROTOCOL_LINE_STATUS) && (strcmp(parsed->message, PROTOCOL_STATUS_MESH_SERVER_STARTED)==0)){ //mesh_server vua khoi dong, thong ke ve 0
    set_status_text(STATUS_PART_BOARD, "Mesh server started"); //O trang thai board
    log_append(DIRECTION_INFORMATION, "Mesh server started, mesh statistics restart from zero"); //Ghi log
    return; //Xong
  } //Het kiem tra MESH SERVER STARTED
  if ((parsed->type==PROTOCOL_LINE_STATUS) && (strcmp(parsed->message, PROTOCOL_STATUS_SENSOR_NODE_RESTARTED)==0)){ //mesh_server thay bo dem sensor_node nhay, khong tinh la mat goi
    set_status_text(STATUS_PART_BOARD, "Sensor node restarted"); //O trang thai board
    log_append(DIRECTION_INFORMATION, "Sensor node restarted (counted in Sensor restarts, not as lost packets)"); //Ghi log
        reset_sequence_tracking(); //Bo dem sensor_node nhay toi khoang danh truoc moi, dong DATA tiep theo chi lam moc
    return; //Xong
  } //Het kiem tra SENSOR NODE RESTARTED
  if (parsed->type==PROTOCOL_LINE_STATUS){ //STATUS khac
    snprintf(text, sizeof(text), "Status: %.300s", parsed->message); //Noi dung nguyen van
    set_status_text(STATUS_PART_BOARD, text); //O trang thai board
    return; //Xong
  } //Het kiem tra STATUS
  stop_waiting_for_response(); //Loi lenh la tra loi cho lenh vua gui
  snprintf(text, sizeof(text), "Board error: %.300s", parsed->message); //Loi lenh, vi du PERIOD OUT OF RANGE
  set_status_text(STATUS_PART_BOARD, text); //O trang thai board
  set_status_message(text); //Tra loi cho lenh nguoi dung vua gui
} //Het ham handle_board_message

static void handle_received_line(const char *line, bool from_simulation){ //Xu ly 1 dong nhan tu board hoac bo mo phong
  protocol_line_t parsed; //Dong da phan tich
  char timestamp[DATABASE_TIMESTAMP_LENGTH]; //Thoi diem nhan
  char sensor[DATABASE_SENSOR_NAME_LENGTH]; //Ten cam bien luu DB
  char reason[DATABASE_REASON_LENGTH]; //Ly do loai dong DATA sai cu phap
  char text[STATUS_TEXT_LENGTH]; //Chuoi thong bao

  log_append(DIRECTION_RECEIVE, line); //Moi dong deu hien trong log tho
  if (protocol_parse_line(line, &parsed)==false){ //Dong khong co khung nhu log khoi dong, hoac loai la
    return; //Khong xu ly them
  } //Het kiem tra phan tich
  format_timestamp(timestamp, sizeof(timestamp)); //Thoi diem nhan
  switch (parsed.type){ //Chon theo loai dong
    case PROTOCOL_LINE_DATA: //Du lieu do
      build_sensor_name(from_simulation, parsed.measurement.sensor_name, sensor, sizeof(sensor)); //Mo phong thi luu "SIMULATION <ten>"
      track_sequence(sensor, parsed.measurement.sequence); //Dem mat dong truoc khi kiem tra pham vi, dong vo ly van den noi
      handle_measurement(&parsed.measurement, sensor, timestamp, line); //Kiem tra pham vi, luu DB, hien thi, ve do thi, refresh_statistics hien Lost lines
      break; //Het DATA
    case PROTOCOL_LINE_CHECKSUM_ERROR: //Dong co khung nhung sai checksum hoac sai khung
      checksum_error_count++; //Dem dong sai checksum
      snprintf(text, sizeof(text), "Checksum error: %.300s", parsed.message); //Chi tiet, vi du "Checksum 2E, calculated 2D"
      log_append(DIRECTION_INFORMATION, text); //Ghi log
      record_rejected(timestamp, line, CHECKSUM_REJECTED_REASON); //Luu vao rejected_measurements voi ly do "checksum"
      break; //Het dong sai checksum
    case PROTOCOL_LINE_INVALID_DATA: //Dong DATA hoac MESH sai cu phap
      if (strncmp(line, "$MESH,", 6)==0){ //6 = do dai "$MESH,", dong thong ke mesh sai
        snprintf(reason, sizeof(reason), "Malformed MESH line: %.80s", parsed.message); //Ly do tu bo phan tich, vi du "Invalid LOSS value"
      } else { //Dong DATA sai
        snprintf(reason, sizeof(reason), "Malformed DATA line: %.80s", parsed.message); //Ly do tu bo phan tich
      } //Het phan loai dong sai
      record_rejected(timestamp, line, reason); //Luu vao rejected_measurements
      break; //Het dong sai cu phap
    case PROTOCOL_LINE_MESH_STATISTICS: //Thong ke mang mesh moi 10 s
      handle_mesh_statistics(&parsed.mesh_statistics, timestamp); //Luu mesh_statistics, cap nhat khung Mesh network
      break; //Het MESH
    case PROTOCOL_LINE_CONFIGURATION: //Cau hinh
      save_event(DIRECTION_RECEIVE, line); //Luu su kien
      if (strcmp(pending_command, PROTOCOL_GET_CONFIGURATION_TEXT)==0){ //Dang cho tra loi GET CONFIG
        stop_waiting_for_response(); //CONFIG la tra loi cua GET CONFIG
      } //Het kiem tra lenh dang cho
      handle_configuration(&parsed.configuration); //Hien cau hinh
      break; //Het CONFIG
    case PROTOCOL_LINE_OK: //Lenh SET thanh cong
      save_event(DIRECTION_RECEIVE, line); //Luu su kien
      stop_waiting_for_response(); //Lenh dang cho da duoc tra loi
      snprintf(text, sizeof(text), "Board accepted %s", parsed.message); //Thong bao
      set_status_message(text); //Hien len
      if (strcmp(parsed.message, PROTOCOL_RESET_ACCEPTED_TEXT)==0){ //Board da tra cau hinh ve mac dinh va luu flash
        reset_sequence_tracking(); //Che do cam bien co the doi ve ALL
        configuration_reset_pending = true; //Dong CONFIG firmware gui ngay sau se ghi de o nhap
        log_append(DIRECTION_INFORMATION, "Board configuration reset to defaults, waiting for CONFIG"); //Ghi log
        break; //Firmware tu gui CONFIG, khong can GET CONFIG
      } //Het kiem tra OK,RESET
      if ((strcmp(parsed.message, PROTOCOL_TEST_FORGED_TEXT)==0) || (strcmp(parsed.message, PROTOCOL_TEST_REPLAY_TEXT)==0)){ //Board bat dau phat goi tan cong, cau hinh khong doi
        snprintf(text, sizeof(text), "Board accepted %s: attack packets are sent in the next measurement cycles, the receiver should reject them", parsed.message); //Thong bao
        set_status_message(text); //Hien len
        log_append(DIRECTION_INFORMATION, text); //Ghi log
        break; //Khong can GET CONFIG
      } //Het kiem tra OK,TEST
      if (strcmp(parsed.message, "SENSOR")==0){ //Vua doi cam bien
        reset_sequence_tracking(); //Cam bien vua bat lai se nhay sequence ma khong phai mat dong
      } //Het kiem tra OK,SENSOR
      send_command(PROTOCOL_GET_CONFIGURATION_TEXT); //Hoi lai cau hinh de khung Board configuration dung voi board
      break; //Het OK
    case PROTOCOL_LINE_ERROR: //Board bao loi
      if ((strcmp(parsed.message, BOARD_CHECKSUM_ERROR_TEXT)==0) && (retry_after_checksum_error())){ //Board nhan lenh vua gui bi sai checksum, da gui lai
        save_event(DIRECTION_RECEIVE, line); //Luu su kien
        break; //Khong bao loi chung
      } //Het kiem tra ERROR,CHECKSUM
      handle_board_message(&parsed, line, from_simulation); //Cap nhat cam bien va thanh trang thai
      break; //Het ERROR
    case PROTOCOL_LINE_STATUS: //Board bao trang thai
      handle_board_message(&parsed, line, from_simulation); //Cap nhat cam bien va thanh trang thai
      break; //Het STATUS
    default: //Khong xay ra vi protocol_parse_line da tra false
      break; //Khong lam gi
  } //Het switch loai dong
} //Het ham handle_received_line

static bool is_line_current(WPARAM source){ //Dong trong hang doi co thuoc nguon dang hoat dong khong
  if (source==LINE_SOURCE_SIMULATION){ //Dong cua bo mo phong
    return simulation_is_running(); //Da tat mo phong thi bo dong con sot
  } //Het kiem tra mo phong
  return (serial_port_is_open()) && (source==serial_port_session()); //Dong cua lan ket noi cu thi bo
} //Het ham is_line_current

static void disconnect_serial(const char *reason){ //Dong cong va cap nhat giao dien
  serial_port_close(); //Dung thread doc, dong cong
  stop_waiting_for_response(); //Khong con board de tra loi
  set_status_text(STATUS_PART_CONNECTION, "Disconnected"); //Trang thai
  log_append(DIRECTION_INFORMATION, reason); //Ghi log
  update_connection_controls(); //Doi nut
} //Het ham disconnect_serial

static void stop_reconnect(const char *reason){ //Dung thu ket noi lai
  KillTimer(main_window, TIMER_RECONNECT); //Dung timer 2 s
  reconnect_active = false; //Het thu lai
  if (reason!=NULL){ //Nguoi dung dung
    set_status_text(STATUS_PART_CONNECTION, "Disconnected"); //Trang thai
    set_status_message(reason); //Thong bao
    log_append(DIRECTION_INFORMATION, reason); //Ghi log
  } //Het kiem tra ly do
  update_connection_controls(); //Doi nut
} //Het ham stop_reconnect

static void start_reconnect(const char *port_name){ //Bat dau thu mo lai cung cong moi 2 s
  char text[STATUS_TEXT_LENGTH]; //Thong bao

  snprintf(reconnect_port_name, sizeof(reconnect_port_name), "%s", port_name); //Nho cong can mo lai
  reconnect_attempt = 0; //Chua thu lan nao
  if (SetTimer(main_window, TIMER_RECONNECT, RECONNECT_INTERVAL_MILLISECONDS, NULL)==0){ //Tao timer loi
    set_status_error("SetTimer failed, cannot reconnect automatically"); //Bao loi
    return; //Khong thu lai
  } //Het kiem tra SetTimer
  reconnect_active = true; //Dang thu lai
  snprintf(text, sizeof(text), "Auto reconnect: retrying %s every %d s", reconnect_port_name, RECONNECT_INTERVAL_MILLISECONDS/1000); //Thong bao
  set_status_text(STATUS_PART_CONNECTION, "Reconnecting..."); //Trang thai
  log_append(DIRECTION_INFORMATION, text); //Ghi log
  update_connection_controls(); //Nut thanh Disconnect de dung thu lai
} //Het ham start_reconnect

static void reconnect_tick(void){ //TIMER_RECONNECT het han, thu mo lai cong
  char error_text[STATUS_TEXT_LENGTH]; //Loi mo cong
  char text[STATUS_TEXT_LENGTH]; //Thong bao

  if (reconnect_active==false){ //Timer con sot sau khi dung
    KillTimer(main_window, TIMER_RECONNECT); //Dung han
    return; //Khong thu
  } //Het kiem tra trang thai
  reconnect_attempt++; //Them 1 lan thu
  snprintf(text, sizeof(text), "Reconnecting... (attempt %d)", reconnect_attempt); //Trang thai
  set_status_text(STATUS_PART_CONNECTION, text); //Hien len thanh trang thai
  if (serial_port_open(reconnect_port_name, main_window, error_text, sizeof(error_text))==false){ //Cong chua co lai, vi du chua cam USB
    snprintf(text, sizeof(text), "Reconnecting to %s... (attempt %d): %.300s", reconnect_port_name, reconnect_attempt, error_text); //Kem ly do
    log_append(DIRECTION_INFORMATION, text); //Ghi log
    return; //2 s sau thu tiep
  } //Het kiem tra mo cong
  stop_reconnect(NULL); //Mo duoc, dung timer
  snprintf(connected_port_name, sizeof(connected_port_name), "%s", reconnect_port_name); //Cong dang ket noi
  snprintf(text, sizeof(text), "Connected to %s (115200 8N1)", connected_port_name); //Trang thai
  set_status_text(STATUS_PART_CONNECTION, text); //Hien len
  snprintf(text, sizeof(text), "Reconnected to %s after %d attempt(s)", connected_port_name, reconnect_attempt); //Thong bao
  set_status_message(text); //Hien len
  log_append(DIRECTION_INFORMATION, text); //Ghi log
  reset_sequence_tracking(); //Dong mat trong luc rut cap khong tinh la mat tren duong truyen
  known_sensor_mode = PROTOCOL_SENSOR_MODE_COUNT; //Cho CONFIG moi
  forget_advertising_mode(); //Cho CONFIG moi de biet BLE
  send_command(PROTOCOL_GET_CONFIGURATION_TEXT); //Hoi lai cau hinh ngay sau khi ket noi lai
} //Het ham reconnect_tick

static void connect_or_disconnect(void){ //Xu ly nut Connect/Disconnect
  char port_name[SERIAL_PORT_NAME_MAXIMUM_LENGTH]; //Cong dang chon
  char error_text[STATUS_TEXT_LENGTH]; //Chuoi loi
  char text[STATUS_TEXT_LENGTH]; //Chuoi thong bao

  if (reconnect_active){ //Dang thu ket noi lai
    stop_reconnect("Reconnect cancelled by user"); //Nguoi dung bam Disconnect
    return; //Xong
  } //Het truong hop dang thu lai
  if (serial_port_is_open()){ //Dang ket noi
    disconnect_serial("Disconnected by user"); //Ngat, khong tu ket noi lai
    set_status_message("Disconnected"); //Thong bao
    return; //Xong
  } //Het truong hop ngat
  if (get_combo_text(combo_port, port_name, sizeof(port_name))==false){ //Chua chon cong
    set_status_error("No COM port selected. Plug in the board and press Refresh"); //Bao loi
    return; //Khong ket noi
  } //Het kiem tra chon cong
  if (serial_port_open(port_name, main_window, error_text, sizeof(error_text))==false){ //Mo cong loi
    set_status_error(error_text); //Bao loi
    log_append(DIRECTION_INFORMATION, error_text); //Ghi log
    return; //That bai
  } //Het kiem tra mo cong
  snprintf(connected_port_name, sizeof(connected_port_name), "%s", port_name); //Nho cong de ket noi lai khi mat
  snprintf(text, sizeof(text), "Connected to %s (115200 8N1)", port_name); //Thong bao
  set_status_text(STATUS_PART_CONNECTION, text); //Trang thai
  set_status_message(text); //Thong bao
  log_append(DIRECTION_INFORMATION, text); //Ghi log
  update_connection_controls(); //Doi nut thanh Disconnect
  reset_sequence_tracking(); //Dong DATA dau tien chi lam moc
  known_sensor_mode = PROTOCOL_SENSOR_MODE_COUNT; //Board moi, chua biet che do
  forget_advertising_mode(); //Board moi, chua biet BLE
  reset_mesh_panel(); //Thong ke mesh cua nguon cu khong con dung
  send_command(PROTOCOL_GET_CONFIGURATION_TEXT); //Hoi cau hinh ngay sau khi ket noi
} //Het ham connect_or_disconnect

static void handle_serial_disconnected(WPARAM session, DWORD error_code){ //Thread doc bao cong loi, vi du rut cap, khong do nguoi dung
  char error_text[STATUS_TEXT_LENGTH]; //Noi dung loi
  char text[STATUS_TEXT_LENGTH]; //Thong bao

  if ((serial_port_is_open()==false) || (session!=serial_port_session())){ //Thong bao cua lan ket noi cu
    return; //Bo qua
  } //Het kiem tra phien
  serial_port_format_error(error_code, error_text, sizeof(error_text)); //Doi ma loi sang chuoi
  snprintf(text, sizeof(text), "Connection lost: %.400s", error_text); //Thong bao, gioi han do dai noi dung loi
  disconnect_serial(text); //Dong cong, cap nhat giao dien
  if (is_auto_reconnect_enabled()){ //Nguoi dung de bat Auto reconnect
    start_reconnect(connected_port_name); //Thu lai cung cong moi 2 s
    set_status_error(text); //Bao loi mat ket noi
    return; //Khong doc lai danh sach cong de giu ten cong tren ComboBox
  } //Het kiem tra tu ket noi lai
  set_status_error(text); //Bao loi
  refresh_port_list(); //Cong vua rut co the da bien mat
  set_status_error(text); //refresh_port_list ghi de thong bao nen ghi lai loi
} //Het ham handle_serial_disconnected

static void set_simulation_mode(bool enabled){ //Bat tat che do mo phong
  stop_waiting_for_response(); //Lenh dang cho thuoc nguon cu
  reset_sequence_tracking(); //Sequence cua bo mo phong va board that khong lien quan
  known_sensor_mode = PROTOCOL_SENSOR_MODE_COUNT; //Cho CONFIG cua nguon moi
  forget_advertising_mode(); //Cho CONFIG cua nguon moi de biet BLE
  reset_mesh_panel(); //Thong ke mesh cua nguon cu khong con dung
  if (enabled){ //Bat
    clear_sensor_rows(); //Khung Latest measurement chi hien cam bien gia
    set_status_text(STATUS_PART_BOARD, ""); //Xoa trang thai board that
    if (simulation_start(main_window)==false){ //Tao timer loi
      SendMessage(check_simulation, BM_SETCHECK, BST_UNCHECKED, 0); //Bo dau tick
      set_status_error("SetTimer failed, simulation not started"); //Bao loi
    } else { //Thanh cong
      set_status_text(STATUS_PART_CONNECTION, "Simulation mode"); //Trang thai
      if (SendMessage(check_simulate_mesh, BM_GETCHECK, 0, 0)==BST_CHECKED){ //Mo phong ca mesh_server
        set_status_message("Simulation started with mesh server, sensors stored as " SIMULATION_SENSOR_PREFIX "MESH_DHT22 and " SIMULATION_SENSOR_PREFIX "MESH_AHT20"); //Thong bao
      } else { //Chi sensor_node
        set_status_message("Simulation started, sensors stored as " SIMULATION_SENSOR_PREFIX "DHT22 and " SIMULATION_SENSOR_PREFIX "AHT20"); //Thong bao
      } //Het kiem tra mesh
      log_append(DIRECTION_INFORMATION, "Simulation mode started"); //Ghi log
    } //Het kiem tra bat mo phong
  } else { //Tat
    simulation_stop(); //Dung tao du lieu va huy timer
    clear_sensor_rows(); //Bo cac dong cam bien gia
    set_status_text(STATUS_PART_BOARD, ""); //Xoa trang thai board gia
    set_status_text(STATUS_PART_CONNECTION, "Disconnected"); //Trang thai
    set_status_message("Simulation stopped"); //Thong bao
    log_append(DIRECTION_INFORMATION, "Simulation mode stopped"); //Ghi log
  } //Het chon bat tat
  update_connection_controls(); //Bat tat nut theo trang thai moi
  refresh_statistics(); //Khung so sanh doi sang cap cam bien gia hoac that
} //Het ham set_simulation_mode

static void set_mesh_simulation(bool enabled){ //Checkbox Simulate mesh server
  if (simulation_set_mesh_server(enabled)==false){ //Tao timer loi
    SendMessage(check_simulate_mesh, BM_SETCHECK, BST_UNCHECKED, 0); //Bo dau tick
    set_status_error("SetTimer failed, mesh server simulation not started"); //Bao loi
    return; //That bai
  } //Het kiem tra bat
  if (simulation_is_running()==false){ //Chua mo phong, ap dung khi bat Simulation mode
    if (enabled){ //Bat truoc
      set_status_message("Mesh server will be simulated when Simulation mode starts"); //Thong bao
    } else { //Tat
      set_status_message("Mesh server simulation turned off"); //Thong bao
    } //Het chon thong bao
    return; //Xong
  } //Het kiem tra mo phong
  clear_sensor_rows(); //Ten cam bien doi giua DHT22 va MESH_DHT22
  reset_sequence_tracking(); //Sequence cua ten moi bat dau lai
  if (enabled){ //Bat
    reset_mesh_panel(); //mesh_server gia bat dau lai tu 0, tat thi giu so cu de sau 30 s hien "Mesh data stale"
    set_status_message("Mesh server simulation started: MESH line every 10 s, sensors " SIMULATION_SENSOR_PREFIX "MESH_DHT22 and " SIMULATION_SENSOR_PREFIX "MESH_AHT20"); //Thong bao
    log_append(DIRECTION_INFORMATION, "Mesh server simulation started"); //Ghi log
  } else { //Tat
    set_status_message("Mesh server simulation stopped, sensors " SIMULATION_SENSOR_PREFIX "DHT22 and " SIMULATION_SENSOR_PREFIX "AHT20"); //Thong bao
    log_append(DIRECTION_INFORMATION, "Mesh server simulation stopped"); //Ghi log
  } //Het chon bat tat
} //Het ham set_mesh_simulation

static bool ask_csv_file_path(const char *prefix, char *file_path, size_t size){ //Hop thoai luu file CSV, ten mac dinh <prefix>_<ngay>_<gio>.csv, false neu huy hoac loi
  OPENFILENAME dialog; //Thong so hop thoai luu file
  SYSTEMTIME now; //Thoi gian dat ten file mac dinh
  char text[STATUS_TEXT_LENGTH]; //Thong bao loi
  DWORD dialog_error; //Ma loi hop thoai

  GetLocalTime(&now); //Gio hien tai
  snprintf(file_path, size, "%s_%04u%02u%02u_%02u%02u%02u.csv", prefix, (unsigned int)now.wYear, (unsigned int)now.wMonth, (unsigned int)now.wDay, (unsigned int)now.wHour, (unsigned int)now.wMinute, (unsigned int)now.wSecond); //Ten mac dinh khong trung
  memset(&dialog, 0, sizeof(dialog)); //Xoa cau truc
  dialog.lStructSize = sizeof(dialog); //Windows bat buoc dien kich thuoc
  dialog.hwndOwner = main_window; //Hop thoai thuoc cua so chinh
  dialog.lpstrFilter = "CSV files (*.csv)\0*.csv\0All files (*.*)\0*.*\0"; //Bo loc loai file, ket thuc bang 2 ky tu 0
  dialog.lpstrFile = file_path; //Bo dem nhan duong dan
  dialog.nMaxFile = (DWORD)size; //Kich thuoc bo dem
  dialog.lpstrDefExt = "csv"; //Tu them duoi .csv
  dialog.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR; //Hoi khi ghi de, khong doi thu muc lam viec
  if (GetSaveFileName(&dialog)==FALSE){ //Nguoi dung huy hoac loi
    dialog_error = CommDlgExtendedError(); //0 la nguoi dung bam Cancel
    if (dialog_error!=0){ //Loi that
      snprintf(text, sizeof(text), "Save dialog failed (code %lu)", (unsigned long)dialog_error); //Mo ta loi
      set_status_error(text); //Bao loi
    } //Het kiem tra loi hop thoai
    return false; //Khong xuat
  } //Het kiem tra hop thoai
  return true; //Da chon file
} //Het ham ask_csv_file_path

static void export_csv(void){ //Xuat khoang dang chon ra file CSV
  char file_path[MAX_PATH]; //Duong dan file
  char sensor_buffer[DATABASE_SENSOR_NAME_LENGTH]; //Ten cam bien dang chon
  char text[STATUS_TEXT_LENGTH + MAX_PATH]; //Thong bao
  const char *sensor = selected_sensor(sensor_buffer, sizeof(sensor_buffer)); //NULL la tat ca
  long long exported_count = 0; //So dong da xuat

  if (ask_csv_file_path("measurements", file_path, sizeof(file_path))==false){ //Nguoi dung huy hoac loi
    return; //Khong xuat
  } //Het kiem tra hop thoai
  if (database_export_csv(file_path, selected_range_modifier(), sensor, &exported_count)==false){ //Xuat loi
    set_status_error(database_last_error()); //Bao loi
    return; //That bai
  } //Het kiem tra xuat
  snprintf(text, sizeof(text), "Exported %lld rows to %s", exported_count, file_path); //Thong bao
  set_status_message(text); //Hien len
  log_append(DIRECTION_INFORMATION, text); //Ghi log
} //Het ham export_csv

static void export_mesh_csv(void){ //Xuat bang mesh_statistics trong khoang dang chon ra file CSV
  char file_path[MAX_PATH]; //Duong dan file
  char text[STATUS_TEXT_LENGTH + MAX_PATH]; //Thong bao
  long long exported_count = 0; //So dong da xuat

  if (ask_csv_file_path("mesh_statistics", file_path, sizeof(file_path))==false){ //Nguoi dung huy hoac loi
    return; //Khong xuat
  } //Het kiem tra hop thoai
  if (database_export_mesh_csv(file_path, selected_range_modifier(), &exported_count)==false){ //Xuat loi
    set_status_error(database_last_error()); //Bao loi
    return; //That bai
  } //Het kiem tra xuat
  snprintf(text, sizeof(text), "Exported %lld mesh rows (%s) to %s", exported_count, selected_range_label(), file_path); //Thong bao
  set_status_message(text); //Hien len
  log_append(DIRECTION_INFORMATION, text); //Ghi log
} //Het ham export_mesh_csv

static void open_database(void){ //Mo measurements.db canh file .exe
  char path[DATABASE_PATH_MAXIMUM_LENGTH]; //Duong dan UTF-8
  char text[VALUE_TEXT_LENGTH]; //Thong bao

  if ((database_build_default_path(path, sizeof(path))==false) || (database_open(path)==false)){ //Loi tao duong dan hoac mo DB
    set_status_error(database_last_error()); //Bao loi, ung dung van chay nhung khong luu
    log_append(DIRECTION_INFORMATION, database_last_error()); //Ghi log
    return; //That bai
  } //Het kiem tra mo DB
  snprintf(database_file_path, sizeof(database_file_path), "%s", path); //Thread dong bo mo ket noi rieng den cung file
  snprintf(text, sizeof(text), "Database: %s (schema version %d)", DATABASE_FILE_NAME, DATABASE_SCHEMA_VERSION); //Chi hien ten file, duong dan day du qua dai cho khung log
  log_append(DIRECTION_INFORMATION, text); //Ghi log
  if (database_upgrade_message()[0]!='\0'){ //Vua nang cap DB cu
    log_append(DIRECTION_INFORMATION, database_upgrade_message()); //Ghi lai da them cot, xoa bao nhieu ban ghi trung
  } //Het kiem tra nang cap
} //Het ham open_database

static void erase_background(HDC device_context){ //To nen cua so chinh, bo qua vung control lon tu ve de khong nhap nhay khi doi kich thuoc
  HWND large_controls[4]; //Control tu ve toan bo vung cua minh
  RECT client; //Vung client cua so chinh
  RECT child; //Vung 1 control con
  int index; //Chi so control

  large_controls[0] = chart_window; //Do thi
  large_controls[1] = list_history; //Bang lich su
  large_controls[2] = edit_log; //Khung log
  large_controls[3] = list_rejected; //Bang dong bi loai
  for (index = 0; index<4; index++){ //Loai tung control khoi vung to
    if ((large_controls[index]!=NULL) && (IsWindowVisible(large_controls[index]))){ //Control da tao va dang hien, control an thi phai to nen cho vung do
      GetWindowRect(large_controls[index], &child); //Toa do man hinh
      MapWindowPoints(NULL, main_window, (POINT *)&child, 2); //Doi sang toa do client cua so chinh
      ExcludeClipRect(device_context, child.left, child.top, child.right, child.bottom); //Khong to len control nay
    } //Het kiem tra control
  } //Het vong lap control
  GetClientRect(main_window, &client); //Toan vung client
  FillRect(device_context, &client, GetSysColorBrush(COLOR_BTNFACE)); //To mau nen hop thoai, ca ben trong groupbox
} //Het ham erase_background

static void discard_pending_lines(void){ //Giai phong cac dong con trong hang doi khi dong cua so, tranh ro ri bo nho
  MSG pending; //Thong diep con cho

  while (PeekMessage(&pending, main_window, WM_APP_SERIAL_LINE, WM_APP_SERIAL_LINE, PM_REMOVE)){ //Lay tung thong diep dong
    free((char *)pending.lParam); //Giai phong chuoi malloc
  } //Het vong lap hang doi
} //Het ham discard_pending_lines

static void set_text_if_changed(HWND control, const char *text){ //Chi doi chu khi khac de khong nhap nhay
  char current[STATUS_TEXT_LENGTH]; //Chu dang hien

  GetWindowText(control, current, sizeof(current)); //Chu cu
  if (strcmp(current, text)!=0){ //Khac
    SetWindowText(control, text); //Cap nhat
  } //Het kiem tra
} //Het ham set_text_if_changed

static bool is_cloud_logged_in(void){ //Thread dong bo dang co phien dang nhap
  return cloud_last_status.email[0]!='\0'; //Email rong la chua dang nhap
} //Het ham is_cloud_logged_in

static void update_cloud_status_line(void){ //Dong trang thai, dem nguoc khi Offline, goi moi giay
  char text[STATUS_TEXT_LENGTH]; //Chuoi hien thi
  ULONGLONG now = GetTickCount64(); //Bay gio
  unsigned long remaining; //So giay con lai

  if (cloud_last_status.state==CLOUD_STATE_OFFLINE){ //Dang cho thu lai
    remaining = 0; //Mac dinh het gio
    if (cloud_retry_deadline>now){ //Con thoi gian
      remaining = (unsigned long)((cloud_retry_deadline - now + 999)/1000); //Lam tron len
    } //Het kiem tra
    if (remaining>0){ //Con dem nguoc
      snprintf(text, sizeof(text), "Status: Offline - retry in %lu s", remaining); //Vi du "Offline - retry in 20 s"
    } else { //Dang thu
      snprintf(text, sizeof(text), "Status: Offline - retrying..."); //Thread dang gui lai
    } //Het kiem tra con lai
  } else { //Trang thai khac
    snprintf(text, sizeof(text), "Status: %s", cloud_state_text(cloud_last_status.state)); //Vi du "Status: Online"
  } //Het kiem tra Offline
  set_text_if_changed(value_cloud_status, text); //Cap nhat
} //Het ham update_cloud_status_line

static void update_cloud_controls(void){ //Ghi 4 dong chu khung Cloud va bat tat nut
  char text[STATUS_TEXT_LENGTH]; //Chuoi hien thi
  bool logged_in = is_cloud_logged_in(); //Co phien

  update_cloud_status_line(); //Dong trang thai
  if (logged_in){ //Da dang nhap
    snprintf(text, sizeof(text), "Account: %.200s    Device: %s", cloud_last_status.email, cloud_settings_current.device_id); //Email va thiet bi
  } else { //Chua dang nhap
    snprintf(text, sizeof(text), "Account: -    Device: %s", cloud_settings_current.device_id); //Chi thiet bi
  } //Het kiem tra dang nhap
  set_text_if_changed(value_cloud_account, text); //Cap nhat
  if (cloud_last_status.counts_valid){ //Doc duoc SQLite
    snprintf(text, sizeof(text), "Pending: %lld    Synced: %lld    Rejected by cloud: %lld", cloud_last_status.counts.pending, cloud_last_status.counts.synced, cloud_last_status.counts.rejected); //So ban ghi theo trang thai
  } else { //Khong doc duoc
    snprintf(text, sizeof(text), "Pending: -    Synced: -    Rejected by cloud: -"); //Dau gach
  } //Het kiem tra so ban ghi
  set_text_if_changed(value_cloud_counts, text); //Cap nhat
  snprintf(text, sizeof(text), "Last sync: %s", (cloud_last_status.last_sync[0]!='\0') ? cloud_last_status.last_sync : "-"); //Lan gui thanh cong cuoi
  set_text_if_changed(value_cloud_last_sync, text); //Cap nhat
  EnableWindow(button_cloud_sync, (cloud_thread_running) && (logged_in)); //Sync now can phien
  EnableWindow(button_cloud_verify, (cloud_thread_running) && (logged_in)); //Verify can phien
  EnableWindow(button_cloud_download, (cloud_thread_running) && (logged_in)); //Download can phien
  EnableWindow(button_cloud_settings, cloud_thread_running); //Thread khong chay thi khong dung duoc cloud
  InvalidateRect(value_cloud_status, NULL, TRUE); //Ve lai de doi mau chu
} //Het ham update_cloud_controls

static bool cloud_status_color(HWND control, COLORREF *color){ //Mau chu dong trang thai cloud
  if (control!=value_cloud_status){ //Khong phai dong trang thai
    return false; //Mau mac dinh
  } //Het kiem tra control
  switch (cloud_last_status.state){ //Chon theo trang thai
    case CLOUD_STATE_ONLINE: //Binh thuong
    case CLOUD_STATE_SYNCING: //Dang gui
      *color = COLOR_CLOUD_ONLINE; //Xanh
      return true; //Dung mau rieng
    case CLOUD_STATE_OFFLINE: //Mat mang
    case CLOUD_STATE_LOGIN_REQUIRED: //Can dang nhap
      *color = COLOR_CLOUD_PROBLEM; //Do
      return true; //Dung mau rieng
    default: //Not configured, Logging in
      return false; //Mau mac dinh
  } //Het switch trang thai
} //Het ham cloud_status_color

static void handle_cloud_status(const cloud_status_t *status){ //WM_APP_CLOUD_STATUS tu thread dong bo
  cloud_state_t previous_state = cloud_last_status.state; //Trang thai truoc

  char text[STATUS_TEXT_LENGTH]; //Thong bao thanh trang thai

  cloud_last_status = *status; //Luu ban sao
  if (status->state==CLOUD_STATE_OFFLINE){ //Dang cho thu lai
    cloud_retry_deadline = GetTickCount64() + (ULONGLONG)status->retry_seconds*1000; //Moc dem nguoc
    if (previous_state!=CLOUD_STATE_OFFLINE){ //Vua mat mang
      set_status_message("Cloud offline, data kept in SQLite and uploaded later"); //Thanh trang thai
    } //Het kiem tra vua mat mang
    cloud_was_offline = true; //Nho de bao khi co mang lai
  } else if (status->state==CLOUD_STATE_ONLINE){ //Gui xong, khong con loi
    if (cloud_was_offline){ //Truoc do mat mang, trang thai di Offline -> Syncing -> Online
      log_append(DIRECTION_CLOUD, "Cloud back online, offline queue uploaded"); //Ghi log
      set_status_message("Cloud back online"); //Thanh trang thai
      cloud_was_offline = false; //Da bao
    } else if (previous_state==CLOUD_STATE_LOGGING_IN){ //Vua dang nhap xong
      snprintf(text, sizeof(text), "Cloud login OK: %.200s", status->email); //Thong bao
      set_status_message(text); //Thanh trang thai
    } //Het kiem tra chuyen trang thai
  } else if (status->state==CLOUD_STATE_LOGIN_REQUIRED){ //Can dang nhap
    if (previous_state==CLOUD_STATE_LOGGING_IN){ //Dang nhap that bai, ly do da ghi log
      set_status_message("Cloud login failed, see the log for the reason"); //Thanh trang thai
    } else if ((previous_state==CLOUD_STATE_ONLINE) || (previous_state==CLOUD_STATE_SYNCING) || (previous_state==CLOUD_STATE_OFFLINE)){ //Mat phien, khong bao luc khoi dong
      set_status_message("Cloud session expired: press Cloud settings and Login"); //Thanh trang thai
    } //Het kiem tra trang thai truoc
    cloud_was_offline = false; //Khong con hang doi dang cho mang
  } //Het kiem tra trang thai
  update_cloud_controls(); //Cap nhat khung Cloud
} //Het ham handle_cloud_status

static void handle_cloud_verify_result(const cloud_verify_result_t *result){ //WM_APP_CLOUD_VERIFY_RESULT: ghi log tung ngay roi hien bang
  char text[STATUS_TEXT_LENGTH]; //Dong log
  int mismatch_count = 0; //So ngay lech
  int day; //Chi so ngay

  for (day = 0; day<CLOUD_VERIFY_DAY_COUNT; day++){ //Moi ngay
    if (result->days[day].cloud_count<0){ //Khong doc duoc cloud
      continue; //Bo qua
    } //Het kiem tra
    if (result->days[day].cloud_count!=result->days[day].local_count){ //Lech
      mismatch_count++; //Dem
    } //Het kiem tra lech
    snprintf(text, sizeof(text), "Verify %s: local %lld, cloud %lld, %s", result->days[day].day, result->days[day].local_count, result->days[day].cloud_count, (result->days[day].cloud_count==result->days[day].local_count) ? "OK" : "MISMATCH"); //1 dong moi ngay
    log_append(DIRECTION_CLOUD, text); //Ghi log
  } //Het vong lap ngay
  if (result->success){ //Du 7 ngay
    snprintf(text, sizeof(text), "Verify cloud (device %s): %d of %d day(s) mismatch", result->device_id, mismatch_count, CLOUD_VERIFY_DAY_COUNT); //Tong ket
  } else { //Loi
    snprintf(text, sizeof(text), "Verify cloud failed: %.400s", result->error); //Ly do
  } //Het kiem tra ket qua
  log_append(DIRECTION_CLOUD, text); //Ghi log
  set_status_message(text); //Thanh trang thai
  if (cloud_dialog_open){ //Dang mo hop thoai khac
    return; //Chi ghi log, khong mo chong hop thoai
  } //Het kiem tra hop thoai
  cloud_dialog_open = true; //Danh dau
  cloud_verify_dialog_show(main_window, font_normal, screen_dpi, result); //Bang ket qua
  cloud_dialog_open = false; //Da dong
} //Het ham handle_cloud_verify_result

static void handle_cloud_download_result(const cloud_download_result_t *result){ //WM_APP_CLOUD_DOWNLOAD_RESULT: ghi log roi hien cua so ListView
  char text[STATUS_TEXT_LENGTH]; //Dong log

  if (result->success){ //Tai thanh cong
    snprintf(text, sizeof(text), "Downloaded %d row(s) from cloud (device %s, %s, %s)", result->row_count, result->device_id, result->filter.range_label, (result->filter.sensor[0]!='\0') ? result->filter.sensor : "all sensors"); //Tom tat
  } else { //Loi
    snprintf(text, sizeof(text), "Download from cloud failed: %.400s", result->error); //Ly do
  } //Het kiem tra ket qua
  log_append(DIRECTION_CLOUD, text); //Ghi log
  set_status_message(text); //Thanh trang thai
  if (cloud_dialog_open){ //Dang mo hop thoai khac
    return; //Chi ghi log
  } //Het kiem tra hop thoai
  cloud_dialog_open = true; //Danh dau
  cloud_download_dialog_show(main_window, font_normal, screen_dpi, result); //Cua so ListView
  cloud_dialog_open = false; //Da dong
} //Het ham handle_cloud_download_result

static void open_cloud_settings(void){ //Nut Cloud settings: sua cau hinh, luu file, dang nhap neu bam Login
  cloud_settings_t edited = cloud_settings_current; //Ban sao de sua
  char password[CLOUD_PASSWORD_LENGTH]; //Mat khau, chi giu trong bo nho
  char error_text[CLOUD_ERROR_TEXT_LENGTH]; //Loi ghi file
  char text[STATUS_TEXT_LENGTH]; //Thong bao
  cloud_settings_dialog_result_t result; //Nut da bam

  if (cloud_dialog_open){ //Dang mo hop thoai khac
    return; //Khong mo chong
  } //Het kiem tra
  cloud_dialog_open = true; //Danh dau
  result = cloud_settings_dialog_show(main_window, font_normal, screen_dpi, &edited, password, sizeof(password)); //Hop thoai modal
  cloud_dialog_open = false; //Da dong
  if (result==CLOUD_SETTINGS_DIALOG_CANCELLED){ //Huy
    SecureZeroMemory(password, sizeof(password)); //Xoa cho chac
    return; //Khong doi gi
  } //Het kiem tra huy
  if (cloud_settings_save(&edited, error_text, sizeof(error_text))){ //Ghi cloud_settings.ini, khong co mat khau
    log_append(DIRECTION_CLOUD, "Cloud settings saved to " CLOUD_SETTINGS_FILE_NAME " (password not saved)"); //Ghi log
  } else { //Ghi loi, van dung cau hinh moi trong phien nay
    set_status_error(error_text); //Bao loi
    log_append(DIRECTION_CLOUD, error_text); //Ghi log
  } //Het kiem tra ghi file
  cloud_settings_current = edited; //Dung cau hinh moi
  cloud_sync_update_settings(&edited); //Bao thread, doi project hoac tai khoan thi phai dang nhap lai
  if (result==CLOUD_SETTINGS_DIALOG_LOGIN){ //Bam Login
    if (cloud_sync_login(password)){ //Gui yeu cau cho thread
      snprintf(text, sizeof(text), "Logging in to cloud as %.200s...", edited.email); //Thong bao
      set_status_message(text); //Hien len
      log_append(DIRECTION_CLOUD, text); //Ghi log
    } else { //Mat khau qua dai hoac thread khong chay
      set_status_error("Cannot start cloud login"); //Bao loi
    } //Het kiem tra gui yeu cau
  } //Het kiem tra Login
  SecureZeroMemory(password, sizeof(password)); //Xoa mat khau khoi stack, thread da co ban sao rieng
  update_cloud_controls(); //DeviceId co the da doi
} //Het ham open_cloud_settings

static void request_cloud_download(void){ //Nut Download from cloud: lay bo loc khoang thoi gian va cam bien cua khu History
  cloud_download_filter_t filter; //Bo loc
  char sensor_buffer[DATABASE_SENSOR_NAME_LENGTH]; //Ten cam bien dang chon
  const char *sensor = selected_sensor(sensor_buffer, sizeof(sensor_buffer)); //NULL la tat ca
  LRESULT index = SendMessage(combo_range, CB_GETCURSEL, 0, 0); //Khoang dang chon
  char text[STATUS_TEXT_LENGTH]; //Thong bao

  memset(&filter, 0, sizeof(filter)); //Xoa cau truc
  if ((index<0) || (index>=RANGE_OPTION_COUNT)){ //Chua chon
    index = RANGE_DEFAULT_INDEX; //Mac dinh
  } //Het kiem tra
  snprintf(filter.range_label, sizeof(filter.range_label), "%s", RANGE_OPTIONS[index].label); //Chu hien thi
  filter.range_seconds = RANGE_OPTIONS[index].seconds; //So giay, 0 la tat ca
  if (sensor!=NULL){ //Chon 1 cam bien
    snprintf(filter.sensor, sizeof(filter.sensor), "%s", sensor); //Ten cam bien
  } //Het kiem tra cam bien
  cloud_sync_request_download(&filter); //Gui yeu cau cho thread
  snprintf(text, sizeof(text), "Downloading from cloud: %s, %s...", filter.range_label, (sensor!=NULL) ? sensor : "all sensors"); //Thong bao
  set_status_message(text); //Hien len
} //Het ham request_cloud_download

static void start_cloud_sync(void){ //Doc cloud_settings.ini va tao thread dong bo
  char error_text[CLOUD_ERROR_TEXT_LENGTH]; //Loi doc cau hinh

  memset(&cloud_last_status, 0, sizeof(cloud_last_status)); //Chua co trang thai
  cloud_last_status.state = CLOUD_STATE_NOT_CONFIGURED; //Mac dinh
  if (cloud_settings_load(&cloud_settings_current, error_text, sizeof(error_text))==false){ //Khong lay duoc duong dan
    log_append(DIRECTION_CLOUD, error_text); //Ghi log, ung dung van chay khong co cloud
  } //Het kiem tra doc cau hinh
  if (database_file_path[0]=='\0'){ //DB khong mo duoc
    log_append(DIRECTION_CLOUD, "Cloud sync disabled: database is not open"); //Ghi log
    update_cloud_controls(); //Tat nut
    return; //Khong tao thread
  } //Het kiem tra DB
  cloud_thread_running = cloud_sync_start(main_window, database_file_path, &cloud_settings_current); //Tao thread
  if (cloud_thread_running==false){ //Tao loi
    set_status_error("Cannot start cloud sync thread"); //Bao loi
    log_append(DIRECTION_CLOUD, "Cannot start cloud sync thread"); //Ghi log
  } else if (cloud_settings_is_complete(&cloud_settings_current)){ //Da cau hinh
    log_append(DIRECTION_CLOUD, "Cloud sync ready, press Cloud settings and Login to start uploading"); //Huong dan
  } else { //Chua cau hinh
    log_append(DIRECTION_CLOUD, "Cloud not configured: press Cloud settings (data is kept in SQLite meanwhile)"); //Huong dan
  } //Het kiem tra tao thread
  update_cloud_controls(); //Khung Cloud
} //Het ham start_cloud_sync

static void discard_cloud_messages(void){ //Giai phong thong diep cloud con trong hang doi khi dong cua so
  MSG pending; //Thong diep con cho

  while (PeekMessage(&pending, main_window, WM_APP_CLOUD_STATUS, WM_APP_CLOUD_DOWNLOAD_RESULT, PM_REMOVE)){ //4 loai thong diep lien tiep
    free((void *)pending.lParam); //Moi loai deu la vung nho malloc
  } //Het vong lap hang doi
} //Het ham discard_cloud_messages

static void confirm_reset_configuration(void){ //Nut Reset config: hoi lai roi gui RESET CONFIG
  if (MessageBox(main_window, "Reset the board configuration (period, advertising, filter, sensors, LCD) to the factory defaults?", "Reset config", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2)!=IDYES){ //Mac dinh chon No de tranh bam nham
    return; //Khong gui
  } //Het kiem tra xac nhan
  if (send_command(PROTOCOL_RESET_CONFIGURATION_TEXT)){ //Gui co khung $RESET CONFIG*7F
    set_status_message("Sent: " PROTOCOL_RESET_CONFIGURATION_TEXT ", waiting for reply"); //Thong bao
  } //Het kiem tra gui
} //Het ham confirm_reset_configuration

static bool handle_create(HWND window){ //Xu ly WM_CREATE
  main_window = window; //Luu handle de cac ham khac dung
  if (create_fonts()==false){ //Tao font loi
    MessageBox(NULL, "Cannot create fonts", "Error", MB_ICONERROR); //Bao loi
    return false; //Huy tao cua so
  } //Het kiem tra font
  if (create_controls()==false){ //Tao control loi
    MessageBox(NULL, "Cannot create controls", "Error", MB_ICONERROR); //Bao loi
    return false; //Huy tao cua so
  } //Het kiem tra control
  set_status_text(STATUS_PART_CONNECTION, "Disconnected"); //Trang thai ban dau
  open_database(); //Mo DB
  update_status_records(); //Hien so ban ghi
  refresh_port_list(); //Nap cong COM
  refresh_sensor_list(); //Nap ten cam bien
  seed_live_points(); //Nap diem Live tu DB
  refresh_history(); //Nap bang, thong ke, do thi
  update_connection_controls(); //Bat tat nut
  start_cloud_sync(); //Thread dong bo Supabase
  if (SetTimer(window, TIMER_SENSOR_STATE, SENSOR_STATE_CHECK_MILLISECONDS, NULL)==0){ //Timer kiem tra "No data"
    set_status_error("SetTimer failed, sensor timeout check disabled"); //Bao loi, ung dung van chay
  } //Het kiem tra SetTimer
  return true; //Thanh cong
} //Het ham handle_create

static void handle_command(WORD identifier, WORD notification){ //Xu ly WM_COMMAND tu cac control
  HWND focused; //Control dang co con tro, dung cho phim Enter
  char port_name[SERIAL_PORT_NAME_MAXIMUM_LENGTH]; //Cong vua chon trong ComboBox

  switch (identifier){ //Chon theo control
    case IDOK: //Phim Enter, IsDialogMessage gui IDOK
      focused = GetFocus(); //O dang go
      if (focused==edit_period){ //Dang o o chu ky doc
        send_set_command(PROTOCOL_PARAMETER_PERIOD, edit_period, "Period"); //Gui SET PERIOD
      } else if (focused==edit_advertising){ //Dang o o quang ba
        send_set_command(PROTOCOL_PARAMETER_ADVERTISING, edit_advertising, "Advertising interval"); //Gui SET ADV
      } else if (focused==edit_filter){ //Dang o o so mau loc
        send_set_command(PROTOCOL_PARAMETER_FILTER, edit_filter, "Filter window"); //Gui SET FILTER
      } else if (focused==combo_sensor_mode){ //Dang o ComboBox Sensors
        send_mode_command(true); //Gui SET SENSOR
      } else if (focused==combo_display_mode){ //Dang o ComboBox LCD display
        send_mode_command(false); //Gui SET DISPLAY
      } else if (focused==combo_advertising_mode){ //Dang o ComboBox BLE mode
        send_advertising_mode_command(); //Gui SET BLE
      } //Het kiem tra o dang go
      break; //Het phim Enter
    case CONTROL_COMBO_PORT: //ComboBox cong COM
      if ((notification==CBN_SELCHANGE) && (reconnect_active)){ //Nguoi dung doi cong luc dang thu ket noi lai
        get_combo_text(combo_port, port_name, sizeof(port_name)); //Cong vua chon
        if (strcmp(port_name, reconnect_port_name)!=0){ //Khac cong dang thu
          stop_reconnect("Reconnect cancelled: COM port changed"); //Dung thu lai
        } //Het kiem tra doi cong
      } //Het kiem tra doi lua chon
      break; //Het ComboBox cong
    case CONTROL_CHECK_AUTO_RECONNECT: //Checkbox Auto reconnect
      if ((notification==BN_CLICKED) && (is_auto_reconnect_enabled()==false) && (reconnect_active)){ //Tat luc dang thu lai
        stop_reconnect("Reconnect stopped: Auto reconnect turned off"); //Dung thu lai
      } //Het kiem tra bam
      break; //Het checkbox Auto reconnect
    case CONTROL_BUTTON_REFRESH_PORTS: //Nut Refresh cong
      refresh_port_list(); //Doc lai registry
      break; //Het nut Refresh cong
    case CONTROL_BUTTON_CONNECT: //Nut Connect/Disconnect
      connect_or_disconnect(); //Ket noi hoac ngat
      break; //Het nut Connect
    case CONTROL_CHECK_SIMULATION: //Checkbox mo phong
      if (notification==BN_CLICKED){ //Nguoi dung bam
        set_simulation_mode(SendMessage(check_simulation, BM_GETCHECK, 0, 0)==BST_CHECKED); //Bat neu duoc tick
      } //Het kiem tra bam
      break; //Het checkbox
    case CONTROL_CHECK_SIMULATE_MESH: //Checkbox Simulate mesh server
      if (notification==BN_CLICKED){ //Nguoi dung bam
        set_mesh_simulation(SendMessage(check_simulate_mesh, BM_GETCHECK, 0, 0)==BST_CHECKED); //Bat neu duoc tick
      } //Het kiem tra bam
      break; //Het checkbox mesh
    case CONTROL_BUTTON_SET_ADVERTISING_MODE: //Nut Apply BLE mode
      send_advertising_mode_command(); //Gui SET BLE
      break; //Het nut Apply
    case CONTROL_BUTTON_TEST_FORGED: //Nut Test forged
      send_attack_test_command(PROTOCOL_TEST_FORGED_TEXT); //Gui TEST FORGED
      break; //Het nut Test forged
    case CONTROL_BUTTON_TEST_REPLAY: //Nut Test replay
      send_attack_test_command(PROTOCOL_TEST_REPLAY_TEXT); //Gui TEST REPLAY
      break; //Het nut Test replay
    case CONTROL_BUTTON_SET_PERIOD: //Nut Set chu ky doc
      send_set_command(PROTOCOL_PARAMETER_PERIOD, edit_period, "Period"); //Gui SET PERIOD
      break; //Het nut Set chu ky
    case CONTROL_BUTTON_SET_ADVERTISING: //Nut Set chu ky quang ba
      send_set_command(PROTOCOL_PARAMETER_ADVERTISING, edit_advertising, "Advertising interval"); //Gui SET ADV
      break; //Het nut Set quang ba
    case CONTROL_BUTTON_SET_FILTER: //Nut Set so mau loc
      send_set_command(PROTOCOL_PARAMETER_FILTER, edit_filter, "Filter window"); //Gui SET FILTER
      break; //Het nut Set loc
    case CONTROL_BUTTON_SET_SENSOR_MODE: //Nut Set cam bien
      send_mode_command(true); //Gui SET SENSOR
      break; //Het nut Set cam bien
    case CONTROL_BUTTON_SET_DISPLAY_MODE: //Nut Set man hinh LCD
      send_mode_command(false); //Gui SET DISPLAY
      break; //Het nut Set man hinh
    case CONTROL_BUTTON_GET_CONFIGURATION: //Nut Get config
      configuration_requested_by_user = true; //Cho CONFIG de bao len thanh trang thai
      if (send_command(PROTOCOL_GET_CONFIGURATION_TEXT)){ //Gui GET CONFIG
        set_status_message("Requesting configuration..."); //Thong bao
      } //Het kiem tra gui
      break; //Het nut Get config
    case CONTROL_BUTTON_RESET_CONFIGURATION: //Nut Reset config
      confirm_reset_configuration(); //Hoi lai roi gui RESET CONFIG
      break; //Het nut Reset config
    case CONTROL_BUTTON_CLOUD_SETTINGS: //Nut Cloud settings
      open_cloud_settings(); //Hop thoai cau hinh
      break; //Het nut Cloud settings
    case CONTROL_BUTTON_CLOUD_SYNC: //Nut Sync now
      cloud_sync_request_sync(); //Gui ngay, bo qua thoi gian cho
      set_status_message("Cloud sync requested"); //Thong bao
      break; //Het nut Sync now
    case CONTROL_BUTTON_CLOUD_VERIFY: //Nut Verify cloud
      cloud_sync_request_verify(); //So sanh 7 ngay
      set_status_message("Verifying cloud data for the last 7 days..."); //Thong bao
      break; //Het nut Verify cloud
    case CONTROL_BUTTON_CLOUD_DOWNLOAD: //Nut Download from cloud
      request_cloud_download(); //Tai theo bo loc History
      break; //Het nut Download
    case CONTROL_COMBO_RANGE: //ComboBox khoang thoi gian
    case CONTROL_COMBO_SENSOR: //ComboBox cam bien
      if (notification==CBN_SELCHANGE){ //Doi lua chon
        refresh_history(); //Truy van lai theo bo loc moi
      } //Het kiem tra doi lua chon
      break; //Het ComboBox bo loc
    case CONTROL_BUTTON_REFRESH_HISTORY: //Nut Refresh lich su
      refresh_sensor_list(); //Cap nhat ten cam bien
      refresh_history(); //Truy van lai
      break; //Het nut Refresh lich su
    case CONTROL_BUTTON_EXPORT: //Nut Export CSV
      export_csv(); //Xuat file
      break; //Het nut Export
    case CONTROL_BUTTON_EXPORT_MESH: //Nut Export mesh CSV
      export_mesh_csv(); //Xuat bang mesh_statistics
      break; //Het nut Export mesh
    case CONTROL_RADIO_TABLE_MEASUREMENTS: //Nut chon bang ban ghi do
    case CONTROL_RADIO_TABLE_REJECTED: //Nut chon bang dong bi loai
      if (notification==BN_CLICKED){ //Nguoi dung bam
        show_selected_table(); //Doi bang
      } //Het kiem tra bam
      break; //Het radio bang
    case CONTROL_RADIO_LIVE: //Nut chon do thi Live
    case CONTROL_RADIO_HISTORY: //Nut chon do thi History
      if (notification==BN_CLICKED){ //Nguoi dung bam
        show_chart(); //Ve theo che do moi
      } //Het kiem tra bam
      break; //Het radio
    default: //Control khac
      break; //Khong lam gi
  } //Het switch control
} //Het ham handle_command

static LRESULT CALLBACK main_window_procedure(HWND window, UINT message, WPARAM word_parameter, LPARAM long_parameter){ //Windows goi ham nay moi khi cua so chinh co su kien
  MINMAXINFO *size_limits; //Gioi han kich thuoc cua so
  COLORREF text_color; //Mau chu o cam bien

  switch (message){ //Chon theo su kien
    case WM_CREATE: //Cua so vua tao, chua hien
      if (handle_create(window)==false){ //Tao control loi
        return -1; //CreateWindow tra ve NULL
      } //Het kiem tra tao
      return 0; //Thanh cong
    case WM_SIZE: //Doi kich thuoc
      if (word_parameter!=SIZE_MINIMIZED){ //Thu nho thi kich thuoc bang 0, khong bo tri
        layout_controls(LOWORD(long_parameter), HIWORD(long_parameter)); //Bo tri lai
      } //Het kiem tra thu nho
      return 0; //Da xu ly
    case WM_ERASEBKGND: //Windows yeu cau to nen
      erase_background((HDC)word_parameter); //Tu to nen, bo qua control lon
      return 1; //Bao da to nen
    case WM_GETMINMAXINFO: //Windows hoi gioi han kich thuoc
      size_limits = (MINMAXINFO *)long_parameter; //Cau truc can dien
      size_limits->ptMinTrackSize.x = scale(WINDOW_MINIMUM_WIDTH); //Chieu rong nho nhat
      size_limits->ptMinTrackSize.y = scale(WINDOW_MINIMUM_HEIGHT); //Chieu cao nho nhat
      return 0; //Da xu ly
    case WM_COMMAND: //Bam nut, doi ComboBox
      handle_command(LOWORD(word_parameter), HIWORD(word_parameter)); //Xu ly theo control
      return 0; //Da xu ly
    case WM_CTLCOLORSTATIC: //EDIT chi doc ve nen xam, doi sang trang cho log de doc, o cam bien doi mau chu
      if ((HWND)long_parameter==edit_log){ //Khung log
        SetBkColor((HDC)word_parameter, GetSysColor(COLOR_WINDOW)); //Nen chu mau trang
        return (LRESULT)GetSysColorBrush(COLOR_WINDOW); //Co to he thong, khong can xoa
      } //Het kiem tra khung log
      if ((sensor_cell_color((HWND)long_parameter, &text_color)) || (cloud_status_color((HWND)long_parameter, &text_color)) || (mesh_text_color((HWND)long_parameter, &text_color))){ //O cam bien, dong trang thai cloud hoac khung Mesh network can mau rieng
        SetTextColor((HDC)word_parameter, text_color); //Xam khi "No data", do khi loi, xanh khi cloud Online
        SetBkColor((HDC)word_parameter, GetSysColor(COLOR_BTNFACE)); //Nen giong cua so
        return (LRESULT)GetSysColorBrush(COLOR_BTNFACE); //Co to he thong, khong can xoa
      } //Het kiem tra o cam bien
      break; //Control khac de mac dinh
    case WM_APP_SERIAL_LINE: //Thread doc hoac bo mo phong gui 1 dong
      if (is_line_current(word_parameter)){ //Bo dong con sot cua lan ket noi cu hoac mo phong da tat
        handle_received_line((const char *)long_parameter, word_parameter==LINE_SOURCE_SIMULATION); //Xu ly dong
      } //Het kiem tra nguon
      free((char *)long_parameter); //Giai phong chuoi malloc ben gui
      return 0; //Da xu ly
    case WM_APP_CLOUD_STATUS: //Thread dong bo bao trang thai
      handle_cloud_status((const cloud_status_t *)long_parameter); //Cap nhat khung Cloud
      free((void *)long_parameter); //Giai phong vung nho thread cap phat
      return 0; //Da xu ly
    case WM_APP_CLOUD_LOG: //Thread dong bo gui 1 dong log
      log_append(DIRECTION_CLOUD, (const char *)long_parameter); //Ghi vao log tho
      free((void *)long_parameter); //Giai phong
      return 0; //Da xu ly
    case WM_APP_CLOUD_VERIFY_RESULT: //Ket qua Verify cloud
      handle_cloud_verify_result((const cloud_verify_result_t *)long_parameter); //Ghi log, hien bang (hop thoai modal)
      free((void *)long_parameter); //Giai phong sau khi hop thoai dong
      return 0; //Da xu ly
    case WM_APP_CLOUD_DOWNLOAD_RESULT: //Ket qua Download from cloud
      handle_cloud_download_result((const cloud_download_result_t *)long_parameter); //Ghi log, hien cua so
      free((void *)long_parameter); //Giai phong sau khi cua so dong
      return 0; //Da xu ly
    case WM_APP_SERIAL_DISCONNECTED: //Thread doc bao mat ket noi
      handle_serial_disconnected(word_parameter, (DWORD)long_parameter); //Tu ngat
      return 0; //Da xu ly
    case WM_TIMER: //Timer het han
      if (simulation_handles_timer(word_parameter)){ //Timer mo phong
        simulation_handle_timer(word_parameter); //Tao dong DATA gia
      } else if (word_parameter==TIMER_RECONNECT){ //Timer ket noi lai
        reconnect_tick(); //Thu mo lai cong
      } else if (word_parameter==TIMER_SENSOR_STATE){ //Timer kiem tra cam bien
        refresh_sensor_states(); //Hien "No data" khi qua 3 chu ky
        refresh_mesh_state(); //Hien "Mesh data stale" khi qua 30 s
        update_cloud_status_line(); //Dem nguoc "Offline - retry in N s"
      } else if (word_parameter==TIMER_COMMAND_RESPONSE){ //Het 1 s cho tra loi
        command_response_timeout(); //Bao "No response"
      } //Het kiem tra timer
      return 0; //Da xu ly
    case WM_DESTROY: //Nguoi dung bam nut X
      KillTimer(window, TIMER_RECONNECT); //Dung thu ket noi lai
      KillTimer(window, TIMER_SENSOR_STATE); //Dung kiem tra cam bien
      KillTimer(window, TIMER_COMMAND_RESPONSE); //Dung cho tra loi lenh
      simulation_stop(); //Dung mo phong va timer cua no
      serial_port_close(); //Dung thread doc, dong cong
      cloud_sync_stop(); //Bao thread dong bo dung va cho no ket thuc truoc khi dong DB
      cloud_thread_running = false; //Da dung
      discard_pending_lines(); //Giai phong dong con trong hang doi
      discard_cloud_messages(); //Giai phong thong diep cloud con trong hang doi
      database_close(); //Dong DB
      PostQuitMessage(0); //Bao vong lap thong diep ket thuc
      return 0; //Da xu ly
    case WM_NCDESTROY: //Cac control con da bi huy
      delete_fonts(); //Xoa font sau khi control khong con dung
      main_window = NULL; //Danh dau cua so da huy
      break; //De DefWindowProc xu ly tiep
    default: //Su kien khac
      break; //De mac dinh
  } //Het switch su kien
  return DefWindowProc(window, message, word_parameter, long_parameter); //Su kien khong xu ly thi de Windows xu ly mac dinh
} //Het ham main_window_procedure

bool main_window_register(HINSTANCE instance){ //Dang ky lop cua so chinh va do thi
  WNDCLASS window_class = {0}; //Mo ta lop cua so, gan het bang 0 truoc

  application_instance = instance; //Luu de tao control
  window_class.lpfnWndProc = main_window_procedure; //Ham xu ly su kien
  window_class.hInstance = instance; //Chuong trinh so huu lop cua so
  window_class.lpszClassName = MAIN_WINDOW_CLASS_NAME; //Ten lop
  window_class.hCursor = LoadCursor(NULL, IDC_ARROW); //Con tro chuot mui ten
  window_class.hIcon = LoadIcon(NULL, IDI_APPLICATION); //Bieu tuong mac dinh
  window_class.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1); //Nen giong hop thoai de nhan chu tinh cung mau
  if (RegisterClass(&window_class)==0){ //Dang ky lop cua so voi Windows
    return false; //That bai
  } //Het kiem tra dang ky
  return (chart_register(instance)) && (cloud_dialogs_register(instance)); //Dang ky lop do thi va 3 lop hop thoai cloud
} //Het ham main_window_register

HWND main_window_create(HINSTANCE instance){ //Tao cua so chinh
  HDC screen; //Device context man hinh de doc DPI

  screen = GetDC(NULL); //Lay DC man hinh
  if (screen!=NULL){ //Lay duoc
    screen_dpi = GetDeviceCaps(screen, LOGPIXELSY); //DPI doc, 96 la 100%
    ReleaseDC(NULL, screen); //Tra DC
  } //Het kiem tra DC
  return CreateWindowEx(0, MAIN_WINDOW_CLASS_NAME, MAIN_WINDOW_TITLE, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, scale(WINDOW_WIDTH), scale(WINDOW_HEIGHT), NULL, NULL, instance, NULL); //Khong dung WS_CLIPCHILDREN vi groupbox can cua so cha to nen ben trong, chong nhap nhay xu ly o WM_ERASEBKGND
} //Het ham main_window_create
