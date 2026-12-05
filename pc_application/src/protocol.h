#ifndef PROTOCOL_H //Chong include file nay 2 lan
#define PROTOCOL_H //Danh dau da include

#include <stdbool.h> //Kieu bool
#include <stddef.h> //Kieu size_t
#include <stdint.h> //Kieu uint32_t

#define PROTOCOL_LINE_MAXIMUM_LENGTH 256 //Do dai toi da 1 dong nhan tu board, dong dai hon bi bo
#define PROTOCOL_SENSOR_NAME_MAXIMUM_LENGTH 32 //Do dai toi da ten cam bien, tinh ca '\0'
#define PROTOCOL_MESSAGE_MAXIMUM_LENGTH PROTOCOL_LINE_MAXIMUM_LENGTH //Noi dung sau OK, ERROR, STATUS hoac ly do DATA sai, khong dai hon ca dong nen khong bao gio bi cat
#define PROTOCOL_COMMAND_MAXIMUM_LENGTH 32 //Do dai toi da 1 lenh gui xuong, bang bo dem lenh cua firmware
#define PROTOCOL_PERIOD_MINIMUM_MILLISECONDS 2000 //Chu ky doc nho nhat, DHT22 can it nhat 2 s
#define PROTOCOL_PERIOD_MAXIMUM_MILLISECONDS 60000 //Chu ky doc lon nhat firmware cho phep
#define PROTOCOL_ADVERTISING_MINIMUM_MILLISECONDS 20 //Chu ky quang ba BLE nho nhat
#define PROTOCOL_ADVERTISING_MAXIMUM_MILLISECONDS 10240 //Chu ky quang ba BLE lon nhat
#define PROTOCOL_FILTER_MINIMUM 1 //So mau loc nho nhat, 1 la khong loc
#define PROTOCOL_FILTER_MAXIMUM 10 //So mau loc lon nhat, bang MOVING_AVERAGE_MAXIMUM_WINDOW cua firmware
#define PROTOCOL_GET_CONFIGURATION_TEXT "GET CONFIG" //Lenh hoi cau hinh hien tai

typedef enum{ //Cac loai dong board gui len
  PROTOCOL_LINE_DATA, //Dong du lieu DATA,<cam bien>,<nhiet do>,<do am>
  PROTOCOL_LINE_CONFIGURATION, //Dong cau hinh CONFIG,PERIOD=<ms>,ADV=<ms>,FILTER=<n>
  PROTOCOL_LINE_OK, //Lenh SET thanh cong: OK,<PERIOD|ADV|FILTER>
  PROTOCOL_LINE_ERROR, //Board bao loi: ERROR,<noi dung loi>
  PROTOCOL_LINE_STATUS, //Board bao trang thai: STATUS,<noi dung>, vi du STATUS,AHT20 CONNECTED
  PROTOCOL_LINE_INVALID_DATA, //Dong bat dau bang DATA nhung sai cu phap, message chua ly do
  PROTOCOL_LINE_OTHER //Dong khac nhu log khoi dong, chi hien trong log tho
} protocol_line_type_t; //Kieu dong da phan tich

typedef enum{ //Cac thong so cau hinh duoc
  PROTOCOL_PARAMETER_PERIOD, //Chu ky doc cam bien, ms
  PROTOCOL_PARAMETER_ADVERTISING, //Chu ky quang ba BLE, ms
  PROTOCOL_PARAMETER_FILTER //So mau loc trung binh truot
} protocol_parameter_t; //Thong so dung cho lenh SET

typedef enum{ //Cac loai lenh PC gui xuong, dung cho che do mo phong
  PROTOCOL_COMMAND_SET_PERIOD, //Lenh SET PERIOD <ms>
  PROTOCOL_COMMAND_SET_ADVERTISING, //Lenh SET ADV <ms>
  PROTOCOL_COMMAND_SET_FILTER, //Lenh SET FILTER <n>
  PROTOCOL_COMMAND_GET_CONFIGURATION, //Lenh GET CONFIG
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
  char sensor_name[PROTOCOL_SENSOR_NAME_MAXIMUM_LENGTH]; //Ten cam bien, vi du "DHT22"
  double temperature; //Nhiet do, do C
  double humidity; //Do am, phan tram
} protocol_measurement_t; //Du lieu tu dong DATA

