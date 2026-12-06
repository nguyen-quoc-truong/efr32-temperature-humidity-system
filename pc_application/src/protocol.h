#ifndef PROTOCOL_H //Chong include file nay 2 lan
#define PROTOCOL_H //Danh dau da include

#include <stdbool.h> //Kieu bool
#include <stddef.h> //Kieu size_t
#include <stdint.h> //Kieu uint32_t

#define PROTOCOL_LINE_MAXIMUM_LENGTH 256 //Do dai toi da 1 dong nhan tu board, dong dai hon bi bo
#define PROTOCOL_SENSOR_NAME_MAXIMUM_LENGTH 32 //Do dai toi da ten cam bien, tinh ca '\0'
#define PROTOCOL_MESSAGE_MAXIMUM_LENGTH PROTOCOL_LINE_MAXIMUM_LENGTH //Noi dung sau OK, ERROR, STATUS hoac ly do DATA sai, khong dai hon ca dong nen khong bao gio bi cat
#define PROTOCOL_COMMAND_MAXIMUM_LENGTH 32 //Do dai toi da noi dung 1 lenh gui xuong, chua tinh khung
#define PROTOCOL_FRAME_START '$' //Ky tu bat dau khung, giong NMEA
#define PROTOCOL_FRAME_CHECKSUM_SEPARATOR '*' //Ky tu ngan noi dung va checksum
#define PROTOCOL_FRAME_OVERHEAD 4 //So ky tu khung them vao: '$', '*' va 2 chu so hex
#define PROTOCOL_FRAMED_COMMAND_MAXIMUM_LENGTH (PROTOCOL_COMMAND_MAXIMUM_LENGTH + PROTOCOL_FRAME_OVERHEAD) //Lenh co khung, nho hon bo dem dong 48 byte cua firmware
#define PROTOCOL_PERIOD_MINIMUM_MILLISECONDS 2000 //Chu ky doc nho nhat, DHT22 can it nhat 2 s
#define PROTOCOL_PERIOD_MAXIMUM_MILLISECONDS 60000 //Chu ky doc lon nhat firmware cho phep
#define PROTOCOL_ADVERTISING_MINIMUM_MILLISECONDS 20 //Chu ky quang ba BLE nho nhat
#define PROTOCOL_ADVERTISING_MAXIMUM_MILLISECONDS 10240 //Chu ky quang ba BLE lon nhat
#define PROTOCOL_FILTER_MINIMUM 1 //So mau loc nho nhat, 1 la khong loc
#define PROTOCOL_FILTER_MAXIMUM 10 //So mau loc lon nhat, bang MOVING_AVERAGE_MAXIMUM_WINDOW cua firmware
#define PROTOCOL_GET_CONFIGURATION_TEXT "GET CONFIG" //Lenh hoi cau hinh hien tai
#define PROTOCOL_RESET_CONFIGURATION_TEXT "RESET CONFIG" //Lenh tra cau hinh ve mac dinh, board tra OK,RESET roi CONFIG
#define PROTOCOL_RESET_ACCEPTED_TEXT "RESET" //Noi dung dong OK tra loi lenh RESET CONFIG
#define PROTOCOL_STATUS_CONFIGURATION_LOADED "CONFIG LOADED" //STATUS luc khoi dong: doc duoc cau hinh da luu trong flash
#define PROTOCOL_STATUS_CONFIGURATION_DEFAULT "CONFIG DEFAULT" //STATUS luc khoi dong: chua luu hoac du lieu hong, dung mac dinh
#define PROTOCOL_STATUS_MESH_SERVER_STARTED "MESH SERVER STARTED" //STATUS luc mesh_server khoi dong
#define PROTOCOL_STATUS_SENSOR_NODE_RESTARTED "SENSOR NODE RESTARTED" //STATUS khi mesh_server thay sensor_node vua khoi dong lai
#define PROTOCOL_TEST_FORGED_TEXT "TEST FORGED" //Lenh yeu cau sensor_node gui 1 goi gia mao sai MAC
#define PROTOCOL_TEST_REPLAY_TEXT "TEST REPLAY" //Lenh yeu cau sensor_node phat lai 1 goi cu
#define PROTOCOL_ADVERTISING_ACCEPTED_TEXT "BLE" //Noi dung dong OK tra loi lenh SET BLE

