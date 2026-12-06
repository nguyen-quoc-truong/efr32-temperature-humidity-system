#ifndef DATABASE_H //Chong include file nay 2 lan
#define DATABASE_H //Danh dau da include

#include <stdbool.h> //Kieu bool
#include <stddef.h> //Kieu size_t
#include "protocol.h" //Hang so PROTOCOL_SENSOR_NAME_MAXIMUM_LENGTH

#define DATABASE_FILE_NAME "measurements.db" //Ten file DB, nam canh file .exe
#define DATABASE_PATH_MAXIMUM_LENGTH 2048 //Do dai toi da duong dan DB dang UTF-8
#define DATABASE_TIMESTAMP_LENGTH 40 //Du cho 'YYYY-MM-DD HH:MM:SS' va '\0', du phong de snprintf khong bao bi cat
#define DATABASE_SENSOR_NAME_LENGTH (PROTOCOL_SENSOR_NAME_MAXIMUM_LENGTH + 16) //Ten cam bien luu DB, them cho tien to "SIMULATION "
#define DATABASE_REASON_LENGTH 128 //Do dai toi da ly do loai 1 dong
#define DATABASE_RAW_LINE_LENGTH (PROTOCOL_LINE_MAXIMUM_LENGTH + 1) //Dong goc board gui, them 1 byte cho '\0'
#define DATABASE_SCHEMA_VERSION 3 //Gia tri PRAGMA user_version cua phien ban schema nay: 1 them sequence va chi muc UNIQUE, 2 them cot synced, 3 them bang mesh_statistics
#define DATABASE_SYNC_PENDING 0 //Gia tri cot synced: chua dong bo len cloud
#define DATABASE_SYNC_DONE 1 //Gia tri cot synced: da co tren cloud
#define DATABASE_SYNC_REJECTED 2 //Gia tri cot synced: cloud tu choi (vi pham check), khong gui lai
#define DATABASE_SYNC_BATCH_MAXIMUM 100 //So ban ghi toi da 1 lo gui len cloud
#define DATABASE_DAY_LENGTH 24 //Du cho 'YYYY-MM-DD' va '\0', du phong de snprintf khong bao bi cat
#define DATABASE_CONNECTION_BUSY_MILLISECONDS 5000 //Ket noi cua thread dong bo cho toi da 5 s khi thread giao dien dang ghi
#define DATABASE_TEMPERATURE_MINIMUM (-40.0) //Nhiet do nho nhat duoc luu, ngoai muc nay vao rejected_measurements
#define DATABASE_TEMPERATURE_MAXIMUM 85.0 //Nhiet do lon nhat duoc luu
#define DATABASE_HUMIDITY_MINIMUM 0.0 //Do am nho nhat duoc luu
#define DATABASE_HUMIDITY_MAXIMUM 100.0 //Do am lon nhat duoc luu

typedef struct sqlite3 database_connection_t; //Ket noi SQLite rieng cho thread dong bo, cung kieu voi sqlite3 nhung khong bat nguoi dung include sqlite3.h

typedef enum{ //Ket qua them 1 ban ghi do
  DATABASE_INSERT_STORED, //Da luu vao measurements
  DATABASE_INSERT_DUPLICATE, //Trung (sensor, timestamp), INSERT OR IGNORE bo qua
  DATABASE_INSERT_FAILED //Loi SQLite hoac DB chua mo
} database_insert_result_t; //Ket qua database_insert_measurement

typedef struct{ //Thong ke cho khoang da chon
  long long sample_count; //So mau
  double temperature_minimum; //Nhiet do nho nhat
  double temperature_maximum; //Nhiet do lon nhat
  double temperature_average; //Nhiet do trung binh
  double humidity_minimum; //Do am nho nhat
  double humidity_maximum; //Do am lon nhat
  double humidity_average; //Do am trung binh
} database_statistics_t; //Ket qua truy van thong ke

typedef struct{ //1 ban ghi do
  char timestamp[DATABASE_TIMESTAMP_LENGTH]; //Thoi diem nhan, gio dia phuong
  char sensor[DATABASE_SENSOR_NAME_LENGTH]; //Ten cam bien
  double temperature; //Nhiet do, do C
  double humidity; //Do am, phan tram
} database_measurement_t; //1 dong bang measurements

typedef struct{ //1 dong bi loai
  char timestamp[DATABASE_TIMESTAMP_LENGTH]; //Thoi diem nhan
  char raw_line[DATABASE_RAW_LINE_LENGTH]; //Dong goc
  char reason[DATABASE_REASON_LENGTH]; //Ly do loai
} database_rejected_t; //1 dong bang rejected_measurements

typedef struct{ //Ket qua so sanh 2 cam bien do cung luc
  long long pair_count; //So cap ghep duoc trong khoang da chon
  double average_temperature_difference; //Trung binh nhiet do cam bien 1 tru cam bien 2
  double average_humidity_difference; //Trung binh do am cam bien 1 tru cam bien 2
  char latest_timestamp[DATABASE_TIMESTAMP_LENGTH]; //Thoi diem cap moi nhat
  double latest_temperature_difference; //Chenh lech nhiet do cua cap moi nhat
  double latest_humidity_difference; //Chenh lech do am cua cap moi nhat
} database_comparison_t; //Ket qua database_query_comparison

