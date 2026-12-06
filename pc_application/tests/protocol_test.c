#include <math.h> //Ham fabs
#include <stdio.h> //Ham printf, snprintf
#include <string.h> //Ham strcmp, strlen, memset
#include "protocol.h" //Module can kiem thu

#define TEST_MAXIMUM_LINES 8 //So dong toi da thu duoc tu bo ghep dong trong 1 phep thu
#define LONG_LINE_LENGTH 300 //Dai hon PROTOCOL_LINE_MAXIMUM_LENGTH de thu chong tran
#define FRAMED_LINE_LENGTH (PROTOCOL_LINE_MAXIMUM_LENGTH + 1) //Bo dem cho 1 dong da them khung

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

static bool parse_framed(const char *payload, protocol_line_t *line){ //Them khung $..*XX cho noi dung roi phan tich, giong dong firmware gui
  char framed[FRAMED_LINE_LENGTH]; //Dong da them khung

  if (protocol_build_frame(payload, framed, sizeof(framed))==false){ //Noi dung qua dai
    return false; //Khong thu duoc
  } //Het kiem tra tao khung
  return protocol_parse_line(framed, line); //Phan tich dong co khung
} //Het ham parse_framed

static bool data_line_is(const char *payload, uint32_t sequence, const char *sensor_name, double temperature, double humidity){ //Kiem tra 1 dong DATA co khung phan tich dung gia tri mong doi
  protocol_line_t line; //Ket qua phan tich

  if (parse_framed(payload, &line)==false){ //Khong nhan ra dong
    return false; //Sai
  } //Het kiem tra phan tich
  return (line.type==PROTOCOL_LINE_DATA) && (line.measurement.sequence==sequence) && (strcmp(line.measurement.sensor_name, sensor_name)==0) && (nearly_equal(line.measurement.temperature, temperature)) && (nearly_equal(line.measurement.humidity, humidity)); //Dung loai va dung tung truong
} //Het ham data_line_is

static bool line_is_other(const char *text){ //Kiem tra dong bi coi la dong khac
  protocol_line_t line; //Ket qua phan tich
  bool recognized = protocol_parse_line(text, &line); //Phan tich

  return (recognized==false) && (line.type==PROTOCOL_LINE_OTHER); //Phai tra false va loai OTHER
} //Het ham line_is_other

static bool framed_line_is_other(const char *payload){ //Kiem tra noi dung co khung dung checksum nhung bi coi la dong khac
  protocol_line_t line; //Ket qua phan tich
  bool recognized = parse_framed(payload, &line); //Phan tich

  return (recognized==false) && (line.type==PROTOCOL_LINE_OTHER); //Phai tra false va loai OTHER
} //Het ham framed_line_is_other

static bool line_is_invalid_data(const char *payload){ //Kiem tra dong DATA co khung nhung sai cu phap duoc nhan ra kem ly do
  protocol_line_t line; //Ket qua phan tich
  bool recognized = parse_framed(payload, &line); //Phan tich

  return (recognized) && (line.type==PROTOCOL_LINE_INVALID_DATA) && (line.message[0]!='\0'); //Phai co ly do de luu vao rejected_measurements
} //Het ham line_is_invalid_data

static bool line_is_checksum_error(const char *text, const char *message){ //Kiem tra dong bi coi la sai checksum, message NULL nghia la khong so noi dung
  protocol_line_t line; //Ket qua phan tich
  bool recognized = protocol_parse_line(text, &line); //Phan tich

  if ((recognized==false) || (line.type!=PROTOCOL_LINE_CHECKSUM_ERROR) || (line.message[0]=='\0')){ //Sai loai hoac khong co ly do
    return false; //Sai
  } //Het kiem tra loai
  return (message==NULL) || (strcmp(line.message, message)==0); //Dung noi dung neu co yeu cau
} //Het ham line_is_checksum_error

