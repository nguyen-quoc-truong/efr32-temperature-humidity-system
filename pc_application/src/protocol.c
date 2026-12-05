#include <ctype.h> //Ham isdigit, isalnum, toupper
#include <stdio.h> //Ham snprintf
#include <stdlib.h> //Ham strtod
#include <string.h> //Ham strncmp, strcmp, strchr, strlen
#include "protocol.h" //Khai bao cac ham cua module nay

#define FIELD_MAXIMUM_COUNT 8 //So truong toi da trong 1 dong, du cho DATA va CONFIG
#define DATA_FIELD_COUNT 4 //DATA,<cam bien>,<nhiet do>,<do am>
#define NUMBER_MAXIMUM_DIGITS 12 //So chu so toi da cua 1 gia tri do, chong chuoi rac rat dai

void protocol_line_assembler_reset(protocol_line_assembler_t *assembler){ //Xoa trang thai bo ghep dong
  assembler->length = 0; //Chua co ky tu nao
  assembler->too_long = false; //Chua vuot gioi han
  assembler->buffer[0] = '\0'; //Chuoi rong
} //Het ham protocol_line_assembler_reset

bool protocol_line_assembler_add_character(protocol_line_assembler_t *assembler, char character){ //Them 1 byte vao dong dang ghep
  bool line_ready = false; //Ket qua tra ve, mac dinh chua du dong

  if ((character=='\r') || (character=='\n')){ //Ket thuc dong, chap nhan \r, \n hoac \r\n
    if ((assembler->too_long==false) && (assembler->length>0)){ //Bo dong rong (vi du \n sau \r) va dong qua dai
      assembler->buffer[assembler->length] = '\0'; //Ket thuc chuoi de nguoi goi doc
      line_ready = true; //Bao co 1 dong hoan chinh
    } //Het kiem tra dong hop le
    assembler->length = 0; //Dong tiep theo ghi lai tu dau
    assembler->too_long = false; //Dong moi chua vuot gioi han
    return line_ready; //Tra ve true neu co dong
  } //Het xu ly ky tu ket thuc dong
  if (assembler->too_long){ //Dang bo phan con lai cua dong qua dai
    return false; //Khong luu ky tu nay
  } //Het kiem tra dang bo dong
  if (assembler->length>=PROTOCOL_LINE_MAXIMUM_LENGTH){ //Dong vuot gioi han, bo dem sap tran
    assembler->too_long = true; //Bo ca dong, tranh phan tich dong bi cat cut
    assembler->length = 0; //Xoa phan da nhan
    return false; //Khong co dong nao
  } //Het kiem tra tran bo dem
  if (((unsigned char)character<0x20) || ((unsigned char)character>0x7E)){ //Ky tu dieu khien hoac ngoai bang ASCII in duoc
    character = '?'; //Thay bang dau hoi de khung log khong bi loi hien thi
  } //Het loc ky tu la
  assembler->buffer[assembler->length] = character; //Luu ky tu
  assembler->length++; //Tang so ky tu da nhan
  return false; //Chua het dong
} //Het ham protocol_line_assembler_add_character

static size_t split_fields(char *text, char *fields[], size_t maximum_count){ //Tach chuoi theo dau phay, sua truc tiep text, tra ve so truong
  size_t count = 0; //So truong da tach
  char *cursor = text; //Vi tri dau truong hien tai

  while (count<maximum_count){ //Con cho trong mang fields
    fields[count] = cursor; //Truong moi bat dau o day
    count++; //Them 1 truong
    cursor = strchr(cursor, ','); //Tim dau phay tiep theo
    if (cursor==NULL){ //Het chuoi
      return count; //Tra ve so truong
    } //Het kiem tra het chuoi
    *cursor = '\0'; //Cat truong hien tai
    cursor++; //Truong sau bat dau ngay sau dau phay
  } //Het vong lap tach truong
  return maximum_count + 1; //Con dau phay nhung het cho, bao qua nhieu truong
} //Het ham split_fields

