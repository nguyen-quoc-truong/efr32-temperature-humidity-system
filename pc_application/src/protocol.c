#include <ctype.h> //Ham isdigit, isalnum, isxdigit, toupper
#include <stdio.h> //Ham snprintf
#include <stdlib.h> //Ham strtod
#include <string.h> //Ham strncmp, strcmp, strchr, strlen
#include "protocol.h" //Khai bao cac ham cua module nay

#define FIELD_MAXIMUM_COUNT 12 //So truong toi da trong 1 dong, du cho DATA, CONFIG va MESH
#define DATA_FIELD_COUNT 5 //DATA,<sequence>,<cam bien>,<nhiet do>,<do am>
#define CONFIGURATION_FIELD_COUNT 6 //CONFIG,PERIOD=..,ADV=..,FILTER=..,SENSOR=..,DISPLAY=..
#define CONFIGURATION_FIELD_COUNT_WITH_BLE 7 //Firmware Cau 3 gui them BLE=PLAIN|SECURE
#define MESH_FIELD_COUNT 10 //MESH va 9 truong KEY=<gia tri>
#define MESH_KEY_MAXIMUM_LENGTH 16 //Do dai toi da ten khoa MESH dua vao ly do loi
#define NUMBER_MAXIMUM_DIGITS 12 //So chu so toi da cua 1 gia tri do, chong chuoi rac rat dai
#define FIRMWARE_LINE_BUFFER_SIZE 48 //Bo dem dong lenh cua firmware, tinh ca khung va '\0'

static const char *const SENSOR_MODE_NAMES[PROTOCOL_SENSOR_MODE_COUNT] = {"ALL", "DHT22", "AHT20"}; //Ten che do cam bien, cung thu tu enum va bang cua firmware
static const char *const DISPLAY_MODE_NAMES[PROTOCOL_DISPLAY_MODE_COUNT] = {"ALL", "TEMPERATURE", "HUMIDITY"}; //Ten che do man hinh, cung thu tu enum va bang cua firmware
static const char *const ADVERTISING_MODE_NAMES[PROTOCOL_ADVERTISING_MODE_COUNT] = {"PLAIN", "SECURE"}; //Ten kieu goi BLE, cung thu tu enum

typedef enum{ //Cac khoa trong dong MESH
  MESH_KEY_RECEIVED, //RECEIVED=<n>
  MESH_KEY_LOST, //LOST=<n>
  MESH_KEY_LOSS, //LOSS=<a>.<b>
  MESH_KEY_DUPLICATE, //DUPLICATE=<n>
  MESH_KEY_RELAYED, //RELAYED=<n>
  MESH_KEY_RESTART, //RESTART=<n>
  MESH_KEY_PING, //PING=<nhan>/<gui>
  MESH_KEY_ROUND_TRIP, //RTT=<ms>
  MESH_KEY_AVERAGE_ROUND_TRIP, //AVERAGE_RTT=<ms>
  MESH_KEY_COUNT //So khoa, khong phai khoa
} mesh_key_t; //Chi so khoa MESH

static const char *const MESH_KEY_NAMES[MESH_KEY_COUNT] = {"RECEIVED", "LOST", "LOSS", "DUPLICATE", "RELAYED", "RESTART", "PING", "RTT", "AVERAGE_RTT"}; //Ten khoa, cung thu tu enum mesh_key_t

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

static uint8_t calculate_checksum_of_length(const char *text, size_t length){ //XOR length ky tu dau cua text
  uint8_t checksum = 0; //Gia tri khoi dau
  size_t index; //Chi so ky tu

  for (index = 0; index<length; index++){ //Duyet tung ky tu noi dung
    checksum ^= (uint8_t)text[index]; //XOR don vao
  } //Het vong lap ky tu
  return checksum; //Tra ket qua
} //Het ham calculate_checksum_of_length

uint8_t protocol_calculate_checksum(const char *payload){ //XOR tat ca ky tu noi dung
  return calculate_checksum_of_length(payload, strlen(payload)); //Tinh tren ca chuoi
} //Het ham protocol_calculate_checksum

bool protocol_build_frame(const char *payload, char *buffer, size_t size){ //Tao "$<noi dung>*<XX>"
  int written; //So ky tu snprintf ghi

  written = snprintf(buffer, size, "%c%s%c%02X", PROTOCOL_FRAME_START, payload, PROTOCOL_FRAME_CHECKSUM_SEPARATOR, (unsigned int)protocol_calculate_checksum(payload)); //Vi du "$SET PERIOD 5000*2B", chu so hex HOA nhu firmware
  return (written>0) && ((size_t)written<size); //Phai vua bo dem
} //Het ham protocol_build_frame

