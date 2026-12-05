#ifndef SIMULATION_H //Chong include file nay 2 lan
#define SIMULATION_H //Danh dau da include

#include <stdbool.h> //Kieu bool
#include <stdint.h> //Kieu uint32_t
#include <windows.h> //Kieu HWND, UINT_PTR

#define SIMULATION_SENSOR_PREFIX "SIMULATION " //Tien to cua so ten cam bien khi luu DB, vi du "SIMULATION DHT22", de phan biet voi du lieu that

bool simulation_start(HWND notify_window); //Bat mo phong, gui dong khoi dong, STATUS CONFIG LOADED/DEFAULT, STATUS cam bien va CONFIG giong board vua reset, false neu SetTimer loi
void simulation_stop(void); //Tat mo phong va huy timer
bool simulation_is_running(void); //true neu dang mo phong
bool simulation_handles_timer(UINT_PTR timer_identifier); //true neu timer thuoc bo mo phong
void simulation_handle_timer(UINT_PTR timer_identifier); //Goi khi WM_TIMER cua TIMER_SIMULATION hoac TIMER_SIMULATION_SECOND_SENSOR
void simulation_handle_command(const char *command); //Nhan lenh co khung $..*XX (hoac khong khung), tra loi SET, GET, RESET CONFIG giong firmware, thinh thoang gia lap lenh hong hoac bi mat

#endif //Het SIMULATION_H
