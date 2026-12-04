#include <stdio.h> //Ham snprintf
#include <stdlib.h> //Ham malloc, free
#include <string.h> //Ham strcmp, memset, strlen, memchr
#include <windows.h> //Ham Win32
#include <commctrl.h> //Control ListView va thanh trang thai
#include <commdlg.h> //Hop thoai GetSaveFileName
#include "application_messages.h" //Ma thong diep WM_APP_SERIAL_LINE va ma so control
#include "chart.h" //Control do thi
#include "database.h" //Luu va truy van SQLite
#include "main_window.h" //Khai bao cac ham cua module nay
#include "protocol.h" //Phan tich dong, tao lenh
#include "serial_port.h" //Cong COM
#include "simulation.h" //Che do mo phong

#define WINDOW_WIDTH 1200 //Chieu rong cua so ban dau, don vi 96 DPI
#define WINDOW_HEIGHT 800 //Chieu cao cua so ban dau
#define WINDOW_MINIMUM_WIDTH 1100 //Chieu rong nho nhat de cac control khong de len nhau
#define WINDOW_MINIMUM_HEIGHT 680 //Chieu cao nho nhat
#define BASE_DPI 96 //Toa do trong code tinh theo 96 DPI roi nhan ti le
#define MARGIN 8 //Le ngoai
#define LEFT_COLUMN_WIDTH 360 //Chieu rong cot trai
#define RIGHT_COLUMN_LEFT 380 //Vi tri bat dau cot phai
#define LOG_GROUP_TOP 402 //Dinh khung log tho
#define STATISTICS_TOP 74 //Dinh khung thong ke
#define STATISTICS_HEIGHT 78 //Chieu cao khung thong ke
#define STATISTICS_ROW_HEIGHT 18 //Chieu cao 1 dong thong ke
#define CHART_TOP 158 //Dinh do thi
#define CHART_HEIGHT_PERCENT 55 //Do thi chiem 55% phan con lai, bang lich su chiem phan duoi
#define LOG_MAXIMUM_LINES 500 //So dong log toi da
#define LOG_REMOVE_LINES 100 //Dat toi da thi xoa 100 dong cu nhat 1 lan, do phai xoa moi dong
#define LOG_TEXT_LIMIT (256*1024) //Gioi han ky tu khung log, mac dinh 30000 la qua it
#define LOG_LINE_LENGTH (PROTOCOL_LINE_MAXIMUM_LENGTH + 400) //1 dong log gom thoi gian, chieu va noi dung
#define LIVE_MAXIMUM_POINTS 100 //So diem do thi Live
#define HISTORY_MAXIMUM_ROWS 1000 //So dong toi da bang lich su
#define SENSOR_MAXIMUM_COUNT 64 //So ten cam bien toi da trong ComboBox
#define STATUS_TEXT_LENGTH 512 //Do dai toi da chuoi trang thai
#define VALUE_TEXT_LENGTH 128 //Do dai toi da chuoi gia tri hien thi
#define CLOCK_TEXT_LENGTH 32 //Du cho 'HH:MM:SS', du phong vi trinh bien dich coi moi truong SYSTEMTIME co the toi 5 chu so
#define INPUT_TEXT_LENGTH 16 //Do dai toi da o nhap so
#define INPUT_MAXIMUM_DIGITS 6 //Cho go 6 chu so de nguoi dung thay loi khi nhap qua lon
#define STATUS_PART_CONNECTION 0 //O trang thai ket noi
#define STATUS_PART_RECORDS 1 //O so ban ghi
#define STATUS_PART_MESSAGE 2 //O thong bao, loi gan nhat
#define DIRECTION_RECEIVE "RX" //Chieu nhan
#define DIRECTION_TRANSMIT "TX" //Chieu gui
#define DIRECTION_INFORMATION "--" //Dong thong tin cua ung dung
#define ALL_SENSORS_TEXT "All sensors" //Muc dau ComboBox cam bien
#define RANGE_DEFAULT_INDEX 1 //Mac dinh Last 1 hour

typedef struct{ //1 lua chon khoang thoi gian
  const char *label; //Chu hien thi
  const char *modifier; //Bo dieu chinh datetime cua SQLite, NULL la tat ca
} range_option_t; //Muc ComboBox khoang thoi gian

typedef struct{ //1 diem trong bo dem Live
  chart_point_t point; //Thoi diem va gia tri
  char sensor[PROTOCOL_SENSOR_NAME_MAXIMUM_LENGTH]; //Ten cam bien de loc
} live_point_t; //Diem Live