static void test_frames(void){ //Thu tach khung va kiem checksum
  protocol_line_t line; //Ket qua phan tich
  char buffer[FRAMED_LINE_LENGTH]; //Bo dem cho ham tao khung
  char small_buffer[8]; //Bo dem qua nho
  bool recognized; //Ket qua tra ve

  recognized = protocol_parse_line("$OK,PERIOD*2D", &line); //Checksum dung, lay tu ghi chu cua firmware
  check((recognized) && (line.type==PROTOCOL_LINE_OK) && (strcmp(line.message, "PERIOD")==0), "Frame correct checksum"); //Nhan dung dong OK
  recognized = protocol_parse_line("$DATA,15,DHT22,25.3,60.5*4B", &line); //Checksum dung tinh tay
  check((recognized) && (line.type==PROTOCOL_LINE_DATA) && (line.measurement.sequence==15), "Frame DATA correct checksum"); //Nhan dung dong DATA
  check(line_is_checksum_error("$OK,PERIOD*2E", "Checksum 2E, calculated 2D"), "Frame wrong checksum"); //Checksum sai 1 bit
  check(line_is_checksum_error("$DATA,15,DHT22,26.3,60.5*4B", NULL), "Frame payload changed on the wire"); //Noi dung bi doi, checksum giu nguyen
  check(line_is_checksum_error("$OK,PERIOD", "Missing '*' before checksum"), "Frame missing star"); //Thieu dau '*'
  check(line_is_checksum_error("$OK,PERIOD*2", NULL), "Frame 1 hex digit"); //Thieu 1 chu so
  check(line_is_checksum_error("$OK,PERIOD*2DA", NULL), "Frame 3 hex digits"); //Thua chu so
  check(line_is_checksum_error("$OK,PERIOD*G1", NULL), "Frame not hex digit"); //Ky tu khong phai hex
  check(line_is_checksum_error("$OK,PER*IOD*2D", NULL), "Frame star inside payload"); //Lay dau '*' dau tien nhu firmware
  recognized = protocol_parse_line("$DATA,15,DHT22,25.3,60.5*4b", &line); //Chu so hex thuong
  check((recognized) && (line.type==PROTOCOL_LINE_DATA), "Frame lowercase hex digits accepted like firmware"); //isxdigit nhan chu thuong
  recognized = protocol_parse_line("$OK,PERIOD*2D  ", &line); //Dau cach thua sau checksum
  check((recognized) && (line.type==PROTOCOL_LINE_OK), "Frame with trailing spaces"); //Bo dau cach cuoi dong truoc khi kiem khung
  check(line_is_other("DATA,15,DHT22,25.3,60.5"), "Unframed DATA only logged"); //Dong khong khung khong phan tich
  check(line_is_other("OK,PERIOD"), "Unframed OK only logged"); //Dong khong khung khong phan tich
  check(line_is_other(" $OK,PERIOD*2D"), "Frame must start at first character"); //Giong firmware
  check(framed_line_is_other("HELLO"), "Framed unknown line type"); //Khung dung nhung loai la
  check(framed_line_is_other(""), "Framed empty payload"); //$*00
  check((protocol_build_frame("SET PERIOD 5000", buffer, sizeof(buffer))) && (strcmp(buffer, "$SET PERIOD 5000*42")==0), "Build frame SET PERIOD 5000"); //Checksum tinh tay 0x42
  check((protocol_build_frame("GET CONFIG", buffer, sizeof(buffer))) && (strcmp(buffer, "$GET CONFIG*7C")==0), "Build frame GET CONFIG"); //Checksum tinh tay 0x7C
  check((protocol_build_frame("SET SENSOR DHT22", buffer, sizeof(buffer))) && (strcmp(buffer, "$SET SENSOR DHT22*0C")==0), "Build frame keeps leading zero"); //Luon 2 chu so
  check(protocol_build_frame("SET PERIOD 5000", small_buffer, sizeof(small_buffer))==false, "Build frame buffer too small"); //Khong vua bo dem
  check(protocol_calculate_checksum("")==0, "Checksum of empty payload"); //XOR rong bang 0
  check((protocol_remove_frame("$GET CONFIG*7C", buffer, sizeof(buffer))==PROTOCOL_FRAME_VALID) && (strcmp(buffer, "GET CONFIG")==0), "Remove frame valid"); //Lay noi dung
  check((protocol_remove_frame("GET CONFIG", buffer, sizeof(buffer))==PROTOCOL_FRAME_NONE) && (strcmp(buffer, "GET CONFIG")==0), "Remove frame keeps unframed line"); //Dong go tay
  check(protocol_remove_frame("$GET CONFIG*7D", buffer, sizeof(buffer))==PROTOCOL_FRAME_CHECKSUM_MISMATCH, "Remove frame mismatch"); //Sai checksum
  check(protocol_remove_frame("$GET CONFIG", buffer, sizeof(buffer))==PROTOCOL_FRAME_MISSING_SEPARATOR, "Remove frame missing star"); //Thieu '*'
} //Het ham test_frames

static void test_data_lines(void){ //Thu cac dong DATA co khung
  check(data_line_is("DATA,15,DHT22,25.3,60.5", 15, "DHT22", 25.3, 60.5), "DATA positive temperature"); //Nhiet do duong
  check(data_line_is("DATA,15,DHT22,-5.3,60.5", 15, "DHT22", -5.3, 60.5), "DATA negative temperature"); //Nhiet do am
  check(data_line_is("DATA,15,AHT20,24.8,55.1", 15, "AHT20", 24.8, 55.1), "DATA AHT20 same sequence"); //Cung chu ky voi DHT22
  check(data_line_is("DATA,1,AHT20,0.0,100.0", 1, "AHT20", 0.0, 100.0), "DATA first sequence after reset"); //Sequence ve 1 sau khi board reset
  check(data_line_is("DATA,0,DHT22,21.0,48.5", 0, "DHT22", 21.0, 48.5), "DATA sequence 0"); //Van la so hop le
  check(data_line_is("DATA,4294967295,DHT22,21.0,48.5", 4294967295u, "DHT22", 21.0, 48.5), "DATA sequence UINT32_MAX"); //Bien tren uint32
  check(data_line_is("DATA,9,SHT31,21.0,48.5", 9, "SHT31", 21.0, 48.5), "DATA unknown sensor name"); //Ten la van nhan, khong viet cung ten cam bien
  check(data_line_is("DATA,9,DHT22,-40.0,0.0", 9, "DHT22", -40.0, 0.0), "DATA minimum DHT22 range"); //Bien duoi DHT22
  check(data_line_is("DATA,9,AHT20,25.1,150.0", 9, "AHT20", 25.1, 150.0), "DATA humidity 150 parsed, range checked by database"); //Pham vi do database kiem tra
  check(data_line_is("DATA,9,DHT22,-200.0,50.0", 9, "DHT22", -200.0, 50.0), "DATA temperature -200 parsed, range checked by database"); //Pham vi do database kiem tra
  check(line_is_invalid_data("DATA,DHT22,25.3,60.5"), "DATA old format without sequence"); //Giao thuc cu 4 truong
  check(line_is_invalid_data("DATA,abc,DHT22,25.3,60.5"), "DATA sequence not a number"); //Sequence la chu
  check(line_is_invalid_data("DATA,,DHT22,25.3,60.5"), "DATA empty sequence"); //Sequence rong
  check(line_is_invalid_data("DATA,-1,DHT22,25.3,60.5"), "DATA negative sequence"); //Sequence am
  check(line_is_invalid_data("DATA,4294967296,DHT22,25.3,60.5"), "DATA sequence overflow"); //Vuot uint32
  check(line_is_invalid_data("DATA,1,DHT22,25.3"), "DATA missing humidity"); //Thieu truong
  check(line_is_invalid_data("DATA,1,DHT22,25.3,60.5,1"), "DATA extra field"); //Thua truong
  check(line_is_invalid_data("DATA,1,2,3,4,5,6,7,8,9"), "DATA too many fields"); //Qua so truong split_fields giu duoc
  check(line_is_invalid_data("DATA"), "DATA without fields"); //Chi co chu DATA
  check(line_is_invalid_data("DATA,1,,25.3,60.5"), "DATA empty sensor name"); //Ten rong
  check(line_is_invalid_data("DATA,1,DHT 22,25.3,60.5"), "DATA sensor name with space"); //Ten co dau cach
  check(line_is_invalid_data("DATA,1,DHT22,abc,60.5"), "DATA temperature not a number"); //Nhiet do khong phai so
  check(line_is_invalid_data("DATA,1,DHT22,25.3,"), "DATA empty humidity"); //Do am rong
  check(line_is_invalid_data("DATA,1,DHT22,nan,60.5"), "DATA temperature nan"); //Chuoi nan strtod chap nhan nhung minh khong
  check(line_is_invalid_data("DATA,1,DHT22,1e2,60.5"), "DATA temperature exponent"); //Dang so mu khong dung
  check(framed_line_is_other("data,1,DHT22,25.3,60.5"), "DATA lowercase prefix"); //Firmware luon gui chu hoa
} //Het ham test_data_lines