typedef enum{ //Cac loai dong board gui len
  PROTOCOL_LINE_DATA, //Dong du lieu DATA,<sequence>,<cam bien>,<nhiet do>,<do am>
  PROTOCOL_LINE_CONFIGURATION, //Dong cau hinh CONFIG,PERIOD=<ms>,ADV=<ms>,FILTER=<n>,SENSOR=<..>,DISPLAY=<..>
  PROTOCOL_LINE_OK, //Lenh thanh cong: OK,<PERIOD|ADV|FILTER|SENSOR|DISPLAY|RESET>
  PROTOCOL_LINE_ERROR, //Board bao loi: ERROR,<noi dung loi>
  PROTOCOL_LINE_STATUS, //Board bao trang thai: STATUS,<noi dung>, vi du STATUS,AHT20 CONNECTED
  PROTOCOL_LINE_MESH_STATISTICS, //Thong ke mang mesh: MESH,RECEIVED=<n>,LOST=<n>,LOSS=<a.b>,...
  PROTOCOL_LINE_INVALID_DATA, //Dong bat dau bang DATA hoac MESH nhung sai cu phap, message chua ly do
  PROTOCOL_LINE_CHECKSUM_ERROR, //Dong bat dau bang '$' nhung sai checksum hoac sai khung, message chua chi tiet
  PROTOCOL_LINE_OTHER //Dong khong co khung nhu log khoi dong, chi hien trong log tho
} protocol_line_type_t; //Kieu dong da phan tich

typedef enum{ //Ket qua tach khung $<noi dung>*<XX>
  PROTOCOL_FRAME_VALID, //Co khung va dung checksum
  PROTOCOL_FRAME_NONE, //Khong bat dau bang '$', dong khong co khung
  PROTOCOL_FRAME_MISSING_SEPARATOR, //Bat dau bang '$' nhung khong co '*'
  PROTOCOL_FRAME_BAD_CHECKSUM_FORMAT, //Sau '*' khong phai dung 2 chu so hex
  PROTOCOL_FRAME_CHECKSUM_MISMATCH //Checksum nhan duoc khac checksum tinh lai
} protocol_frame_result_t; //Trang thai khung cua 1 dong

typedef enum{ //Cam bien board doc, dung thu tu bang sensor_mode_names cua firmware
  PROTOCOL_SENSOR_MODE_ALL, //Doc ca DHT22 va AHT20
  PROTOCOL_SENSOR_MODE_DHT22, //Chi doc DHT22
  PROTOCOL_SENSOR_MODE_AHT20, //Chi doc AHT20
  PROTOCOL_SENSOR_MODE_COUNT //So che do, khong phai che do
} protocol_sensor_mode_t; //Gia tri SENSOR trong CONFIG va lenh SET SENSOR

typedef enum{ //Noi dung man hinh LCD, dung thu tu bang display_mode_names cua firmware
  PROTOCOL_DISPLAY_MODE_ALL, //Hien nhiet do va do am
  PROTOCOL_DISPLAY_MODE_TEMPERATURE, //Chi hien nhiet do
  PROTOCOL_DISPLAY_MODE_HUMIDITY, //Chi hien do am
  PROTOCOL_DISPLAY_MODE_COUNT //So che do, khong phai che do
} protocol_display_mode_t; //Gia tri DISPLAY trong CONFIG va lenh SET DISPLAY

typedef enum{ //Kieu goi quang ba BLE cua sensor_node
  PROTOCOL_ADVERTISING_MODE_PLAIN, //Goi khong ma hoa
  PROTOCOL_ADVERTISING_MODE_SECURE, //Goi co ma hoa va MAC chong gia mao, phat lai
  PROTOCOL_ADVERTISING_MODE_COUNT //So che do, khong phai che do
} protocol_advertising_mode_t; //Gia tri BLE trong CONFIG va lenh SET BLE

typedef enum{ //Cac thong so cau hinh duoc
  PROTOCOL_PARAMETER_PERIOD, //Chu ky doc cam bien, ms
  PROTOCOL_PARAMETER_ADVERTISING, //Chu ky quang ba BLE, ms
  PROTOCOL_PARAMETER_FILTER //So mau loc trung binh truot
} protocol_parameter_t; //Thong so dung cho lenh SET

