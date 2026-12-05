#ifndef CLOUD_SYNC_H //Chong include file nay 2 lan
#define CLOUD_SYNC_H //Danh dau da include

#include <stdbool.h> //Kieu bool
#include <windows.h> //Kieu HWND
#include "cloud_settings.h" //Cau hinh Supabase
#include "database.h" //Kieu database_sync_counts_t, do dai ten cam bien

#define CLOUD_SYNC_INTERVAL_MILLISECONDS 5000 //Moi 5 s kiem tra ban ghi chua dong bo
#define CLOUD_RETRY_FIRST_SECONDS 5 //Lan thu lai dau tien sau khi mat mang
#define CLOUD_RETRY_MAXIMUM_SECONDS 60 //Thoi gian cho toi da giua 2 lan thu lai: 5, 10, 20, 40, 60, 60...
#define CLOUD_VERIFY_DAY_COUNT 7 //Verify cloud so sanh 7 ngay gan nhat
#define CLOUD_DOWNLOAD_MAXIMUM_ROWS 100 //Download from cloud lay toi da 100 ban ghi moi nhat
#define CLOUD_TIME_TEXT_LENGTH 40 //Du cho 'YYYY-MM-DD HH:MM:SS' va du phong
#define CLOUD_MESSAGE_LENGTH 512 //Do dai toi da 1 thong bao loi
#define CLOUD_RANGE_LABEL_LENGTH 64 //Do dai toi da chu khoang thoi gian, vi du "Last 1 hour"

typedef enum{ //Trang thai dong bo hien trong khung Cloud
  CLOUD_STATE_NOT_CONFIGURED, //Chua dien Url, ApiKey hoac DeviceId
  CLOUD_STATE_LOGIN_REQUIRED, //Da cau hinh nhung chua dang nhap hoac token het han khong lam moi duoc
  CLOUD_STATE_LOGGING_IN, //Dang gui yeu cau dang nhap
  CLOUD_STATE_ONLINE, //Da dang nhap, khong co loi
  CLOUD_STATE_SYNCING, //Dang gui 1 lo ban ghi
  CLOUD_STATE_OFFLINE //Mat mang hoac loi server, dang cho thu lai
} cloud_state_t; //Trang thai thread dong bo

typedef struct{ //Thong bao trang thai thread gui cho cua so chinh qua WM_APP_CLOUD_STATUS
  cloud_state_t state; //Trang thai hien tai
  int retry_seconds; //Chi co nghia khi OFFLINE: so giay den lan thu lai
  char email[CLOUD_EMAIL_LENGTH]; //Email dang dang nhap, rong neu chua dang nhap
  bool counts_valid; //false neu khong doc duoc SQLite
  database_sync_counts_t counts; //So ban ghi Pending, Synced, Rejected by cloud
  char last_sync[CLOUD_TIME_TEXT_LENGTH]; //Gio dia phuong lan gui thanh cong gan nhat, rong neu chua co
} cloud_status_t; //Noi dung WM_APP_CLOUD_STATUS, cap phat bang malloc, nguoi nhan free

typedef struct{ //Ket qua so sanh 1 ngay
  char day[DATABASE_DAY_LENGTH]; //'YYYY-MM-DD' gio dia phuong
  long long local_count; //So ban ghi synced = 1 trong SQLite
  long long cloud_count; //So ban ghi tren cloud cung device_id trong ngay, -1 neu khong doc duoc
} cloud_verify_day_t; //1 dong bang ket qua Verify cloud

typedef struct{ //Noi dung WM_APP_CLOUD_VERIFY_RESULT, cap phat bang malloc, nguoi nhan free
  bool success; //false neu khong chay duoc (chua dang nhap, mat mang)
  char error[CLOUD_MESSAGE_LENGTH]; //Ly do khi success la false
  char device_id[CLOUD_DEVICE_ID_LENGTH]; //Thiet bi da so sanh
  cloud_verify_day_t days[CLOUD_VERIFY_DAY_COUNT]; //Hom nay truoc, 6 ngay truoc sau
} cloud_verify_result_t; //Ket qua Verify cloud

typedef struct{ //Bo loc Download from cloud lay tu khu History
  char range_label[CLOUD_RANGE_LABEL_LENGTH]; //Chu hien thi, vi du "Last 1 hour"
  long range_seconds; //Lay ban ghi trong range_seconds giay gan nhat, 0 la tat ca
  char sensor[DATABASE_SENSOR_NAME_LENGTH]; //Ten cam bien, rong la tat ca
} cloud_download_filter_t; //Tham so tai du lieu

typedef struct{ //1 ban ghi tai ve tu cloud
  char measured_at[CLOUD_TIME_TEXT_LENGTH]; //Thoi diem do doi sang gio dia phuong
  char sensor[DATABASE_SENSOR_NAME_LENGTH]; //Ten cam bien
  double temperature; //Nhiet do
  double humidity; //Do am
  bool has_sequence; //false neu cot sequence la null
  long long sequence; //So thu tu chu ky do
  char created_at[CLOUD_TIME_TEXT_LENGTH]; //Thoi diem cloud nhan ban ghi, gio dia phuong
} cloud_download_row_t; //1 dong cua so Download from cloud

typedef struct{ //Noi dung WM_APP_CLOUD_DOWNLOAD_RESULT, cap phat bang malloc, nguoi nhan free
  bool success; //false neu tai loi
  char error[CLOUD_MESSAGE_LENGTH]; //Ly do khi success la false
  char device_id[CLOUD_DEVICE_ID_LENGTH]; //Thiet bi da loc
  cloud_download_filter_t filter; //Bo loc da dung
  int row_count; //So dong hop le trong rows
  cloud_download_row_t rows[CLOUD_DOWNLOAD_MAXIMUM_ROWS]; //Moi nhat truoc
} cloud_download_result_t; //Ket qua Download from cloud

bool cloud_sync_start(HWND notify_window, const char *database_path, const cloud_settings_t *settings); //Tao thread dong bo, false khi khong tao duoc thread hoac event
void cloud_sync_stop(void); //Bao thread dung va cho toi da CLOUD_STOP_TIMEOUT, goi truoc khi dong DB va huy cua so
void cloud_sync_update_settings(const cloud_settings_t *settings); //Doi cau hinh, doi Url, ApiKey, Email hoac DeviceId thi phai dang nhap lai
bool cloud_sync_login(const char *password); //Yeu cau dang nhap bang Email trong cau hinh, mat khau chi giu trong bo nho den khi gui xong, false neu mat khau qua dai
void cloud_sync_request_sync(void); //Sync now: gui ngay khong cho het 5 s hoac het thoi gian cho thu lai
void cloud_sync_request_verify(void); //Verify cloud: ket qua gui ve qua WM_APP_CLOUD_VERIFY_RESULT
void cloud_sync_request_download(const cloud_download_filter_t *filter); //Download from cloud: ket qua gui ve qua WM_APP_CLOUD_DOWNLOAD_RESULT
const char *cloud_state_text(cloud_state_t state); //Chu hien thi, vi du "Online"

#endif //Het CLOUD_SYNC_H