static void test_configuration_lines(void){ //Thu cac dong CONFIG co khung
  protocol_line_t line; //Ket qua phan tich
  bool recognized; //Ket qua tra ve

  recognized = protocol_parse_line("$CONFIG,PERIOD=2000,ADV=1000,FILTER=3,SENSOR=ALL,DISPLAY=ALL*31", &line); //Dong CONFIG mac dinh, checksum tinh tay
  check((recognized) && (line.type==PROTOCOL_LINE_CONFIGURATION) && (line.configuration.period_milliseconds==2000) && (line.configuration.advertising_interval_milliseconds==1000) && (line.configuration.filter_window==3) && (line.configuration.sensor_mode==PROTOCOL_SENSOR_MODE_ALL) && (line.configuration.display_mode==PROTOCOL_DISPLAY_MODE_ALL), "CONFIG 5 fields standard"); //Dung ca 5 gia tri
  recognized = parse_framed("CONFIG,PERIOD=5000,ADV=500,FILTER=1,SENSOR=DHT22,DISPLAY=HUMIDITY", &line); //Che do khac
  check((recognized) && (line.type==PROTOCOL_LINE_CONFIGURATION) && (line.configuration.sensor_mode==PROTOCOL_SENSOR_MODE_DHT22) && (line.configuration.display_mode==PROTOCOL_DISPLAY_MODE_HUMIDITY), "CONFIG SENSOR=DHT22 DISPLAY=HUMIDITY"); //Doc dung che do
  recognized = parse_framed("CONFIG,DISPLAY=TEMPERATURE,SENSOR=AHT20,FILTER=10,PERIOD=60000,ADV=10240", &line); //Thu tu khac
  check((recognized) && (line.configuration.period_milliseconds==60000) && (line.configuration.advertising_interval_milliseconds==10240) && (line.configuration.filter_window==10) && (line.configuration.sensor_mode==PROTOCOL_SENSOR_MODE_AHT20) && (line.configuration.display_mode==PROTOCOL_DISPLAY_MODE_TEMPERATURE), "CONFIG different field order"); //Khong phu thuoc thu tu
  check(framed_line_is_other("CONFIG,PERIOD=2000,ADV=1000,FILTER=3"), "CONFIG old format 3 fields"); //Giao thuc cu
  check(framed_line_is_other("CONFIG,PERIOD=2000,ADV=1000,FILTER=3,SENSOR=ALL"), "CONFIG missing DISPLAY"); //Thieu 1 truong
  check(framed_line_is_other("CONFIG,PERIOD=2000,ADV=1000,FILTER=3,SENSOR=ALL,SENSOR=ALL"), "CONFIG duplicated field"); //Lap SENSOR, thieu DISPLAY
  check(framed_line_is_other("CONFIG,PERIOD=2000,ADV=1000,FILTER=3,SENSOR=SHT31,DISPLAY=ALL"), "CONFIG unknown sensor mode"); //Ten che do la
  check(framed_line_is_other("CONFIG,PERIOD=2000,ADV=1000,FILTER=3,SENSOR=ALL,DISPLAY=all"), "CONFIG lowercase display mode"); //Firmware luon gui chu hoa
  check(framed_line_is_other("CONFIG,PERIOD=20x0,ADV=1000,FILTER=3,SENSOR=ALL,DISPLAY=ALL"), "CONFIG bad number"); //So sai
  check(framed_line_is_other("CONFIG,PERIOD=,ADV=1000,FILTER=3,SENSOR=ALL,DISPLAY=ALL"), "CONFIG empty number"); //So rong
  check(framed_line_is_other("CONFIG,SPEED=1,ADV=1000,FILTER=3,SENSOR=ALL,DISPLAY=ALL"), "CONFIG unknown key"); //Key la
  check(line_is_other("CONFIG,PERIOD=2000,ADV=1000,FILTER=3,SENSOR=ALL,DISPLAY=ALL"), "CONFIG without frame"); //Khong khung chi hien log
  recognized = parse_framed("CONFIG,PERIOD=2000,ADV=1000,FILTER=3,SENSOR=ALL,DISPLAY=ALL", &line); //Firmware cu chi gui 5 truong
  check((recognized) && (line.type==PROTOCOL_LINE_CONFIGURATION) && (line.configuration.has_advertising_mode==false), "CONFIG 5 fields has no BLE"); //Giao dien hien "BLE: -"
  recognized = parse_framed("CONFIG,PERIOD=2000,ADV=1000,FILTER=3,SENSOR=ALL,DISPLAY=ALL,BLE=SECURE", &line); //Firmware Cau 3
  check((recognized) && (line.type==PROTOCOL_LINE_CONFIGURATION) && (line.configuration.has_advertising_mode) && (line.configuration.advertising_mode==PROTOCOL_ADVERTISING_MODE_SECURE) && (line.configuration.period_milliseconds==2000), "CONFIG BLE=SECURE"); //Luu kieu goi BLE
  recognized = parse_framed("CONFIG,BLE=PLAIN,DISPLAY=ALL,SENSOR=DHT22,FILTER=3,ADV=1000,PERIOD=5000", &line); //BLE dung dau
  check((recognized) && (line.configuration.has_advertising_mode) && (line.configuration.advertising_mode==PROTOCOL_ADVERTISING_MODE_PLAIN) && (line.configuration.sensor_mode==PROTOCOL_SENSOR_MODE_DHT22), "CONFIG BLE=PLAIN different order"); //Khong phu thuoc thu tu
  check(framed_line_is_other("CONFIG,PERIOD=2000,ADV=1000,FILTER=3,SENSOR=ALL,DISPLAY=ALL,BLE=ENCRYPTED"), "CONFIG unknown BLE value"); //Ten kieu goi la
  check(framed_line_is_other("CONFIG,PERIOD=2000,ADV=1000,FILTER=3,SENSOR=ALL,DISPLAY=ALL,BLE=secure"), "CONFIG lowercase BLE value"); //Firmware luon gui chu hoa
  check(framed_line_is_other("CONFIG,PERIOD=2000,ADV=1000,FILTER=3,SENSOR=ALL,BLE=PLAIN,BLE=PLAIN"), "CONFIG duplicated BLE"); //Lap BLE, thieu DISPLAY
} //Het ham test_configuration_lines

