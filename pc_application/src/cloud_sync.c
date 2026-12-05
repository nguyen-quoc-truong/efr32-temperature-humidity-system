#include <stdarg.h> //Kieu va_list cho post_log
#include <stdio.h> //Ham snprintf, vsnprintf, sscanf
#include <stdlib.h> //Ham malloc, free
#include <string.h> //Ham strcmp, strlen, strchr, memset
#include <windows.h> //Thread, event, CRITICAL_SECTION, thoi gian
#include "application_messages.h" //Ma thong diep WM_APP_CLOUD_*
#include "cloud_sync.h" //Khai bao cac ham cua module nay
#include "http_client.h" //Gui yeu cau HTTPS
#include "json_writer.h" //Ghep va doc JSON

#define CLOUD_STOP_TIMEOUT_MILLISECONDS 15000 //Cho thread dung toi da 15 s, yeu cau dang chay co timeout 10 s moi buoc
#define TOKEN_REFRESH_MARGIN_MILLISECONDS 60000 //Lam moi token khi con duoi 60 s
#define TOKEN_DEFAULT_LIFETIME_SECONDS 3600 //Supabase mac dinh 1 gio neu khong doc duoc expires_in
#define ACCESS_TOKEN_LENGTH 4096 //Access token JWT dai khoang 1 KB, du phong
#define REFRESH_TOKEN_LENGTH 512 //Refresh token ngan
#define URL_LENGTH 2048 //Do dai toi da 1 URL kem query string
#define HEADER_LENGTH (ACCESS_TOKEN_LENGTH + CLOUD_API_KEY_LENGTH + 512) //apikey, Authorization va header them
#define ISO_TIME_LENGTH 64 //Du cho 'YYYY-MM-DDTHH:MM:SS+07:00', du phong de snprintf khong bao bi cat
#define ENCODED_LENGTH 256 //Gia tri da ma hoa phan tram
#define OFFSET_TEXT_LENGTH 16 //Du cho '+07:00', du phong de snprintf khong bao bi cat
#define MAXIMUM_BATCHES_PER_CYCLE 10 //Ton dong nhieu thi gui lien 10 lo roi xu ly yeu cau khac
#define MILLISECONDS_PER_SECOND 1000 //Doi giay sang ms
#define FILETIME_UNITS_PER_SECOND 10000000ULL //FILETIME dem theo 100 ns
#define SECONDS_PER_DAY 86400ULL //So giay 1 ngay
#define SECONDS_PER_MINUTE 60 //So giay 1 phut
#define MINUTES_PER_HOUR 60 //So phut 1 gio
#define HTTP_OK_FIRST 200 //Ma 2xx dau tien
#define HTTP_OK_LAST 299 //Ma 2xx cuoi cung
#define HTTP_UNAUTHORIZED 401 //Token het han hoac sai
#define HTTP_FORBIDDEN 403 //RLS tu choi, thuong do cau hinh policy sai, khong phai loi du lieu
#define HTTP_RANGE_NOT_SATISFIABLE 416 //PostgREST tra khi Range vuot so ban ghi, Content-Range van co tong
#define MEASUREMENTS_PATH "/rest/v1/measurements" //Bang measurements qua PostgREST

typedef enum{ //Ket qua gui 1 lo
  UPLOAD_OK, //Cloud nhan (201, 200), ke ca ban ghi trung bi bo qua
  UPLOAD_RETRY_LATER, //Mat mang, timeout, 5xx, 403: giu nguyen synced = 0, thu lai sau
  UPLOAD_AUTH_FAILED, //Token het han va lam moi that bai
  UPLOAD_REJECTED //Loi 4xx khac, vi du vi pham check
} upload_result_t; //Phan loai phan hoi

static HANDLE thread_handle = NULL; //Thread dong bo
static HANDLE stop_event = NULL; //Bao thread dung, manual reset
static HANDLE wake_event = NULL; //Danh thuc thread khi co yeu cau moi, auto reset
static CRITICAL_SECTION shared_lock; //Bao ve cac bien chia se giua thread giao dien va thread dong bo
static bool shared_lock_ready = false; //Da InitializeCriticalSection
static HWND notify_window = NULL; //Cua so nhan PostMessage
static char database_path[DATABASE_PATH_MAXIMUM_LENGTH]; //Duong dan measurements.db, chep luc start

static cloud_settings_t shared_settings; //Cau hinh moi nhat do giao dien dat, doc trong shared_lock
static bool shared_settings_changed = false; //Giao dien vua doi cau hinh
static bool shared_login_requested = false; //Nguoi dung bam Login
static char shared_password[CLOUD_PASSWORD_LENGTH]; //Mat khau cho thread dung, xoa ngay sau khi lay
static bool shared_sync_requested = false; //Nguoi dung bam Sync now
static bool shared_verify_requested = false; //Nguoi dung bam Verify cloud
static bool shared_download_requested = false; //Nguoi dung bam Download from cloud
static cloud_download_filter_t shared_download_filter; //Bo loc tai du lieu

static cloud_settings_t settings; //Ban sao cau hinh cua thread, chi thread dong bo dung
static database_connection_t *connection = NULL; //Ket noi SQLite rieng cua thread
static bool logged_in = false; //Dang co phien dang nhap
static char access_token[ACCESS_TOKEN_LENGTH]; //Token gui trong Authorization, chi trong bo nho
static char refresh_token[REFRESH_TOKEN_LENGTH]; //Token lam moi phien, chi trong bo nho, khong ghi file
static char session_email[CLOUD_EMAIL_LENGTH]; //Email cua phien dang nhap
static ULONGLONG token_expiry_tick = 0; //GetTickCount64 luc access token het han
static cloud_state_t state = CLOUD_STATE_NOT_CONFIGURED; //Trang thai hien tai
static int retry_delay_seconds = 0; //Thoi gian cho lan thu lai gan nhat, 0 la khong loi
static ULONGLONG next_sync_tick = 0; //Thoi diem chu ky dong bo tiep theo
static char last_sync_text[CLOUD_TIME_TEXT_LENGTH]; //Gio lan gui thanh cong gan nhat
static database_sync_row_t batch_rows[DATABASE_SYNC_BATCH_MAXIMUM]; //Lo ban ghi dang gui, static vi khoang 13 KB
static long long batch_identifiers[DATABASE_SYNC_BATCH_MAXIMUM]; //id cua lo de danh dau synced

static bool post_to_window(UINT message, void *data){ //Gui du lieu malloc cho cua so chinh, gui loi thi tu free
  if ((notify_window==NULL) || (PostMessage(notify_window, message, 0, (LPARAM)data)==FALSE)){ //Cua so da dong hoac hang doi day
    free(data); //Khong ai nhan, tu giai phong
    return false; //That bai
  } //Het kiem tra PostMessage
  return true; //Cua so chinh se free
} //Het ham post_to_window

static void post_log(const char *format, ...){ //Gui 1 dong log cho cua so chinh, khong cham vao control tu thread nay
  char *text = (char *)malloc(CLOUD_MESSAGE_LENGTH); //Chuoi log, cua so chinh free
  va_list arguments; //Danh sach tham so

  if (text==NULL){ //Het bo nho
    return; //Bo dong log
  } //Het kiem tra malloc
  va_start(arguments, format); //Bat dau doc tham so
  vsnprintf(text, CLOUD_MESSAGE_LENGTH, format, arguments); //Dinh dang, qua dai thi cat
  va_end(arguments); //Ket thuc doc tham so
  post_to_window(WM_APP_CLOUD_LOG, text); //Gui
} //Het ham post_log

static void format_local_now(char *buffer, size_t size){ //Gio dia phuong 'YYYY-MM-DD HH:MM:SS'
  SYSTEMTIME now; //Thoi gian hien tai

  GetLocalTime(&now); //Gio dia phuong
  snprintf(buffer, size, "%04u-%02u-%02u %02u:%02u:%02u", (unsigned int)now.wYear, (unsigned int)now.wMonth, (unsigned int)now.wDay, (unsigned int)now.wHour, (unsigned int)now.wMinute, (unsigned int)now.wSecond); //Cung dinh dang voi cot timestamp
} //Het ham format_local_now

static void publish_status(void){ //Gui trang thai, so ban ghi theo trang thai cho cua so chinh
  cloud_status_t *status = (cloud_status_t *)malloc(sizeof(cloud_status_t)); //Cua so chinh free

  if (status==NULL){ //Het bo nho
    return; //Lan sau gui lai
  } //Het kiem tra malloc
  memset(status, 0, sizeof(*status)); //Xoa cau truc
  status->state = state; //Trang thai
  status->retry_seconds = retry_delay_seconds; //So giay den lan thu lai
  if (logged_in){ //Co phien
    snprintf(status->email, sizeof(status->email), "%s", session_email); //Email dang dang nhap
  } //Het kiem tra phien
  status->counts_valid = database_count_sync_states(connection, &status->counts); //Pending, Synced, Rejected by cloud tu ket noi rieng
  snprintf(status->last_sync, sizeof(status->last_sync), "%s", last_sync_text); //Lan gui thanh cong gan nhat
  post_to_window(WM_APP_CLOUD_STATUS, status); //Gui
} //Het ham publish_status

