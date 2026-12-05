#include <math.h> //Ham fabs
#include <stdio.h> //Ham printf, snprintf
#include <string.h> //Ham strcmp, strlen, memset
#include "protocol.h" //Module can kiem thu

#define TEST_MAXIMUM_LINES 8 //So dong toi da thu duoc tu bo ghep dong trong 1 phep thu
#define LONG_LINE_LENGTH 300 //Dai hon PROTOCOL_LINE_MAXIMUM_LENGTH de thu chong tran

static int test_count = 0; //Tong so phep kiem tra da chay
static int failure_count = 0; //So phep kiem tra that bai

static void check(bool condition, const char *description){ //Ghi nhan ket qua 1 phep kiem tra
  test_count++; //Dem phep kiem tra
  if (condition){ //Dung nhu mong doi
    printf("PASS: %s\n", description); //In ket qua dat
  } else { //Sai
    failure_count++; //Dem loi
    printf("FAIL: %s\n", description); //In ket qua sai
  } //Het kiem tra ket qua
} //Het ham check

static bool nearly_equal(double first, double second){ //So sanh 2 so thuc co sai so nho
  return fabs(first - second)<0.0001; //Sai so cho phep do lam tron he 2
} //Het ham nearly_equal

static bool data_line_is(const char *text, const char *sensor_name, double temperature, double humidity){ //Kiem tra 1 dong DATA phan tich dung gia tri mong doi
  protocol_line_t line; //Ket qua phan tich

  if (protocol_parse_line(text, &line)==false){ //Khong nhan ra dong
    return false; //Sai
  } //Het kiem tra phan tich
  return (line.type==PROTOCOL_LINE_DATA) && (strcmp(line.measurement.sensor_name, sensor_name)==0) && (nearly_equal(line.measurement.temperature, temperature)) && (nearly_equal(line.measurement.humidity, humidity)); //Dung loai va dung tung truong
} //Het ham data_line_is

static bool line_is_other(const char *text){ //Kiem tra dong bi coi la dong khac
  protocol_line_t line; //Ket qua phan tich
  bool recognized = protocol_parse_line(text, &line); //Phan tich

  return (recognized==false) && (line.type==PROTOCOL_LINE_OTHER); //Phai tra false va loai OTHER
} //Het ham line_is_other

static bool line_is_invalid_data(const char *text){ //Kiem tra dong DATA sai cu phap duoc nhan ra kem ly do
  protocol_line_t line; //Ket qua phan tich
  bool recognized = protocol_parse_line(text, &line); //Phan tich

  return (recognized) && (line.type==PROTOCOL_LINE_INVALID_DATA) && (line.message[0]!='\0'); //Phai co ly do de luu vao rejected_measurements
} //Het ham line_is_invalid_data