static bool mesh_line_is_invalid(const char *payload, const char *message){ //Kiem tra dong MESH co khung bi tu choi dung ly do
  protocol_line_t line; //Ket qua phan tich
  bool recognized = parse_framed(payload, &line); //Phan tich

  return (recognized) && (line.type==PROTOCOL_LINE_INVALID_DATA) && (strcmp(line.message, message)==0); //Dung loai va dung ly do
} //Het ham mesh_line_is_invalid

static void test_mesh_lines(void){ //Thu cac dong MESH co khung
  protocol_line_t line; //Ket qua phan tich
  bool recognized; //Ket qua tra ve

  recognized = parse_framed("MESH,RECEIVED=120,LOST=3,LOSS=2.4,DUPLICATE=1,RELAYED=0,RESTART=0,PING=11/12,RTT=48,AVERAGE_RTT=52", &line); //Vi du trong de bai
  check((recognized) && (line.type==PROTOCOL_LINE_MESH_STATISTICS) && (line.mesh_statistics.received_count==120) && (line.mesh_statistics.lost_count==3) && (line.mesh_statistics.loss_tenths==24) && (line.mesh_statistics.duplicate_count==1) && (line.mesh_statistics.relayed_count==0) && (line.mesh_statistics.restart_count==0) && (line.mesh_statistics.ping_received_count==11) && (line.mesh_statistics.ping_sent_count==12) && (line.mesh_statistics.round_trip_milliseconds==48) && (line.mesh_statistics.average_round_trip_milliseconds==52), "MESH standard order"); //Dung ca 10 gia tri
  recognized = parse_framed("MESH,AVERAGE_RTT=61,PING=7/7,RTT=33,RESTART=2,RELAYED=15,DUPLICATE=4,LOSS=10.0,LOST=50,RECEIVED=450", &line); //Thu tu nguoc
  check((recognized) && (line.type==PROTOCOL_LINE_MESH_STATISTICS) && (line.mesh_statistics.received_count==450) && (line.mesh_statistics.lost_count==50) && (line.mesh_statistics.loss_tenths==100) && (line.mesh_statistics.duplicate_count==4) && (line.mesh_statistics.relayed_count==15) && (line.mesh_statistics.restart_count==2) && (line.mesh_statistics.ping_received_count==7) && (line.mesh_statistics.ping_sent_count==7) && (line.mesh_statistics.round_trip_milliseconds==33) && (line.mesh_statistics.average_round_trip_milliseconds==61), "MESH different order"); //Khong phu thuoc thu tu
  check(protocol_parse_line("$MESH,RECEIVED=120,LOST=3,LOSS=2.4,DUPLICATE=1,RELAYED=0,RESTART=0,PING=11/12,RTT=48,AVERAGE_RTT=52*13", &line) && (line.type==PROTOCOL_LINE_CHECKSUM_ERROR), "MESH wrong checksum"); //Sai checksum khong phai dong MESH
  check(mesh_line_is_invalid("MESH,RECEIVED=120,LOST=3,LOSS=2.4,DUPLICATE=1,RELAYED=0,RESTART=0,PING=11/12,RTT=48", "Wrong field count 8, expected 9"), "MESH missing field"); //Thieu AVERAGE_RTT
  check(mesh_line_is_invalid("MESH,RECEIVED=120,LOST=3,LOSS=2.4,DUPLICATE=1,RELAYED=0,RESTART=0,PING=11/12,RTT=48,RTT=52", "Duplicate key RTT"), "MESH duplicate key"); //Lap RTT, thieu AVERAGE_RTT
  check(mesh_line_is_invalid("MESH,RECEIVED=120,LOST=3,LOSS=2.4,DUPLICATE=1,RELAYED=0,RESTART=0,PING=11/12,RTT=48,AVERAGE_RTT=52,EXTRA=1", "Wrong field count 10, expected 9"), "MESH extra field"); //Thua truong
  check(mesh_line_is_invalid("MESH,RECEIVED=120,LOST=3,LOSS=2.4,DUPLICATE=1,RELAYED=0,RESTART=0,PING=11/12,RTT=48,SPEED=52", "Unknown key SPEED"), "MESH unknown key"); //Khoa la
  check(mesh_line_is_invalid("MESH,RECEIVED=120,LOST=3,LOSS=2.4,DUPLICATE=1,RELAYED=0,RESTART=0,PING=11/12,RTT=48,AVERAGE_RTT", "Field without '=': AVERAGE_RTT"), "MESH field without value"); //Thieu dau bang
  check(mesh_line_is_invalid("MESH,RECEIVED=12a,LOST=3,LOSS=2.4,DUPLICATE=1,RELAYED=0,RESTART=0,PING=11/12,RTT=48,AVERAGE_RTT=52", "Invalid RECEIVED value"), "MESH bad number"); //So sai
  check(mesh_line_is_invalid("MESH,RECEIVED=120,LOST=3,LOSS=2,DUPLICATE=1,RELAYED=0,RESTART=0,PING=11/12,RTT=48,AVERAGE_RTT=52", "Invalid LOSS value"), "MESH LOSS without decimal"); //LOSS=2
  check(mesh_line_is_invalid("MESH,RECEIVED=120,LOST=3,LOSS=2.45,DUPLICATE=1,RELAYED=0,RESTART=0,PING=11/12,RTT=48,AVERAGE_RTT=52", "Invalid LOSS value"), "MESH LOSS two decimals"); //LOSS=2.45
  check(mesh_line_is_invalid("MESH,RECEIVED=120,LOST=3,LOSS=a.b,DUPLICATE=1,RELAYED=0,RESTART=0,PING=11/12,RTT=48,AVERAGE_RTT=52", "Invalid LOSS value"), "MESH LOSS letters"); //LOSS=a.b
  check(mesh_line_is_invalid("MESH,RECEIVED=120,LOST=3,LOSS=.4,DUPLICATE=1,RELAYED=0,RESTART=0,PING=11/12,RTT=48,AVERAGE_RTT=52", "Invalid LOSS value"), "MESH LOSS without integer part"); //LOSS=.4
  check(mesh_line_is_invalid("MESH,RECEIVED=120,LOST=3,LOSS=2.4,DUPLICATE=1,RELAYED=0,RESTART=0,PING=5,RTT=48,AVERAGE_RTT=52", "Invalid PING value"), "MESH PING without slash"); //PING=5
  check(mesh_line_is_invalid("MESH,RECEIVED=120,LOST=3,LOSS=2.4,DUPLICATE=1,RELAYED=0,RESTART=0,PING=6/5,RTT=48,AVERAGE_RTT=52", "Invalid PING value"), "MESH PING received above sent"); //PING=6/5
  check(mesh_line_is_invalid("MESH,RECEIVED=120,LOST=3,LOSS=2.4,DUPLICATE=1,RELAYED=0,RESTART=0,PING=x/5,RTT=48,AVERAGE_RTT=52", "Invalid PING value"), "MESH PING letter"); //PING=x/5
  check(mesh_line_is_invalid("MESH,RECEIVED=120,LOST=3,LOSS=2.4,DUPLICATE=1,RELAYED=0,RESTART=0,PING=1/2/3,RTT=48,AVERAGE_RTT=52", "Invalid PING value"), "MESH PING two slashes"); //PING=1/2/3
  check(mesh_line_is_invalid("MESH,RECEIVED=1,LOST=1,LOSS=1.0,DUPLICATE=1,RELAYED=1,RESTART=1,PING=1/1,RTT=1,AVERAGE_RTT=1,A=1,B=2,C=3", "Too many fields, expected 9"), "MESH too many fields"); //Vuot FIELD_MAXIMUM_COUNT
  check(line_is_other("MESH,RECEIVED=120,LOST=3,LOSS=2.4,DUPLICATE=1,RELAYED=0,RESTART=0,PING=11/12,RTT=48,AVERAGE_RTT=52"), "MESH without frame"); //Khong khung chi hien log
} //Het ham test_mesh_lines