static void set_state(cloud_state_t new_state){ //Doi trang thai va bao ngay
  state = new_state; //Luu
  publish_status(); //Bao cua so chinh
} //Het ham set_state

static bool stop_requested(void){ //Kiem tra cua so chinh da yeu cau dung chua
  return WaitForSingleObject(stop_event, 0)==WAIT_OBJECT_0; //Khong cho
} //Het ham stop_requested

static void clear_session(void){ //Xoa token khoi bo nho
  logged_in = false; //Het phien
  SecureZeroMemory(access_token, sizeof(access_token)); //Xoa han, trinh bien dich khong duoc bo qua
  SecureZeroMemory(refresh_token, sizeof(refresh_token)); //Xoa han
  session_email[0] = '\0'; //Khong con email
  token_expiry_tick = 0; //Khong con han
} //Het ham clear_session

static void local_offset_text(char *buffer, size_t size){ //Mui gio cua may dang '+07:00'
  TIME_ZONE_INFORMATION zone; //Thong tin mui gio
  DWORD zone_result = GetTimeZoneInformation(&zone); //Mui gio hien tai
  long bias = 0; //UTC = gio dia phuong + bias (phut)
  long offset; //Gio dia phuong - UTC (phut)
  char sign = '+'; //Dau cua offset

  if (zone_result!=TIME_ZONE_ID_INVALID){ //Doc duoc mui gio
    bias = zone.Bias; //Do lech chuan
    if (zone_result==TIME_ZONE_ID_DAYLIGHT){ //Dang gio mua he
      bias += zone.DaylightBias; //Cong them
    } else if (zone_result==TIME_ZONE_ID_STANDARD){ //Dang gio chuan
      bias += zone.StandardBias; //Thuong la 0
    } //Het kiem tra gio mua he
  } //Het kiem tra doc mui gio
  offset = -bias; //Viet Nam: bias -420 phut thanh +420
  if (offset<0){ //Mui gio phia tay
    sign = '-'; //Dau tru
    offset = -offset; //Lay tri tuyet doi
  } //Het kiem tra dau
  snprintf(buffer, size, "%c%02ld:%02ld", sign, offset/MINUTES_PER_HOUR, offset%MINUTES_PER_HOUR); //Vi du +07:00
} //Het ham local_offset_text

static bool local_to_iso(const char *timestamp, char *buffer, size_t size){ //'2026-12-05 15:49:31' thanh '2026-12-05T15:49:31+07:00'
  char offset[OFFSET_TEXT_LENGTH]; //Mui gio may

  if ((strlen(timestamp)!=19) || (timestamp[10]!=' ')){ //Sai dinh dang cot timestamp
    return false; //Khong doi
  } //Het kiem tra dinh dang
  local_offset_text(offset, sizeof(offset)); //'+07:00'
  snprintf(buffer, size, "%.10sT%.8s%s", timestamp, timestamp + 11, offset); //Ngay, 'T', gio, mui gio
  return true; //Thanh cong
} //Het ham local_to_iso

static ULONGLONG system_time_to_seconds(const SYSTEMTIME *time){ //Doi SYSTEMTIME sang so giay de cong tru, 0 khi loi
  FILETIME file_time; //So 100 ns tu 1601
  ULARGE_INTEGER value; //Ghep 2 nua FILETIME

  if (SystemTimeToFileTime(time, &file_time)==FALSE){ //Ngay gio sai
    return 0; //Loi
  } //Het kiem tra doi
  value.LowPart = file_time.dwLowDateTime; //Nua thap
  value.HighPart = file_time.dwHighDateTime; //Nua cao
  return value.QuadPart/FILETIME_UNITS_PER_SECOND; //Doi sang giay
} //Het ham system_time_to_seconds

static bool seconds_to_system_time(ULONGLONG seconds, SYSTEMTIME *time){ //Doi nguoc so giay sang SYSTEMTIME
  FILETIME file_time; //So 100 ns tu 1601
  ULARGE_INTEGER value; //Ghep 2 nua FILETIME

  value.QuadPart = seconds*FILETIME_UNITS_PER_SECOND; //Doi sang 100 ns
  file_time.dwLowDateTime = value.LowPart; //Nua thap
  file_time.dwHighDateTime = value.HighPart; //Nua cao
  return FileTimeToSystemTime(&file_time, time)!=FALSE; //Doi
} //Het ham seconds_to_system_time

static void local_day_text(int days_ago, char *buffer, size_t size){ //Ngay dia phuong cach hom nay days_ago ngay, dang 'YYYY-MM-DD'
  SYSTEMTIME now; //Gio dia phuong
  SYSTEMTIME day; //Ngay can tinh
  ULONGLONG seconds; //So giay

  GetLocalTime(&now); //Hom nay
  now.wHour = 12; //Giua ngay de tru ngay khong bi lech do gio mua he
  now.wMinute = 0; //Bo phut
  now.wSecond = 0; //Bo giay
  now.wMilliseconds = 0; //Bo ms
  seconds = system_time_to_seconds(&now) - (ULONGLONG)days_ago*SECONDS_PER_DAY; //Lui ve truoc
  if (seconds_to_system_time(seconds, &day)==false){ //Loi doi
    day = now; //Dung hom nay
  } //Het kiem tra doi
  snprintf(buffer, size, "%04u-%02u-%02u", (unsigned int)day.wYear, (unsigned int)day.wMonth, (unsigned int)day.wDay); //Dinh dang ngay
} //Het ham local_day_text

static void next_day_text(const char *day_text, char *buffer, size_t size){ //Ngay sau 'YYYY-MM-DD'
  SYSTEMTIME day; //Ngay
  SYSTEMTIME next; //Ngay sau
  unsigned int year = 0; //Nam
  unsigned int month = 0; //Thang
  unsigned int day_of_month = 0; //Ngay trong thang

  memset(&day, 0, sizeof(day)); //Xoa cau truc
  if (sscanf(day_text, "%4u-%2u-%2u", &year, &month, &day_of_month)!=3){ //Sai dinh dang
    snprintf(buffer, size, "%s", day_text); //Giu nguyen
    return; //Xong
  } //Het kiem tra doc
  day.wYear = (WORD)year; //Nam
  day.wMonth = (WORD)month; //Thang
  day.wDay = (WORD)day_of_month; //Ngay
  day.wHour = 12; //Giua ngay
  if (seconds_to_system_time(system_time_to_seconds(&day) + SECONDS_PER_DAY, &next)==false){ //Cong 1 ngay
    snprintf(buffer, size, "%s", day_text); //Giu nguyen
    return; //Xong
  } //Het kiem tra doi
  snprintf(buffer, size, "%04u-%02u-%02u", (unsigned int)next.wYear, (unsigned int)next.wMonth, (unsigned int)next.wDay); //Dinh dang ngay
} //Het ham next_day_text

static void range_start_iso(long range_seconds, char *buffer, size_t size){ //Thoi diem cach day range_seconds giay, dang ISO kem mui gio
  SYSTEMTIME now; //Gio dia phuong
  SYSTEMTIME start; //Dau khoang
  char offset[OFFSET_TEXT_LENGTH]; //Mui gio

  GetLocalTime(&now); //Bay gio
  now.wMilliseconds = 0; //Bo ms
  if (seconds_to_system_time(system_time_to_seconds(&now) - (ULONGLONG)range_seconds, &start)==false){ //Lui ve truoc
    start = now; //Loi thi dung bay gio
  } //Het kiem tra doi
  local_offset_text(offset, sizeof(offset)); //'+07:00'
  snprintf(buffer, size, "%04u-%02u-%02uT%02u:%02u:%02u%s", (unsigned int)start.wYear, (unsigned int)start.wMonth, (unsigned int)start.wDay, (unsigned int)start.wHour, (unsigned int)start.wMinute, (unsigned int)start.wSecond, offset); //Dinh dang ISO 8601
} //Het ham range_start_iso