static bool parse_decimal(const char *text, double *value){ //Doi chuoi so thap phan dang -12.3 sang double
  const char *cursor = text; //Ky tu dang kiem tra
  size_t digit_count = 0; //So chu so da gap
  char *end; //Vi tri strtod dung lai

  if ((*cursor=='-') || (*cursor=='+')){ //Co dau
    cursor++; //Bo qua dau
  } //Het kiem tra dau
  while (isdigit((unsigned char)*cursor)){ //Phan nguyen
    cursor++; //Sang ky tu sau
    digit_count++; //Dem chu so
  } //Het phan nguyen
  if (*cursor=='.'){ //Co phan thap phan
    cursor++; //Bo qua dau cham
    while (isdigit((unsigned char)*cursor)){ //Phan thap phan
      cursor++; //Sang ky tu sau
      digit_count++; //Dem chu so
    } //Het phan thap phan
  } //Het kiem tra dau cham
  if ((digit_count==0) || (digit_count>NUMBER_MAXIMUM_DIGITS) || (*cursor!='\0')){ //Khong co chu so, qua dai, hoac con ky tu thua nhu "12ab", "nan", "1e5"
    return false; //Sai cu phap
  } //Het kiem tra cu phap
  *value = strtod(text, &end); //Chuoi da dung dinh dang, doi sang so
  return *end=='\0'; //strtod phai doc het chuoi
} //Het ham parse_decimal

static bool is_valid_sensor_name(const char *name){ //Ten cam bien chi gom chu, so, '_', '-', '.', do dai 1 den 31
  size_t length = strlen(name); //Do dai ten

  if ((length==0) || (length>=PROTOCOL_SENSOR_NAME_MAXIMUM_LENGTH)){ //Rong hoac qua dai
    return false; //Ten khong hop le
  } //Het kiem tra do dai
  while (*name!='\0'){ //Duyet tung ky tu
    if ((isalnum((unsigned char)*name)==0) && (*name!='_') && (*name!='-') && (*name!='.')){ //Ky tu khong cho phep
      return false; //Ten khong hop le
    } //Het kiem tra ky tu
    name++; //Sang ky tu sau
  } //Het vong lap ten
  return true; //Ten hop le
} //Het ham is_valid_sensor_name

static bool set_invalid_data(protocol_line_t *result, const char *reason){ //Danh dau dong DATA sai cu phap va ghi ly do
  snprintf(result->message, sizeof(result->message), "%s", reason); //Ly do de luu vao bang rejected_measurements
  result->type = PROTOCOL_LINE_INVALID_DATA; //Van la dong DATA nhung khong dung duoc
  return true; //Bao da nhan ra dong, nguoi goi xem type
} //Het ham set_invalid_data

static bool parse_data_line(char *fields[], size_t field_count, protocol_line_t *result){ //Phan tich DATA,<cam bien>,<nhiet do>,<do am>, pham vi gia tri do database kiem tra
  double temperature; //Nhiet do doc duoc
  double humidity; //Do am doc duoc

  if (field_count>FIELD_MAXIMUM_COUNT){ //split_fields bao qua nhieu truong
    return set_invalid_data(result, "Too many fields, expected 4"); //Sai cu phap
  } //Het kiem tra qua nhieu truong
  if (field_count!=DATA_FIELD_COUNT){ //Phai dung 4 truong
    snprintf(result->message, sizeof(result->message), "Wrong field count %u, expected 4", (unsigned int)field_count); //Ghi so truong nhan duoc
    result->type = PROTOCOL_LINE_INVALID_DATA; //Dong DATA sai
    return true; //Nguoi goi xem type
  } //Het kiem tra so truong
  if (is_valid_sensor_name(fields[1])==false){ //Ten cam bien sai
    return set_invalid_data(result, "Invalid sensor name"); //Sai cu phap
  } //Het kiem tra ten
  if (parse_decimal(fields[2], &temperature)==false){ //Nhiet do khong phai so
    return set_invalid_data(result, "Temperature is not a number"); //Sai cu phap
  } //Het kiem tra nhiet do
  if (parse_decimal(fields[3], &humidity)==false){ //Do am khong phai so
    return set_invalid_data(result, "Humidity is not a number"); //Sai cu phap
  } //Het kiem tra do am
  snprintf(result->measurement.sensor_name, sizeof(result->measurement.sensor_name), "%s", fields[1]); //Chep ten, da kiem tra do dai o tren
  result->measurement.temperature = temperature; //Luu nhiet do
  result->measurement.humidity = humidity; //Luu do am
  result->type = PROTOCOL_LINE_DATA; //Danh dau dong DATA
  return true; //Phan tich thanh cong
} //Het ham parse_data_line

