#ifndef SIMULATION_H //Chong include file nay 2 lan
#define SIMULATION_H //Danh dau da include

#include <stdbool.h> //Kieu bool
#include <stdint.h> //Kieu uint32_t
#include <windows.h> //Kieu HWND

#define SIMULATION_SENSOR_NAME "SIMULATION" //Ten cam bien luu vao DB de phan biet voi du lieu that

void simulation_start(HWND notify_window); //Bat mo phong, gui dong khoi dong va CONFIG giong board vua reset
void simulation_stop(void); //Tat mo phong
bool simulation_is_running(void); //true neu dang mo phong
uint32_t simulation_period_milliseconds(void); //Chu ky tao du lieu hien tai, dung de dat timer
void simulation_generate_measurement(void); //Tao 1 dong DATA gia, goi moi lan WM_TIMER
void simulation_handle_command(const char *command); //Tra loi lenh SET, GET giong firmware

#endif //Het SIMULATION_H