typedef enum{ //Cac loai lenh PC gui xuong, dung cho che do mo phong
  PROTOCOL_COMMAND_SET_PERIOD, //Lenh SET PERIOD <ms>
  PROTOCOL_COMMAND_SET_ADVERTISING, //Lenh SET ADV <ms>
  PROTOCOL_COMMAND_SET_FILTER, //Lenh SET FILTER <n>
  PROTOCOL_COMMAND_SET_SENSOR, //Lenh SET SENSOR <ALL|DHT22|AHT20>
  PROTOCOL_COMMAND_SET_DISPLAY, //Lenh SET DISPLAY <ALL|TEMPERATURE|HUMIDITY>
  PROTOCOL_COMMAND_GET_CONFIGURATION, //Lenh GET CONFIG
  PROTOCOL_COMMAND_RESET_CONFIGURATION, //Lenh RESET CONFIG
  PROTOCOL_COMMAND_SET_BLE, //Lenh SET BLE <PLAIN|SECURE>
  PROTOCOL_COMMAND_TEST_FORGED, //Lenh TEST FORGED
  PROTOCOL_COMMAND_TEST_REPLAY, //Lenh TEST REPLAY
  PROTOCOL_COMMAND_CHECKSUM_ERROR, //Lenh co khung nhung sai checksum, board tra ERROR,CHECKSUM
  PROTOCOL_COMMAND_UNKNOWN //Lenh sai cu phap
} protocol_command_type_t; //Kieu lenh da phan tich

typedef enum{ //Su kien cua 1 cam bien doc tu dong STATUS hoac ERROR
  PROTOCOL_SENSOR_EVENT_CONNECTED, //STATUS,<cam bien> CONNECTED
  PROTOCOL_SENSOR_EVENT_NOT_FOUND, //ERROR,<cam bien> NOT FOUND
  PROTOCOL_SENSOR_EVENT_READ_FAILED, //ERROR,<cam bien> READ FAILED
  PROTOCOL_SENSOR_EVENT_CRC_ERROR, //ERROR,<cam bien> CRC ERROR
  PROTOCOL_SENSOR_EVENT_BUSY //ERROR,<cam bien> BUSY
} protocol_sensor_event_t; //Loai su kien cam bien

typedef struct{ //1 lan do
  uint32_t sequence; //So thu tu chu ky do, cac cam bien cung chu ky co cung sequence
  char sensor_name[PROTOCOL_SENSOR_NAME_MAXIMUM_LENGTH]; //Ten cam bien, vi du "DHT22"
  double temperature; //Nhiet do, do C
  double humidity; //Do am, phan tram
} protocol_measurement_t; //Du lieu tu dong DATA

typedef struct{ //Cau hinh cua board
  uint32_t period_milliseconds; //Chu ky doc cam bien
  uint32_t advertising_interval_milliseconds; //Chu ky quang ba BLE
  uint32_t filter_window; //So mau loc trung binh truot
  protocol_sensor_mode_t sensor_mode; //Cam bien dang doc
  protocol_display_mode_t display_mode; //Noi dung man hinh LCD
  protocol_advertising_mode_t advertising_mode; //Kieu goi BLE, chi co nghia khi has_advertising_mode la true
  bool has_advertising_mode; //CONFIG co truong BLE, firmware cu chi gui 5 truong
} protocol_configuration_t; //Du lieu tu dong CONFIG

typedef struct{ //Thong ke mang mesh do mesh_server gui moi 10 s
  uint32_t received_count; //So goi du lieu nhan duoc
  uint32_t lost_count; //So goi bi mat theo sequence
  uint32_t loss_tenths; //Ty le mat goi tinh bang phan nghin, 24 la 2.4 %
  uint32_t duplicate_count; //So goi trung lap
  uint32_t relayed_count; //So goi da chuyen tiep
  uint32_t restart_count; //So lan sensor_node khoi dong lai
  uint32_t ping_received_count; //So ping duoc tra loi
  uint32_t ping_sent_count; //So ping da gui
  uint32_t round_trip_milliseconds; //Thoi gian di ve cua ping gan nhat
  uint32_t average_round_trip_milliseconds; //Thoi gian di ve trung binh
} protocol_mesh_statistics_t; //Du lieu tu dong MESH

typedef struct{ //Ket qua phan tich 1 dong
  protocol_line_type_t type; //Loai dong, quyet dinh truong nao co nghia
  protocol_measurement_t measurement; //Chi co nghia khi type la PROTOCOL_LINE_DATA
  protocol_configuration_t configuration; //Chi co nghia khi type la PROTOCOL_LINE_CONFIGURATION
  protocol_mesh_statistics_t mesh_statistics; //Chi co nghia khi type la PROTOCOL_LINE_MESH_STATISTICS
  char message[PROTOCOL_MESSAGE_MAXIMUM_LENGTH]; //Noi dung sau "OK,", "ERROR,", "STATUS," hoac ly do dong DATA sai
} protocol_line_t; //1 dong da tach truong

typedef struct{ //1 lenh da tach
  protocol_command_type_t type; //Loai lenh
  uint32_t value; //Gia tri di kem lenh SET, voi SET SENSOR va SET DISPLAY la gia tri enum che do
} protocol_command_t; //Lenh PC gui xuong