static bool parse_key_value(const char *field, const char *key, uint32_t *value){ //Doc truong dang KEY=<so>
  size_t key_length = strlen(key); //Do dai "KEY="

  if (strncmp(field, key, key_length)!=0){ //Khong bat dau bang key
    return false; //Khong phai truong nay
  } //Het so sanh key
  return protocol_parse_unsigned(field + key_length, value); //Doc so sau dau bang
} //Het ham parse_key_value

static bool parse_configuration_line(char *fields[], size_t field_count, protocol_line_t *result){ //Phan tich CONFIG,PERIOD=..,ADV=..,FILTER=..
  bool period_found = false; //Da gap PERIOD
  bool advertising_found = false; //Da gap ADV
  bool filter_found = false; //Da gap FILTER
  size_t index; //Chi so truong
  uint32_t value; //Gia tri vua doc

  if (field_count!=4){ //Phai dung 4 truong
    return false; //Sai cu phap
  } //Het kiem tra so truong
  for (index = 1; index<field_count; index++){ //Duyet 3 truong sau CONFIG, chap nhan moi thu tu
    if ((period_found==false) && (parse_key_value(fields[index], "PERIOD=", &value))){ //Truong PERIOD
      result->configuration.period_milliseconds = value; //Luu chu ky doc
      period_found = true; //Danh dau da co
    } else if ((advertising_found==false) && (parse_key_value(fields[index], "ADV=", &value))){ //Truong ADV
      result->configuration.advertising_interval_milliseconds = value; //Luu chu ky quang ba
      advertising_found = true; //Danh dau da co
    } else if ((filter_found==false) && (parse_key_value(fields[index], "FILTER=", &value))){ //Truong FILTER
      result->configuration.filter_window = value; //Luu so mau loc
      filter_found = true; //Danh dau da co
    } else { //Truong la hoac bi lap
      return false; //Sai cu phap
    } //Het phan loai truong
  } //Het vong lap truong
  result->type = PROTOCOL_LINE_CONFIGURATION; //Du 3 truong vi da duyet dung 3 truong khong lap
  return true; //Phan tich thanh cong
} //Het ham parse_configuration_line

static bool parse_message_line(const char *line, const char *prefix, protocol_line_type_t type, protocol_line_t *result){ //Phan tich OK,<..>, ERROR,<..> hoac STATUS,<..>
  size_t prefix_length = strlen(prefix); //Do dai "OK,", "ERROR," hoac "STATUS,"

  if ((strncmp(line, prefix, prefix_length)!=0) || (line[prefix_length]=='\0')){ //Sai tien to hoac khong co noi dung
    return false; //Khong phai loai dong nay
  } //Het kiem tra tien to
  snprintf(result->message, sizeof(result->message), "%s", line + prefix_length); //Chep noi dung, bo dem du chua ca dong
  result->type = type; //Ghi loai dong
  return true; //Phan tich thanh cong
} //Het ham parse_message_line

bool protocol_parse_line(const char *line, protocol_line_t *result){ //Phan tich 1 dong board gui len
  char copy[PROTOCOL_LINE_MAXIMUM_LENGTH + 1]; //Ban sao de cat truong ma khong sua chuoi goc
  char *fields[FIELD_MAXIMUM_COUNT]; //Con tro den tung truong
  size_t field_count; //So truong tach duoc
  size_t length; //Do dai dong

  memset(result, 0, sizeof(*result)); //Xoa ket qua cu
  result->type = PROTOCOL_LINE_OTHER; //Mac dinh la dong khac
  length = strlen(line); //Do dai dong goc
  if ((length==0) || (length>PROTOCOL_LINE_MAXIMUM_LENGTH)){ //Rong hoac qua dai
    return false; //Bo qua
  } //Het kiem tra do dai
  memcpy(copy, line, length + 1); //Chep ca '\0'
  while ((length>0) && ((copy[length - 1]==' ') || (copy[length - 1]=='\t'))){ //Bo dau cach thua cuoi dong
    length--; //Lui 1 ky tu
    copy[length] = '\0'; //Cat bot
  } //Het vong lap bo dau cach
  if (parse_message_line(copy, "OK,", PROTOCOL_LINE_OK, result)){ //Dong OK
    return true; //Xong
  } //Het kiem tra OK
  if (parse_message_line(copy, "ERROR,", PROTOCOL_LINE_ERROR, result)){ //Dong ERROR
    return true; //Xong
  } //Het kiem tra ERROR
  if (parse_message_line(copy, "STATUS,", PROTOCOL_LINE_STATUS, result)){ //Dong STATUS
    return true; //Xong
  } //Het kiem tra STATUS
  field_count = split_fields(copy, fields, FIELD_MAXIMUM_COUNT); //Tach truong theo dau phay, fields[0] luon co nghia
  if (strcmp(fields[0], "DATA")==0){ //Dong du lieu do, ke ca khi qua nhieu truong
    return parse_data_line(fields, field_count, result); //Phan tich DATA
  } //Het kiem tra DATA
  if (field_count>FIELD_MAXIMUM_COUNT){ //Qua nhieu truong
    return false; //Dong khac
  } //Het kiem tra so truong
  if (strcmp(fields[0], "CONFIG")==0){ //Dong cau hinh
    return parse_configuration_line(fields, field_count, result); //Phan tich CONFIG
  } //Het kiem tra CONFIG
  return false; //Dong khac, chi hien trong log
} //Het ham protocol_parse_line