static void iso_to_local(const char *iso, char *buffer, size_t size){ //'2026-12-05T08:49:31.123+00:00' thanh gio dia phuong '2026-12-05 15:49:31'
  SYSTEMTIME parsed; //Thoi diem theo mui gio trong chuoi
  SYSTEMTIME universal; //Thoi diem UTC
  SYSTEMTIME local; //Thoi diem dia phuong
  unsigned int fields[6] = {0, 0, 0, 0, 0, 0}; //Nam, thang, ngay, gio, phut, giay
  unsigned int offset_hours = 0; //Gio cua mui gio
  unsigned int offset_minutes = 0; //Phut cua mui gio
  long offset_seconds = 0; //Mui gio tinh bang giay
  const char *cursor; //Vi tri sau phan giay

  if ((strlen(iso)<19) || (sscanf(iso, "%4u-%2u-%2uT%2u:%2u:%2u", &fields[0], &fields[1], &fields[2], &fields[3], &fields[4], &fields[5])!=6)){ //Sai dinh dang
    snprintf(buffer, size, "%s", iso); //Hien nguyen van
    return; //Xong
  } //Het kiem tra doc
  cursor = iso + 19; //Sau 'YYYY-MM-DDTHH:MM:SS'
  if (*cursor=='.'){ //Co phan le cua giay
    cursor++; //Qua dau cham
    while ((*cursor>='0') && (*cursor<='9')){ //Bo cac chu so
      cursor++; //Sang ky tu sau
    } //Het vong lap
  } //Het kiem tra phan le
  if (((*cursor=='+') || (*cursor=='-')) && (sscanf(cursor + 1, "%2u:%2u", &offset_hours, &offset_minutes)>=1)){ //Mui gio dang +07:00 hoac +07
    offset_seconds = (long)(offset_hours*MINUTES_PER_HOUR + offset_minutes)*SECONDS_PER_MINUTE; //Doi sang giay
    if (*cursor=='-'){ //Mui gio phia tay
      offset_seconds = -offset_seconds; //Doi dau
    } //Het kiem tra dau
  } //Het kiem tra mui gio, 'Z' hoac khong co la UTC
  memset(&parsed, 0, sizeof(parsed)); //Xoa cau truc
  parsed.wYear = (WORD)fields[0]; //Nam
  parsed.wMonth = (WORD)fields[1]; //Thang
  parsed.wDay = (WORD)fields[2]; //Ngay
  parsed.wHour = (WORD)fields[3]; //Gio
  parsed.wMinute = (WORD)fields[4]; //Phut
  parsed.wSecond = (WORD)fields[5]; //Giay
  if ((seconds_to_system_time(system_time_to_seconds(&parsed) - (ULONGLONG)(long long)offset_seconds, &universal)==false) || (SystemTimeToTzSpecificLocalTime(NULL, &universal, &local)==FALSE)){ //Tru mui gio ra UTC roi doi sang gio may
    snprintf(buffer, size, "%s", iso); //Loi thi hien nguyen van
    return; //Xong
  } //Het kiem tra doi
  snprintf(buffer, size, "%04u-%02u-%02u %02u:%02u:%02u", (unsigned int)local.wYear, (unsigned int)local.wMonth, (unsigned int)local.wDay, (unsigned int)local.wHour, (unsigned int)local.wMinute, (unsigned int)local.wSecond); //Cung dinh dang voi SQLite
} //Het ham iso_to_local

static void describe_response(const http_response_t *response, char *buffer, size_t size){ //Mo ta loi tu phan hoi: loi truyen hoac noi dung loi Supabase
  char message[CLOUD_MESSAGE_LENGTH] = ""; //Noi dung loi trong JSON
  char code[32] = ""; //Ma loi Postgres, vi du 23514 la vi pham check

  if (response->status_code==0){ //Khong co phan hoi
    snprintf(buffer, size, "%s", response->error_text); //Mo ta loi WinHTTP
    return; //Xong
  } //Het kiem tra loi truyen
  if (response->body!=NULL){ //Co than JSON
    if ((json_get_string(response->body, response->body_length, "message", message, sizeof(message))==false) && (json_get_string(response->body, response->body_length, "msg", message, sizeof(message))==false) && (json_get_string(response->body, response->body_length, "error_description", message, sizeof(message))==false)){ //PostgREST dung message, Auth dung msg hoac error_description
      json_get_string(response->body, response->body_length, "error", message, sizeof(message)); //Dang loi OAuth
    } //Het tim noi dung loi
    json_get_string(response->body, response->body_length, "code", code, sizeof(code)); //Ma loi neu co
  } //Het kiem tra than
  if (message[0]=='\0'){ //Khong co noi dung
    snprintf(message, sizeof(message), "no error message"); //Ghi chung
  } //Het kiem tra noi dung
  if (code[0]!='\0'){ //Co ma loi
    snprintf(buffer, size, "HTTP %d: %.300s (code %s)", response->status_code, message, code); //Vi du "HTTP 400: ... violates check constraint (code 23514)"
  } else { //Khong co ma
    snprintf(buffer, size, "HTTP %d: %.300s", response->status_code, message); //Vi du "HTTP 400: Invalid login credentials"
  } //Het kiem tra ma
} //Het ham describe_response

static bool is_success(const http_response_t *response){ //Ma 2xx
  return (response->status_code>=HTTP_OK_FIRST) && (response->status_code<=HTTP_OK_LAST); //200, 201, 204...
} //Het ham is_success

static bool store_tokens(const http_response_t *response){ //Doc access_token, refresh_token, expires_in tu phan hoi dang nhap hoac lam moi
  double expires_in = TOKEN_DEFAULT_LIFETIME_SECONDS; //Thoi han token, giay

  if ((response->body==NULL) || (json_get_string(response->body, response->body_length, "access_token", access_token, sizeof(access_token))==false) || (json_get_string(response->body, response->body_length, "refresh_token", refresh_token, sizeof(refresh_token))==false)){ //Thieu token
    clear_session(); //Khong de lai token do dang
    return false; //That bai
  } //Het kiem tra token
  if ((json_get_number(response->body, response->body_length, "expires_in", &expires_in)==false) || (expires_in<=0)){ //Khong co thoi han
    expires_in = TOKEN_DEFAULT_LIFETIME_SECONDS; //Dung mac dinh
  } //Het kiem tra thoi han
  token_expiry_tick = GetTickCount64() + (ULONGLONG)(expires_in*MILLISECONDS_PER_SECOND); //Thoi diem het han theo dong ho may
  logged_in = true; //Co phien
  return true; //Thanh cong
} //Het ham store_tokens

static void build_auth_url(const char *grant_type, char *buffer, size_t size){ //URL lay token
  snprintf(buffer, size, "%s/auth/v1/token?grant_type=%s", settings.url, grant_type); //password hoac refresh_token
} //Het ham build_auth_url

static void build_public_headers(char *buffer, size_t size){ //Header cho Auth: chi apikey
  snprintf(buffer, size, "apikey: %s\r\nContent-Type: application/json\r\n", settings.api_key); //Khong co Authorization
} //Het ham build_public_headers

static void login(char *password){ //Dang nhap bang email va mat khau, xoa mat khau khi xong
  json_writer_t writer; //Than yeu cau
  http_response_t response; //Phan hoi
  char url[URL_LENGTH]; //URL dang nhap
  char headers[HEADER_LENGTH]; //Header
  char error_text[CLOUD_MESSAGE_LENGTH]; //Mo ta loi

  clear_session(); //Bo phien cu
  if ((cloud_settings_is_complete(&settings)==false) || (settings.email[0]=='\0')){ //Thieu cau hinh
    SecureZeroMemory(password, CLOUD_PASSWORD_LENGTH); //Xoa mat khau
    post_log("Cloud login failed: fill in Url, ApiKey, Email and DeviceId first"); //Ghi log
    set_state((cloud_settings_is_complete(&settings)) ? CLOUD_STATE_LOGIN_REQUIRED : CLOUD_STATE_NOT_CONFIGURED); //Trang thai
    return; //Khong gui
  } //Het kiem tra cau hinh
  set_state(CLOUD_STATE_LOGGING_IN); //Bao dang dang nhap
  if (json_writer_initialize(&writer)==false){ //Het bo nho
    SecureZeroMemory(password, CLOUD_PASSWORD_LENGTH); //Xoa mat khau
    post_log("Cloud login failed: out of memory"); //Ghi log
    set_state(CLOUD_STATE_LOGIN_REQUIRED); //Trang thai
    return; //Khong gui
  } //Het kiem tra bo nho
  json_writer_append_raw(&writer, "{"); //Mo object
  json_writer_append_key(&writer, "email"); //Khoa email
  json_writer_append_string(&writer, settings.email); //Escape dung neu co ky tu dac biet
  json_writer_append_raw(&writer, ","); //Phan cach
  json_writer_append_key(&writer, "password"); //Khoa password
  json_writer_append_string(&writer, password); //Mat khau, escape " va \.
  json_writer_append_raw(&writer, "}"); //Dong object
  SecureZeroMemory(password, CLOUD_PASSWORD_LENGTH); //Mat khau da nam trong than yeu cau, xoa ban goc ngay
  build_auth_url("password", url, sizeof(url)); //URL dang nhap
  build_public_headers(headers, sizeof(headers)); //Header
  if (json_writer_succeeded(&writer)){ //Ghep thanh cong
    http_request("POST", url, headers, writer.buffer, &response); //Gui
  } else { //Loi ghep
    memset(&response, 0, sizeof(response)); //Coi nhu loi truyen
    snprintf(response.error_text, sizeof(response.error_text), "Cannot build request"); //Mo ta
  } //Het kiem tra ghep
  SecureZeroMemory(writer.buffer, writer.capacity); //Xoa than co mat khau truoc khi free
  json_writer_free(&writer); //Giai phong
  if ((is_success(&response)) && (store_tokens(&response))){ //Dang nhap thanh cong
    snprintf(session_email, sizeof(session_email), "%s", settings.email); //Nho email cua phien
    retry_delay_seconds = 0; //Bo trang thai loi cu
    next_sync_tick = 0; //Dong bo ngay
    post_log("Cloud login OK: %s (token valid %llu s)", session_email, (unsigned long long)((token_expiry_tick - GetTickCount64())/MILLISECONDS_PER_SECOND)); //Ghi log, khong ghi token
    set_state(CLOUD_STATE_ONLINE); //Trang thai
  } else { //That bai
    describe_response(&response, error_text, sizeof(error_text)); //Ly do tu Supabase hoac WinHTTP
    post_log("Cloud login failed: %s", error_text); //Vi du "HTTP 400: Invalid login credentials"
    set_state(CLOUD_STATE_LOGIN_REQUIRED); //Trang thai
  } //Het kiem tra dang nhap
  SecureZeroMemory(response.body, response.body_length); //Than phan hoi co token, xoa truoc khi free
  http_response_free(&response); //Giai phong
} //Het ham login

