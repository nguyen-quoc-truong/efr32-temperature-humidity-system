#include <stdio.h> //Ham printf, snprintf, vsnprintf
#include <stdarg.h> //Kieu va_list cho ham so tham so thay doi
#include <stdlib.h> //Ham strtoul
#include <string.h> //Ham strncmp, strcmp, strchr
#include <ctype.h> //Ham toupper, isxdigit
#include "sl_iostream.h" //Ham sl_iostream_getchar
#include "sl_iostream_handles.h" //Bien sl_iostream_vcom_handle
#include "uart_protocol.h"

#define LINE_BUFFER_SIZE 48 //Do dai toi da 1 dong lenh (tinh ca $ va *XX)
#define FRAME_BUFFER_SIZE 96 //Do dai toi da phan noi dung 1 ban tin gui di
#define FRAME_START '$' //Ky tu bat dau khung
#define FRAME_CHECKSUM_SEPARATOR '*' //Ky tu ngan noi dung va checksum

static char line_buffer[LINE_BUFFER_SIZE]; //Chua cac ky tu cua dong dang nhan
static uint32_t line_length = 0; //So ky tu da nhan trong dong
static const char *sensor_mode_names[SENSOR_MODE_COUNT] = {"ALL", "DHT22", "AHT20"}; //Ten chu cua sensor_mode_t, dung thu tu enum
static const char *display_mode_names[DISPLAY_MODE_COUNT] = {"ALL", "TEMPERATURE", "HUMIDITY"}; //Ten chu cua display_mode_t, dung thu tu enum
static const char *advertising_mode_names[ADVERTISING_MODE_COUNT] = {"PLAIN", "SECURE"}; //Ten chu cua advertising_mode_t, dung thu tu enum

static uint8_t calculate_checksum(const char *text, uint32_t length){ //XOR tat ca ky tu noi dung, giong checksum cua NMEA
  uint8_t checksum = 0; //Gia tri khoi dau
  uint32_t i; //Bien dem

  for (i = 0; i<length; i++){ //Duyet tung ky tu
    checksum ^= (uint8_t)text[i]; //XOR don vao
  } //Het vong duyet
  return checksum;
} //Het ham calculate_checksum

static uint8_t hex_value(char character){ //Doi 1 ky tu hex sang so 0 den 15
  if ((character>='0') && (character<='9')){
    return (uint8_t)(character - '0');
  } //Het kiem tra chu so
  return (uint8_t)(toupper((unsigned char)character) - 'A' + 10); //A den F
} //Het ham hex_value

static void send_frame(const char *format, ...){ //Ghep noi dung theo format roi gui dang $noi dung*XX\r\n
  char payload[FRAME_BUFFER_SIZE]; //Noi dung ban tin
  va_list arguments; //Danh sach tham so thay doi
  int length; //Do dai noi dung

  va_start(arguments, format); //Bat dau doc tham so
  length = vsnprintf(payload, sizeof(payload), format, arguments); //Ghep noi dung nhu printf
  va_end(arguments); //Ket thuc doc tham so
  if (length<0){ //Loi dinh dang
    return; //Khong gui gi
  } //Het kiem tra loi
  if ((uint32_t)length>=sizeof(payload)){ //Noi dung bi cat bot
    length = (int)sizeof(payload) - 1; //Chi tinh checksum tren phan da ghi
  } //Het kiem tra cat bot
  printf("%c%s%c%02X\r\n", FRAME_START, payload, FRAME_CHECKSUM_SEPARATOR, calculate_checksum(payload, (uint32_t)length)); //Vi du "$OK,PERIOD*2D"
} //Het ham send_frame

static bool parse_number(const char *text, uint32_t *value){ //Doi chuoi so sang uint32_t, sai cu phap tra ve false
  char *end; //Vi tri ky tu dau tien khong phai so

  if (*text=='\0'){ //Khong co so nao
    return false;
  } //Het kiem tra chuoi rong
  *value = (uint32_t)strtoul(text, &end, 10); //Doi he 10
  return *end=='\0'; //Phai het chuoi, khong duoc con ky tu thua nhu "12ab"
} //Het ham parse_number