typedef struct{ //1 mau su kien cam bien
  protocol_line_type_t line_type; //Loai dong chua su kien
  const char *suffix; //Phan sau ten cam bien
  protocol_sensor_event_t event; //Su kien tuong ung
} sensor_event_pattern_t; //Bang tra su kien

static const sensor_event_pattern_t SENSOR_EVENT_PATTERNS[] = { //Cac su kien firmware gui, ten cam bien khong viet cung
  {PROTOCOL_LINE_STATUS, "CONNECTED", PROTOCOL_SENSOR_EVENT_CONNECTED}, //Cam bien vua khoi tao duoc
  {PROTOCOL_LINE_ERROR, "NOT FOUND", PROTOCOL_SENSOR_EVENT_NOT_FOUND}, //Cam bien khong tra loi
  {PROTOCOL_LINE_ERROR, "READ FAILED", PROTOCOL_SENSOR_EVENT_READ_FAILED}, //Doc loi
  {PROTOCOL_LINE_ERROR, "CRC ERROR", PROTOCOL_SENSOR_EVENT_CRC_ERROR}, //Sai CRC
  {PROTOCOL_LINE_ERROR, "BUSY", PROTOCOL_SENSOR_EVENT_BUSY} //Cam bien chua do xong
}; //Het mang SENSOR_EVENT_PATTERNS

bool protocol_parse_sensor_event(const protocol_line_t *line, char *sensor_name, size_t size, protocol_sensor_event_t *event){ //Tach "<cam bien> <su kien>" tu dong STATUS, ERROR
  char name[PROTOCOL_SENSOR_NAME_MAXIMUM_LENGTH]; //Ten cam bien tach duoc
  const char *space = strchr(line->message, ' '); //Dau cach dau tien ngan ten va su kien
  size_t name_length; //Do dai ten
  size_t index; //Chi so mau

  if (((line->type!=PROTOCOL_LINE_STATUS) && (line->type!=PROTOCOL_LINE_ERROR)) || (space==NULL)){ //Khong phai STATUS, ERROR hoac khong co dau cach
    return false; //Khong phai su kien cam bien
  } //Het kiem tra loai dong
  name_length = (size_t)(space - line->message); //So ky tu truoc dau cach
  if ((name_length==0) || (name_length>=sizeof(name))){ //Ten rong hoac qua dai
    return false; //Khong phai su kien cam bien
  } //Het kiem tra do dai ten
  memcpy(name, line->message, name_length); //Chep ten
  name[name_length] = '\0'; //Ket thuc chuoi
  if (is_valid_sensor_name(name)==false){ //Ten co ky tu la
    return false; //Khong phai su kien cam bien
  } //Het kiem tra ten
  for (index = 0; index<sizeof(SENSOR_EVENT_PATTERNS)/sizeof(SENSOR_EVENT_PATTERNS[0]); index++){ //Thu tung mau
    if ((SENSOR_EVENT_PATTERNS[index].line_type==line->type) && (strcmp(space + 1, SENSOR_EVENT_PATTERNS[index].suffix)==0)){ //Dung loai dong va dung phan sau
      snprintf(sensor_name, size, "%s", name); //Tra ten cam bien
      *event = SENSOR_EVENT_PATTERNS[index].event; //Tra loai su kien
      return true; //Thanh cong
    } //Het kiem tra mau
  } //Het vong lap mau
  return false; //Vi du "PERIOD OUT OF RANGE", "ADV FAILED" la loi lenh, khong phai loi cam bien
} //Het ham protocol_parse_sensor_event