typedef enum{ //Ket qua lam moi token
  REFRESH_OK, //Co token moi
  REFRESH_NETWORK_ERROR, //Mat mang, thu lai sau, van giu refresh token
  REFRESH_REJECTED //Refresh token het han hoac bi thu hoi, phai dang nhap lai
} refresh_result_t; //Ket qua refresh_session

static refresh_result_t refresh_session(void){ //Doi refresh token lay access token moi
  json_writer_t writer; //Than yeu cau
  http_response_t response; //Phan hoi
  char url[URL_LENGTH]; //URL lam moi
  char headers[HEADER_LENGTH]; //Header
  char error_text[CLOUD_MESSAGE_LENGTH]; //Mo ta loi
  refresh_result_t result; //Ket qua

  if (refresh_token[0]=='\0'){ //Khong co refresh token
    return REFRESH_REJECTED; //Phai dang nhap
  } //Het kiem tra token
  if (json_writer_initialize(&writer)==false){ //Het bo nho
    return REFRESH_NETWORK_ERROR; //Thu lai sau
  } //Het kiem tra bo nho
  json_writer_append_raw(&writer, "{"); //Mo object
  json_writer_append_key(&writer, "refresh_token"); //Khoa
  json_writer_append_string(&writer, refresh_token); //Gia tri
  json_writer_append_raw(&writer, "}"); //Dong object
  build_auth_url("refresh_token", url, sizeof(url)); //URL lam moi
  build_public_headers(headers, sizeof(headers)); //Header
  memset(&response, 0, sizeof(response)); //Mac dinh loi truyen
  if (json_writer_succeeded(&writer)){ //Ghep thanh cong
    http_request("POST", url, headers, writer.buffer, &response); //Gui
  } //Het kiem tra ghep
  SecureZeroMemory(writer.buffer, writer.capacity); //Xoa than co refresh token
  json_writer_free(&writer); //Giai phong
  if ((is_success(&response)) && (store_tokens(&response))){ //Co token moi, refresh token cu bi thay boi token moi
    result = REFRESH_OK; //Thanh cong
    post_log("Cloud token refreshed (valid %llu s)", (unsigned long long)((token_expiry_tick - GetTickCount64())/MILLISECONDS_PER_SECOND)); //Ghi log
  } else if (http_is_transport_error(&response)){ //Mat mang
    describe_response(&response, error_text, sizeof(error_text)); //Ly do
    post_log("Cloud token refresh postponed: %s", error_text); //Ghi log
    result = REFRESH_NETWORK_ERROR; //Thu lai sau
  } else { //Supabase tu choi
    describe_response(&response, error_text, sizeof(error_text)); //Ly do
    post_log("Cloud token refresh failed: %s. Login required", error_text); //Ghi log
    clear_session(); //Xoa token
    result = REFRESH_REJECTED; //Phai dang nhap lai
  } //Het kiem tra ket qua
  SecureZeroMemory(response.body, response.body_length); //Than co token, xoa truoc khi free
  http_response_free(&response); //Giai phong
  return result; //Tra ket qua
} //Het ham refresh_session

static bool authorized_request(const char *method, const char *url, const char *extra_headers, const char *body, http_response_t *response){ //Gui yeu cau REST kem token, gap 401 thi lam moi token 1 lan roi gui lai
  char headers[HEADER_LENGTH]; //Header day du
  int attempt; //Lan gui
  refresh_result_t refresh_result; //Ket qua lam moi

  memset(response, 0, sizeof(*response)); //Mac dinh loi truyen
  for (attempt = 0; attempt<2; attempt++){ //Toi da 2 lan: lan dau va sau khi lam moi token
    snprintf(headers, sizeof(headers), "apikey: %s\r\nAuthorization: Bearer %s\r\n%s", settings.api_key, access_token, extra_headers); //apikey va token cua nguoi dung
    http_request(method, url, headers, body, response); //Gui
    SecureZeroMemory(headers, sizeof(headers)); //Header co token
    if ((response->status_code!=HTTP_UNAUTHORIZED) || (attempt>0)){ //Khong phai 401 hoac da thu lai roi
      return response->status_code!=0; //Tra ket qua
    } //Het kiem tra 401
    http_response_free(response); //Bo phan hoi 401
    post_log("Cloud request returned 401, refreshing token"); //Ghi log
    refresh_result = refresh_session(); //Lam moi 1 lan
    memset(response, 0, sizeof(*response)); //Xoa phan hoi cu
    if (refresh_result==REFRESH_NETWORK_ERROR){ //Mat mang luc lam moi
      snprintf(response->error_text, sizeof(response->error_text), "Token refresh failed: network error"); //Coi nhu loi truyen
      return false; //Thu lai sau
    } //Het kiem tra loi mang
    if (refresh_result==REFRESH_REJECTED){ //Phai dang nhap lai
      response->status_code = HTTP_UNAUTHORIZED; //Giu ma 401 de nguoi goi chuyen Login required
      snprintf(response->error_text, sizeof(response->error_text), "Login required"); //Mo ta
      return true; //Co ket qua (401)
    } //Het kiem tra bi tu choi
  } //Het vong lap gui
  return response->status_code!=0; //Khong toi day
} //Het ham authorized_request

static void enter_offline(const char *reason){ //Mat mang hoac loi server: cho 5, 10, 20, 40, 60 s
  if (retry_delay_seconds==0){ //Lan loi dau tien
    retry_delay_seconds = CLOUD_RETRY_FIRST_SECONDS; //5 s
  } else { //Loi lien tiep
    retry_delay_seconds *= 2; //Gap doi
    if (retry_delay_seconds>CLOUD_RETRY_MAXIMUM_SECONDS){ //Vuot toi da
      retry_delay_seconds = CLOUD_RETRY_MAXIMUM_SECONDS; //60 s
    } //Het kiem tra toi da
  } //Het kiem tra lan dau
  next_sync_tick = GetTickCount64() + (ULONGLONG)retry_delay_seconds*MILLISECONDS_PER_SECOND; //Lan thu sau
  post_log("Cloud offline: %s. Data kept in SQLite, retry in %d s", reason, retry_delay_seconds); //Ghi log
  set_state(CLOUD_STATE_OFFLINE); //Trang thai
} //Het ham enter_offline

static void enter_login_required(void){ //Token het han khong lam moi duoc
  clear_session(); //Xoa token
  retry_delay_seconds = 0; //Khong dem thu lai
  set_state(CLOUD_STATE_LOGIN_REQUIRED); //Trang thai
} //Het ham enter_login_required

static bool ensure_fresh_token(void){ //Lam moi token truoc khi het han, false neu khong the dong bo luc nay
  if (GetTickCount64() + TOKEN_REFRESH_MARGIN_MILLISECONDS<token_expiry_tick){ //Con hon 60 s
    return true; //Dung token hien tai
  } //Het kiem tra han
  switch (refresh_session()){ //Lam moi
    case REFRESH_OK: //Co token moi
      return true; //Tiep tuc
    case REFRESH_NETWORK_ERROR: //Mat mang
      enter_offline("token refresh failed"); //Cho thu lai
      return false; //Dung chu ky nay
    default: //Bi tu choi
      enter_login_required(); //Phai dang nhap lai
      return false; //Dung chu ky nay
  } //Het switch ket qua
} //Het ham ensure_fresh_token

static void append_record(json_writer_t *writer, const database_sync_row_t *row){ //Ghep 1 ban ghi JSON, khong gui id, user_id, created_at
  char measured_at[ISO_TIME_LENGTH]; //Thoi diem ISO 8601

  if (local_to_iso(row->timestamp, measured_at, sizeof(measured_at))==false){ //Cot timestamp sai dinh dang
    snprintf(measured_at, sizeof(measured_at), "%s", row->timestamp); //Gui nguyen van, cloud se tu choi va danh dau synced = 2
  } //Het kiem tra doi
  json_writer_append_raw(writer, "{"); //Mo object
  json_writer_append_key(writer, "device_id"); //Ma thiet bi
  json_writer_append_string(writer, settings.device_id); //Tu cau hinh
  json_writer_append_raw(writer, ","); //Phan cach
  json_writer_append_key(writer, "local_id"); //id trong SQLite
  json_writer_append_integer(writer, row->id); //So nguyen
  json_writer_append_raw(writer, ","); //Phan cach
  json_writer_append_key(writer, "sensor"); //Ten cam bien
  json_writer_append_string(writer, row->sensor); //Vi du "SIMULATION DHT22"
  json_writer_append_raw(writer, ","); //Phan cach
  json_writer_append_key(writer, "measured_at"); //Thoi diem do
  json_writer_append_string(writer, measured_at); //Vi du "2026-12-05T15:49:31+07:00"
  json_writer_append_raw(writer, ","); //Phan cach
  json_writer_append_key(writer, "temperature"); //Nhiet do
  json_writer_append_number(writer, row->temperature); //So thuc
  json_writer_append_raw(writer, ","); //Phan cach
  json_writer_append_key(writer, "humidity"); //Do am
  json_writer_append_number(writer, row->humidity); //So thuc
  json_writer_append_raw(writer, ","); //Phan cach
  json_writer_append_key(writer, "sequence"); //So thu tu chu ky
  if (row->has_sequence){ //Co sequence
    json_writer_append_integer(writer, row->sequence); //So nguyen
  } else { //Ban ghi cu
    json_writer_append_raw(writer, "null"); //Cot sequence cho phep null
  } //Het kiem tra sequence
  json_writer_append_raw(writer, "}"); //Dong object
} //Het ham append_record