static const range_option_t RANGE_OPTIONS[] = { //Cac khoang thoi gian
  {"Last 10 minutes", "-10 minutes"}, //10 phut gan nhat
  {"Last 1 hour", "-1 hours"}, //1 gio gan nhat
  {"Last 24 hours", "-24 hours"}, //24 gio gan nhat
  {"All", NULL} //Tat ca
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
static HWND value_sensor = NULL; //Ten cam bien gan nhat
static HWND value_temperature = NULL; //Nhiet do gan nhat
static HWND value_humidity = NULL; //Do am gan nhat
static HWND value_received_time = NULL; //Thoi diem nhan gan nhat
static HWND value_period = NULL; //PERIOD hien tai cua board
static HWND value_advertising = NULL; //ADV hien tai cua board
static HWND value_filter = NULL; //FILTER hien tai cua board
static HWND edit_period = NULL; //O nhap chu ky doc
static HWND edit_advertising = NULL; //O nhap chu ky quang ba
static HWND edit_filter = NULL; //O nhap so mau loc
static HWND button_set_period = NULL; //Nut Set chu ky doc
static HWND button_set_advertising = NULL; //Nut Set chu ky quang ba
static HWND button_set_filter = NULL; //Nut Set so mau loc
static HWND button_get_configuration = NULL; //Nut Get config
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
static HWND chart_window = NULL; //Control do thi
static HWND list_history = NULL; //Bang lich su
static HWND status_bar = NULL; //Thanh trang thai
static int log_line_count = 0; //So dong dang co trong log
static bool configuration_requested_by_user = false; //Nguoi dung bam Get config, cho CONFIG de bao len thanh trang thai
static live_point_t live_points[LIVE_MAXIMUM_POINTS]; //Bo dem vong cac diem Live
static int live_start = 0; //Vi tri diem cu nhat
static int live_count = 0; //So diem dang co
static database_measurement_t history_rows[HISTORY_MAXIMUM_ROWS]; //Ket qua truy van lich su gan nhat, moi nhat truoc
static int history_row_count = 0; //So dong trong history_rows
static chart_point_t chart_points[HISTORY_MAXIMUM_ROWS]; //Bo dem dung chung de dua du lieu vao do thi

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

static bool add_list_column(int index, const char *title, int width, int format){ //Them 1 cot cho ListView
  LVCOLUMN column; //Mo ta cot

  memset(&column, 0, sizeof(column)); //Xoa cau truc
  column.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM | LVCF_FMT; //Cac truong co nghia
  column.fmt = format; //Can trai hoac phai
  column.cx = scale(width); //Chieu rong theo DPI
  column.pszText = (char *)title; //Win32 khai bao khong const nhung khong sua chuoi
  column.iSubItem = index; //Chi so cot
  return ListView_InsertColumn(list_history, index, &column)!=-1; //-1 la loi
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
  check_simulation = create_control(0, "BUTTON", "Simulation mode", BS_AUTOCHECKBOX | WS_TABSTOP, RIGHT_COLUMN_LEFT, 10, 140, 22, CONTROL_CHECK_SIMULATION, font_normal); //Checkbox mo phong
} //Het ham create_connection_controls

static void create_measurement_controls(void){ //Khung Latest measurement va Board configuration
  create_group("Latest measurement", MARGIN, 42, LEFT_COLUMN_WIDTH, 108); //Khung gia tri moi nhat
  create_label("Sensor:", 20, 62, 100); //Nhan ten cam bien
  value_sensor = create_value(124, 62, 236); //Gia tri ten cam bien
  create_label("Temperature:", 20, 82, 100); //Nhan nhiet do
  value_temperature = create_value(124, 82, 236); //Gia tri nhiet do
  create_label("Humidity:", 20, 102, 100); //Nhan do am
  value_humidity = create_value(124, 102, 236); //Gia tri do am
  create_label("Received at:", 20, 122, 100); //Nhan thoi diem
  value_received_time = create_value(124, 122, 236); //Gia tri thoi diem
  create_group("Board configuration", MARGIN, 156, LEFT_COLUMN_WIDTH, 88); //Khung cau hinh hien tai
  create_label("Period:", 20, 176, 100); //Nhan chu ky doc
  value_period = create_value(124, 176, 236); //Gia tri chu ky doc
  create_label("Advertising:", 20, 196, 100); //Nhan chu ky quang ba
  value_advertising = create_value(124, 196, 236); //Gia tri chu ky quang ba
  create_label("Filter window:", 20, 216, 100); //Nhan so mau loc
  value_filter = create_value(124, 216, 236); //Gia tri so mau loc
} //Het ham create_measurement_controls

static void create_configuration_controls(void){ //Khung Configure board
  char range_text[VALUE_TEXT_LENGTH]; //Chuoi ghi chu pham vi

  create_group("Configure board", MARGIN, 250, LEFT_COLUMN_WIDTH, 146); //Khung cau hinh
  create_label("Period (ms):", 20, 275, 108); //Nhan
  edit_period = create_number_edit(130, 272, CONTROL_EDIT_PERIOD); //O nhap
  button_set_period = create_button("Set", 206, 271, 48, 25, CONTROL_BUTTON_SET_PERIOD); //Nut gui
  snprintf(range_text, sizeof(range_text), "%u - %u", PROTOCOL_PERIOD_MINIMUM_MILLISECONDS, PROTOCOL_PERIOD_MAXIMUM_MILLISECONDS); //Lay pham vi tu protocol.h de khong lech
  create_label(range_text, 262, 275, 100); //Ghi chu pham vi
  create_label("Advertising (ms):", 20, 305, 108); //Nhan
  edit_advertising = create_number_edit(130, 302, CONTROL_EDIT_ADVERTISING); //O nhap
  button_set_advertising = create_button("Set", 206, 301, 48, 25, CONTROL_BUTTON_SET_ADVERTISING); //Nut gui
  snprintf(range_text, sizeof(range_text), "%u - %u", PROTOCOL_ADVERTISING_MINIMUM_MILLISECONDS, PROTOCOL_ADVERTISING_MAXIMUM_MILLISECONDS); //Pham vi quang ba
  create_label(range_text, 262, 305, 100); //Ghi chu pham vi
  create_label("Filter window:", 20, 335, 108); //Nhan
  edit_filter = create_number_edit(130, 332, CONTROL_EDIT_FILTER); //O nhap
  button_set_filter = create_button("Set", 206, 331, 48, 25, CONTROL_BUTTON_SET_FILTER); //Nut gui
  snprintf(range_text, sizeof(range_text), "%u - %u (1 = off)", PROTOCOL_FILTER_MINIMUM, PROTOCOL_FILTER_MAXIMUM); //Pham vi so mau loc
  create_label(range_text, 262, 335, 100); //Ghi chu pham vi
  button_get_configuration = create_button("Get config", 20, 362, 110, 26, CONTROL_BUTTON_GET_CONFIGURATION); //Nut hoi cau hinh
  group_log = create_group("Raw log", MARGIN, LOG_GROUP_TOP, LEFT_COLUMN_WIDTH, 200); //Khung log, kich thuoc that dat trong WM_SIZE
  edit_log = create_control(WS_EX_CLIENTEDGE, "EDIT", "", ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL, MARGIN + 8, LOG_GROUP_TOP + 20, LEFT_COLUMN_WIDTH - 16, 170, CONTROL_EDIT_LOG, font_log); //Khong co ES_AUTOHSCROLL va WS_HSCROLL nen dong dai tu xuong dong, khong co thanh cuon ngang
  if (edit_log!=NULL){ //Tao thanh cong
    SendMessage(edit_log, EM_SETLIMITTEXT, LOG_TEXT_LIMIT, 0); //Tang gioi han ky tu
  } //Het kiem tra tao
} //Het ham create_configuration_controls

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
  combo_sensor = create_combo(RIGHT_COLUMN_LEFT + 234, 42, 128, CONTROL_COMBO_SENSOR); //Chon cam bien, noi dung nap tu DB
  create_button("Refresh", RIGHT_COLUMN_LEFT + 372, 41, 72, 26, CONTROL_BUTTON_REFRESH_HISTORY); //Truy van lai
  create_button("Export CSV", RIGHT_COLUMN_LEFT + 450, 41, 90, 26, CONTROL_BUTTON_EXPORT); //Xuat CSV
  radio_live = create_control(0, "BUTTON", "Live", BS_AUTORADIOBUTTON | WS_GROUP | WS_TABSTOP, RIGHT_COLUMN_LEFT + 556, 44, 54, 22, CONTROL_RADIO_LIVE, font_normal); //WS_GROUP bat dau nhom radio
  radio_history = create_control(0, "BUTTON", "History", BS_AUTORADIOBUTTON, RIGHT_COLUMN_LEFT + 612, 44, 72, 22, CONTROL_RADIO_HISTORY, font_normal); //Cung nhom voi Live
  SendMessage(radio_live, BM_SETCHECK, BST_CHECKED, 0); //Mac dinh Live
  group_statistics = create_group("Statistics (selected range and sensor)", RIGHT_COLUMN_LEFT, STATISTICS_TOP, 400, STATISTICS_HEIGHT); //Khung thong ke, chieu rong dat trong WM_SIZE
  value_statistics_samples = create_value(RIGHT_COLUMN_LEFT + 12, STATISTICS_TOP + 18, 380); //Dong so mau
  value_statistics_temperature = create_value(RIGHT_COLUMN_LEFT + 12, STATISTICS_TOP + 18 + STATISTICS_ROW_HEIGHT, 380); //Dong nhiet do
  value_statistics_humidity = create_value(RIGHT_COLUMN_LEFT + 12, STATISTICS_TOP + 18 + STATISTICS_ROW_HEIGHT*2, 380); //Dong do am
  chart_window = create_control(0, CHART_CLASS_NAME, "", 0, RIGHT_COLUMN_LEFT, CHART_TOP, 400, 300, CONTROL_CHART, font_normal); //Control do thi tu ve
  list_history = create_control(WS_EX_CLIENTEDGE, WC_LISTVIEW, "", LVS_REPORT | LVS_SHOWSELALWAYS | LVS_SINGLESEL | WS_TABSTOP, RIGHT_COLUMN_LEFT, CHART_TOP + 306, 400, 200, CONTROL_LIST_HISTORY, font_normal); //Bang lich su
  if (list_history!=NULL){ //Tao thanh cong
    ListView_SetExtendedListViewStyle(list_history, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER); //Chon ca dong, ke luoi, khong nhap nhay
    snprintf(temperature_title, sizeof(temperature_title), "Temperature (%s)", chart_celsius_unit()); //Tieu de cot kem don vi do C
    if ((add_list_column(0, "Time", 160, LVCFMT_LEFT)==false) || (add_list_column(1, "Sensor", 120, LVCFMT_LEFT)==false) || (add_list_column(2, temperature_title, 120, LVCFMT_RIGHT)==false) || (add_list_column(3, "Humidity (%)", 110, LVCFMT_RIGHT)==false)){ //Them 4 cot
      control_creation_failed = true; //Bao loi
    } //Het kiem tra them cot
  } //Het kiem tra tao ListView
} //Het ham create_history_controls

