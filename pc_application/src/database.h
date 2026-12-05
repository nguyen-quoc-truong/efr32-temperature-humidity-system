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
#define DATABASE_SCHEMA_VERSION 1 //Gia tri PRAGMA user_version cua phien ban schema nay
#define DATABASE_TEMPERATURE_MINIMUM (-40.0) //Nhiet do nho nhat duoc luu, ngoai muc nay vao rejected_measurements
#define DATABASE_TEMPERATURE_MAXIMUM 85.0 //Nhiet do lon nhat duoc luu
#define DATABASE_HUMIDITY_MINIMUM 0.0 //Do am nho nhat duoc luu
#define DATABASE_HUMIDITY_MAXIMUM 100.0 //Do am lon nhat duoc luu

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

bool database_build_default_path(char *path, size_t size); //Tao duong dan measurements.db canh file .exe, ma UTF-8 cho sqlite3_open_v2
bool database_open(const char *path); //Mo hoac tao DB, nang cap schema cu, tao bang, chuan bi cau lenh insert
void database_close(void); //Giai phong cau lenh va dong DB
bool database_is_open(void); //true neu DB dang mo
const char *database_last_error(void); //Chuoi mo ta loi gan nhat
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
bool database_export_csv(const char *file_path, const char *range_modifier, const char *sensor, long long *exported_count); //Xuat khoang da chon ra file CSV, cu nhat truoc

#endif //Het DATABASE_H