static void test_data_lines(void){ //Thu cac dong DATA
  check(data_line_is("DATA,DHT22,25.3,60.5", "DHT22", 25.3, 60.5), "DATA positive temperature"); //Nhiet do duong
  check(data_line_is("DATA,DHT22,-5.3,60.5", "DHT22", -5.3, 60.5), "DATA negative temperature"); //Nhiet do am
  check(data_line_is("DATA,AHT20,24.8,55.1", "AHT20", 24.8, 55.1), "DATA AHT20"); //Cam bien thu 2 cua firmware moi
  check(data_line_is("DATA,AHT20,0.0,100.0", "AHT20", 0.0, 100.0), "DATA AHT20 humidity 100"); //Bien tren do am
  check(data_line_is("DATA,SHT31,21.0,48.5", "SHT31", 21.0, 48.5), "DATA unknown sensor name"); //Ten la van nhan, khong viet cung ten cam bien
  check(data_line_is("DATA,DHT22,-40.0,0.0", "DHT22", -40.0, 0.0), "DATA minimum DHT22 range"); //Bien duoi DHT22
  check(data_line_is("DATA,DHT22,25.3,60.5  ", "DHT22", 25.3, 60.5), "DATA with trailing spaces"); //Dau cach thua cuoi dong
  check(data_line_is("DATA,AHT20,25.1,150.0", "AHT20", 25.1, 150.0), "DATA humidity 150 parsed, range checked by database"); //Pham vi do database kiem tra
  check(data_line_is("DATA,DHT22,-200.0,50.0", "DHT22", -200.0, 50.0), "DATA temperature -200 parsed, range checked by database"); //Pham vi do database kiem tra
  check(line_is_invalid_data("DATA,DHT22,25.3"), "DATA missing humidity"); //Thieu truong
  check(line_is_invalid_data("DATA,DHT22,25.3,60.5,1"), "DATA extra field"); //Thua truong
  check(line_is_invalid_data("DATA,1,2,3,4,5,6,7,8,9"), "DATA too many fields"); //Qua so truong split_fields giu duoc
  check(line_is_invalid_data("DATA"), "DATA without fields"); //Chi co chu DATA
  check(line_is_invalid_data("DATA,,25.3,60.5"), "DATA empty sensor name"); //Ten rong
  check(line_is_invalid_data("DATA,DHT 22,25.3,60.5"), "DATA sensor name with space"); //Ten co dau cach
  check(line_is_invalid_data("DATA,DHT22,abc,60.5"), "DATA temperature not a number"); //Nhiet do khong phai so
  check(line_is_invalid_data("DATA,DHT22,25.3,"), "DATA empty humidity"); //Do am rong
  check(line_is_invalid_data("DATA,DHT22,nan,60.5"), "DATA temperature nan"); //Chuoi nan strtod chap nhan nhung minh khong
  check(line_is_invalid_data("DATA,DHT22,1e2,60.5"), "DATA temperature exponent"); //Dang so mu khong dung
  check(line_is_other("data,DHT22,25.3,60.5"), "DATA lowercase prefix"); //Firmware luon gui chu hoa
} //Het ham test_data_lines

static void test_configuration_lines(void){ //Thu cac dong CONFIG
  protocol_line_t line; //Ket qua phan tich
  bool recognized; //Ket qua tra ve

  recognized = protocol_parse_line("CONFIG,PERIOD=2000,ADV=1000,FILTER=3", &line); //Dong CONFIG chuan
  check((recognized) && (line.type==PROTOCOL_LINE_CONFIGURATION) && (line.configuration.period_milliseconds==2000) && (line.configuration.advertising_interval_milliseconds==1000) && (line.configuration.filter_window==3), "CONFIG standard"); //Dung ca 3 gia tri
  recognized = protocol_parse_line("CONFIG,FILTER=10,PERIOD=60000,ADV=10240", &line); //Thu tu khac
  check((recognized) && (line.configuration.period_milliseconds==60000) && (line.configuration.advertising_interval_milliseconds==10240) && (line.configuration.filter_window==10), "CONFIG different field order"); //Khong phu thuoc thu tu
  check(line_is_other("CONFIG,PERIOD=2000,ADV=1000"), "CONFIG missing field"); //Thieu FILTER
  check(line_is_other("CONFIG,PERIOD=2000,PERIOD=1000,FILTER=3"), "CONFIG duplicated field"); //Lap PERIOD, thieu ADV
  check(line_is_other("CONFIG,PERIOD=20x0,ADV=1000,FILTER=3"), "CONFIG bad number"); //So sai
  check(line_is_other("CONFIG,PERIOD=,ADV=1000,FILTER=3"), "CONFIG empty number"); //So rong
  check(line_is_other("CONFIG,SPEED=1,ADV=1000,FILTER=3"), "CONFIG unknown key"); //Key la
} //Het ham test_configuration_lines