typedef struct{ //Cau hinh cua board
  uint32_t period_milliseconds; //Chu ky doc cam bien
  uint32_t advertising_interval_milliseconds; //Chu ky quang ba BLE
  uint32_t filter_window; //So mau loc trung binh truot
} protocol_configuration_t; //Du lieu tu dong CONFIG

typedef struct{ //Ket qua phan tich 1 dong
  protocol_line_type_t type; //Loai dong, quyet dinh truong nao co nghia
  protocol_measurement_t measurement; //Chi co nghia khi type la PROTOCOL_LINE_DATA
  protocol_configuration_t configuration; //Chi co nghia khi type la PROTOCOL_LINE_CONFIGURATION
  char message[PROTOCOL_MESSAGE_MAXIMUM_LENGTH]; //Noi dung sau "OK,", "ERROR,", "STATUS," hoac ly do dong DATA sai
} protocol_line_t; //1 dong da tach truong

typedef struct{ //1 lenh da tach
  protocol_command_type_t type; //Loai lenh
  uint32_t value; //Gia tri di kem lenh SET
} protocol_command_t; //Lenh PC gui xuong

typedef struct{ //Bo ghep byte thanh dong
  char buffer[PROTOCOL_LINE_MAXIMUM_LENGTH + 1]; //Cac ky tu cua dong dang nhan, them 1 byte cho '\0'
  size_t length; //So ky tu dang co trong buffer
  bool too_long; //Dong hien tai vuot qua gioi han, bo den het dong
} protocol_line_assembler_t; //Trang thai ghep dong

void protocol_line_assembler_reset(protocol_line_assembler_t *assembler); //Xoa trang thai, san sang nhan dong moi
bool protocol_line_assembler_add_character(protocol_line_assembler_t *assembler, char character); //Them 1 byte, tra ve true khi buffer chua 1 dong hoan chinh
bool protocol_parse_line(const char *line, protocol_line_t *result); //Phan tich 1 dong board gui, tra ve false neu la dong khac, DATA sai cu phap van tra true voi loai PROTOCOL_LINE_INVALID_DATA
bool protocol_parse_sensor_event(const protocol_line_t *line, char *sensor_name, size_t size, protocol_sensor_event_t *event); //Tach ten cam bien va loai su kien tu dong STATUS, ERROR, false neu khong phai su kien cam bien
const char *protocol_sensor_event_text(protocol_sensor_event_t event); //Chu ngan gon cho thanh trang thai, vi du "not found"
bool protocol_parse_unsigned(const char *text, uint32_t *value); //Doi chuoi chu so sang so, sai cu phap hoac tran tra ve false
bool protocol_check_range(protocol_parameter_t parameter, uint32_t value); //Kiem tra gia tri nam trong pham vi firmware chap nhan
uint32_t protocol_parameter_minimum(protocol_parameter_t parameter); //Gia tri nho nhat hop le cua thong so
uint32_t protocol_parameter_maximum(protocol_parameter_t parameter); //Gia tri lon nhat hop le cua thong so
const char *protocol_parameter_name(protocol_parameter_t parameter); //Ten thong so trong lenh: PERIOD, ADV, FILTER
bool protocol_build_set_command(protocol_parameter_t parameter, uint32_t value, char *buffer, size_t size); //Tao lenh "SET <ten> <gia tri>", false neu ngoai pham vi
bool protocol_parse_command(const char *line, protocol_command_t *command); //Phan tich lenh giong firmware, khong phan biet chu hoa chu thuong

#endif //Het PROTOCOL_H
