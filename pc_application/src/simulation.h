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
void simulation_handle_timer(UINT_PTR timer_identifier); //Goi khi WM_TIMER cua TIMER_SIMULATION, TIMER_SIMULATION_SECOND_SENSOR hoac TIMER_SIMULATION_MESH
void simulation_handle_command(const char *command); //Nhan lenh co khung $..*XX (hoac khong khung), tra loi SET, GET, RESET CONFIG, SET BLE, TEST giong firmware, thinh thoang gia lap lenh hong hoac bi mat
bool simulation_set_mesh_server(bool enabled); //Bat tat gia lap mesh_server: dong MESH moi 10 s, DATA ten MESH_DHT22/MESH_AHT20, false neu SetTimer loi

#endif //Het SIMULATION_H