static bool message_line_is(const char *payload, protocol_line_type_t type, const char *message){ //Kiem tra dong OK, ERROR, STATUS co khung dung loai va noi dung
  protocol_line_t line; //Ket qua phan tich

  if (parse_framed(payload, &line)==false){ //Khong nhan ra dong
    return false; //Sai
  } //Het kiem tra phan tich
  return (line.type==type) && (strcmp(line.message, message)==0); //Dung loai va noi dung
} //Het ham message_line_is

static void test_message_lines(void){ //Thu cac dong OK, ERROR va STATUS
  check(message_line_is("OK,PERIOD", PROTOCOL_LINE_OK, "PERIOD"), "OK,PERIOD"); //Lenh SET PERIOD thanh cong
  check(message_line_is("OK,ADV", PROTOCOL_LINE_OK, "ADV"), "OK,ADV"); //Lenh SET ADV thanh cong
  check(message_line_is("OK,SENSOR", PROTOCOL_LINE_OK, "SENSOR"), "OK,SENSOR"); //Lenh SET SENSOR thanh cong
  check(message_line_is("OK,DISPLAY", PROTOCOL_LINE_OK, "DISPLAY"), "OK,DISPLAY"); //Lenh SET DISPLAY thanh cong
  check(message_line_is("OK,RESET", PROTOCOL_LINE_OK, PROTOCOL_RESET_ACCEPTED_TEXT), "OK,RESET"); //Lenh RESET CONFIG thanh cong
  check(message_line_is("ERROR,CHECKSUM", PROTOCOL_LINE_ERROR, "CHECKSUM"), "ERROR,CHECKSUM"); //Board nhan lenh sai checksum
  check(message_line_is("ERROR,PERIOD OUT OF RANGE", PROTOCOL_LINE_ERROR, "PERIOD OUT OF RANGE"), "ERROR,PERIOD OUT OF RANGE"); //Loi pham vi
  check(message_line_is("ERROR,DHT22 READ FAILED", PROTOCOL_LINE_ERROR, "DHT22 READ FAILED"), "ERROR,DHT22 READ FAILED"); //Loi doc cam bien
  check(message_line_is("ERROR,AHT20 NOT FOUND", PROTOCOL_LINE_ERROR, "AHT20 NOT FOUND"), "ERROR,AHT20 NOT FOUND"); //Chua cam AHT20
  check(message_line_is("ERROR,AHT20 CRC ERROR", PROTOCOL_LINE_ERROR, "AHT20 CRC ERROR"), "ERROR,AHT20 CRC ERROR"); //Sai CRC
  check(message_line_is("STATUS,AHT20 CONNECTED", PROTOCOL_LINE_STATUS, "AHT20 CONNECTED"), "STATUS,AHT20 CONNECTED"); //Loai dong moi
  check(message_line_is("STATUS,BOARD READY", PROTOCOL_LINE_STATUS, "BOARD READY"), "STATUS with other content"); //Noi dung STATUS bat ky
  check(message_line_is("STATUS,CONFIG LOADED", PROTOCOL_LINE_STATUS, PROTOCOL_STATUS_CONFIGURATION_LOADED), "STATUS,CONFIG LOADED"); //Board doc duoc cau hinh tu flash
  check(message_line_is("STATUS,CONFIG DEFAULT", PROTOCOL_LINE_STATUS, PROTOCOL_STATUS_CONFIGURATION_DEFAULT), "STATUS,CONFIG DEFAULT"); //Board dung cau hinh mac dinh
  check(framed_line_is_other("OK,"), "OK without message"); //Khong co noi dung
  check(framed_line_is_other("ERROR"), "ERROR without comma"); //Thieu dau phay
  check(framed_line_is_other("STATUS,"), "STATUS without message"); //Khong co noi dung
  check(framed_line_is_other("STATUS"), "STATUS without comma"); //Thieu dau phay
} //Het ham test_message_lines