static upload_result_t upload_rows(const database_sync_row_t *rows, int count, char *error_text, size_t error_size){ //Gui count ban ghi trong 1 yeu cau POST
  json_writer_t writer; //Than yeu cau
  http_response_t response; //Phan hoi
  char url[URL_LENGTH]; //URL ghi
  upload_result_t result; //Ket qua
  int index; //Chi so ban ghi

  if (json_writer_initialize(&writer)==false){ //Het bo nho
    snprintf(error_text, error_size, "out of memory"); //Mo ta
    return UPLOAD_RETRY_LATER; //Thu lai sau
  } //Het kiem tra bo nho
  json_writer_append_raw(&writer, "["); //Mang ban ghi
  for (index = 0; index<count; index++){ //Moi ban ghi
    if (index>0){ //Tu ban ghi thu 2
      json_writer_append_raw(&writer, ","); //Phan cach
    } //Het kiem tra
    append_record(&writer, &rows[index]); //Ghep ban ghi
  } //Het vong lap
  json_writer_append_raw(&writer, "]"); //Dong mang
  if (json_writer_succeeded(&writer)==false){ //Loi ghep
    json_writer_free(&writer); //Giai phong
    snprintf(error_text, error_size, "cannot build request body"); //Mo ta
    return UPLOAD_RETRY_LATER; //Thu lai sau
  } //Het kiem tra ghep
  snprintf(url, sizeof(url), "%s" MEASUREMENTS_PATH "?on_conflict=device_id,local_id", settings.url); //Trung (device_id, local_id) thi bo qua
  authorized_request("POST", url, "Content-Type: application/json\r\nPrefer: resolution=ignore-duplicates,return=minimal\r\n", writer.buffer, &response); //Gui lo
  json_writer_free(&writer); //Giai phong than
  describe_response(&response, error_text, error_size); //Mo ta de ghi log neu loi
  if (is_success(&response)){ //201 hoac 200
    result = UPLOAD_OK; //Thanh cong
  } else if (response.status_code==HTTP_UNAUTHORIZED){ //Lam moi token that bai
    result = UPLOAD_AUTH_FAILED; //Phai dang nhap lai
  } else if ((http_is_transport_error(&response)) || (response.status_code==HTTP_FORBIDDEN)){ //Mat mang, 5xx, hoac RLS tu choi do cau hinh policy, khong phai loi cua ban ghi
    result = UPLOAD_RETRY_LATER; //Giu ban ghi, thu lai sau
  } else { //4xx khac, vi du 400 vi pham check
    result = UPLOAD_REJECTED; //Can tim ban ghi loi
  } //Het phan loai
  http_response_free(&response); //Giai phong
  return result; //Tra ket qua
} //Het ham upload_rows

static bool mark_rows(const database_sync_row_t *rows, int count, int sync_state){ //Gan synced cho count ban ghi
  int index; //Chi so

  for (index = 0; index<count; index++){ //Chep id
    batch_identifiers[index] = rows[index].id; //id SQLite
  } //Het vong lap
  if (database_mark_sync_state(connection, batch_identifiers, count, sync_state)==false){ //Ghi SQLite loi, ban ghi van synced = 0 va se gui lai, cloud bo qua ban trung
    post_log("Cloud sync: cannot update SQLite: %s", database_last_error()); //Ghi log
    return false; //That bai
  } //Het kiem tra ghi
  return true; //Thanh cong
} //Het ham mark_rows

static void finish_successful_upload(int count){ //Cap nhat trang thai sau khi cloud nhan
  retry_delay_seconds = 0; //Het loi
  format_local_now(last_sync_text, sizeof(last_sync_text)); //Gio gui thanh cong
  (void)count; //So ban ghi da ghi log o noi goi
} //Het ham finish_successful_upload

static bool isolate_rejected_rows(int count){ //Lo bi tu choi: gui lai tung ban ghi de tim ban ghi loi, false neu phai dung chu ky (mat mang, het phien)
  char error_text[CLOUD_MESSAGE_LENGTH]; //Mo ta loi
  int index; //Chi so ban ghi
  int accepted = 0; //So ban ghi cloud nhan
  int rejected = 0; //So ban ghi cloud tu choi

  post_log("Cloud rejected a batch of %d record(s), resending one by one to find the bad record", count); //Ghi log
  for (index = 0; index<count; index++){ //Moi ban ghi
    if (stop_requested()){ //Dang dong ung dung
      return false; //Dung, ban ghi con lai van synced = 0
    } //Het kiem tra dung
    switch (upload_rows(&batch_rows[index], 1, error_text, sizeof(error_text))){ //Gui 1 ban ghi
      case UPLOAD_OK: //Ban ghi tot
        if (mark_rows(&batch_rows[index], 1, DATABASE_SYNC_DONE)){ //synced = 1
          accepted++; //Dem
        } //Het kiem tra ghi
        break; //Het OK
      case UPLOAD_REJECTED: //Ban ghi loi
        if (mark_rows(&batch_rows[index], 1, DATABASE_SYNC_REJECTED)){ //synced = 2, khong gui lai mai
          rejected++; //Dem
        } //Het kiem tra ghi
        post_log("Cloud rejected local_id %lld (%s %s, %.1f C, %.1f %%): %s", batch_rows[index].id, batch_rows[index].sensor, batch_rows[index].timestamp, batch_rows[index].temperature, batch_rows[index].humidity, error_text); //Noi dung loi tu Supabase
        break; //Het tu choi
      case UPLOAD_AUTH_FAILED: //Het phien
        enter_login_required(); //Phai dang nhap lai
        return false; //Dung
      default: //Mat mang giua chung
        enter_offline(error_text); //Cho thu lai, ban ghi con lai van synced = 0
        return false; //Dung
    } //Het switch ket qua
  } //Het vong lap ban ghi
  if (accepted>0){ //Co ban ghi len cloud
    finish_successful_upload(accepted); //Cap nhat gio dong bo
  } //Het kiem tra
  post_log("Cloud sync: %d record(s) accepted, %d rejected (marked synced = 2)", accepted, rejected); //Tong ket
  return true; //Tiep tuc
} //Het ham isolate_rejected_rows

static void run_sync_cycle(void){ //1 chu ky dong bo: lam moi token neu can, gui toi da MAXIMUM_BATCHES_PER_CYCLE lo
  char error_text[CLOUD_MESSAGE_LENGTH]; //Mo ta loi
  int batch; //Chi so lo trong chu ky
  int count; //So ban ghi cua lo

  next_sync_tick = GetTickCount64() + CLOUD_SYNC_INTERVAL_MILLISECONDS; //Mac dinh 5 s sau
  if (cloud_settings_is_complete(&settings)==false){ //Chua cau hinh
    set_state(CLOUD_STATE_NOT_CONFIGURED); //Van bao so ban ghi cho dong bo
    return; //Xong
  } //Het kiem tra cau hinh
  if (logged_in==false){ //Chua dang nhap, du lieu van nam trong SQLite
    set_state(CLOUD_STATE_LOGIN_REQUIRED); //Bao so ban ghi cho
    return; //Xong
  } //Het kiem tra dang nhap
  if ((connection==NULL) || (ensure_fresh_token()==false)){ //Khong co SQLite hoac khong lam moi duoc token
    if (connection==NULL){ //Khong co SQLite
      set_state(CLOUD_STATE_ONLINE); //Phien van tot, chi khong co gi de gui
    } //Het kiem tra SQLite
    return; //Xong
  } //Het kiem tra
  for (batch = 0; batch<MAXIMUM_BATCHES_PER_CYCLE; batch++){ //Gui lien neu dang ton dong
    if (stop_requested()){ //Dang dong ung dung
      return; //Dung
    } //Het kiem tra dung
    count = database_fetch_unsynced(connection, batch_rows, DATABASE_SYNC_BATCH_MAXIMUM); //Toi da 100 ban ghi synced = 0
    if (count<0){ //Loi SQLite
      post_log("Cloud sync: cannot read SQLite: %s", database_last_error()); //Ghi log
      set_state(CLOUD_STATE_ONLINE); //Thu lai chu ky sau
      return; //Xong
    } //Het kiem tra loi
    if (count==0){ //Het ban ghi cho
      retry_delay_seconds = 0; //Khong loi
      set_state(CLOUD_STATE_ONLINE); //Trang thai
      return; //Xong
    } //Het kiem tra het
    set_state(CLOUD_STATE_SYNCING); //Bao dang gui
    switch (upload_rows(batch_rows, count, error_text, sizeof(error_text))){ //Gui lo
      case UPLOAD_OK: //Cloud nhan
        if (mark_rows(batch_rows, count, DATABASE_SYNC_DONE)){ //synced = 1
          finish_successful_upload(count); //Cap nhat gio dong bo
          post_log("Cloud sync: %d record(s) uploaded (local_id %lld..%lld)", count, batch_rows[0].id, batch_rows[count - 1].id); //Ghi log
        } //Het kiem tra ghi
        break; //Het OK
      case UPLOAD_REJECTED: //4xx khac
        if (count==1){ //Lo chi co 1 ban ghi, chinh no la ban ghi loi
          if (mark_rows(batch_rows, 1, DATABASE_SYNC_REJECTED)){ //synced = 2
            post_log("Cloud rejected local_id %lld (%s %s, %.1f C, %.1f %%): %s", batch_rows[0].id, batch_rows[0].sensor, batch_rows[0].timestamp, batch_rows[0].temperature, batch_rows[0].humidity, error_text); //Noi dung loi tu Supabase
          } //Het kiem tra ghi
        } else if (isolate_rejected_rows(count)==false){ //Gui tung ban ghi, gap mat mang hoac het phien
          return; //Trang thai da dat
        } //Het kiem tra so ban ghi
        break; //Het tu choi
      case UPLOAD_AUTH_FAILED: //Het phien
        enter_login_required(); //Phai dang nhap lai
        return; //Dung
      default: //Mat mang, timeout, 5xx, 403
        enter_offline(error_text); //Cho 5, 10, 20, 40, 60 s
        return; //Dung
    } //Het switch ket qua
    if (count<DATABASE_SYNC_BATCH_MAXIMUM){ //Lo khong day, da het ton dong
      set_state(CLOUD_STATE_ONLINE); //Trang thai
      return; //Xong
    } //Het kiem tra ton dong
  } //Het vong lap lo
  next_sync_tick = 0; //Van con ton dong, chu ky sau chay ngay sau khi xu ly yeu cau khac
  set_state(CLOUD_STATE_ONLINE); //Trang thai
} //Het ham run_sync_cycle