static bool message_line_is(const char *text, protocol_line_type_t type, const char *message){ //Kiem tra dong OK, ERROR, STATUS dung loai va noi dung
  protocol_line_t line; //Ket qua phan tich

  if (protocol_parse_line(text, &line)==false){ //Khong nhan ra dong
    return false; //Sai
  } //Het kiem tra phan tich
  return (line.type==type) && (strcmp(line.message, message)==0); //Dung loai va noi dung
} //Het ham message_line_is

static void test_message_lines(void){ //Thu cac dong OK, ERROR va STATUS
  check(message_line_is("OK,PERIOD", PROTOCOL_LINE_OK, "PERIOD"), "OK,PERIOD"); //Lenh SET PERIOD thanh cong
  check(message_line_is("OK,ADV", PROTOCOL_LINE_OK, "ADV"), "OK,ADV"); //Lenh SET ADV thanh cong
  check(message_line_is("ERROR,PERIOD OUT OF RANGE", PROTOCOL_LINE_ERROR, "PERIOD OUT OF RANGE"), "ERROR,PERIOD OUT OF RANGE"); //Loi pham vi
  check(message_line_is("ERROR,DHT22 READ FAILED", PROTOCOL_LINE_ERROR, "DHT22 READ FAILED"), "ERROR,DHT22 READ FAILED"); //Loi doc cam bien
  check(message_line_is("ERROR,AHT20 NOT FOUND", PROTOCOL_LINE_ERROR, "AHT20 NOT FOUND"), "ERROR,AHT20 NOT FOUND"); //Chua cam AHT20
  check(message_line_is("ERROR,AHT20 CRC ERROR", PROTOCOL_LINE_ERROR, "AHT20 CRC ERROR"), "ERROR,AHT20 CRC ERROR"); //Sai CRC
  check(message_line_is("STATUS,AHT20 CONNECTED", PROTOCOL_LINE_STATUS, "AHT20 CONNECTED"), "STATUS,AHT20 CONNECTED"); //Loai dong moi
  check(message_line_is("STATUS,BOARD READY", PROTOCOL_LINE_STATUS, "BOARD READY"), "STATUS with other content"); //Noi dung STATUS bat ky
  check(line_is_other("OK,"), "OK without message"); //Khong co noi dung
  check(line_is_other("ERROR"), "ERROR without comma"); //Thieu dau phay
  check(line_is_other("STATUS,"), "STATUS without message"); //Khong co noi dung
  check(line_is_other("STATUS"), "STATUS without comma"); //Thieu dau phay
} //Het ham test_message_lines

static bool sensor_event_is(const char *text, const char *sensor_name, protocol_sensor_event_t event){ //Kiem tra tach su kien cam bien, sensor_name NULL nghia la phai khong phai su kien
  protocol_line_t line; //Ket qua phan tich
  char name[PROTOCOL_SENSOR_NAME_MAXIMUM_LENGTH]; //Ten cam bien tach duoc
  protocol_sensor_event_t parsed_event = PROTOCOL_SENSOR_EVENT_CONNECTED; //Su kien tach duoc
  bool found; //Co phai su kien cam bien

  if (protocol_parse_line(text, &line)==false){ //Khong nhan ra dong
    return false; //Sai
  } //Het kiem tra phan tich
  found = protocol_parse_sensor_event(&line, name, sizeof(name), &parsed_event); //Tach su kien
  if (sensor_name==NULL){ //Mong doi khong phai su kien cam bien
    return found==false; //Phai tra false
  } //Het truong hop khong phai su kien
  return (found) && (strcmp(name, sensor_name)==0) && (parsed_event==event); //Dung ten va dung su kien
} //Het ham sensor_event_is