static bool parse_name(const char *text, const char *names[], uint32_t count, uint32_t *value){ //Tim text trong bang ten, tra ve vi tri (gia tri enum)
  uint32_t i; //Bien dem

  for (i = 0; i<count; i++){ //Duyet bang ten
    if (strcmp(text, names[i])==0){ //Trung ten
      *value = i; //Vi tri trong bang chinh la gia tri enum
      return true;
    } //Het kiem tra trung
  } //Het vong duyet
  return false; //Khong co ten nay
} //Het ham parse_name

static bool remove_frame(char *line){ //Neu dong co khung $...*XX thi kiem tra checksum va bo khung; dong khong khung giu nguyen
  char *separator; //Vi tri dau *
  uint32_t payload_length; //Do dai noi dung
  uint8_t received_checksum; //Checksum PC gui

  if (line[0]!=FRAME_START){ //Dong go tay trong MobaXterm, khong co khung
    return true; //Chap nhan de van thu bang tay duoc
  } //Het kiem tra khung
  separator = strchr(line, FRAME_CHECKSUM_SEPARATOR); //Tim dau *
  if ((separator==NULL) || (!isxdigit((unsigned char)separator[1])) || (!isxdigit((unsigned char)separator[2])) || (separator[3]!='\0')){ //Phai co dung 2 chu so hex sau *
    return false; //Khung sai
  } //Het kiem tra dinh dang khung
  payload_length = (uint32_t)(separator - line) - 1; //So ky tu giua $ va *
  received_checksum = (uint8_t)((hex_value(separator[1])<<4) | hex_value(separator[2])); //Ghep 2 chu so hex
  if (calculate_checksum(line + 1, payload_length)!=received_checksum){ //So sanh checksum
    return false; //Du lieu bi sai tren duong truyen
  } //Het kiem tra checksum
  *separator = '\0'; //Cat bo *XX
  memmove(line, line + 1, payload_length + 1); //Bo dau $, dich noi dung ve dau chuoi (ca '\0')
  return true;
} //Het ham remove_frame

static void parse_line(uart_command_t *command){ //Tach dong lenh trong line_buffer thanh uart_command_t
  uint32_t i; //Bien dem

  command->type = UART_COMMAND_UNKNOWN; //Mac dinh la lenh sai
  command->value = 0;
  if (!remove_frame(line_buffer)){ //Checksum hoac khung sai
    command->type = UART_COMMAND_CHECKSUM_ERROR;
    return;
  } //Het kiem tra khung
  for (i = 0; line_buffer[i]!='\0'; i++){ //Doi sang chu hoa sau khi da kiem checksum
    line_buffer[i] = (char)toupper((unsigned char)line_buffer[i]); //Go "set adv 500" van duoc
  } //Het vong doi chu hoa
  if ((strncmp(line_buffer, "SET PERIOD ", 11)==0) && parse_number(line_buffer + 11, &command->value)){ //11 = do dai "SET PERIOD "
    command->type = UART_COMMAND_SET_PERIOD;
  } else if ((strncmp(line_buffer, "SET ADV ", 8)==0) && parse_number(line_buffer + 8, &command->value)){ //8 = do dai "SET ADV "
    command->type = UART_COMMAND_SET_ADVERTISING;
  } else if ((strncmp(line_buffer, "SET FILTER ", 11)==0) && parse_number(line_buffer + 11, &command->value)){ //11 = do dai "SET FILTER "
    command->type = UART_COMMAND_SET_FILTER;
  } else if ((strncmp(line_buffer, "SET SENSOR ", 11)==0) && parse_name(line_buffer + 11, sensor_mode_names, SENSOR_MODE_COUNT, &command->value)){ //11 = do dai "SET SENSOR "
    command->type = UART_COMMAND_SET_SENSOR;
  } else if ((strncmp(line_buffer, "SET DISPLAY ", 12)==0) && parse_name(line_buffer + 12, display_mode_names, DISPLAY_MODE_COUNT, &command->value)){ //12 = do dai "SET DISPLAY "
    command->type = UART_COMMAND_SET_DISPLAY;
  } else if ((strncmp(line_buffer, "SET BLE ", 8)==0) && parse_name(line_buffer + 8, advertising_mode_names, ADVERTISING_MODE_COUNT, &command->value)){ //8 = do dai "SET BLE "
    command->type = UART_COMMAND_SET_BLE;
  } else if (strcmp(line_buffer, "TEST FORGED")==0){
    command->type = UART_COMMAND_TEST_FORGED;
  } else if (strcmp(line_buffer, "TEST REPLAY")==0){
    command->type = UART_COMMAND_TEST_REPLAY;
  } else if (strcmp(line_buffer, "GET CONFIG")==0){
    command->type = UART_COMMAND_GET_CONFIG;
  } else if (strcmp(line_buffer, "RESET CONFIG")==0){
    command->type = UART_COMMAND_RESET_CONFIG;
  } //Het phan loai lenh
} //Het ham parse_line