static bool read_total_count(const http_response_t *response, long long *count){ //Doc tong tu Content-Range dang "0-0/1234" hoac "*/0"
  const char *slash = strchr(response->content_range, '/'); //Dau '/' truoc tong
  char *end; //Vi tri strtoll dung

  if ((slash==NULL) || (slash[1]=='*') || (slash[1]=='\0')){ //Khong co tong
    return false; //That bai
  } //Het kiem tra
  *count = strtoll(slash + 1, &end, 10); //Doc tong
  return (*end=='\0') && (*count>=0); //Phai la so hop le
} //Het ham read_total_count

static void verify_cloud(void){ //So sanh so ban ghi synced = 1 trong SQLite voi cloud cho 7 ngay gan nhat
  cloud_verify_result_t *result = (cloud_verify_result_t *)malloc(sizeof(cloud_verify_result_t)); //Ket qua, cua so chinh free
  database_day_count_t local_days[CLOUD_VERIFY_DAY_COUNT]; //So ban ghi SQLite theo ngay
  http_response_t response; //Phan hoi dem
  char url[URL_LENGTH]; //URL dem
  char device_encoded[ENCODED_LENGTH]; //device_id da ma hoa
  char start_iso[ISO_TIME_LENGTH]; //Dau ngay
  char end_iso[ISO_TIME_LENGTH]; //Dau ngay sau
  char start_encoded[ENCODED_LENGTH]; //Dau ngay da ma hoa, '+' thanh %2B
  char end_encoded[ENCODED_LENGTH]; //Dau ngay sau da ma hoa
  char next_day[DATABASE_DAY_LENGTH]; //Ngay sau
  char offset[OFFSET_TEXT_LENGTH]; //Mui gio
  int local_day_count; //So ngay SQLite co du lieu
  int day; //Chi so ngay
  int index; //Chi so trong local_days

  if (result==NULL){ //Het bo nho
    post_log("Verify cloud: out of memory"); //Ghi log
    return; //Xong
  } //Het kiem tra malloc
  memset(result, 0, sizeof(*result)); //Xoa cau truc
  snprintf(result->device_id, sizeof(result->device_id), "%s", settings.device_id); //Thiet bi so sanh
  if ((logged_in==false) || (connection==NULL)){ //Chua dang nhap hoac khong co SQLite
    snprintf(result->error, sizeof(result->error), "%s", (logged_in) ? "SQLite is not available" : "Login required. Open Cloud settings and press Login"); //Ly do
    post_to_window(WM_APP_CLOUD_VERIFY_RESULT, result); //Gui ket qua loi
    return; //Xong
  } //Het kiem tra
  if (ensure_fresh_token()==false){ //Khong lam moi duoc token
    snprintf(result->error, sizeof(result->error), "Cannot refresh login token (offline or login required)"); //Ly do
    post_to_window(WM_APP_CLOUD_VERIFY_RESULT, result); //Gui ket qua loi
    return; //Xong
  } //Het kiem tra token
  for (day = 0; day<CLOUD_VERIFY_DAY_COUNT; day++){ //Danh sach 7 ngay, hom nay truoc
    local_day_text(day, result->days[day].day, sizeof(result->days[day].day)); //'YYYY-MM-DD'
    result->days[day].cloud_count = -1; //Chua doc
  } //Het vong lap ngay
  local_day_count = database_count_synced_per_day(connection, result->days[CLOUD_VERIFY_DAY_COUNT - 1].day, local_days, CLOUD_VERIFY_DAY_COUNT); //So ban ghi synced = 1 theo ngay tu ngay xa nhat
  if (local_day_count<0){ //Loi SQLite
    snprintf(result->error, sizeof(result->error), "SQLite: %s", database_last_error()); //Ly do
    post_to_window(WM_APP_CLOUD_VERIFY_RESULT, result); //Gui ket qua loi
    return; //Xong
  } //Het kiem tra loi
  for (index = 0; index<local_day_count; index++){ //Gan so SQLite vao dung ngay
    for (day = 0; day<CLOUD_VERIFY_DAY_COUNT; day++){ //Tim ngay
      if (strcmp(local_days[index].day, result->days[day].day)==0){ //Cung ngay
        result->days[day].local_count = local_days[index].count; //So ban ghi
      } //Het so sanh ngay
    } //Het vong lap ngay
  } //Het vong lap ket qua SQLite
  local_offset_text(offset, sizeof(offset)); //'+07:00'
  http_url_encode(settings.device_id, device_encoded, sizeof(device_encoded)); //DeviceId da kiem tra chi co ky tu an toan, van ma hoa cho chac
  for (day = 0; day<CLOUD_VERIFY_DAY_COUNT; day++){ //Dem tren cloud tung ngay
    if (stop_requested()){ //Dang dong ung dung
      free(result); //Khong gui
      return; //Dung
    } //Het kiem tra dung
    next_day_text(result->days[day].day, next_day, sizeof(next_day)); //Ngay sau
    snprintf(start_iso, sizeof(start_iso), "%sT00:00:00%s", result->days[day].day, offset); //00:00 gio dia phuong
    snprintf(end_iso, sizeof(end_iso), "%sT00:00:00%s", next_day, offset); //00:00 ngay sau
    http_url_encode(start_iso, start_encoded, sizeof(start_encoded)); //'+' phai thanh %2B, neu khong server doc thanh dau cach
    http_url_encode(end_iso, end_encoded, sizeof(end_encoded)); //Ma hoa
    snprintf(url, sizeof(url), "%s" MEASUREMENTS_PATH "?select=id&device_id=eq.%s&measured_at=gte.%s&measured_at=lt.%s", settings.url, device_encoded, start_encoded, end_encoded); //Loc tren server theo thiet bi va khoang [dau ngay, dau ngay sau)
    authorized_request("GET", url, "Prefer: count=exact\r\nRange-Unit: items\r\nRange: 0-0\r\n", NULL, &response); //Chi lay tong qua Content-Range
    if (((is_success(&response)) || (response.status_code==HTTP_RANGE_NOT_SATISFIABLE)) && (read_total_count(&response, &result->days[day].cloud_count))){ //Doc duoc tong
      http_response_free(&response); //Giai phong
      continue; //Ngay tiep
    } //Het kiem tra thanh cong
    describe_response(&response, result->error, sizeof(result->error)); //Ly do loi
    if (response.status_code==HTTP_UNAUTHORIZED){ //Het phien
      enter_login_required(); //Phai dang nhap lai
    } //Het kiem tra 401
    http_response_free(&response); //Giai phong
    post_to_window(WM_APP_CLOUD_VERIFY_RESULT, result); //Gui ket qua do dang kem loi
    return; //Dung
  } //Het vong lap ngay
  result->success = true; //Du 7 ngay
  post_to_window(WM_APP_CLOUD_VERIFY_RESULT, result); //Gui ket qua
} //Het ham verify_cloud