static bool create_controls(void){ //Tao toan bo control
  int status_parts[3]; //Bien phai cua 3 o trang thai

  control_creation_failed = false; //Xoa co loi
  create_connection_controls(); //Hang ket noi
  create_measurement_controls(); //Khung gia tri
  create_configuration_controls(); //Khung cau hinh va log
  create_history_controls(); //Cot phai
  status_bar = CreateWindowEx(0, STATUSCLASSNAME, NULL, WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP, 0, 0, 0, 0, main_window, (HMENU)(INT_PTR)CONTROL_STATUS_BAR, application_instance, NULL); //Thanh trang thai tu dat vi tri o day cua so
  if (status_bar==NULL){ //Tao loi
    control_creation_failed = true; //Bao loi
  } else { //Tao thanh cong
    status_parts[0] = scale(260); //O ket noi
    status_parts[1] = scale(430); //O so ban ghi
    status_parts[2] = -1; //O thong bao keo den het
    SendMessage(status_bar, SB_SETPARTS, 3, (LPARAM)status_parts); //Chia 3 o ngay khi tao, WM_SIZE den sau WM_CREATE nen chu ghi luc khoi dong khong bi mat
  } //Het kiem tra status bar
  return control_creation_failed==false; //true neu tat ca tao duoc
} //Het ham create_controls