const char *protocol_sensor_event_text(protocol_sensor_event_t event){ //Chu ngan gon de hien thi
  switch (event){ //Chon theo su kien
    case PROTOCOL_SENSOR_EVENT_CONNECTED: //Da ket noi
      return "connected"; //Vi du "AHT20 connected"
    case PROTOCOL_SENSOR_EVENT_NOT_FOUND: //Khong thay
      return "not found"; //Vi du "AHT20 not found"
    case PROTOCOL_SENSOR_EVENT_READ_FAILED: //Doc loi
      return "read failed"; //Vi du "DHT22 read failed"
    case PROTOCOL_SENSOR_EVENT_CRC_ERROR: //Sai CRC
      return "CRC error"; //Vi du "AHT20 CRC error"
    case PROTOCOL_SENSOR_EVENT_BUSY: //Dang ban
      return "busy"; //Vi du "AHT20 busy"
    default: //Su kien la
      return "unknown event"; //Khong xay ra
  } //Het switch su kien
} //Het ham protocol_sensor_event_text

bool protocol_parse_unsigned(const char *text, uint32_t *value){ //Doi chuoi chu so sang uint32_t
  uint64_t result = 0; //Dung 64 bit de phat hien tran

  if (*text=='\0'){ //Khong co chu so nao
    return false; //Sai cu phap
  } //Het kiem tra chuoi rong
  while (*text!='\0'){ //Duyet tung ky tu
    if (isdigit((unsigned char)*text)==0){ //Khong phai chu so
      return false; //Sai cu phap
    } //Het kiem tra chu so
    result = result*10 + (uint64_t)(*text - '0'); //Them 1 chu so he 10
    if (result>UINT32_MAX){ //Vuot uint32_t
      return false; //Bao tran
    } //Het kiem tra tran
    text++; //Sang ky tu sau
  } //Het vong lap chu so
  *value = (uint32_t)result; //Tra ket qua
  return true; //Thanh cong
} //Het ham protocol_parse_unsigned

uint32_t protocol_parameter_minimum(protocol_parameter_t parameter){ //Gia tri nho nhat hop le
  switch (parameter){ //Chon theo thong so
    case PROTOCOL_PARAMETER_PERIOD: //Chu ky doc
      return PROTOCOL_PERIOD_MINIMUM_MILLISECONDS; //Toi thieu 2000 ms
    case PROTOCOL_PARAMETER_ADVERTISING: //Chu ky quang ba
      return PROTOCOL_ADVERTISING_MINIMUM_MILLISECONDS; //Toi thieu 20 ms
    case PROTOCOL_PARAMETER_FILTER: //So mau loc
      return PROTOCOL_FILTER_MINIMUM; //Toi thieu 1 mau
    default: //Thong so la
      return 0; //Khong co gioi han
  } //Het switch thong so
} //Het ham protocol_parameter_minimum

uint32_t protocol_parameter_maximum(protocol_parameter_t parameter){ //Gia tri lon nhat hop le
  switch (parameter){ //Chon theo thong so
    case PROTOCOL_PARAMETER_PERIOD: //Chu ky doc
      return PROTOCOL_PERIOD_MAXIMUM_MILLISECONDS; //Toi da 60000 ms
    case PROTOCOL_PARAMETER_ADVERTISING: //Chu ky quang ba
      return PROTOCOL_ADVERTISING_MAXIMUM_MILLISECONDS; //Toi da 10240 ms
    case PROTOCOL_PARAMETER_FILTER: //So mau loc
      return PROTOCOL_FILTER_MAXIMUM; //Toi da 10 mau
    default: //Thong so la
      return 0; //Khong gia tri nao hop le
  } //Het switch thong so
} //Het ham protocol_parameter_maximum

const char *protocol_parameter_name(protocol_parameter_t parameter){ //Ten thong so dung trong lenh SET va dong OK
  switch (parameter){ //Chon theo thong so
    case PROTOCOL_PARAMETER_PERIOD: //Chu ky doc
      return "PERIOD"; //Ten firmware dung
    case PROTOCOL_PARAMETER_ADVERTISING: //Chu ky quang ba
      return "ADV"; //Ten firmware dung
    case PROTOCOL_PARAMETER_FILTER: //So mau loc
      return "FILTER"; //Ten firmware dung
    default: //Thong so la
      return "UNKNOWN"; //Khong dung toi
  } //Het switch thong so
} //Het ham protocol_parameter_name