static void parse_download_row(const char *object, size_t length, cloud_download_row_t *row){ //Doc 1 object JSON thanh 1 dong
  char time_text[CLOUD_TIME_TEXT_LENGTH]; //Thoi diem dang ISO
  double number = 0.0; //Gia tri so

  memset(row, 0, sizeof(*row)); //Xoa dong
  if (json_get_string(object, length, "measured_at", time_text, sizeof(time_text))){ //Thoi diem do
    iso_to_local(time_text, row->measured_at, sizeof(row->measured_at)); //Doi sang gio dia phuong
  } //Het kiem tra measured_at
  json_get_string(object, length, "sensor", row->sensor, sizeof(row->sensor)); //Ten cam bien, thieu thi chuoi rong
  if (json_get_number(object, length, "temperature", &number)){ //Nhiet do
    row->temperature = number; //Gan
  } //Het kiem tra nhiet do
  if (json_get_number(object, length, "humidity", &number)){ //Do am
    row->humidity = number; //Gan
  } //Het kiem tra do am
  row->has_sequence = json_get_number(object, length, "sequence", &number); //null thi false
  if (row->has_sequence){ //Co sequence
    row->sequence = (long long)number; //So nguyen
  } //Het kiem tra sequence
  if (json_get_string(object, length, "created_at", time_text, sizeof(time_text))){ //Thoi diem cloud nhan
    iso_to_local(time_text, row->created_at, sizeof(row->created_at)); //Doi sang gio dia phuong
  } //Het kiem tra created_at
} //Het ham parse_download_row

static void download_from_cloud(const cloud_download_filter_t *filter){ //Lay 100 ban ghi moi nhat theo bo loc, loc tren server bang query string
  cloud_download_result_t *result = (cloud_download_result_t *)malloc(sizeof(cloud_download_result_t)); //Ket qua, cua so chinh free
  http_response_t response; //Phan hoi
  char url[URL_LENGTH]; //URL truy van
  char device_encoded[ENCODED_LENGTH]; //device_id da ma hoa
  char start_iso[ISO_TIME_LENGTH]; //Dau khoang thoi gian
  char start_encoded[ENCODED_LENGTH]; //Dau khoang da ma hoa
  char sensor_encoded[ENCODED_LENGTH]; //Ten cam bien da ma hoa, dau cach thanh %20
  size_t length; //Do dai URL hien tai
  const char *cursor; //Vi tri doc mang JSON
  const char *object; //Dau 1 object
  size_t object_length; //Do dai object

  if (result==NULL){ //Het bo nho
    post_log("Download from cloud: out of memory"); //Ghi log
    return; //Xong
  } //Het kiem tra malloc
  memset(result, 0, sizeof(*result)); //Xoa cau truc
  result->filter = *filter; //Bo loc da dung
  snprintf(result->device_id, sizeof(result->device_id), "%s", settings.device_id); //Thiet bi
  if (logged_in==false){ //Chua dang nhap
    snprintf(result->error, sizeof(result->error), "Login required. Open Cloud settings and press Login"); //Ly do
    post_to_window(WM_APP_CLOUD_DOWNLOAD_RESULT, result); //Gui ket qua loi
    return; //Xong
  } //Het kiem tra dang nhap
  if (ensure_fresh_token()==false){ //Khong lam moi duoc token
    snprintf(result->error, sizeof(result->error), "Cannot refresh login token (offline or login required)"); //Ly do
    post_to_window(WM_APP_CLOUD_DOWNLOAD_RESULT, result); //Gui ket qua loi
    return; //Xong
  } //Het kiem tra token
  http_url_encode(settings.device_id, device_encoded, sizeof(device_encoded)); //Ma hoa
  length = (size_t)snprintf(url, sizeof(url), "%s" MEASUREMENTS_PATH "?select=measured_at,sensor,temperature,humidity,sequence,created_at&device_id=eq.%s", settings.url, device_encoded); //Cot can lay va thiet bi
  if (filter->range_seconds>0){ //Co gioi han thoi gian
    range_start_iso(filter->range_seconds, start_iso, sizeof(start_iso)); //Vi du 2026-12-05T14:49:31+07:00
    http_url_encode(start_iso, start_encoded, sizeof(start_encoded)); //Ma hoa '+' va ':'
    length += (size_t)snprintf(url + length, sizeof(url) - length, "&measured_at=gte.%s", start_encoded); //Loc thoi gian tren server
  } //Het kiem tra khoang
  if ((filter->sensor[0]!='\0') && (length<sizeof(url))){ //Chon 1 cam bien
    http_url_encode(filter->sensor, sensor_encoded, sizeof(sensor_encoded)); //"SIMULATION DHT22" thanh "SIMULATION%20DHT22"
    length += (size_t)snprintf(url + length, sizeof(url) - length, "&sensor=eq.%s", sensor_encoded); //Loc cam bien tren server
  } //Het kiem tra cam bien
  if (length<sizeof(url)){ //Con cho
    snprintf(url + length, sizeof(url) - length, "&order=measured_at.desc&limit=%d", CLOUD_DOWNLOAD_MAXIMUM_ROWS); //Moi nhat truoc, toi da 100
  } //Het kiem tra cho
  authorized_request("GET", url, "", NULL, &response); //Gui
  if ((is_success(&response)) && (response.body!=NULL)){ //Co mang JSON
    cursor = response.body; //Bat dau doc
    while ((result->row_count<CLOUD_DOWNLOAD_MAXIMUM_ROWS) && (json_next_object(&cursor, &object, &object_length))){ //Moi object 1 ban ghi
      parse_download_row(object, object_length, &result->rows[result->row_count]); //Doc dong
      result->row_count++; //Them 1 dong
    } //Het vong lap object
    result->success = true; //Thanh cong
  } else { //Loi
    describe_response(&response, result->error, sizeof(result->error)); //Ly do
    if (response.status_code==HTTP_UNAUTHORIZED){ //Het phien
      enter_login_required(); //Phai dang nhap lai
    } //Het kiem tra 401
  } //Het kiem tra ket qua
  http_response_free(&response); //Giai phong
  post_to_window(WM_APP_CLOUD_DOWNLOAD_RESULT, result); //Gui ket qua
} //Het ham download_from_cloud

static bool settings_session_changed(const cloud_settings_t *old_settings, const cloud_settings_t *new_settings){ //Doi Url, ApiKey, Email hoac DeviceId thi phien cu khong con dung
  return (strcmp(old_settings->url, new_settings->url)!=0) || (strcmp(old_settings->api_key, new_settings->api_key)!=0) || (strcmp(old_settings->email, new_settings->email)!=0) || (strcmp(old_settings->device_id, new_settings->device_id)!=0); //So sanh 4 truong
} //Het ham settings_session_changed

static DWORD WINAPI sync_thread(LPVOID parameter){ //Vong lap thread dong bo, khong cham vao control giao dien
  HANDLE events[2]; //stop_event va wake_event
  cloud_settings_t new_settings; //Cau hinh vua doi
  cloud_download_filter_t filter; //Bo loc tai du lieu
  char password[CLOUD_PASSWORD_LENGTH]; //Mat khau lay tu yeu cau Login
  bool settings_changed; //Giao dien vua doi cau hinh
  bool login_requested; //Co yeu cau Login
  bool sync_requested; //Co yeu cau Sync now
  bool verify_requested; //Co yeu cau Verify cloud
  bool download_requested; //Co yeu cau Download from cloud
  ULONGLONG now; //Thoi diem hien tai
  DWORD wait_milliseconds; //Thoi gian ngu den chu ky sau

  (void)parameter; //Khong dung
  events[0] = stop_event; //Uu tien dung
  events[1] = wake_event; //Yeu cau moi
  connection = database_open_connection(database_path); //Ket noi SQLite rieng, khong dung chung ket noi cua thread giao dien
  if (connection==NULL){ //Khong mo duoc
    post_log("Cloud sync: cannot open SQLite connection: %s", database_last_error()); //Ghi log, thread van chay de dang nhap, Verify bao loi
  } //Het kiem tra ket noi
  EnterCriticalSection(&shared_lock); //Lay cau hinh ban dau
  settings = shared_settings; //Chep
  shared_settings_changed = false; //Da lay
  LeaveCriticalSection(&shared_lock); //Tra khoa
  state = (cloud_settings_is_complete(&settings)) ? CLOUD_STATE_LOGIN_REQUIRED : CLOUD_STATE_NOT_CONFIGURED; //Mo ung dung luon phai dang nhap lai vi khong luu mat khau va token xuong dia
  publish_status(); //Bao trang thai dau
  while (stop_requested()==false){ //Den khi cua so chinh dung
    EnterCriticalSection(&shared_lock); //Lay va xoa cac yeu cau
    settings_changed = shared_settings_changed; //Doi cau hinh
    new_settings = shared_settings; //Cau hinh moi
    shared_settings_changed = false; //Da lay
    login_requested = shared_login_requested; //Login
    memcpy(password, shared_password, sizeof(password)); //Chep mat khau
    SecureZeroMemory(shared_password, sizeof(shared_password)); //Xoa ban chia se ngay
    shared_login_requested = false; //Da lay
    sync_requested = shared_sync_requested; //Sync now
    shared_sync_requested = false; //Da lay
    verify_requested = shared_verify_requested; //Verify cloud
    shared_verify_requested = false; //Da lay
    download_requested = shared_download_requested; //Download from cloud
    filter = shared_download_filter; //Bo loc
    shared_download_requested = false; //Da lay
    LeaveCriticalSection(&shared_lock); //Tra khoa, khong giu khoa khi goi mang
    if (settings_changed){ //Cau hinh moi
      if ((logged_in) && (settings_session_changed(&settings, &new_settings))){ //Phien cu thuoc project, tai khoan hoac thiet bi khac
        clear_session(); //Phai dang nhap lai
        post_log("Cloud settings changed, login required"); //Ghi log
      } //Het kiem tra doi phien
      settings = new_settings; //Dung cau hinh moi
      retry_delay_seconds = 0; //Bo dem thu lai
      next_sync_tick = 0; //Chay chu ky ngay
    } //Het kiem tra doi cau hinh
    if (login_requested){ //Nguoi dung bam Login
      login(password); //Dang nhap, ham xoa mat khau
    } //Het kiem tra Login
    SecureZeroMemory(password, sizeof(password)); //Luon xoa ban sao cua thread
    if (verify_requested){ //Verify cloud
      verify_cloud(); //So sanh 7 ngay
    } //Het kiem tra Verify
    if (download_requested){ //Download from cloud
      download_from_cloud(&filter); //Tai 100 ban ghi
    } //Het kiem tra Download
    now = GetTickCount64(); //Thoi diem hien tai
    if ((sync_requested) || (settings_changed) || (login_requested) || (now>=next_sync_tick)){ //Den chu ky, nguoi dung bam Sync now, hoac vua dang nhap
      if ((sync_requested) && (logged_in)){ //Bam Sync now
        post_log("Cloud sync requested by user"); //Ghi log
      } //Het kiem tra Sync now
      run_sync_cycle(); //Gui ban ghi cho
    } //Het kiem tra chu ky
    now = GetTickCount64(); //Thoi diem sau khi gui
    wait_milliseconds = 0; //Mac dinh khong ngu
    if (next_sync_tick>now){ //Con thoi gian den chu ky sau
      wait_milliseconds = (DWORD)(next_sync_tick - now); //Ngu den luc do, toi da 60 s
    } //Het kiem tra
    if (WaitForMultipleObjects(2, events, FALSE, wait_milliseconds)==WAIT_OBJECT_0){ //stop_event duoc bat
      break; //Thoat vong lap
    } //Het kiem tra dung
  } //Het vong lap thread
  clear_session(); //Xoa token khoi bo nho
  database_close_connection(connection); //Dong ket noi rieng
  connection = NULL; //Danh dau da dong
  return 0; //Ma thoat thread
} //Het ham sync_thread