static void layout_controls(int client_width, int client_height){ //Bo tri lai cac control phu thuoc kich thuoc cua so
  RECT status_rectangle; //Vi tri thanh trang thai
  int status_height; //Chieu cao thanh trang thai
  int bottom; //Day vung noi dung
  int right_left = scale(RIGHT_COLUMN_LEFT); //Bien trai cot phai
  int right_width; //Chieu rong cot phai
  int chart_top = scale(CHART_TOP); //Dinh do thi
  int chart_height; //Chieu cao do thi
  int list_top; //Dinh bang lich su

  SendMessage(status_bar, WM_SIZE, 0, 0); //Status bar tu dat lai vi tri, 3 o da chia luc tao
  GetWindowRect(status_bar, &status_rectangle); //Lay chieu cao
  status_height = status_rectangle.bottom - status_rectangle.top; //Chieu cao thanh trang thai
  bottom = client_height - status_height - scale(MARGIN); //Day vung noi dung
  MoveWindow(group_log, scale(MARGIN), scale(LOG_GROUP_TOP), scale(LEFT_COLUMN_WIDTH), bottom - scale(LOG_GROUP_TOP), TRUE); //Khung log keo den day
  MoveWindow(edit_log, scale(MARGIN + 8), scale(LOG_GROUP_TOP + 20), scale(LEFT_COLUMN_WIDTH - 16), bottom - scale(LOG_GROUP_TOP + 28), TRUE); //O log nam trong khung
  right_width = client_width - right_left - scale(MARGIN); //Cot phai keo den bien phai
  MoveWindow(group_statistics, right_left, scale(STATISTICS_TOP), right_width, scale(STATISTICS_HEIGHT), TRUE); //Khung thong ke
  MoveWindow(value_statistics_samples, right_left + scale(12), scale(STATISTICS_TOP + 18), right_width - scale(24), scale(STATISTICS_ROW_HEIGHT), TRUE); //Dong so mau
  MoveWindow(value_statistics_temperature, right_left + scale(12), scale(STATISTICS_TOP + 18 + STATISTICS_ROW_HEIGHT), right_width - scale(24), scale(STATISTICS_ROW_HEIGHT), TRUE); //Dong nhiet do
  MoveWindow(value_statistics_humidity, right_left + scale(12), scale(STATISTICS_TOP + 18 + STATISTICS_ROW_HEIGHT*2), right_width - scale(24), scale(STATISTICS_ROW_HEIGHT), TRUE); //Dong do am
  chart_height = (bottom - chart_top)*CHART_HEIGHT_PERCENT/100; //Do thi chiem phan tren
  MoveWindow(chart_window, right_left, chart_top, right_width, chart_height, TRUE); //Do thi
  list_top = chart_top + chart_height + scale(6); //Bang nam duoi do thi
  MoveWindow(list_history, right_left, list_top, right_width, bottom - list_top, TRUE); //Bang lich su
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
  char names[SENSOR_MAXIMUM_COUNT][PROTOCOL_SENSOR_NAME_MAXIMUM_LENGTH]; //Ten doc tu DB
  char previous[PROTOCOL_SENSOR_NAME_MAXIMUM_LENGTH]; //Ten dang chon truoc khi nap lai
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

static void set_statistics_text(HWND control, const char *name, const char *unit, long long count, double minimum, double average, double maximum){ //Hien 1 dong thong ke
  char text[VALUE_TEXT_LENGTH]; //Chuoi hien thi

  if (count==0){ //Khong co mau
    snprintf(text, sizeof(text), "%s (%s):   -", name, unit); //Hien dau gach
  } else { //Co mau
    snprintf(text, sizeof(text), "%s (%s):   min %.1f    avg %.2f    max %.1f", name, unit, minimum, average, maximum); //Gia tri nho nhat, trung binh, lon nhat
  } //Het kiem tra so mau
  SetWindowText(control, text); //Cap nhat
} //Het ham set_statistics_text

static void refresh_statistics(void){ //Tinh lai thong ke bang SQL cho khoang da chon
  database_statistics_t statistics; //Ket qua
  char sensor_buffer[PROTOCOL_SENSOR_NAME_MAXIMUM_LENGTH]; //Ten cam bien dang chon
  char text[VALUE_TEXT_LENGTH]; //Chuoi hien thi
  const char *sensor = selected_sensor(sensor_buffer, sizeof(sensor_buffer)); //NULL la tat ca

  if (database_query_statistics(selected_range_modifier(), sensor, &statistics)==false){ //Truy van loi
    SetWindowText(value_statistics_samples, "Samples: -"); //Khong co so lieu
    if (database_is_open()){ //DB mo ma van loi
      set_status_error(database_last_error()); //Bao loi
    } //Het kiem tra DB
  } else { //Thanh cong
    snprintf(text, sizeof(text), "Samples: %lld", statistics.sample_count); //So mau
    SetWindowText(value_statistics_samples, text); //Cap nhat
  } //Het kiem tra truy van
  set_statistics_text(value_statistics_temperature, "Temperature", chart_celsius_unit(), statistics.sample_count, statistics.temperature_minimum, statistics.temperature_average, statistics.temperature_maximum); //Dong nhiet do
  set_statistics_text(value_statistics_humidity, "Humidity", "%", statistics.sample_count, statistics.humidity_minimum, statistics.humidity_average, statistics.humidity_maximum); //Dong do am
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

static void show_live_chart(void){ //Ve do thi Live tu bo dem, loc theo cam bien dang chon
  char sensor_buffer[PROTOCOL_SENSOR_NAME_MAXIMUM_LENGTH]; //Ten cam bien dang chon
  char title[CHART_TITLE_LENGTH]; //Tieu de do thi
  const char *sensor = selected_sensor(sensor_buffer, sizeof(sensor_buffer)); //NULL la tat ca
  const live_point_t *live_point; //Diem dang xet
  int count = 0; //So diem dua vao do thi
  int index; //Chi so trong bo dem

  for (index = 0; index<live_count; index++){ //Duyet tu cu den moi
    live_point = &live_points[(live_start + index)%LIVE_MAXIMUM_POINTS]; //Vi tri trong bo dem vong
    if ((sensor==NULL) || (strcmp(live_point->sensor, sensor)==0)){ //Dung cam bien
      chart_points[count] = live_point->point; //Chep diem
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
  char sensor_buffer[PROTOCOL_SENSOR_NAME_MAXIMUM_LENGTH]; //Ten cam bien dang chon
  char title[CHART_TITLE_LENGTH]; //Tieu de do thi
  const char *sensor = selected_sensor(sensor_buffer, sizeof(sensor_buffer)); //NULL la tat ca
  const database_measurement_t *row; //Dong dang xet
  int index; //Chi so diem

  for (index = 0; index<history_row_count; index++){ //history_rows moi nhat truoc, do thi can cu nhat truoc
    row = &history_rows[history_row_count - 1 - index]; //Dao thu tu
    snprintf(chart_points[index].timestamp, sizeof(chart_points[index].timestamp), "%s", row->timestamp); //Chep thoi diem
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

static void refresh_history(void){ //Truy van lai bang lich su, thong ke va do thi
  char sensor_buffer[PROTOCOL_SENSOR_NAME_MAXIMUM_LENGTH]; //Ten cam bien dang chon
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
  refresh_statistics(); //Thong ke cung khoang
  show_chart(); //Do thi theo che do
} //Het ham refresh_history

static void live_append(const char *timestamp, const char *sensor, double temperature, double humidity){ //Them 1 diem vao bo dem Live
  live_point_t *live_point; //O se ghi

  if (live_count<LIVE_MAXIMUM_POINTS){ //Chua day
    live_point = &live_points[(live_start + live_count)%LIVE_MAXIMUM_POINTS]; //O trong tiep theo
    live_count++; //Them 1 diem
  } else { //Da day
    live_point = &live_points[live_start]; //Ghi de diem cu nhat
    live_start = (live_start + 1)%LIVE_MAXIMUM_POINTS; //Diem cu nhat dich sang
  } //Het kiem tra day
  snprintf(live_point->point.timestamp, sizeof(live_point->point.timestamp), "%s", timestamp); //Chep thoi diem
  snprintf(live_point->sensor, sizeof(live_point->sensor), "%s", sensor); //Chep ten cam bien
  live_point->point.temperature = temperature; //Chep nhiet do
  live_point->point.humidity = humidity; //Chep do am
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

static void seed_live_points(void){ //Nap 100 diem moi nhat tu DB de do thi Live khong trong khi mo ung dung
  int count = database_query_history(NULL, NULL, history_rows, LIVE_MAXIMUM_POINTS); //Moi nhat truoc
  int index; //Chi so dong

  for (index = count - 1; index>=0; index--){ //Them tu cu den moi, count -1 thi khong chay
    live_append(history_rows[index].timestamp, history_rows[index].sensor, history_rows[index].temperature, history_rows[index].humidity); //Them vao bo dem
  } //Het vong lap nap
} //Het ham seed_live_points

static void update_connection_controls(void){ //Bat tat control theo trang thai ket noi
  bool connected = serial_port_is_open(); //Dang ket noi cong COM
  bool simulating = simulation_is_running(); //Dang mo phong
  BOOL can_send = (connected) || (simulating); //Co the gui lenh

  if (connected){ //Dang ket noi
    SetWindowText(button_connect, "Disconnect"); //Nut doi chu
  } else { //Chua ket noi
    SetWindowText(button_connect, "Connect"); //Nut doi chu
  } //Het doi chu nut
  EnableWindow(button_connect, simulating==false); //Mo phong thi khong ket noi cong that
  EnableWindow(combo_port, (connected==false) && (simulating==false)); //Khong doi cong khi dang dung
  EnableWindow(button_refresh_ports, (connected==false) && (simulating==false)); //Khong doc lai cong khi dang dung
  EnableWindow(check_simulation, connected==false); //Phai ngat cong that truoc khi mo phong
  EnableWindow(button_set_period, can_send); //Nut Set chi dung khi co noi nhan
  EnableWindow(button_set_advertising, can_send); //Nut Set
  EnableWindow(button_set_filter, can_send); //Nut Set
  EnableWindow(button_get_configuration, can_send); //Nut Get config
} //Het ham update_connection_controls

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

static bool send_command(const char *command){ //Gui 1 lenh xuong board hoac bo mo phong, ghi log va DB
  char error_text[STATUS_TEXT_LENGTH]; //Chuoi loi
  char log_text[STATUS_TEXT_LENGTH]; //Dong log khi loi

  if (simulation_is_running()){ //Dang mo phong
    log_append(DIRECTION_TRANSMIT, command); //Ghi log
    save_event(DIRECTION_TRANSMIT, command); //Ghi DB
    simulation_handle_command(command); //Bo mo phong tra loi qua WM_APP_SERIAL_LINE
    return true; //Thanh cong
  } //Het truong hop mo phong
  if (serial_port_is_open()==false){ //Chua ket noi
    set_status_error("Not connected. Connect to a COM port or enable Simulation mode"); //Bao loi
    return false; //That bai
  } //Het kiem tra ket noi
  if (serial_port_write_line(command, error_text, sizeof(error_text))==false){ //Gui loi
    snprintf(log_text, sizeof(log_text), "Cannot send \"%.40s\": %.400s", command, error_text); //Mo ta loi, gioi han do dai tung phan de vua bo dem
    log_append(DIRECTION_INFORMATION, log_text); //Ghi log
    set_status_error(log_text); //Bao loi
    return false; //That bai
  } //Het kiem tra gui
  log_append(DIRECTION_TRANSMIT, command); //Ghi log
  save_event(DIRECTION_TRANSMIT, command); //Ghi DB
  return true; //Thanh cong
} //Het ham send_command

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

static void restart_simulation_timer(void){ //Dat lai timer mo phong theo chu ky hien tai
  if (SetTimer(main_window, TIMER_SIMULATION, simulation_period_milliseconds(), NULL)==0){ //Cung ID thi thay timer cu
    set_status_error("SetTimer failed"); //Bao loi
  } //Het kiem tra SetTimer
} //Het ham restart_simulation_timer

static void handle_measurement(const protocol_measurement_t *measurement, const char *timestamp){ //Xu ly 1 dong DATA hop le
  char text[VALUE_TEXT_LENGTH]; //Chuoi hien thi
  char sensor_buffer[PROTOCOL_SENSOR_NAME_MAXIMUM_LENGTH]; //Ten cam bien dang loc
  const char *sensor_filter; //NULL la tat ca

  SetWindowText(value_sensor, measurement->sensor_name); //Ten cam bien
  snprintf(text, sizeof(text), "%.1f %s", measurement->temperature, chart_celsius_unit()); //Nhiet do kem don vi
  SetWindowText(value_temperature, text); //Cap nhat
  snprintf(text, sizeof(text), "%.1f %%", measurement->humidity); //Do am kem don vi
  SetWindowText(value_humidity, text); //Cap nhat
  SetWindowText(value_received_time, timestamp); //Thoi diem nhan
  if (database_insert_measurement(timestamp, measurement->sensor_name, measurement->temperature, measurement->humidity)){ //Luu DB
    update_status_records(); //Dem lai bang measurements, cap nhat thanh trang thai
  } else if (database_is_open()){ //DB mo ma ghi loi
    set_status_error(database_last_error()); //Bao loi, khong crash
  } //Het kiem tra ghi DB
  ensure_sensor_listed(measurement->sensor_name); //Cam bien moi thi them vao bo loc
  live_append(timestamp, measurement->sensor_name, measurement->temperature, measurement->humidity); //Them vao bo dem Live
  sensor_filter = selected_sensor(sensor_buffer, sizeof(sensor_buffer)); //Cam bien dang loc
  if ((sensor_filter==NULL) || (strcmp(sensor_filter, measurement->sensor_name)==0)){ //Dong moi thuoc bo loc
    history_prepend(timestamp, measurement->sensor_name, measurement->temperature, measurement->humidity); //Ban ghi moi luon thuoc khoang "Last ..." hoac "All"
    list_insert_row(0, timestamp, measurement->sensor_name, measurement->temperature, measurement->humidity); //Chen len dau bang
    if (ListView_GetItemCount(list_history)>HISTORY_MAXIMUM_ROWS){ //Qua 1000 dong
      ListView_DeleteItem(list_history, ListView_GetItemCount(list_history) - 1); //Xoa dong cu nhat o cuoi
    } //Het kiem tra gioi han
  } //Het kiem tra bo loc
  show_chart(); //Ve lai do thi theo che do dang chon, ca Live va History deu co diem moi
  refresh_statistics(); //Thong ke co them mau moi
} //Het ham handle_measurement

static void handle_configuration(const protocol_configuration_t *configuration){ //Xu ly dong CONFIG
  char text[VALUE_TEXT_LENGTH]; //Chuoi hien thi

  snprintf(text, sizeof(text), "%lu ms", (unsigned long)configuration->period_milliseconds); //Chu ky doc
  SetWindowText(value_period, text); //Cap nhat
  chart_set_period(chart_window, (unsigned long)configuration->period_milliseconds); //Do thi ngat duong theo chu ky moi
  snprintf(text, sizeof(text), "%lu ms", (unsigned long)configuration->advertising_interval_milliseconds); //Chu ky quang ba
  SetWindowText(value_advertising, text); //Cap nhat
  if (configuration->filter_window<=1){ //1 mau la khong loc
    snprintf(text, sizeof(text), "%lu (no filtering)", (unsigned long)configuration->filter_window); //Ghi ro khong loc
  } else { //Co loc
    snprintf(text, sizeof(text), "%lu samples", (unsigned long)configuration->filter_window); //So mau
  } //Het kiem tra loc
  SetWindowText(value_filter, text); //Cap nhat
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

static void handle_received_line(const char *line){ //Xu ly 1 dong nhan tu board hoac bo mo phong
  protocol_line_t parsed; //Dong da phan tich
  char timestamp[DATABASE_TIMESTAMP_LENGTH]; //Thoi diem nhan
  char text[STATUS_TEXT_LENGTH]; //Chuoi thong bao

  log_append(DIRECTION_RECEIVE, line); //Moi dong deu hien trong log tho
  if (protocol_parse_line(line, &parsed)==false){ //Dong khac nhu log khoi dong
    return; //Khong xu ly them
  } //Het kiem tra phan tich
  format_timestamp(timestamp, sizeof(timestamp)); //Thoi diem nhan
  switch (parsed.type){ //Chon theo loai dong
    case PROTOCOL_LINE_DATA: //Du lieu do
      handle_measurement(&parsed.measurement, timestamp); //Hien thi, luu DB, ve do thi
      break; //Het DATA
    case PROTOCOL_LINE_CONFIGURATION: //Cau hinh
      save_event(DIRECTION_RECEIVE, line); //Luu su kien
      handle_configuration(&parsed.configuration); //Hien cau hinh
      break; //Het CONFIG
    case PROTOCOL_LINE_OK: //Lenh SET thanh cong
      save_event(DIRECTION_RECEIVE, line); //Luu su kien
      snprintf(text, sizeof(text), "Board accepted %s", parsed.message); //Thong bao
      set_status_message(text); //Hien len
      if (simulation_is_running()){ //Mo phong co the vua doi chu ky
        restart_simulation_timer(); //Dat lai timer
      } //Het kiem tra mo phong
      send_command(PROTOCOL_GET_CONFIGURATION_TEXT); //Hoi lai cau hinh de khung Board configuration dung voi board
      break; //Het OK
    case PROTOCOL_LINE_ERROR: //Board bao loi
      save_event(DIRECTION_RECEIVE, line); //Luu su kien
      snprintf(text, sizeof(text), "Board error: %s", parsed.message); //Thong bao
      set_status_message(text); //Hien len
      break; //Het ERROR
    default: //Khong xay ra vi protocol_parse_line da tra false
      break; //Khong lam gi
  } //Het switch loai dong
} //Het ham handle_received_line

static void disconnect_serial(const char *reason){ //Dong cong va cap nhat giao dien
  serial_port_close(); //Dung thread doc, dong cong
  set_status_text(STATUS_PART_CONNECTION, "Disconnected"); //Trang thai
  log_append(DIRECTION_INFORMATION, reason); //Ghi log
  update_connection_controls(); //Doi nut
} //Het ham disconnect_serial

static void connect_or_disconnect(void){ //Xu ly nut Connect/Disconnect
  char port_name[SERIAL_PORT_NAME_MAXIMUM_LENGTH]; //Cong dang chon
  char error_text[STATUS_TEXT_LENGTH]; //Chuoi loi
  char text[STATUS_TEXT_LENGTH]; //Chuoi thong bao

  if (serial_port_is_open()){ //Dang ket noi
    disconnect_serial("Disconnected by user"); //Ngat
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
  snprintf(text, sizeof(text), "Connected to %s (115200 8N1)", port_name); //Thong bao
  set_status_text(STATUS_PART_CONNECTION, text); //Trang thai
  set_status_message(text); //Thong bao
  log_append(DIRECTION_INFORMATION, text); //Ghi log
  update_connection_controls(); //Doi nut thanh Disconnect
  send_command(PROTOCOL_GET_CONFIGURATION_TEXT); //Hoi cau hinh ngay sau khi ket noi
} //Het ham connect_or_disconnect

static void handle_serial_disconnected(WPARAM session, DWORD error_code){ //Thread doc bao cong loi, vi du rut cap
  char error_text[STATUS_TEXT_LENGTH]; //Noi dung loi
  char text[STATUS_TEXT_LENGTH]; //Thong bao

  if ((serial_port_is_open()==false) || (session!=serial_port_session())){ //Thong bao cua lan ket noi cu
    return; //Bo qua
  } //Het kiem tra phien
  serial_port_format_error(error_code, error_text, sizeof(error_text)); //Doi ma loi sang chuoi
  snprintf(text, sizeof(text), "Connection lost: %.400s", error_text); //Thong bao, gioi han do dai noi dung loi
  disconnect_serial(text); //Dong cong, cap nhat giao dien
  set_status_error(text); //Bao loi
  refresh_port_list(); //Cong vua rut co the da bien mat
  set_status_error(text); //refresh_port_list ghi de thong bao nen ghi lai loi
} //Het ham handle_serial_disconnected

static void set_simulation_mode(bool enabled){ //Bat tat che do mo phong
  if (enabled){ //Bat
    simulation_start(main_window); //Bo mo phong gui dong khoi dong va CONFIG
    if (SetTimer(main_window, TIMER_SIMULATION, simulation_period_milliseconds(), NULL)==0){ //Tao timer loi
      simulation_stop(); //Tat lai
      SendMessage(check_simulation, BM_SETCHECK, BST_UNCHECKED, 0); //Bo dau tick
      set_status_error("SetTimer failed, simulation not started"); //Bao loi
    } else { //Thanh cong
      set_status_text(STATUS_PART_CONNECTION, "Simulation mode"); //Trang thai
      set_status_message("Simulation started, sensor name SIMULATION"); //Thong bao
      log_append(DIRECTION_INFORMATION, "Simulation mode started"); //Ghi log
    } //Het kiem tra SetTimer
  } else { //Tat
    KillTimer(main_window, TIMER_SIMULATION); //Dung timer
    simulation_stop(); //Dung tao du lieu
    set_status_text(STATUS_PART_CONNECTION, "Disconnected"); //Trang thai
    set_status_message("Simulation stopped"); //Thong bao
    log_append(DIRECTION_INFORMATION, "Simulation mode stopped"); //Ghi log
  } //Het chon bat tat
  update_connection_controls(); //Bat tat nut theo trang thai moi
} //Het ham set_simulation_mode

static void export_csv(void){ //Xuat khoang dang chon ra file CSV
  OPENFILENAME dialog; //Thong so hop thoai luu file
  SYSTEMTIME now; //Thoi gian dat ten file mac dinh
  char file_path[MAX_PATH]; //Duong dan file
  char sensor_buffer[PROTOCOL_SENSOR_NAME_MAXIMUM_LENGTH]; //Ten cam bien dang chon
  char text[STATUS_TEXT_LENGTH + MAX_PATH]; //Thong bao
  const char *sensor = selected_sensor(sensor_buffer, sizeof(sensor_buffer)); //NULL la tat ca
  long long exported_count = 0; //So dong da xuat
  DWORD dialog_error; //Ma loi hop thoai

  GetLocalTime(&now); //Gio hien tai
  snprintf(file_path, sizeof(file_path), "measurements_%04u%02u%02u_%02u%02u%02u.csv", (unsigned int)now.wYear, (unsigned int)now.wMonth, (unsigned int)now.wDay, (unsigned int)now.wHour, (unsigned int)now.wMinute, (unsigned int)now.wSecond); //Ten mac dinh khong trung
  memset(&dialog, 0, sizeof(dialog)); //Xoa cau truc
  dialog.lStructSize = sizeof(dialog); //Windows bat buoc dien kich thuoc
  dialog.hwndOwner = main_window; //Hop thoai thuoc cua so chinh
  dialog.lpstrFilter = "CSV files (*.csv)\0*.csv\0All files (*.*)\0*.*\0"; //Bo loc loai file, ket thuc bang 2 ky tu 0
  dialog.lpstrFile = file_path; //Bo dem nhan duong dan
  dialog.nMaxFile = sizeof(file_path); //Kich thuoc bo dem
  dialog.lpstrDefExt = "csv"; //Tu them duoi .csv
  dialog.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR; //Hoi khi ghi de, khong doi thu muc lam viec
  if (GetSaveFileName(&dialog)==FALSE){ //Nguoi dung huy hoac loi
    dialog_error = CommDlgExtendedError(); //0 la nguoi dung bam Cancel
    if (dialog_error!=0){ //Loi that
      snprintf(text, sizeof(text), "Save dialog failed (code %lu)", (unsigned long)dialog_error); //Mo ta loi
      set_status_error(text); //Bao loi
    } //Het kiem tra loi hop thoai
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

static void open_database(void){ //Mo measurements.db canh file .exe
  char path[DATABASE_PATH_MAXIMUM_LENGTH]; //Duong dan UTF-8
  char text[VALUE_TEXT_LENGTH]; //Thong bao

  if ((database_build_default_path(path, sizeof(path))==false) || (database_open(path)==false)){ //Loi tao duong dan hoac mo DB
    set_status_error(database_last_error()); //Bao loi, ung dung van chay nhung khong luu
    log_append(DIRECTION_INFORMATION, database_last_error()); //Ghi log
    return; //That bai
  } //Het kiem tra mo DB
  snprintf(text, sizeof(text), "Database: %s", DATABASE_FILE_NAME); //Chi hien ten file, duong dan day du qua dai cho khung log
  log_append(DIRECTION_INFORMATION, text); //Ghi log
} //Het ham open_database

static void erase_background(HDC device_context){ //To nen cua so chinh, bo qua vung control lon tu ve de khong nhap nhay khi doi kich thuoc
  HWND large_controls[3]; //Control tu ve toan bo vung cua minh
  RECT client; //Vung client cua so chinh
  RECT child; //Vung 1 control con
  int index; //Chi so control

  large_controls[0] = chart_window; //Do thi
  large_controls[1] = list_history; //Bang lich su
  large_controls[2] = edit_log; //Khung log
  for (index = 0; index<3; index++){ //Loai tung control khoi vung to
    if (large_controls[index]!=NULL){ //Control da tao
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
  return true; //Thanh cong
} //Het ham handle_create

static void handle_command(WORD identifier, WORD notification){ //Xu ly WM_COMMAND tu cac control
  HWND focused; //Control dang co con tro, dung cho phim Enter

  switch (identifier){ //Chon theo control
    case IDOK: //Phim Enter, IsDialogMessage gui IDOK
      focused = GetFocus(); //O dang go
      if (focused==edit_period){ //Dang o o chu ky doc
        send_set_command(PROTOCOL_PARAMETER_PERIOD, edit_period, "Period"); //Gui SET PERIOD
      } else if (focused==edit_advertising){ //Dang o o quang ba
        send_set_command(PROTOCOL_PARAMETER_ADVERTISING, edit_advertising, "Advertising interval"); //Gui SET ADV
      } else if (focused==edit_filter){ //Dang o o so mau loc
        send_set_command(PROTOCOL_PARAMETER_FILTER, edit_filter, "Filter window"); //Gui SET FILTER
      } //Het kiem tra o dang go
      break; //Het phim Enter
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
    case CONTROL_BUTTON_SET_PERIOD: //Nut Set chu ky doc
      send_set_command(PROTOCOL_PARAMETER_PERIOD, edit_period, "Period"); //Gui SET PERIOD
      break; //Het nut Set chu ky
    case CONTROL_BUTTON_SET_ADVERTISING: //Nut Set chu ky quang ba
      send_set_command(PROTOCOL_PARAMETER_ADVERTISING, edit_advertising, "Advertising interval"); //Gui SET ADV
      break; //Het nut Set quang ba
    case CONTROL_BUTTON_SET_FILTER: //Nut Set so mau loc
      send_set_command(PROTOCOL_PARAMETER_FILTER, edit_filter, "Filter window"); //Gui SET FILTER
      break; //Het nut Set loc
    case CONTROL_BUTTON_GET_CONFIGURATION: //Nut Get config
      configuration_requested_by_user = true; //Cho CONFIG de bao len thanh trang thai
      if (send_command(PROTOCOL_GET_CONFIGURATION_TEXT)){ //Gui GET CONFIG
        set_status_message("Requesting configuration..."); //Thong bao
      } //Het kiem tra gui
      break; //Het nut Get config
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
    case WM_CTLCOLORSTATIC: //EDIT chi doc ve nen xam, doi sang trang cho log de doc
      if ((HWND)long_parameter==edit_log){ //Chi ap dung cho khung log
        SetBkColor((HDC)word_parameter, GetSysColor(COLOR_WINDOW)); //Nen chu mau trang
        return (LRESULT)GetSysColorBrush(COLOR_WINDOW); //Co to he thong, khong can xoa
      } //Het kiem tra khung log
      break; //Control khac de mac dinh
    case WM_APP_SERIAL_LINE: //Thread doc hoac bo mo phong gui 1 dong
      handle_received_line((const char *)long_parameter); //Xu ly dong
      free((char *)long_parameter); //Giai phong chuoi malloc ben gui
      return 0; //Da xu ly
    case WM_APP_SERIAL_DISCONNECTED: //Thread doc bao mat ket noi
      handle_serial_disconnected(word_parameter, (DWORD)long_parameter); //Tu ngat
      return 0; //Da xu ly
    case WM_TIMER: //Timer het han
      if (word_parameter==TIMER_SIMULATION){ //Timer mo phong
        simulation_generate_measurement(); //Tao 1 dong DATA gia
      } //Het kiem tra timer
      return 0; //Da xu ly
    case WM_DESTROY: //Nguoi dung bam nut X
      KillTimer(window, TIMER_SIMULATION); //Dung timer mo phong
      simulation_stop(); //Dung mo phong
      serial_port_close(); //Dung thread doc, dong cong
      discard_pending_lines(); //Giai phong dong con trong hang doi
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
  return chart_register(instance); //Dang ky lop do thi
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