bool uart_protocol_poll(uart_command_t *command){
  char character; //Ky tu vua nhan

  while (sl_iostream_getchar(sl_iostream_vcom_handle, &character)==SL_STATUS_OK){ //Doc het cac ky tu dang co, khong cho
    if ((character=='\r') || (character=='\n')){ //Ket thuc dong, PC co the gui \r, \n hoac \r\n
      if (line_length>0){ //Bo qua dong rong (vi du \n sau \r)
        line_buffer[line_length] = '\0'; //Ket thuc chuoi
        line_length = 0; //San sang nhan dong moi
        parse_line(command);
        return true;
      } //Het kiem tra dong rong
    } else if (line_length<LINE_BUFFER_SIZE - 1){ //Con cho, chua 1 byte cho '\0'
      line_buffer[line_length] = character; //Luu nguyen ky tu goc, checksum tinh tren ky tu goc
      line_length++;
    } //Het phan loai ky tu
  } //Het vong doc
  return false; //Chua du 1 dong
} //Het ham uart_protocol_poll

static void format_tenths(char *buffer, uint32_t size, int32_t value){ //Doi so nhan 10 thanh chuoi, vi du -53 thanh "-5.3"
  const char *sign = ""; //Dau, mac dinh khong co

  if (value<0){ //So am
    sign = "-";
    value = -value;
  } //Het kiem tra so am
  snprintf(buffer, size, "%s%ld.%ld", sign, (long)(value/10), (long)(value%10));
} //Het ham format_tenths

void uart_protocol_send_data(uint32_t sequence, const char *sensor_name, int16_t temperature_tenths, uint16_t humidity_tenths){
  char temperature_text[8]; //Vi du "-40.0"
  char humidity_text[8]; //Vi du "100.0"

  format_tenths(temperature_text, sizeof(temperature_text), temperature_tenths);
  format_tenths(humidity_text, sizeof(humidity_text), humidity_tenths);
  send_frame("DATA,%lu,%s,%s,%s", (unsigned long)sequence, sensor_name, temperature_text, humidity_text); //Vi du "$DATA,15,DHT22,25.3,60.5*XX"
} //Het ham uart_protocol_send_data

void uart_protocol_send_config(const system_configuration_t *configuration){
  send_frame("CONFIG,PERIOD=%lu,ADV=%lu,FILTER=%lu,SENSOR=%s,DISPLAY=%s,BLE=%s", (unsigned long)configuration->period_milliseconds, (unsigned long)configuration->advertising_interval_milliseconds, (unsigned long)configuration->filter_window, sensor_mode_names[configuration->sensor_mode], display_mode_names[configuration->display_mode], advertising_mode_names[configuration->advertising_mode]); //Gui du 6 thong so cau hinh
} //Het ham uart_protocol_send_config

void uart_protocol_send_ok(const char *message){
  send_frame("OK,%s", message);
} //Het ham uart_protocol_send_ok

void uart_protocol_send_error(const char *message){
  send_frame("ERROR,%s", message);
} //Het ham uart_protocol_send_error

void uart_protocol_send_status(const char *message){
  send_frame("STATUS,%s", message); //Vi du "$STATUS,AHT20 CONNECTED*XX"
} //Het ham uart_protocol_send_status
