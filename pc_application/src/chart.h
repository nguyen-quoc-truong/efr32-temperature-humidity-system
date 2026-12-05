#ifndef CHART_H //Chong include file nay 2 lan
#define CHART_H //Danh dau da include

#include <stdbool.h> //Kieu bool
#include <windows.h> //Kieu HWND, HINSTANCE

#define CHART_CLASS_NAME "MeasurementChart" //Ten lop cua so do thi
#define CHART_MAXIMUM_POINTS 1000 //So diem toi da 1 do thi giu
#define CHART_TIMESTAMP_LENGTH 40 //Bang DATABASE_TIMESTAMP_LENGTH de chep tu ban ghi DB khong bi cat
#define CHART_TITLE_LENGTH 128 //Do dai toi da tieu de do thi
#define CHART_SENSOR_NAME_LENGTH 48 //Bang DATABASE_SENSOR_NAME_LENGTH, du cho "SIMULATION DHT22"
#define CHART_MAXIMUM_SERIES 8 //So cam bien toi da ve cung luc, cam bien thu 9 tro di bi bo qua
#define CHART_DEFAULT_PERIOD_MILLISECONDS 2000UL //Chu ky do mac dinh khi chua nhan CONFIG

typedef struct{ //1 diem tren do thi
  char timestamp[CHART_TIMESTAMP_LENGTH]; //Thoi diem do, dang 'YYYY-MM-DD HH:MM:SS'
  char sensor[CHART_SENSOR_NAME_LENGTH]; //Ten cam bien, moi ten la 1 cap duong nhiet do va do am
  double temperature; //Nhiet do, ve theo truc trai
  double humidity; //Do am, ve theo truc phai
} chart_point_t; //Du lieu 1 diem

bool chart_register(HINSTANCE instance); //Dang ky lop cua so MeasurementChart, goi 1 lan truoc khi tao control
void chart_set_points(HWND chart, const chart_point_t *points, int count); //Thay toan bo du lieu, diem cu nhat truoc, co the tron nhieu cam bien, toi da CHART_MAXIMUM_POINTS
void chart_set_title(HWND chart, const char *title); //Doi tieu de o goc tren ben trai
void chart_set_period(HWND chart, unsigned long period_milliseconds); //Doi chu ky do, 2 diem cach nhau qua 3 lan chu ky thi ngat duong
const char *chart_celsius_unit(void); //Chuoi "do C" ma hoa theo code page ANSI dang dung, dung chung cho moi chu hien thi

#endif //Het CHART_H
