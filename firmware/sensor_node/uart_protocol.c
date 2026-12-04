#include <stdio.h> //Ham printf, snprintf
#include <stdlib.h> //Ham strtoul
#include <string.h> //Ham strncmp, strcmp
#include <ctype.h> //Ham toupper
#include "sl_iostream.h" //Ham sl_iostream_getchar
#include "sl_iostream_handles.h" //Bien sl_iostream_vcom_handle
#include "uart_protocol.h"

#define LINE_BUFFER_SIZE 32 //Do dai toi da 1 dong lenh

static char line_buffer[LINE_BUFFER_SIZE]; //Chua cac ky tu cua dong dang nhan
static uint32_t line_length = 0; //So ky tu da nhan trong dong

static bool parse_number(const char *text, uint32_t *value){ //Doi chuoi so sang uint32_t, sai cu phap tra ve false
  char *end; //Vi tri ky tu dau tien khong phai so

  if (*text=='\0') { //Khong co so nao
    return false;
  }
  *value = (uint32_t)strtoul(text, &end, 10); //Doi he 10
  return *end=='\0'; //Phai het chuoi, khong duoc con ky tu thua nhu "12ab"
}

static void parse_line(uart_command_t *command){ //Tach dong lenh trong line_buffer thanh uart_command_t
  command->type = UART_COMMAND_UNKNOWN; //Mac dinh la lenh sai
  command->value = 0;
  if ((strncmp(line_buffer, "SET PERIOD ", 11)==0) && parse_number(line_buffer + 11, &command->value)){ //11 = do dai "SET PERIOD "
    command->type = UART_COMMAND_SET_PERIOD;
  } else if ((strncmp(line_buffer, "SET ADV ", 8)==0) && parse_number(line_buffer + 8, &command->value)){ //8 = do dai "SET ADV "
    command->type = UART_COMMAND_SET_ADVERTISING;
  } else if ((strncmp(line_buffer, "SET FILTER ", 11)==0) && parse_number(line_buffer + 11, &command->value)){ //11 = do dai "SET FILTER "
    command->type = UART_COMMAND_SET_FILTER;
  } else if (strcmp(line_buffer, "GET CONFIG")==0){
    command->type = UART_COMMAND_GET_CONFIG;
  }
}
bool uart_protocol_poll(uart_command_t *command){
  char character; //Ky tu vua nhan

  while (sl_iostream_getchar(sl_iostream_vcom_handle, &character)==SL_STATUS_OK){ //Doc het cac ky tu dang co, khong cho
    if ((character=='\r') || (character=='\n')) { //Ket thuc dong, PC co the gui \r, \n hoac \r\n
      if (line_length>0) { //Bo qua dong rong (vi du \n sau \r)
        line_buffer[line_length] = '\0'; //Ket thuc chuoi
        line_length = 0; //San sang nhan dong moi
        parse_line(command);
        return true;
      }
    } else if (line_length<LINE_BUFFER_SIZE - 1){ //Con cho, chua 1 byte cho '\0'
      line_buffer[line_length] = (char)toupper((unsigned char)character); //Doi sang chu hoa de go "set adv 500" van duoc
      line_length++;
    }
  }
  return false; //Chua du 1 dong
}
static void format_tenths(char *buffer, uint32_t size, int32_t value){ //Doi so nhan 10 thanh chuoi, vi du -53 thanh "-5.3"
  const char *sign = ""; //Dau, mac dinh khong co

  if (value<0) { //So am
    sign = "-";
    value = -value;
  }
  snprintf(buffer, size, "%s%ld.%ld", sign, (long)(value/10), (long)(value%10));
}

void uart_protocol_send_data(const char *sensor_name, int16_t temperature_tenths, uint16_t humidity_tenths){
  char temperature_text[8]; //Vi du "-40.0"
  char humidity_text[8]; //Vi du "100.0"

  format_tenths(temperature_text, sizeof(temperature_text), temperature_tenths);
  format_tenths(humidity_text, sizeof(humidity_text), humidity_tenths);
  printf("DATA,%s,%s,%s\r\n", sensor_name, temperature_text, humidity_text); //Vi du "DATA,DHT22,25.3,60.5"
}

void uart_protocol_send_config(uint32_t period_milliseconds, uint32_t advertising_interval_milliseconds, uint32_t filter_window){
  printf("CONFIG,PERIOD=%lu,ADV=%lu,FILTER=%lu\r\n", (unsigned long)period_milliseconds, (unsigned long)advertising_interval_milliseconds, (unsigned long)filter_window);
}

void uart_protocol_send_ok(const char *message){
  printf("OK,%s\r\n", message);
}

void uart_protocol_send_error(const char *message){
  printf("ERROR,%s\r\n", message);
}

void uart_protocol_send_status(const char *message){
  printf("STATUS,%s\r\n", message); //Vi du "STATUS,AHT20 CONNECTED"
} //Het ham uart_protocol_send_status