static bool sensor_event_is(const char *payload, const char *sensor_name, protocol_sensor_event_t event){ //Kiem tra tach su kien cam bien tu dong co khung, sensor_name NULL nghia la phai khong phai su kien
  protocol_line_t line; //Ket qua phan tich
  char name[PROTOCOL_SENSOR_NAME_MAXIMUM_LENGTH]; //Ten cam bien tach duoc
  protocol_sensor_event_t parsed_event = PROTOCOL_SENSOR_EVENT_CONNECTED; //Su kien tach duoc
  bool found; //Co phai su kien cam bien

  if (parse_framed(payload, &line)==false){ //Khong nhan ra dong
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
  check(sensor_event_is("ERROR,CHECKSUM", NULL, PROTOCOL_SENSOR_EVENT_CONNECTED), "CHECKSUM is not a sensor event"); //Loi lenh, khong co dau cach
  check(sensor_event_is("STATUS,AHT20 NOT FOUND", NULL, PROTOCOL_SENSOR_EVENT_CONNECTED), "NOT FOUND in STATUS is not an event"); //Sai loai dong
  check(sensor_event_is("OK,PERIOD", NULL, PROTOCOL_SENSOR_EVENT_CONNECTED), "OK line is not an event"); //Dong OK
} //Het ham test_sensor_events

static void test_garbage_lines(void){ //Thu dong rac va dong qua dai
  char long_line[LONG_LINE_LENGTH + 1]; //Dong dai hon gioi han

  check(line_is_other("Sensor node started"), "Startup log line"); //Log khoi dong cua firmware
  check(line_is_other(""), "Empty line"); //Dong rong
  check(line_is_other(",,,,,,,,,,,,,,,"), "Only commas"); //Qua nhieu truong rong
  check(framed_line_is_other(",,,,,,,,,,,,,,,"), "Framed only commas"); //Qua nhieu truong rong trong khung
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

static void test_mode_commands(void){ //Thu tao lenh SET SENSOR, SET DISPLAY va doi ten che do
  char command[PROTOCOL_COMMAND_MAXIMUM_LENGTH]; //Lenh tao ra
  protocol_sensor_mode_t sensor_mode = PROTOCOL_SENSOR_MODE_ALL; //Che do cam bien doc duoc
  protocol_display_mode_t display_mode = PROTOCOL_DISPLAY_MODE_ALL; //Che do man hinh doc duoc

  check((protocol_build_sensor_command(PROTOCOL_SENSOR_MODE_ALL, command, sizeof(command))) && (strcmp(command, "SET SENSOR ALL")==0), "SET SENSOR ALL"); //Lenh hop le
  check((protocol_build_sensor_command(PROTOCOL_SENSOR_MODE_AHT20, command, sizeof(command))) && (strcmp(command, "SET SENSOR AHT20")==0), "SET SENSOR AHT20"); //Lenh hop le
  check(protocol_build_sensor_command(PROTOCOL_SENSOR_MODE_COUNT, command, sizeof(command))==false, "SET SENSOR invalid mode"); //Ngoai bang
  check((protocol_build_display_command(PROTOCOL_DISPLAY_MODE_TEMPERATURE, command, sizeof(command))) && (strcmp(command, "SET DISPLAY TEMPERATURE")==0), "SET DISPLAY TEMPERATURE"); //Lenh dai nhat
  check((protocol_build_display_command(PROTOCOL_DISPLAY_MODE_HUMIDITY, command, sizeof(command))) && (strcmp(command, "SET DISPLAY HUMIDITY")==0), "SET DISPLAY HUMIDITY"); //Lenh hop le
  check(protocol_build_display_command(PROTOCOL_DISPLAY_MODE_COUNT, command, sizeof(command))==false, "SET DISPLAY invalid mode"); //Ngoai bang
  check((protocol_parse_sensor_mode("DHT22", &sensor_mode)) && (sensor_mode==PROTOCOL_SENSOR_MODE_DHT22), "Parse sensor mode DHT22"); //Doi ten
  check(protocol_parse_sensor_mode("dht22", &sensor_mode)==false, "Parse sensor mode lowercase"); //CONFIG luon chu hoa
  check((protocol_parse_display_mode("HUMIDITY", &display_mode)) && (display_mode==PROTOCOL_DISPLAY_MODE_HUMIDITY), "Parse display mode HUMIDITY"); //Doi ten
  check(protocol_parse_display_mode("HUMID", &display_mode)==false, "Parse display mode unknown"); //Ten la
  check((strcmp(protocol_sensor_mode_name(PROTOCOL_SENSOR_MODE_AHT20), "AHT20")==0) && (strcmp(protocol_display_mode_name(PROTOCOL_DISPLAY_MODE_ALL), "ALL")==0), "Mode names"); //Ten dung bang firmware
  check((protocol_build_advertising_command(PROTOCOL_ADVERTISING_MODE_PLAIN, command, sizeof(command))) && (strcmp(command, "SET BLE PLAIN")==0), "SET BLE PLAIN"); //Lenh hop le
  check((protocol_build_advertising_command(PROTOCOL_ADVERTISING_MODE_SECURE, command, sizeof(command))) && (strcmp(command, "SET BLE SECURE")==0), "SET BLE SECURE"); //Lenh hop le
  check(protocol_build_advertising_command(PROTOCOL_ADVERTISING_MODE_COUNT, command, sizeof(command))==false, "SET BLE invalid mode"); //Ngoai bang
  check(protocol_build_advertising_command(PROTOCOL_ADVERTISING_MODE_SECURE, command, 8)==false, "SET BLE buffer too small"); //Bo dem nho
  check(strcmp(protocol_advertising_mode_name(PROTOCOL_ADVERTISING_MODE_SECURE), "SECURE")==0, "Advertising mode name"); //Ten dung giao thuc
} //Het ham test_mode_commands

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
  check((protocol_parse_command("reset config", &command)) && (command.type==PROTOCOL_COMMAND_RESET_CONFIGURATION), "Command reset config"); //Tra cau hinh ve mac dinh
  check((protocol_parse_command("RESET CONFIG NOW", &command)==false) && (command.type==PROTOCOL_COMMAND_UNKNOWN), "Command reset config with extra text"); //Firmware so sanh ca dong
  check((protocol_parse_command("SET PERIOD 99999999999", &command)) && (command.value==UINT32_MAX), "Command overflow becomes UINT32_MAX"); //Giong strtoul firmware
  check(protocol_parse_command("SET PERIOD", &command)==false, "Command missing value"); //Thieu so
  check(protocol_parse_command("HELLO", &command)==false, "Command unknown"); //Lenh la
  check((protocol_parse_command("$SET PERIOD 5000*42", &command)) && (command.type==PROTOCOL_COMMAND_SET_PERIOD) && (command.value==5000), "Command framed SET PERIOD"); //Lenh co khung dung checksum
  check((protocol_parse_command("$SET PERIOD 5000*2B", &command)==false) && (command.type==PROTOCOL_COMMAND_CHECKSUM_ERROR), "Command framed wrong checksum"); //Board tra ERROR,CHECKSUM
  check((protocol_parse_command("$SET PERIOD 5000", &command)==false) && (command.type==PROTOCOL_COMMAND_CHECKSUM_ERROR), "Command framed missing star"); //Sai khung cung la loi checksum
  check((protocol_parse_command("$SET SENSOR DHT22*0c", &command)) && (command.type==PROTOCOL_COMMAND_SET_SENSOR) && (command.value==PROTOCOL_SENSOR_MODE_DHT22), "Command framed lowercase hex"); //isxdigit nhan chu thuong
  check((protocol_parse_command("set display humidity", &command)) && (command.type==PROTOCOL_COMMAND_SET_DISPLAY) && (command.value==PROTOCOL_DISPLAY_MODE_HUMIDITY), "Command unframed set display"); //Go tay khong khung van duoc
  check((protocol_parse_command("SET SENSOR AHT20", &command)) && (command.type==PROTOCOL_COMMAND_SET_SENSOR) && (command.value==PROTOCOL_SENSOR_MODE_AHT20), "Command SET SENSOR AHT20"); //Lenh chuan
  check((protocol_parse_command("SET SENSOR SHT31", &command)==false) && (command.type==PROTOCOL_COMMAND_UNKNOWN), "Command SET SENSOR unknown name"); //Firmware tra UNKNOWN COMMAND
  check(protocol_parse_command("SET DISPLAY", &command)==false, "Command SET DISPLAY missing name"); //Thieu ten
  check((protocol_parse_command("set ble secure", &command)) && (command.type==PROTOCOL_COMMAND_SET_BLE) && (command.value==PROTOCOL_ADVERTISING_MODE_SECURE), "Command set ble secure"); //Khong phan biet hoa thuong
  check((protocol_parse_command("SET BLE OPEN", &command)==false) && (command.type==PROTOCOL_COMMAND_UNKNOWN), "Command SET BLE unknown name"); //Ten la
  check((protocol_parse_command("TEST FORGED", &command)) && (command.type==PROTOCOL_COMMAND_TEST_FORGED), "Command TEST FORGED"); //Lenh thu gia mao
  check((protocol_parse_command("test replay", &command)) && (command.type==PROTOCOL_COMMAND_TEST_REPLAY), "Command test replay"); //Lenh thu phat lai
} //Het ham test_command_parser

static void test_command_round_trip(void){ //Lenh PC tao ra phai duoc bo phan tich giong firmware chap nhan
  char command[PROTOCOL_COMMAND_MAXIMUM_LENGTH]; //Lenh chua khung
  char framed[PROTOCOL_FRAMED_COMMAND_MAXIMUM_LENGTH]; //Lenh co khung
  protocol_command_t parsed; //Lenh phan tich lai

  check((protocol_build_display_command(PROTOCOL_DISPLAY_MODE_TEMPERATURE, command, sizeof(command))) && (protocol_build_frame(command, framed, sizeof(framed))) && (protocol_parse_command(framed, &parsed)) && (parsed.type==PROTOCOL_COMMAND_SET_DISPLAY) && (parsed.value==PROTOCOL_DISPLAY_MODE_TEMPERATURE), "Round trip SET DISPLAY TEMPERATURE"); //Lenh dai nhat van vua bo dem
  check((protocol_build_set_command(PROTOCOL_PARAMETER_ADVERTISING, 10240, command, sizeof(command))) && (protocol_build_frame(command, framed, sizeof(framed))) && (protocol_parse_command(framed, &parsed)) && (parsed.type==PROTOCOL_COMMAND_SET_ADVERTISING) && (parsed.value==10240), "Round trip SET ADV 10240"); //Lenh SET so
  check((protocol_build_frame(PROTOCOL_GET_CONFIGURATION_TEXT, framed, sizeof(framed))) && (protocol_parse_command(framed, &parsed)) && (parsed.type==PROTOCOL_COMMAND_GET_CONFIGURATION), "Round trip GET CONFIG"); //Lenh hoi cau hinh
  check((protocol_build_frame(PROTOCOL_RESET_CONFIGURATION_TEXT, framed, sizeof(framed))) && (strcmp(framed, "$RESET CONFIG*7F")==0) && (protocol_parse_command(framed, &parsed)) && (parsed.type==PROTOCOL_COMMAND_RESET_CONFIGURATION), "Round trip RESET CONFIG"); //Lenh co khung, checksum tinh tay
  check((protocol_build_advertising_command(PROTOCOL_ADVERTISING_MODE_SECURE, command, sizeof(command))) && (protocol_build_frame(command, framed, sizeof(framed))) && (protocol_parse_command(framed, &parsed)) && (parsed.type==PROTOCOL_COMMAND_SET_BLE) && (parsed.value==PROTOCOL_ADVERTISING_MODE_SECURE), "Round trip SET BLE SECURE"); //Lenh co khung
  check((protocol_build_frame(PROTOCOL_TEST_FORGED_TEXT, framed, sizeof(framed))) && (protocol_parse_command(framed, &parsed)) && (parsed.type==PROTOCOL_COMMAND_TEST_FORGED), "Round trip TEST FORGED"); //Lenh co khung
  check((protocol_build_frame(PROTOCOL_TEST_REPLAY_TEXT, framed, sizeof(framed))) && (protocol_parse_command(framed, &parsed)) && (parsed.type==PROTOCOL_COMMAND_TEST_REPLAY), "Round trip TEST REPLAY"); //Lenh co khung
} //Het ham test_command_round_trip

int main(void){ //Chay tat ca phep thu
  test_frames(); //Khung va checksum
  test_data_lines(); //Dong DATA
  test_configuration_lines(); //Dong CONFIG
  test_mesh_lines(); //Dong MESH
  test_message_lines(); //Dong OK, ERROR, STATUS
  test_sensor_events(); //Su kien cam bien
  test_garbage_lines(); //Dong rac, dong qua dai
  test_line_assembler(); //Bo ghep dong
  test_commands(); //Tao lenh SET
  test_mode_commands(); //Tao lenh SET SENSOR, SET DISPLAY
  test_unsigned_parser(); //Doi so
  test_command_parser(); //Phan tich lenh
  test_command_round_trip(); //Tao lenh roi phan tich lai
  printf("\n%d tests, %d failed\n", test_count, failure_count); //Tong ket
  if (failure_count>0){ //Co phep thu sai
    return 1; //Ma loi cho task build
  } //Het kiem tra loi
  return 0; //Tat ca dat
} //Het ham main