bool protocol_check_range(protocol_parameter_t parameter, uint32_t value){ //Kiem tra pham vi giong firmware
  return (value>=protocol_parameter_minimum(parameter)) && (value<=protocol_parameter_maximum(parameter)); //Nam trong [min, max]
} //Het ham protocol_check_range

bool protocol_build_set_command(protocol_parameter_t parameter, uint32_t value, char *buffer, size_t size){ //Tao lenh SET
  int written; //So ky tu snprintf ghi

  if (protocol_check_range(parameter, value)==false){ //Ngoai pham vi
    return false; //Khong tao lenh
  } //Het kiem tra pham vi
  written = snprintf(buffer, size, "SET %s %lu", protocol_parameter_name(parameter), (unsigned long)value); //Vi du "SET PERIOD 5000"
  return (written>0) && ((size_t)written<size); //Phai vua bo dem
} //Het ham protocol_build_set_command

static bool parse_command_number(const char *text, uint32_t *value){ //Doc so trong lenh, so qua lon thanh UINT32_MAX nhu strtoul cua firmware
  const char *cursor = text; //Ky tu dang kiem tra

  if (protocol_parse_unsigned(text, value)){ //So hop le va vua uint32_t
    return true; //Xong
  } //Het truong hop binh thuong
  if (*cursor=='\0'){ //Khong co chu so
    return false; //Sai cu phap
  } //Het kiem tra chuoi rong
  while (*cursor!='\0'){ //Kiem tra con lai toan chu so
    if (isdigit((unsigned char)*cursor)==0){ //Co ky tu thua
      return false; //Sai cu phap
    } //Het kiem tra chu so
    cursor++; //Sang ky tu sau
  } //Het vong lap kiem tra
  *value = UINT32_MAX; //Toan chu so nhung tran, firmware se bao ngoai pham vi
  return true; //Cu phap dung
} //Het ham parse_command_number

bool protocol_parse_command(const char *line, protocol_command_t *command){ //Phan tich lenh nhu firmware uart_protocol.c
  char upper[PROTOCOL_COMMAND_MAXIMUM_LENGTH]; //Lenh da doi chu hoa, cung kich thuoc bo dem firmware
  size_t length = 0; //So ky tu da chep

  command->type = PROTOCOL_COMMAND_UNKNOWN; //Mac dinh la lenh sai
  command->value = 0; //Chua co gia tri
  while ((line[length]!='\0') && (length<sizeof(upper) - 1)){ //Chep toi da 31 ky tu nhu firmware
    upper[length] = (char)toupper((unsigned char)line[length]); //Doi chu hoa de "set adv 500" van dung
    length++; //Sang ky tu sau
  } //Het vong lap chep
  upper[length] = '\0'; //Ket thuc chuoi
  if ((strncmp(upper, "SET PERIOD ", 11)==0) && (parse_command_number(upper + 11, &command->value))){ //11 = do dai "SET PERIOD "
    command->type = PROTOCOL_COMMAND_SET_PERIOD; //Lenh doi chu ky doc
  } else if ((strncmp(upper, "SET ADV ", 8)==0) && (parse_command_number(upper + 8, &command->value))){ //8 = do dai "SET ADV "
    command->type = PROTOCOL_COMMAND_SET_ADVERTISING; //Lenh doi chu ky quang ba
  } else if ((strncmp(upper, "SET FILTER ", 11)==0) && (parse_command_number(upper + 11, &command->value))){ //11 = do dai "SET FILTER "
    command->type = PROTOCOL_COMMAND_SET_FILTER; //Lenh doi so mau loc
  } else if (strcmp(upper, PROTOCOL_GET_CONFIGURATION_TEXT)==0){ //Lenh hoi cau hinh
    command->type = PROTOCOL_COMMAND_GET_CONFIGURATION; //Lenh GET CONFIG
  } //Het phan loai lenh
  return command->type!=PROTOCOL_COMMAND_UNKNOWN; //true neu nhan ra lenh
} //Het ham protocol_parse_command