static void test_sensor_events(void){ //Thu tach su kien cam bien tu STATUS va ERROR
  check(sensor_event_is("STATUS,AHT20 CONNECTED", "AHT20", PROTOCOL_SENSOR_EVENT_CONNECTED), "Event AHT20 connected"); //Cam AHT20
  check(sensor_event_is("ERROR,AHT20 NOT FOUND", "AHT20", PROTOCOL_SENSOR_EVENT_NOT_FOUND), "Event AHT20 not found"); //Rut AHT20
  check(sensor_event_is("ERROR,AHT20 CRC ERROR", "AHT20", PROTOCOL_SENSOR_EVENT_CRC_ERROR), "Event AHT20 CRC error"); //Sai CRC
  check(sensor_event_is("ERROR,AHT20 BUSY", "AHT20", PROTOCOL_SENSOR_EVENT_BUSY), "Event AHT20 busy"); //Chua do xong
  check(sensor_event_is("ERROR,DHT22 READ FAILED", "DHT22", PROTOCOL_SENSOR_EVENT_READ_FAILED), "Event DHT22 read failed"); //DHT22 loi
  check(sensor_event_is("ERROR,SHT31 NOT FOUND", "SHT31", PROTOCOL_SENSOR_EVENT_NOT_FOUND), "Event unknown sensor name"); //Ten la van nhan
  check(sensor_event_is("ERROR,PERIOD OUT OF RANGE", NULL, PROTOCOL_SENSOR_EVENT_CONNECTED), "Command error is not a sensor event"); //Loi lenh
  check(sensor_event_is("ERROR,ADV FAILED", NULL, PROTOCOL_SENSOR_EVENT_CONNECTED), "ADV FAILED is not a sensor event"); //Loi lenh, giong duoi FAILED
  check(sensor_event_is("ERROR,UNKNOWN COMMAND", NULL, PROTOCOL_SENSOR_EVENT_CONNECTED), "UNKNOWN COMMAND is not a sensor event"); //Loi lenh
  check(sensor_event_is("STATUS,AHT20 NOT FOUND", NULL, PROTOCOL_SENSOR_EVENT_CONNECTED), "NOT FOUND in STATUS is not an event"); //Sai loai dong
  check(sensor_event_is("OK,PERIOD", NULL, PROTOCOL_SENSOR_EVENT_CONNECTED), "OK line is not an event"); //Dong OK
} //Het ham test_sensor_events

static void test_garbage_lines(void){ //Thu dong rac va dong qua dai
  char long_line[LONG_LINE_LENGTH + 1]; //Dong dai hon gioi han

  check(line_is_other("Sensor node started"), "Startup log line"); //Log khoi dong cua firmware
  check(line_is_other(""), "Empty line"); //Dong rong
  check(line_is_other(",,,,,,,,,,,,,,,"), "Only commas"); //Qua nhieu truong rong
  check(line_is_other("\x7F\x01garbage"), "Control characters"); //Byte rac
  memset(long_line, 'A', LONG_LINE_LENGTH); //Tao dong 300 ky tu
  long_line[LONG_LINE_LENGTH] = '\0'; //Ket thuc chuoi
  check(line_is_other(long_line), "Line longer than limit"); //Dong qua dai bi bo
} //Het ham test_garbage_lines

static size_t feed_assembler(protocol_line_assembler_t *assembler, const char *input, size_t input_length, char lines[][PROTOCOL_LINE_MAXIMUM_LENGTH + 1]){ //Dua tung byte vao bo ghep, tra ve so dong thu duoc
  size_t index; //Chi so byte
  size_t line_count = 0; //So dong thu duoc

  for (index = 0; index<input_length; index++){ //Duyet tung byte
    if (protocol_line_assembler_add_character(assembler, input[index])){ //Du 1 dong
      if (line_count<TEST_MAXIMUM_LINES){ //Con cho luu
        snprintf(lines[line_count], PROTOCOL_LINE_MAXIMUM_LENGTH + 1, "%s", assembler->buffer); //Chep dong
      } //Het kiem tra cho luu
      line_count++; //Dem dong
    } //Het kiem tra du dong
  } //Het vong lap byte
  return line_count; //Tra so dong
} //Het ham feed_assembler

