#ifndef DATABASE_H //Chong include file nay 2 lan
#define DATABASE_H //Danh dau da include

#include <stdbool.h> //Kieu bool
#include <stddef.h> //Kieu size_t
#include "protocol.h" //Hang so PROTOCOL_SENSOR_NAME_MAXIMUM_LENGTH

#define DATABASE_FILE_NAME "measurements.db" //Ten file DB, nam canh file .exe
#define DATABASE_PATH_MAXIMUM_LENGTH 2048 //Do dai toi da duong dan DB dang UTF-8
#define DATABASE_TIMESTAMP_LENGTH 40 //Du cho 'YYYY-MM-DD HH:MM:SS' va '\0', du phong de snprintf khong bao bi cat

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
  char sensor[PROTOCOL_SENSOR_NAME_MAXIMUM_LENGTH]; //Ten cam bien
  double temperature; //Nhiet do, do C
  double humidity; //Do am, phan tram
} database_measurement_t; //1 dong bang measurements

bool database_build_default_path(char *path, size_t size); //Tao duong dan measurements.db canh file .exe, ma UTF-8 cho sqlite3_open_v2
bool database_open(const char *path); //Mo hoac tao DB, tao bang, chuan bi cau lenh insert
void database_close(void); //Giai phong cau lenh va dong DB
bool database_is_open(void); //true neu DB dang mo
const char *database_last_error(void); //Chuoi mo ta loi gan nhat
bool database_insert_measurement(const char *timestamp, const char *sensor, double temperature, double humidity); //Them 1 ban ghi do
bool database_insert_event(const char *timestamp, const char *direction, const char *message); //Them 1 su kien RX/TX
bool database_count_measurements(long long *count); //Dem tong so ban ghi do
bool database_query_statistics(const char *range_modifier, const char *sensor, database_statistics_t *statistics); //Thong ke, range_modifier NULL la tat ca, sensor NULL la moi cam bien
int database_query_history(const char *range_modifier, const char *sensor, database_measurement_t *rows, int maximum_rows); //Lich su moi nhat truoc, tra ve so dong hoac -1 khi loi
int database_query_sensors(char names[][PROTOCOL_SENSOR_NAME_MAXIMUM_LENGTH], int maximum_count); //Cac ten cam bien co trong DB, tra ve so ten hoac -1 khi loi
bool database_export_csv(const char *file_path, const char *range_modifier, const char *sensor, long long *exported_count); //Xuat khoang da chon ra file CSV, cu nhat truoc

#endif //Het DATABASE_H