static uint8_t hex_digit_value(char character){ //Doi 1 chu so hex (hoa hoac thuong) sang 0 den 15, nguoi goi da kiem tra isxdigit
  if (isdigit((unsigned char)character)){ //Chu so 0 den 9
    return (uint8_t)(character - '0'); //Gia tri 0 den 9
  } //Het truong hop chu so
  return (uint8_t)(toupper((unsigned char)character) - 'A' + 10); //Chu A den F hoac a den f
} //Het ham hex_digit_value

static protocol_frame_result_t check_frame(const char *line, size_t *payload_length, uint8_t *received_checksum, uint8_t *calculated_checksum){ //Kiem tra khung giong remove_frame cua firmware, noi dung bat dau o line + 1
  const char *separator; //Vi tri dau '*' dau tien

  *payload_length = 0; //Mac dinh khong co noi dung
  *received_checksum = 0; //Mac dinh chua doc
  *calculated_checksum = 0; //Mac dinh chua tinh
  if (line[0]!=PROTOCOL_FRAME_START){ //Khong bat dau bang '$'
    return PROTOCOL_FRAME_NONE; //Dong khong co khung
  } //Het kiem tra ky tu dau
  separator = strchr(line, PROTOCOL_FRAME_CHECKSUM_SEPARATOR); //Tim dau '*' dau tien nhu firmware
  if (separator==NULL){ //Khong co '*'
    return PROTOCOL_FRAME_MISSING_SEPARATOR; //Sai khung
  } //Het kiem tra dau '*'
  if ((isxdigit((unsigned char)separator[1])==0) || (isxdigit((unsigned char)separator[2])==0) || (separator[3]!='\0')){ //Phai co dung 2 chu so hex roi het dong, isxdigit nhan ca chu thuong
    return PROTOCOL_FRAME_BAD_CHECKSUM_FORMAT; //Sai khung
  } //Het kiem tra 2 chu so hex
  *payload_length = (size_t)(separator - line) - 1; //So ky tu giua '$' va '*'
  *received_checksum = (uint8_t)((hex_digit_value(separator[1])<<4) | hex_digit_value(separator[2])); //Ghep 2 chu so hex
  *calculated_checksum = calculate_checksum_of_length(line + 1, *payload_length); //Tinh lai tren noi dung
  if (*received_checksum!=*calculated_checksum){ //Khac nhau
    return PROTOCOL_FRAME_CHECKSUM_MISMATCH; //Dong bi hong tren duong truyen
  } //Het so sanh checksum
  return PROTOCOL_FRAME_VALID; //Khung dung
} //Het ham check_frame

protocol_frame_result_t protocol_remove_frame(const char *line, char *payload, size_t size){ //Kiem tra khung va lay noi dung
  protocol_frame_result_t frame_result; //Ket qua kiem tra khung
  size_t payload_length; //So ky tu noi dung
  uint8_t received_checksum; //Checksum trong dong
  uint8_t calculated_checksum; //Checksum tinh lai

  frame_result = check_frame(line, &payload_length, &received_checksum, &calculated_checksum); //Kiem tra khung
  if (frame_result==PROTOCOL_FRAME_NONE){ //Dong khong co khung
    snprintf(payload, size, "%s", line); //Giu nguyen dong
  } else if (frame_result==PROTOCOL_FRAME_VALID){ //Khung dung
    snprintf(payload, size, "%.*s", (int)payload_length, line + 1); //Chep phan giua '$' va '*'
  } else { //Khung sai
    snprintf(payload, size, "%s", ""); //Khong co noi dung dung duoc
  } //Het phan loai khung
  return frame_result; //Tra ket qua
} //Het ham protocol_remove_frame

const char *protocol_frame_result_text(protocol_frame_result_t frame_result){ //Mo ta ngan ket qua kiem tra khung
  switch (frame_result){ //Chon theo ket qua
    case PROTOCOL_FRAME_VALID: //Khung dung
      return "Frame valid"; //Khong loi
    case PROTOCOL_FRAME_NONE: //Khong co khung
      return "No frame"; //Dong khong co '$'
    case PROTOCOL_FRAME_MISSING_SEPARATOR: //Thieu '*'
      return "Missing '*' before checksum"; //Sai khung
    case PROTOCOL_FRAME_BAD_CHECKSUM_FORMAT: //Sau '*' sai dinh dang
      return "Checksum is not 2 hex digits at end of line"; //Sai khung
    case PROTOCOL_FRAME_CHECKSUM_MISMATCH: //Sai checksum
      return "Checksum mismatch"; //Dong bi hong
    default: //Gia tri la
      return "Unknown frame result"; //Khong xay ra
  } //Het switch ket qua
} //Het ham protocol_frame_result_text