typedef struct{ //Bo ghep byte thanh dong
  char buffer[PROTOCOL_LINE_MAXIMUM_LENGTH + 1]; //Cac ky tu cua dong dang nhan, them 1 byte cho '\0'
  size_t length; //So ky tu dang co trong buffer
  bool too_long; //Dong hien tai vuot qua gioi han, bo den het dong
} protocol_line_assembler_t; //Trang thai ghep dong

void protocol_line_assembler_reset(protocol_line_assembler_t *assembler); //Xoa trang thai, san sang nhan dong moi
bool protocol_line_assembler_add_character(protocol_line_assembler_t *assembler, char character); //Them 1 byte, tra ve true khi buffer chua 1 dong hoan chinh
uint8_t protocol_calculate_checksum(const char *payload); //XOR tat ca ky tu noi dung, giong calculate_checksum cua firmware
bool protocol_build_frame(const char *payload, char *buffer, size_t size); //Tao "$<noi dung>*<XX>", khong kem \r\n, false neu bo dem nho
protocol_frame_result_t protocol_remove_frame(const char *line, char *payload, size_t size); //Kiem tra khung va chep noi dung giua '$' va '*' vao payload, dong khong khung duoc chep nguyen
const char *protocol_frame_result_text(protocol_frame_result_t frame_result); //Mo ta ngan cho log
bool protocol_parse_line(const char *line, protocol_line_t *result); //Phan tich 1 dong board gui, tra ve false neu dong khong co khung hoac la dong khac, DATA sai cu phap hoac sai checksum van tra true kem loai rieng
bool protocol_parse_sensor_event(const protocol_line_t *line, char *sensor_name, size_t size, protocol_sensor_event_t *event); //Tach ten cam bien va loai su kien tu dong STATUS, ERROR, false neu khong phai su kien cam bien
const char *protocol_sensor_event_text(protocol_sensor_event_t event); //Chu ngan gon cho thanh trang thai, vi du "not found"
bool protocol_parse_unsigned(const char *text, uint32_t *value); //Doi chuoi chu so sang so, sai cu phap hoac tran tra ve false
bool protocol_check_range(protocol_parameter_t parameter, uint32_t value); //Kiem tra gia tri nam trong pham vi firmware chap nhan
uint32_t protocol_parameter_minimum(protocol_parameter_t parameter); //Gia tri nho nhat hop le cua thong so
uint32_t protocol_parameter_maximum(protocol_parameter_t parameter); //Gia tri lon nhat hop le cua thong so
const char *protocol_parameter_name(protocol_parameter_t parameter); //Ten thong so trong lenh: PERIOD, ADV, FILTER
bool protocol_build_set_command(protocol_parameter_t parameter, uint32_t value, char *buffer, size_t size); //Tao lenh "SET <ten> <gia tri>", false neu ngoai pham vi
const char *protocol_sensor_mode_name(protocol_sensor_mode_t mode); //Ten che do trong giao thuc: ALL, DHT22, AHT20
const char *protocol_display_mode_name(protocol_display_mode_t mode); //Ten che do trong giao thuc: ALL, TEMPERATURE, HUMIDITY
bool protocol_parse_sensor_mode(const char *text, protocol_sensor_mode_t *mode); //Doi ten sang che do cam bien, phan biet chu hoa
bool protocol_parse_display_mode(const char *text, protocol_display_mode_t *mode); //Doi ten sang che do man hinh, phan biet chu hoa
bool protocol_build_sensor_command(protocol_sensor_mode_t mode, char *buffer, size_t size); //Tao lenh "SET SENSOR <ten>", false neu che do sai
bool protocol_build_display_command(protocol_display_mode_t mode, char *buffer, size_t size); //Tao lenh "SET DISPLAY <ten>", false neu che do sai
const char *protocol_advertising_mode_name(protocol_advertising_mode_t mode); //Ten che do trong giao thuc: PLAIN, SECURE
bool protocol_parse_advertising_mode(const char *text, protocol_advertising_mode_t *mode); //Doi ten sang kieu goi BLE, phan biet chu hoa
bool protocol_build_advertising_command(protocol_advertising_mode_t mode, char *buffer, size_t size); //Tao lenh "SET BLE <ten>", false neu che do sai
bool protocol_parse_command(const char *line, protocol_command_t *command); //Phan tich lenh giong firmware: bo khung neu co, sai checksum cho loai PROTOCOL_COMMAND_CHECKSUM_ERROR, khong phan biet chu hoa chu thuong

#endif //Het PROTOCOL_H