bool cloud_sync_start(HWND window, const char *path, const cloud_settings_t *initial_settings){ //Tao thread dong bo
  if (thread_handle!=NULL){ //Da chay
    return true; //Khong tao them
  } //Het kiem tra
  notify_window = window; //Cua so nhan PostMessage
  snprintf(database_path, sizeof(database_path), "%s", path); //Chep duong dan DB
  if (shared_lock_ready==false){ //Lan dau
    InitializeCriticalSection(&shared_lock); //Tao khoa
    shared_lock_ready = true; //Danh dau
  } //Het kiem tra khoa
  shared_settings = *initial_settings; //Cau hinh ban dau
  shared_settings_changed = false; //Thread doc luc bat dau
  stop_event = CreateEvent(NULL, TRUE, FALSE, NULL); //Manual reset, giu trang thai bao dung
  wake_event = CreateEvent(NULL, FALSE, FALSE, NULL); //Auto reset, moi lan SetEvent danh thuc 1 lan
  if ((stop_event==NULL) || (wake_event==NULL)){ //Tao event loi
    cloud_sync_stop(); //Don dep
    return false; //That bai
  } //Het kiem tra event
  thread_handle = CreateThread(NULL, 0, sync_thread, NULL, 0, NULL); //Tao thread
  if (thread_handle==NULL){ //Tao loi
    cloud_sync_stop(); //Don dep event
    return false; //That bai
  } //Het kiem tra thread
  return true; //Thanh cong
} //Het ham cloud_sync_start

void cloud_sync_stop(void){ //Dung thread an toan
  DWORD wait_result = WAIT_OBJECT_0; //Ket qua cho thread

  if (stop_event!=NULL){ //Da tao event
    SetEvent(stop_event); //Bao thread dung, thread kiem tra giua cac yeu cau
  } //Het kiem tra event
  if (thread_handle!=NULL){ //Thread dang chay
    wait_result = WaitForSingleObject(thread_handle, CLOUD_STOP_TIMEOUT_MILLISECONDS); //Cho thread ket thuc, yeu cau HTTP dang chay toi da khoang 10 s moi buoc
    if (wait_result==WAIT_OBJECT_0){ //Thread da ket thuc
      CloseHandle(thread_handle); //Dong handle
      thread_handle = NULL; //Danh dau
    } //Het kiem tra ket thuc
  } //Het kiem tra thread
  if (wait_result!=WAIT_OBJECT_0){ //Thread van ket trong yeu cau mang, giu event va khoa cho thread dung tiep, tien trinh sap thoat
    notify_window = NULL; //Khong gui thong diep cho cua so sap huy, post_to_window se tu free
    return; //Khong giai phong tai nguyen thread con dung
  } //Het kiem tra timeout
  if (stop_event!=NULL){ //Da tao
    CloseHandle(stop_event); //Dong
    stop_event = NULL; //Danh dau
  } //Het dong stop_event
  if (wake_event!=NULL){ //Da tao
    CloseHandle(wake_event); //Dong
    wake_event = NULL; //Danh dau
  } //Het dong wake_event
  if (shared_lock_ready){ //Da tao khoa
    SecureZeroMemory(shared_password, sizeof(shared_password)); //Xoa mat khau con sot neu co
    DeleteCriticalSection(&shared_lock); //Xoa khoa
    shared_lock_ready = false; //Danh dau
  } //Het xoa khoa
  notify_window = NULL; //Khong con cua so nhan
} //Het ham cloud_sync_stop

static void wake_thread(void){ //Danh thuc thread de xu ly yeu cau ngay
  if (wake_event!=NULL){ //Thread dang chay
    SetEvent(wake_event); //Danh thuc
  } //Het kiem tra
} //Het ham wake_thread

void cloud_sync_update_settings(const cloud_settings_t *new_settings){ //Giao dien doi cau hinh
  if (shared_lock_ready==false){ //Thread chua chay
    return; //Bo qua
  } //Het kiem tra
  EnterCriticalSection(&shared_lock); //Khoa
  shared_settings = *new_settings; //Chep
  shared_settings_changed = true; //Bao thread
  LeaveCriticalSection(&shared_lock); //Tra khoa
  wake_thread(); //Ap dung ngay
} //Het ham cloud_sync_update_settings

bool cloud_sync_login(const char *password){ //Yeu cau dang nhap
  if ((shared_lock_ready==false) || (strlen(password)>=CLOUD_PASSWORD_LENGTH)){ //Thread chua chay hoac mat khau qua dai
    return false; //That bai
  } //Het kiem tra
  EnterCriticalSection(&shared_lock); //Khoa
  snprintf(shared_password, sizeof(shared_password), "%s", password); //Chi giu trong bo nho den khi thread lay
  shared_login_requested = true; //Bao thread
  LeaveCriticalSection(&shared_lock); //Tra khoa
  wake_thread(); //Dang nhap ngay
  return true; //Da gui yeu cau
} //Het ham cloud_sync_login

void cloud_sync_request_sync(void){ //Sync now
  if (shared_lock_ready==false){ //Thread chua chay
    return; //Bo qua
  } //Het kiem tra
  EnterCriticalSection(&shared_lock); //Khoa
  shared_sync_requested = true; //Bao thread
  LeaveCriticalSection(&shared_lock); //Tra khoa
  wake_thread(); //Gui ngay
} //Het ham cloud_sync_request_sync

void cloud_sync_request_verify(void){ //Verify cloud
  if (shared_lock_ready==false){ //Thread chua chay
    return; //Bo qua
  } //Het kiem tra
  EnterCriticalSection(&shared_lock); //Khoa
  shared_verify_requested = true; //Bao thread
  LeaveCriticalSection(&shared_lock); //Tra khoa
  wake_thread(); //Chay ngay
} //Het ham cloud_sync_request_verify

void cloud_sync_request_download(const cloud_download_filter_t *filter){ //Download from cloud
  if (shared_lock_ready==false){ //Thread chua chay
    return; //Bo qua
  } //Het kiem tra
  EnterCriticalSection(&shared_lock); //Khoa
  shared_download_filter = *filter; //Bo loc
  shared_download_requested = true; //Bao thread
  LeaveCriticalSection(&shared_lock); //Tra khoa
  wake_thread(); //Chay ngay
} //Het ham cloud_sync_request_download

const char *cloud_state_text(cloud_state_t cloud_state){ //Chu hien thi cho trang thai
  switch (cloud_state){ //Chon theo trang thai
    case CLOUD_STATE_NOT_CONFIGURED: //Chua cau hinh
      return "Not configured"; //Chu
    case CLOUD_STATE_LOGIN_REQUIRED: //Chua dang nhap
      return "Login required"; //Chu
    case CLOUD_STATE_LOGGING_IN: //Dang dang nhap
      return "Logging in..."; //Chu
    case CLOUD_STATE_ONLINE: //Binh thuong
      return "Online"; //Chu
    case CLOUD_STATE_SYNCING: //Dang gui
      return "Syncing"; //Chu
    case CLOUD_STATE_OFFLINE: //Mat mang
      return "Offline"; //Chu, cua so chinh them "- retry in N s"
    default: //Khong xay ra
      return "-"; //Chu
  } //Het switch trang thai
} //Het ham cloud_state_text
