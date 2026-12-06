#ifndef APPLICATION_MESSAGES_H //Chong include file nay 2 lan
#define APPLICATION_MESSAGES_H //Danh dau da include

#include <windows.h> //Hang so WM_APP

#define WM_APP_SERIAL_LINE (WM_APP + 1) //Nhan du 1 dong, word_parameter la so phien cong COM hoac LINE_SOURCE_SIMULATION, long_parameter la chuoi cap phat bang malloc, nguoi nhan phai free
#define WM_APP_SERIAL_DISCONNECTED (WM_APP + 2) //Thread doc bao cong COM loi, word_parameter la so phien, long_parameter la ma loi Win32
#define WM_APP_CLOUD_STATUS (WM_APP + 3) //Thread dong bo bao trang thai, long_parameter la cloud_status_t cap phat bang malloc, nguoi nhan phai free
#define WM_APP_CLOUD_LOG (WM_APP + 4) //Thread dong bo gui 1 dong log, long_parameter la chuoi cap phat bang malloc, nguoi nhan phai free
#define WM_APP_CLOUD_VERIFY_RESULT (WM_APP + 5) //Ket qua Verify cloud, long_parameter la cloud_verify_result_t cap phat bang malloc, nguoi nhan phai free
#define WM_APP_CLOUD_DOWNLOAD_RESULT (WM_APP + 6) //Ket qua Download from cloud, long_parameter la cloud_download_result_t cap phat bang malloc, nguoi nhan phai free

#define LINE_SOURCE_SIMULATION 0 //word_parameter cua dong do bo mo phong gui, so phien cong COM luon tu 1 tro len

#define TIMER_SIMULATION 1 //Timer chu ky do gia trong che do mo phong
#define TIMER_SIMULATION_SECOND_SENSOR 2 //Timer 1 lan, cam bien thu 2 gui sau cam bien dau 80 ms giong firmware
#define TIMER_RECONNECT 3 //Timer thu ket noi lai cong COM moi 2 s
#define TIMER_SENSOR_STATE 4 //Timer kiem tra cam bien qua 3 chu ky khong co du lieu
#define TIMER_COMMAND_RESPONSE 5 //Timer 1 lan, het 1 s ma board chua tra OK hoac ERROR thi bao "No response"
#define TIMER_SIMULATION_MESH 6 //Timer 10 s, bo mo phong mesh_server gui dong MESH

#define CONTROL_COMBO_PORT 1001 //ComboBox chon cong COM
#define CONTROL_BUTTON_REFRESH_PORTS 1002 //Nut doc lai danh sach cong COM
#define CONTROL_BUTTON_CONNECT 1003 //Nut Connect/Disconnect
#define CONTROL_CHECK_SIMULATION 1004 //Checkbox bat che do mo phong
#define CONTROL_CHECK_AUTO_RECONNECT 1005 //Checkbox tu ket noi lai khi mat cong COM
#define CONTROL_CHECK_SIMULATE_MESH 1006 //Checkbox mo phong them mesh_server
#define CONTROL_EDIT_PERIOD 1101 //O nhap chu ky doc
#define CONTROL_EDIT_ADVERTISING 1102 //O nhap chu ky quang ba
#define CONTROL_EDIT_FILTER 1103 //O nhap so mau loc
#define CONTROL_COMBO_SENSOR_MODE 1104 //ComboBox chon cam bien board doc
#define CONTROL_COMBO_DISPLAY_MODE 1105 //ComboBox chon noi dung man hinh LCD
#define CONTROL_COMBO_ADVERTISING_MODE 1106 //ComboBox chon kieu goi BLE
#define CONTROL_BUTTON_SET_PERIOD 1111 //Nut gui SET PERIOD
#define CONTROL_BUTTON_SET_ADVERTISING 1112 //Nut gui SET ADV
#define CONTROL_BUTTON_SET_FILTER 1113 //Nut gui SET FILTER
#define CONTROL_BUTTON_GET_CONFIGURATION 1114 //Nut gui GET CONFIG
#define CONTROL_BUTTON_SET_SENSOR_MODE 1115 //Nut gui SET SENSOR
#define CONTROL_BUTTON_SET_DISPLAY_MODE 1116 //Nut gui SET DISPLAY
#define CONTROL_BUTTON_RESET_CONFIGURATION 1117 //Nut gui RESET CONFIG
#define CONTROL_BUTTON_SET_ADVERTISING_MODE 1118 //Nut Apply gui SET BLE
#define CONTROL_BUTTON_TEST_FORGED 1119 //Nut gui TEST FORGED
#define CONTROL_BUTTON_TEST_REPLAY 1120 //Nut gui TEST REPLAY
#define CONTROL_EDIT_LOG 1201 //Khung log tho
#define CONTROL_COMBO_RANGE 1301 //ComboBox chon khoang thoi gian
#define CONTROL_COMBO_SENSOR 1302 //ComboBox chon cam bien
#define CONTROL_BUTTON_REFRESH_HISTORY 1303 //Nut truy van lai lich su
#define CONTROL_BUTTON_EXPORT 1304 //Nut xuat CSV
#define CONTROL_RADIO_LIVE 1305 //Do thi che do Live
#define CONTROL_RADIO_HISTORY 1306 //Do thi che do History
#define CONTROL_BUTTON_EXPORT_MESH 1307 //Nut xuat CSV bang mesh_statistics
#define CONTROL_CHART 1401 //Control do thi
#define CONTROL_LIST_HISTORY 1402 //ListView bang lich su
#define CONTROL_LIST_REJECTED 1403 //ListView cac dong bi loai
#define CONTROL_RADIO_TABLE_MEASUREMENTS 1404 //Bang hien ban ghi do
#define CONTROL_RADIO_TABLE_REJECTED 1405 //Bang hien dong bi loai
#define CONTROL_STATUS_BAR 1501 //Thanh trang thai
#define CONTROL_BUTTON_CLOUD_SETTINGS 1601 //Nut mo hop thoai Cloud settings
#define CONTROL_BUTTON_CLOUD_SYNC 1602 //Nut Sync now
#define CONTROL_BUTTON_CLOUD_VERIFY 1603 //Nut Verify cloud
#define CONTROL_BUTTON_CLOUD_DOWNLOAD 1604 //Nut Download from cloud

#endif //Het APPLICATION_MESSAGES_H
