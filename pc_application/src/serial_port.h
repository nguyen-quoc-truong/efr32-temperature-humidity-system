#ifndef SERIAL_PORT_H //Chong include file nay 2 lan
#define SERIAL_PORT_H //Danh dau da include

#include <stdbool.h> //Kieu bool
#include <stddef.h> //Kieu size_t
#include <windows.h> //Kieu HWND, DWORD

#define SERIAL_PORT_NAME_MAXIMUM_LENGTH 32 //Do dai toi da ten cong, vi du "COM15"
#define SERIAL_PORT_MAXIMUM_COUNT 64 //So cong COM toi da liet ke
#define SERIAL_PORT_BAUD_RATE CBR_115200 //Toc do giong firmware

int serial_port_list(char names[][SERIAL_PORT_NAME_MAXIMUM_LENGTH], int maximum_count); //Doc danh sach cong tu registry, sap xep theo so, tra ve so cong
bool serial_port_open(const char *port_name, HWND notify_window, char *error_text, size_t error_size); //Mo cong 115200 8N1 va chay thread doc
void serial_port_close(void); //Dung thread doc va dong cong, goi nhieu lan khong sao
bool serial_port_is_open(void); //true neu cong dang mo
WPARAM serial_port_session(void); //So phien hien tai, dung de bo thong bao cu cua lan ket noi truoc
bool serial_port_write_line(const char *text, char *error_text, size_t error_size); //Gui text kem "\r\n"
void serial_port_format_error(DWORD error_code, char *buffer, size_t size); //Doi ma loi Win32 sang chuoi de hien thi

#endif //Het SERIAL_PORT_H
