#ifndef MAIN_WINDOW_H //Chong include file nay 2 lan
#define MAIN_WINDOW_H //Danh dau da include

#include <stdbool.h> //Kieu bool
#include <windows.h> //Kieu HWND, HINSTANCE

#define MAIN_WINDOW_CLASS_NAME "TemperatureHumidityMonitor" //Ten lop cua so chinh
#define MAIN_WINDOW_TITLE "Temperature and Humidity Monitor" //Chu tren thanh tieu de

bool main_window_register(HINSTANCE instance); //Dang ky lop cua so chinh va lop do thi
HWND main_window_create(HINSTANCE instance); //Tao cua so chinh va toan bo control, tra ve NULL khi loi

#endif //Het MAIN_WINDOW_H