static bool find_name(const char *text, const char *const names[], size_t count, uint32_t *index){ //Tim text trong bang ten, tra ve vi tri, giong parse_name cua firmware
  size_t position; //Vi tri dang so sanh

  for (position = 0; position<count; position++){ //Duyet bang ten
    if (strcmp(text, names[position])==0){ //Trung ten
      *index = (uint32_t)position; //Vi tri chinh la gia tri enum
      return true; //Tim thay
    } //Het so sanh ten
  } //Het vong lap bang ten
  return false; //Ten la
} //Het ham find_name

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

static bool parse_data_line(char *fields[], size_t field_count, protocol_line_t *result){ //Phan tich DATA,<sequence>,<cam bien>,<nhiet do>,<do am>, pham vi gia tri do database kiem tra
  uint32_t sequence; //So thu tu chu ky do doc duoc
  double temperature; //Nhiet do doc duoc
  double humidity; //Do am doc duoc

  if (field_count>FIELD_MAXIMUM_COUNT){ //split_fields bao qua nhieu truong
    return set_invalid_data(result, "Too many fields, expected 5"); //Sai cu phap
  } //Het kiem tra qua nhieu truong
  if (field_count!=DATA_FIELD_COUNT){ //Phai dung 5 truong
    snprintf(result->message, sizeof(result->message), "Wrong field count %u, expected 5", (unsigned int)field_count); //Ghi so truong nhan duoc
    result->type = PROTOCOL_LINE_INVALID_DATA; //Dong DATA sai
    return true; //Nguoi goi xem type
  } //Het kiem tra so truong
  if (protocol_parse_unsigned(fields[1], &sequence)==false){ //Sequence khong phai so nguyen khong dau 32 bit
    return set_invalid_data(result, "Sequence is not a number"); //Sai cu phap
  } //Het kiem tra sequence
  if (is_valid_sensor_name(fields[2])==false){ //Ten cam bien sai
    return set_invalid_data(result, "Invalid sensor name"); //Sai cu phap
  } //Het kiem tra ten
  if (parse_decimal(fields[3], &temperature)==false){ //Nhiet do khong phai so
    return set_invalid_data(result, "Temperature is not a number"); //Sai cu phap
  } //Het kiem tra nhiet do
  if (parse_decimal(fields[4], &humidity)==false){ //Do am khong phai so
    return set_invalid_data(result, "Humidity is not a number"); //Sai cu phap
  } //Het kiem tra do am
  result->measurement.sequence = sequence; //Luu so thu tu chu ky
  snprintf(result->measurement.sensor_name, sizeof(result->measurement.sensor_name), "%s", fields[2]); //Chep ten, da kiem tra do dai o tren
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

static bool parse_key_name(const char *field, const char *key, const char *const names[], size_t count, uint32_t *index){ //Doc truong dang KEY=<ten trong bang>
  size_t key_length = strlen(key); //Do dai "KEY="

  if (strncmp(field, key, key_length)!=0){ //Khong bat dau bang key
    return false; //Khong phai truong nay
  } //Het so sanh key
  return find_name(field + key_length, names, count, index); //Tim ten sau dau bang
} //Het ham parse_key_name

static bool parse_configuration_line(char *fields[], size_t field_count, protocol_line_t *result){ //Phan tich CONFIG,PERIOD=..,ADV=..,FILTER=..,SENSOR=..,DISPLAY=..
  bool period_found = false; //Da gap PERIOD
  bool advertising_found = false; //Da gap ADV
  bool filter_found = false; //Da gap FILTER
  bool sensor_found = false; //Da gap SENSOR
  bool display_found = false; //Da gap DISPLAY
  bool ble_found = false; //Da gap BLE (chi co o firmware moi)
  size_t index; //Chi so truong
  uint32_t value; //Gia tri vua doc

  if ((field_count!=CONFIGURATION_FIELD_COUNT) && (field_count!=CONFIGURATION_FIELD_COUNT_WITH_BLE)){ //6 truong (firmware cu) hoac 7 truong (co BLE)
    return false; //Sai cu phap
  } //Het kiem tra so truong
  for (index = 1; index<field_count; index++){ //Duyet 5 truong sau CONFIG, chap nhan moi thu tu
    if ((period_found==false) && (parse_key_value(fields[index], "PERIOD=", &value))){ //Truong PERIOD
      result->configuration.period_milliseconds = value; //Luu chu ky doc
      period_found = true; //Danh dau da co
    } else if ((advertising_found==false) && (parse_key_value(fields[index], "ADV=", &value))){ //Truong ADV
      result->configuration.advertising_interval_milliseconds = value; //Luu chu ky quang ba
      advertising_found = true; //Danh dau da co
    } else if ((filter_found==false) && (parse_key_value(fields[index], "FILTER=", &value))){ //Truong FILTER
      result->configuration.filter_window = value; //Luu so mau loc
      filter_found = true; //Danh dau da co
    } else if ((sensor_found==false) && (parse_key_name(fields[index], "SENSOR=", SENSOR_MODE_NAMES, PROTOCOL_SENSOR_MODE_COUNT, &value))){ //Truong SENSOR
      result->configuration.sensor_mode = (protocol_sensor_mode_t)value; //Luu che do cam bien
      sensor_found = true; //Danh dau da co
    } else if ((display_found==false) && (parse_key_name(fields[index], "DISPLAY=", DISPLAY_MODE_NAMES, PROTOCOL_DISPLAY_MODE_COUNT, &value))){ //Truong DISPLAY
      result->configuration.display_mode = (protocol_display_mode_t)value; //Luu che do man hinh
      display_found = true; //Danh dau da co
    } else if ((ble_found==false) && (parse_key_name(fields[index], "BLE=", ADVERTISING_MODE_NAMES, PROTOCOL_ADVERTISING_MODE_COUNT, &value))){ //Truong BLE cua firmware moi
      result->configuration.advertising_mode = (protocol_advertising_mode_t)value; //Luu kieu goi BLE
      result->configuration.has_advertising_mode = true; //Danh dau CONFIG co BLE
      ble_found = true; //Danh dau da co
    } else { //Truong la, ten che do la hoac bi lap
      return false; //Sai cu phap
    } //Het phan loai truong
  } //Het vong lap truong
  result->type = PROTOCOL_LINE_CONFIGURATION; //Du 5 truong vi da duyet dung 5 truong khong lap, CONFIG 6 truong thi has_advertising_mode van false do memset
  return true; //Phan tich thanh cong
} //Het ham parse_configuration_line

static bool parse_loss_tenths(const char *text, uint32_t *tenths){ //Doc LOSS dang <so nguyen>.<1 chu so>, tra ve phan nghin
  char integer_text[NUMBER_MAXIMUM_DIGITS + 1]; //Phan nguyen
  const char *dot = strchr(text, '.'); //Vi tri dau cham
  size_t integer_length; //So chu so phan nguyen
  uint32_t integer_part; //Gia tri phan nguyen

  if ((dot==NULL) || (isdigit((unsigned char)dot[1])==0) || (dot[2]!='\0')){ //Thieu dau cham hoac sau dau cham khong phai dung 1 chu so
    return false; //Sai cu phap
  } //Het kiem tra phan thap phan
  integer_length = (size_t)(dot - text); //So ky tu truoc dau cham
  if ((integer_length==0) || (integer_length>NUMBER_MAXIMUM_DIGITS)){ //Khong co phan nguyen hoac qua dai
    return false; //Sai cu phap
  } //Het kiem tra do dai phan nguyen
  memcpy(integer_text, text, integer_length); //Chep phan nguyen
  integer_text[integer_length] = '\0'; //Ket thuc chuoi
  if ((protocol_parse_unsigned(integer_text, &integer_part)==false) || (integer_part>(UINT32_MAX - 9)/10)){ //Khong phai so hoac nhan 10 bi tran
    return false; //Sai cu phap
  } //Het kiem tra phan nguyen
  *tenths = integer_part*10 + (uint32_t)(dot[1] - '0'); //Vi du "2.4" thanh 24
  return true; //Thanh cong
} //Het ham parse_loss_tenths

static bool parse_ping(char *text, uint32_t *received_count, uint32_t *sent_count){ //Doc PING dang <nhan>/<gui>, sua truc tiep text
  char *slash = strchr(text, '/'); //Vi tri dau gach cheo

  if (slash==NULL){ //Thieu dau gach cheo
    return false; //Sai cu phap
  } //Het kiem tra dau gach cheo
  *slash = '\0'; //Cat thanh 2 so
  if ((protocol_parse_unsigned(text, received_count)==false) || (protocol_parse_unsigned(slash + 1, sent_count)==false)){ //1 trong 2 khong phai so, ke ca co them dau '/'
    return false; //Sai cu phap
  } //Het kiem tra 2 so
  return *received_count<=*sent_count; //Khong the nhan nhieu tra loi hon so ping da gui
} //Het ham parse_ping

static bool parse_mesh_line(char *fields[], size_t field_count, protocol_line_t *result){ //Phan tich MESH,RECEIVED=..,LOST=..,LOSS=..,DUPLICATE=..,RELAYED=..,RESTART=..,PING=../..,RTT=..,AVERAGE_RTT=..
  char reason[PROTOCOL_MESSAGE_MAXIMUM_LENGTH]; //Ly do sai cu phap
  bool found[MESH_KEY_COUNT] = {false}; //Khoa da gap
  uint32_t values[MESH_KEY_COUNT] = {0}; //Gia tri theo khoa, PING luu so nhan, LOSS luu phan nghin
  uint32_t ping_sent_count = 0; //So ping da gui
  uint32_t key; //Khoa cua truong dang doc
  char *equal_sign; //Vi tri dau bang
  bool valid; //Gia tri dung cu phap
  size_t index; //Chi so truong

  if (field_count>FIELD_MAXIMUM_COUNT){ //split_fields bao qua nhieu truong
    return set_invalid_data(result, "Too many fields, expected 9"); //Sai cu phap
  } //Het kiem tra qua nhieu truong
  if (field_count!=MESH_FIELD_COUNT){ //Phai dung 9 truong sau MESH
    snprintf(reason, sizeof(reason), "Wrong field count %u, expected 9", (unsigned int)(field_count - 1)); //Ghi so truong nhan duoc, khong tinh MESH
    return set_invalid_data(result, reason); //Sai cu phap
  } //Het kiem tra so truong
  for (index = 1; index<field_count; index++){ //Duyet 9 truong, chap nhan moi thu tu
    equal_sign = strchr(fields[index], '='); //Tach khoa va gia tri
    if (equal_sign==NULL){ //Khong co dau bang
      snprintf(reason, sizeof(reason), "Field without '=': %.40s", fields[index]); //Ghi truong sai
      return set_invalid_data(result, reason); //Sai cu phap
    } //Het kiem tra dau bang
    *equal_sign = '\0'; //Cat ten khoa
    if (find_name(fields[index], MESH_KEY_NAMES, MESH_KEY_COUNT, &key)==false){ //Khoa la
      snprintf(reason, sizeof(reason), "Unknown key %.*s", MESH_KEY_MAXIMUM_LENGTH, fields[index]); //Ghi ten khoa
      return set_invalid_data(result, reason); //Sai cu phap
    } //Het kiem tra ten khoa
    if (found[key]){ //Khoa xuat hien lan 2
      snprintf(reason, sizeof(reason), "Duplicate key %s", MESH_KEY_NAMES[key]); //Ghi ten khoa
      return set_invalid_data(result, reason); //Sai cu phap
    } //Het kiem tra lap khoa
    found[key] = true; //Danh dau da gap
    if (key==MESH_KEY_LOSS){ //Ty le mat goi
      valid = parse_loss_tenths(equal_sign + 1, &values[key]); //Dang <so>.<1 chu so>
    } else if (key==MESH_KEY_PING){ //So ping
      valid = parse_ping(equal_sign + 1, &values[key], &ping_sent_count); //Dang <nhan>/<gui>
    } else { //Cac khoa con lai la so nguyen khong dau
      valid = protocol_parse_unsigned(equal_sign + 1, &values[key]); //Doc so
    } //Het chon cach doc gia tri
    if (valid==false){ //Gia tri sai
      snprintf(reason, sizeof(reason), "Invalid %s value", MESH_KEY_NAMES[key]); //Vi du "Invalid LOSS value"
      return set_invalid_data(result, reason); //Sai cu phap
    } //Het kiem tra gia tri
  } //Het vong lap truong, du 9 truong khong lap va khong la nen moi khoa co dung 1 lan
  result->mesh_statistics.received_count = values[MESH_KEY_RECEIVED]; //So goi nhan
  result->mesh_statistics.lost_count = values[MESH_KEY_LOST]; //So goi mat
  result->mesh_statistics.loss_tenths = values[MESH_KEY_LOSS]; //Ty le mat, phan nghin
  result->mesh_statistics.duplicate_count = values[MESH_KEY_DUPLICATE]; //So goi trung
  result->mesh_statistics.relayed_count = values[MESH_KEY_RELAYED]; //So goi chuyen tiep
  result->mesh_statistics.restart_count = values[MESH_KEY_RESTART]; //So lan sensor_node khoi dong lai
  result->mesh_statistics.ping_received_count = values[MESH_KEY_PING]; //So ping duoc tra loi
  result->mesh_statistics.ping_sent_count = ping_sent_count; //So ping da gui
  result->mesh_statistics.round_trip_milliseconds = values[MESH_KEY_ROUND_TRIP]; //RTT gan nhat
  result->mesh_statistics.average_round_trip_milliseconds = values[MESH_KEY_AVERAGE_ROUND_TRIP]; //RTT trung binh
  result->type = PROTOCOL_LINE_MESH_STATISTICS; //Danh dau dong MESH
  return true; //Phan tich thanh cong
} //Het ham parse_mesh_line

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
  char *payload; //Noi dung giua '$' va '*', nam trong copy
  protocol_frame_result_t frame_result; //Ket qua kiem tra khung
  size_t payload_length; //So ky tu noi dung
  uint8_t received_checksum; //Checksum trong dong
  uint8_t calculated_checksum; //Checksum tinh lai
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
  frame_result = check_frame(copy, &payload_length, &received_checksum, &calculated_checksum); //Kiem tra khung $<noi dung>*<XX>
  if (frame_result==PROTOCOL_FRAME_NONE){ //Dong khong co khung, vi du "Sensor node started"
    return false; //Chi hien trong log tho, khong phan tich
  } //Het kiem tra khong co khung
  if (frame_result==PROTOCOL_FRAME_CHECKSUM_MISMATCH){ //Sai checksum
    snprintf(result->message, sizeof(result->message), "Checksum %02X, calculated %02X", (unsigned int)received_checksum, (unsigned int)calculated_checksum); //Ghi ca 2 gia tri de de do loi
    result->type = PROTOCOL_LINE_CHECKSUM_ERROR; //Dong hong, nguoi goi dem va luu
    return true; //Bao da nhan ra dong
  } //Het kiem tra sai checksum
  if (frame_result!=PROTOCOL_FRAME_VALID){ //Thieu '*' hoac sau '*' khong phai 2 chu so hex
    snprintf(result->message, sizeof(result->message), "%s", protocol_frame_result_text(frame_result)); //Ly do sai khung
    result->type = PROTOCOL_LINE_CHECKSUM_ERROR; //Khong kiem duoc checksum, coi nhu sai checksum giong firmware
    return true; //Bao da nhan ra dong
  } //Het kiem tra sai khung
  payload = copy + 1; //Bo dau '$'
  payload[payload_length] = '\0'; //Cat tai dau '*'
  if (parse_message_line(payload, "OK,", PROTOCOL_LINE_OK, result)){ //Dong OK
    return true; //Xong
  } //Het kiem tra OK
  if (parse_message_line(payload, "ERROR,", PROTOCOL_LINE_ERROR, result)){ //Dong ERROR
    return true; //Xong
  } //Het kiem tra ERROR
  if (parse_message_line(payload, "STATUS,", PROTOCOL_LINE_STATUS, result)){ //Dong STATUS
    return true; //Xong
  } //Het kiem tra STATUS
  field_count = split_fields(payload, fields, FIELD_MAXIMUM_COUNT); //Tach truong theo dau phay, fields[0] luon co nghia
  if (strcmp(fields[0], "DATA")==0){ //Dong du lieu do, ke ca khi qua nhieu truong
    return parse_data_line(fields, field_count, result); //Phan tich DATA
  } //Het kiem tra DATA
  if (strcmp(fields[0], "MESH")==0){ //Dong thong ke mesh, ke ca khi qua nhieu truong
    return parse_mesh_line(fields, field_count, result); //Phan tich MESH
  } //Het kiem tra MESH
  if (field_count>FIELD_MAXIMUM_COUNT){ //Qua nhieu truong
    return false; //Dong khac
  } //Het kiem tra so truong
  if (strcmp(fields[0], "CONFIG")==0){ //Dong cau hinh
    return parse_configuration_line(fields, field_count, result); //Phan tich CONFIG
  } //Het kiem tra CONFIG
  return false; //Dong co khung nhung loai la, chi hien trong log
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

const char *protocol_sensor_mode_name(protocol_sensor_mode_t mode){ //Ten che do cam bien
  if ((unsigned int)mode>=PROTOCOL_SENSOR_MODE_COUNT){ //Gia tri ngoai bang
    return "UNKNOWN"; //Khong dung toi
  } //Het kiem tra pham vi
  return SENSOR_MODE_NAMES[mode]; //Tra ten trong bang
} //Het ham protocol_sensor_mode_name

const char *protocol_display_mode_name(protocol_display_mode_t mode){ //Ten che do man hinh
  if ((unsigned int)mode>=PROTOCOL_DISPLAY_MODE_COUNT){ //Gia tri ngoai bang
    return "UNKNOWN"; //Khong dung toi
  } //Het kiem tra pham vi
  return DISPLAY_MODE_NAMES[mode]; //Tra ten trong bang
} //Het ham protocol_display_mode_name

bool protocol_parse_sensor_mode(const char *text, protocol_sensor_mode_t *mode){ //Doi ten sang che do cam bien
  uint32_t index; //Vi tri trong bang ten

  if (find_name(text, SENSOR_MODE_NAMES, PROTOCOL_SENSOR_MODE_COUNT, &index)==false){ //Ten la
    return false; //Sai
  } //Het kiem tra ten
  *mode = (protocol_sensor_mode_t)index; //Vi tri chinh la gia tri enum
  return true; //Thanh cong
} //Het ham protocol_parse_sensor_mode

bool protocol_parse_display_mode(const char *text, protocol_display_mode_t *mode){ //Doi ten sang che do man hinh
  uint32_t index; //Vi tri trong bang ten

  if (find_name(text, DISPLAY_MODE_NAMES, PROTOCOL_DISPLAY_MODE_COUNT, &index)==false){ //Ten la
    return false; //Sai
  } //Het kiem tra ten
  *mode = (protocol_display_mode_t)index; //Vi tri chinh la gia tri enum
  return true; //Thanh cong
} //Het ham protocol_parse_display_mode

bool protocol_build_sensor_command(protocol_sensor_mode_t mode, char *buffer, size_t size){ //Tao lenh SET SENSOR
  int written; //So ky tu snprintf ghi

  if ((unsigned int)mode>=PROTOCOL_SENSOR_MODE_COUNT){ //Che do sai
    return false; //Khong tao lenh
  } //Het kiem tra che do
  written = snprintf(buffer, size, "SET SENSOR %s", SENSOR_MODE_NAMES[mode]); //Vi du "SET SENSOR DHT22"
  return (written>0) && ((size_t)written<size); //Phai vua bo dem
} //Het ham protocol_build_sensor_command

bool protocol_build_display_command(protocol_display_mode_t mode, char *buffer, size_t size){ //Tao lenh SET DISPLAY
  int written; //So ky tu snprintf ghi

  if ((unsigned int)mode>=PROTOCOL_DISPLAY_MODE_COUNT){ //Che do sai
    return false; //Khong tao lenh
  } //Het kiem tra che do
  written = snprintf(buffer, size, "SET DISPLAY %s", DISPLAY_MODE_NAMES[mode]); //Vi du "SET DISPLAY TEMPERATURE"
  return (written>0) && ((size_t)written<size); //Phai vua bo dem
} //Het ham protocol_build_display_command

const char *protocol_advertising_mode_name(protocol_advertising_mode_t mode){ //Ten kieu goi BLE
  if ((unsigned int)mode>=PROTOCOL_ADVERTISING_MODE_COUNT){ //Gia tri ngoai bang
    return "UNKNOWN"; //Khong dung toi
  } //Het kiem tra pham vi
  return ADVERTISING_MODE_NAMES[mode]; //Tra ten trong bang
} //Het ham protocol_advertising_mode_name

bool protocol_parse_advertising_mode(const char *text, protocol_advertising_mode_t *mode){ //Doi ten sang kieu goi BLE
  uint32_t index; //Vi tri trong bang ten

  if (find_name(text, ADVERTISING_MODE_NAMES, PROTOCOL_ADVERTISING_MODE_COUNT, &index)==false){ //Ten la
    return false; //Sai
  } //Het kiem tra ten
  *mode = (protocol_advertising_mode_t)index; //Vi tri chinh la gia tri enum
  return true; //Thanh cong
} //Het ham protocol_parse_advertising_mode

bool protocol_build_advertising_command(protocol_advertising_mode_t mode, char *buffer, size_t size){ //Tao lenh SET BLE
  int written; //So ky tu snprintf ghi

  if ((unsigned int)mode>=PROTOCOL_ADVERTISING_MODE_COUNT){ //Che do sai
    return false; //Khong tao lenh
  } //Het kiem tra che do
  written = snprintf(buffer, size, "SET BLE %s", ADVERTISING_MODE_NAMES[mode]); //Vi du "SET BLE SECURE"
  return (written>0) && ((size_t)written<size); //Phai vua bo dem
} //Het ham protocol_build_advertising_command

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
  char received[FIRMWARE_LINE_BUFFER_SIZE]; //Dong nhan duoc, cat o 47 ky tu nhu bo dem firmware
  char payload[FIRMWARE_LINE_BUFFER_SIZE]; //Noi dung sau khi bo khung
  char upper[FIRMWARE_LINE_BUFFER_SIZE]; //Noi dung da doi chu hoa
  size_t length = 0; //So ky tu da chep

  command->type = PROTOCOL_COMMAND_UNKNOWN; //Mac dinh la lenh sai
  command->value = 0; //Chua co gia tri
  snprintf(received, sizeof(received), "%s", line); //Firmware bo ky tu vuot bo dem
  if ((protocol_remove_frame(received, payload, sizeof(payload))!=PROTOCOL_FRAME_VALID) && (received[0]==PROTOCOL_FRAME_START)){ //Co khung nhung sai checksum hoac sai khung
    command->type = PROTOCOL_COMMAND_CHECKSUM_ERROR; //Board tra ERROR,CHECKSUM
    return false; //Khong phai lenh dung duoc
  } //Het kiem tra khung
  while (payload[length]!='\0'){ //Doi chu hoa sau khi da kiem checksum, giong firmware
    upper[length] = (char)toupper((unsigned char)payload[length]); //Doi chu hoa de "set adv 500" van dung
    length++; //Sang ky tu sau
  } //Het vong lap chep
  upper[length] = '\0'; //Ket thuc chuoi
  if ((strncmp(upper, "SET PERIOD ", 11)==0) && (parse_command_number(upper + 11, &command->value))){ //11 = do dai "SET PERIOD "
    command->type = PROTOCOL_COMMAND_SET_PERIOD; //Lenh doi chu ky doc
  } else if ((strncmp(upper, "SET ADV ", 8)==0) && (parse_command_number(upper + 8, &command->value))){ //8 = do dai "SET ADV "
    command->type = PROTOCOL_COMMAND_SET_ADVERTISING; //Lenh doi chu ky quang ba
  } else if ((strncmp(upper, "SET FILTER ", 11)==0) && (parse_command_number(upper + 11, &command->value))){ //11 = do dai "SET FILTER "
    command->type = PROTOCOL_COMMAND_SET_FILTER; //Lenh doi so mau loc
  } else if ((strncmp(upper, "SET SENSOR ", 11)==0) && (find_name(upper + 11, SENSOR_MODE_NAMES, PROTOCOL_SENSOR_MODE_COUNT, &command->value))){ //11 = do dai "SET SENSOR "
    command->type = PROTOCOL_COMMAND_SET_SENSOR; //Lenh chon cam bien
  } else if ((strncmp(upper, "SET DISPLAY ", 12)==0) && (find_name(upper + 12, DISPLAY_MODE_NAMES, PROTOCOL_DISPLAY_MODE_COUNT, &command->value))){ //12 = do dai "SET DISPLAY "
    command->type = PROTOCOL_COMMAND_SET_DISPLAY; //Lenh chon noi dung LCD
  } else if (strcmp(upper, PROTOCOL_GET_CONFIGURATION_TEXT)==0){ //Lenh hoi cau hinh
    command->type = PROTOCOL_COMMAND_GET_CONFIGURATION; //Lenh GET CONFIG
  } else if (strcmp(upper, PROTOCOL_RESET_CONFIGURATION_TEXT)==0){ //Lenh tra cau hinh ve mac dinh
    command->type = PROTOCOL_COMMAND_RESET_CONFIGURATION; //Lenh RESET CONFIG
  } else if ((strncmp(upper, "SET BLE ", 8)==0) && (find_name(upper + 8, ADVERTISING_MODE_NAMES, PROTOCOL_ADVERTISING_MODE_COUNT, &command->value))){ //8 = do dai "SET BLE "
    command->type = PROTOCOL_COMMAND_SET_BLE; //Lenh chon kieu goi BLE
  } else if (strcmp(upper, PROTOCOL_TEST_FORGED_TEXT)==0){ //Lenh thu goi gia mao
    command->type = PROTOCOL_COMMAND_TEST_FORGED; //Lenh TEST FORGED
  } else if (strcmp(upper, PROTOCOL_TEST_REPLAY_TEXT)==0){ //Lenh thu phat lai goi cu
    command->type = PROTOCOL_COMMAND_TEST_REPLAY; //Lenh TEST REPLAY
  } //Het phan loai lenh
  return command->type!=PROTOCOL_COMMAND_UNKNOWN; //true neu nhan ra lenh
} //Het ham protocol_parse_command