typedef struct{ //1 ban ghi cho dong bo len cloud
  long long id; //id trong SQLite, gui len cot local_id
  char timestamp[DATABASE_TIMESTAMP_LENGTH]; //'YYYY-MM-DD HH:MM:SS' gio dia phuong
  char sensor[DATABASE_SENSOR_NAME_LENGTH]; //Ten cam bien
  double temperature; //Nhiet do, do C
  double humidity; //Do am, phan tram
  bool has_sequence; //false voi ban ghi cua phien ban cu (cot sequence NULL)
  long long sequence; //So thu tu chu ky do
} database_sync_row_t; //Ket qua database_fetch_unsynced

typedef struct{ //So ban ghi theo trang thai dong bo
  long long pending; //synced = 0
  long long synced; //synced = 1
  long long rejected; //synced = 2
} database_sync_counts_t; //Ket qua database_count_sync_states

typedef struct{ //So ban ghi da dong bo cua 1 ngay
  char day[DATABASE_DAY_LENGTH]; //'YYYY-MM-DD' gio dia phuong
  long long count; //So ban ghi synced = 1 trong ngay
} database_day_count_t; //1 dong ket qua database_count_synced_per_day

bool database_build_default_path(char *path, size_t size); //Tao duong dan measurements.db canh file .exe, ma UTF-8 cho sqlite3_open_v2
bool database_open(const char *path); //Mo hoac tao DB, nang cap schema cu, tao bang, chuan bi cau lenh insert
void database_close(void); //Giai phong cau lenh va dong DB
bool database_is_open(void); //true neu DB dang mo
const char *database_last_error(void); //Chuoi mo ta loi gan nhat cua thread dang goi, moi thread co bo dem rieng
const char *database_upgrade_message(void); //Mo ta nang cap schema lan mo gan nhat, chuoi rong neu khong nang cap
bool database_validate_measurement(double temperature, double humidity, char *reason, size_t reason_size); //Kiem tra pham vi [-40, 85] do C va [0, 100] %, false kem ly do neu vo ly
database_insert_result_t database_insert_measurement(const char *timestamp, const char *sensor, double temperature, double humidity, uint32_t sequence); //Them 1 ban ghi do kem so thu tu chu ky bang INSERT OR IGNORE, goi sau database_validate_measurement
bool database_insert_rejected(const char *timestamp, const char *raw_line, const char *reason); //Luu 1 dong bi loai vao rejected_measurements
long long database_duplicate_count(void); //So ban ghi trung da bo qua tu luc mo chuong trinh
bool database_insert_event(const char *timestamp, const char *direction, const char *message); //Them 1 su kien RX/TX
bool database_count_measurements(long long *count); //Dem tong so ban ghi do
bool database_count_rejected(const char *range_modifier, long long *count); //Dem so dong bi loai trong khoang, range_modifier NULL la tat ca
bool database_query_statistics(const char *range_modifier, const char *sensor, database_statistics_t *statistics); //Thong ke, range_modifier NULL la tat ca, sensor NULL la moi cam bien
bool database_query_comparison(const char *range_modifier, const char *first_sensor, const char *second_sensor, database_comparison_t *comparison); //Ghep cap 2 cam bien lech nhau toi da 1 s, tinh chenh lech moi nhat va trung binh
int database_query_history(const char *range_modifier, const char *sensor, database_measurement_t *rows, int maximum_rows); //Lich su moi nhat truoc, tra ve so dong hoac -1 khi loi
int database_query_rejected(database_rejected_t *rows, int maximum_rows); //Cac dong bi loai moi nhat truoc, tra ve so dong hoac -1 khi loi
int database_query_sensors(char names[][DATABASE_SENSOR_NAME_LENGTH], int maximum_count); //Cac ten cam bien co trong DB, tra ve so ten hoac -1 khi loi
database_connection_t *database_open_connection(const char *path); //Mo them 1 ket noi den DB da tao boi database_open, dung trong thread dong bo, NULL khi loi
void database_close_connection(database_connection_t *connection); //Dong ket noi rieng, NULL thi khong lam gi
int database_fetch_unsynced(database_connection_t *connection, database_sync_row_t *rows, int maximum_rows); //Toi da maximum_rows ban ghi synced = 0, id nho truoc, tra ve so dong hoac -1 khi loi
bool database_mark_sync_state(database_connection_t *connection, const long long *identifiers, int count, int state); //Gan synced = state cho danh sach id trong 1 transaction
bool database_count_sync_states(database_connection_t *connection, database_sync_counts_t *counts); //Dem so ban ghi cho, da dong bo, bi cloud tu choi
int database_count_synced_per_day(database_connection_t *connection, const char *first_day, database_day_count_t *rows, int maximum_rows); //So ban ghi synced = 1 cua tung ngay tu first_day 'YYYY-MM-DD', moi nhat truoc, tra ve so ngay co du lieu hoac -1 khi loi
bool database_export_csv(const char *file_path, const char *range_modifier, const char *sensor, long long *exported_count); //Xuat khoang da chon ra file CSV, cu nhat truoc
bool database_insert_mesh_statistics(const char *timestamp, const protocol_mesh_statistics_t *statistics); //Them 1 dong MESH vao bang mesh_statistics, bang nay khong dong bo len cloud
bool database_export_mesh_csv(const char *file_path, const char *range_modifier, long long *exported_count); //Xuat bang mesh_statistics trong khoang da chon ra file CSV, cu nhat truoc

#endif //Het DATABASE_H