static void test_line_assembler(void){ //Thu bo ghep byte thanh dong
  protocol_line_assembler_t assembler; //Bo ghep dong
  char lines[TEST_MAXIMUM_LINES][PROTOCOL_LINE_MAXIMUM_LENGTH + 1]; //Cac dong thu duoc
  char long_input[LONG_LINE_LENGTH + 32]; //Dong qua dai roi den 1 dong binh thuong
  const char *mixed_input = "DATA,DHT22,25.3,60.5\r\nCONFIG,PERIOD=2000,ADV=1000,FILTER=3\n\r\n\rOK,ADV\r"; //Ket thuc dong kieu \r\n, \n, \r va dong rong
  size_t line_count; //So dong thu duoc

  protocol_line_assembler_reset(&assembler); //Bat dau tu trang thai sach
  line_count = feed_assembler(&assembler, mixed_input, strlen(mixed_input), lines); //Ghep dong
  check((line_count==3) && (strcmp(lines[0], "DATA,DHT22,25.3,60.5")==0) && (strcmp(lines[1], "CONFIG,PERIOD=2000,ADV=1000,FILTER=3")==0) && (strcmp(lines[2], "OK,ADV")==0), "Assembler accepts CR, LF, CRLF and skips empty lines"); //Dung 3 dong, bo dong rong
  memset(long_input, 'B', LONG_LINE_LENGTH); //300 ky tu khong co ket thuc dong
  snprintf(long_input + LONG_LINE_LENGTH, sizeof(long_input) - LONG_LINE_LENGTH, "\r\nOK,FILTER\r\n"); //Sau do la 1 dong binh thuong
  line_count = feed_assembler(&assembler, long_input, strlen(long_input), lines); //Ghep dong
  check((line_count==1) && (strcmp(lines[0], "OK,FILTER")==0), "Assembler drops too long line and keeps next line"); //Dong qua dai bi bo, dong sau van dung
  line_count = feed_assembler(&assembler, "A\x01" "B\n", 4, lines); //Dong co ky tu dieu khien
  check((line_count==1) && (strcmp(lines[0], "A?B")==0), "Assembler replaces control characters"); //Ky tu la thanh '?'
} //Het ham test_line_assembler

static bool set_command_is(protocol_parameter_t parameter, uint32_t value, const char *expected){ //Kiem tra lenh SET tao ra, expected NULL nghia la phai bi tu choi
  char command[PROTOCOL_COMMAND_MAXIMUM_LENGTH]; //Lenh tao ra
  bool built = protocol_build_set_command(parameter, value, command, sizeof(command)); //Tao lenh

  if (expected==NULL){ //Mong doi bi tu choi vi ngoai pham vi
    return built==false; //Phai tra false
  } //Het truong hop tu choi
  return (built) && (strcmp(command, expected)==0); //Phai tao dung chuoi
} //Het ham set_command_is

static void test_commands(void){ //Thu tao lenh va kiem tra pham vi
  check(set_command_is(PROTOCOL_PARAMETER_PERIOD, 5000, "SET PERIOD 5000"), "SET PERIOD 5000"); //Lenh hop le
  check(set_command_is(PROTOCOL_PARAMETER_PERIOD, 2000, "SET PERIOD 2000"), "SET PERIOD minimum"); //Bien duoi
  check(set_command_is(PROTOCOL_PARAMETER_PERIOD, 60000, "SET PERIOD 60000"), "SET PERIOD maximum"); //Bien tren
  check(set_command_is(PROTOCOL_PARAMETER_PERIOD, 1999, NULL), "SET PERIOD below range"); //Ngoai pham vi
  check(set_command_is(PROTOCOL_PARAMETER_PERIOD, 60001, NULL), "SET PERIOD above range"); //Ngoai pham vi
  check(set_command_is(PROTOCOL_PARAMETER_ADVERTISING, 20, "SET ADV 20"), "SET ADV minimum"); //Bien duoi
  check(set_command_is(PROTOCOL_PARAMETER_ADVERTISING, 10240, "SET ADV 10240"), "SET ADV maximum"); //Bien tren
  check(set_command_is(PROTOCOL_PARAMETER_ADVERTISING, 19, NULL), "SET ADV below range"); //Ngoai pham vi
  check(set_command_is(PROTOCOL_PARAMETER_ADVERTISING, 10241, NULL), "SET ADV above range"); //Ngoai pham vi
  check(set_command_is(PROTOCOL_PARAMETER_FILTER, 1, "SET FILTER 1"), "SET FILTER minimum"); //Bien duoi
  check(set_command_is(PROTOCOL_PARAMETER_FILTER, 10, "SET FILTER 10"), "SET FILTER maximum"); //Bien tren
  check(set_command_is(PROTOCOL_PARAMETER_FILTER, 0, NULL), "SET FILTER zero"); //Ngoai pham vi
  check(set_command_is(PROTOCOL_PARAMETER_FILTER, 11, NULL), "SET FILTER above range"); //Ngoai pham vi
} //Het ham test_commands

static void test_unsigned_parser(void){ //Thu ham doi chuoi sang so
  uint32_t value = 0; //Ket qua

  check(protocol_parse_unsigned("123", &value) && (value==123), "Parse 123"); //So binh thuong
  check(protocol_parse_unsigned("4294967295", &value) && (value==4294967295u), "Parse UINT32_MAX"); //So lon nhat
  check(protocol_parse_unsigned("4294967296", &value)==false, "Parse overflow"); //Tran
  check(protocol_parse_unsigned("", &value)==false, "Parse empty"); //Chuoi rong
  check(protocol_parse_unsigned("12a", &value)==false, "Parse trailing letter"); //Ky tu thua
  check(protocol_parse_unsigned("-5", &value)==false, "Parse negative"); //So am
} //Het ham test_unsigned_parser

static void test_command_parser(void){ //Thu phan tich lenh dung cho mo phong
  protocol_command_t command; //Lenh da phan tich

  check((protocol_parse_command("set adv 500", &command)) && (command.type==PROTOCOL_COMMAND_SET_ADVERTISING) && (command.value==500), "Command lowercase set adv"); //Khong phan biet hoa thuong
  check((protocol_parse_command("SET PERIOD 5000", &command)) && (command.type==PROTOCOL_COMMAND_SET_PERIOD) && (command.value==5000), "Command SET PERIOD"); //Lenh chuan
  check((protocol_parse_command("SET FILTER 3", &command)) && (command.type==PROTOCOL_COMMAND_SET_FILTER) && (command.value==3), "Command SET FILTER"); //Lenh chuan
  check((protocol_parse_command("get config", &command)) && (command.type==PROTOCOL_COMMAND_GET_CONFIGURATION), "Command get config"); //Hoi cau hinh
  check((protocol_parse_command("SET PERIOD 99999999999", &command)) && (command.value==UINT32_MAX), "Command overflow becomes UINT32_MAX"); //Giong strtoul firmware
  check(protocol_parse_command("SET PERIOD", &command)==false, "Command missing value"); //Thieu so
  check(protocol_parse_command("HELLO", &command)==false, "Command unknown"); //Lenh la
} //Het ham test_command_parser

int main(void){ //Chay tat ca phep thu
  test_data_lines(); //Dong DATA
  test_configuration_lines(); //Dong CONFIG
  test_message_lines(); //Dong OK, ERROR, STATUS
  test_sensor_events(); //Su kien cam bien
  test_garbage_lines(); //Dong rac, dong qua dai
  test_line_assembler(); //Bo ghep dong
  test_commands(); //Tao lenh SET
  test_unsigned_parser(); //Doi so
  test_command_parser(); //Phan tich lenh
  printf("\n%d tests, %d failed\n", test_count, failure_count); //Tong ket
  if (failure_count>0){ //Co phep thu sai
    return 1; //Ma loi cho task build
  } //Het kiem tra loi
  return 0; //Tat ca dat
} //Het ham main
