#include <stdarg.h> //Kieu va_list cho ham so tham so thay doi
#include <stdio.h> //Ham printf, snprintf, vsnprintf
#include <string.h> //Ham memset
#include "sl_sleeptimer.h" //Dem thoi gian khu hoi cua ping
#include "sensor_packet.h" //Giai nen 6 byte so do
#include "my_model_def.h" //Ma opcode va do dai goi
#include "mesh_gateway.h"

#define FRAME_BUFFER_SIZE 128 //Do dai toi da phan noi dung 1 dong gui len PC
#define SEQUENCE_HALF_RANGE 0x8000 //Khoang cach 16 bit lon hon nua vong coi la goi cu den tre
#define SEQUENCE_RESTART_LIMIT 100 //Bo dem nhay qua 100 coi la sensor node khoi dong lai (moi lan khoi dong danh truoc 1000 gia tri)

static mesh_gateway_statistics_t statistics; //Thong ke duong truyen
static bool has_sequence = false; //Da nhan goi so do nao chua
static uint32_t last_sequence = 0; //Bo dem 32 bit da mo rong tu 16 bit cua goi gan nhat
static uint16_t ping_sequence = 0; //So thu tu lan ping gan nhat
static bool ping_pending = false; //Dang cho client tra loi ping
static uint64_t ping_sent_tick = 0; //Thoi diem gui ping, tinh bang tick sleeptimer
static sensor_readings_t latest_readings; //So do moi nhat nhan qua mesh, de hien len LCD
static bool has_readings = false; //Da nhan so do nao chua

static uint8_t calculate_checksum(const char *text, size_t length){ //XOR tat ca ky tu noi dung, giong sensor node va ung dung PC
  uint8_t checksum = 0; //Gia tri khoi dau
  size_t i; //Bien dem

  for (i = 0; i<length; i++){ //Duyet tung ky tu
    checksum ^= (uint8_t)text[i]; //XOR don vao
  } //Het vong duyet
  return checksum;
} //Het ham calculate_checksum

static void send_frame(const char *format, ...){ //Ghep noi dung roi gui dang $noi dung*XX\r\n qua VCOM
  char payload[FRAME_BUFFER_SIZE]; //Noi dung ban tin
  va_list arguments; //Danh sach tham so thay doi
  int length; //Do dai noi dung

  va_start(arguments, format); //Bat dau doc tham so
  length = vsnprintf(payload, sizeof(payload), format, arguments); //Ghep noi dung nhu printf
  va_end(arguments); //Ket thuc doc tham so
  if (length<0){ //Loi dinh dang
    return;
  } //Het kiem tra loi
  if ((size_t)length>=sizeof(payload)){ //Noi dung bi cat bot
    length = (int)sizeof(payload) - 1; //Chi tinh checksum tren phan da ghi
  } //Het kiem tra cat bot
  printf("$%s*%02X\r\n", payload, calculate_checksum(payload, (size_t)length)); //Cung khung voi sensor node nen ung dung PC doc duoc ngay
} //Het ham send_frame

static void format_tenths(char *buffer, size_t size, int32_t value){ //Doi so nhan 10 thanh chuoi, vi du -53 thanh "-5.3"
  const char *sign = ""; //Dau, mac dinh khong co

  if (value<0){ //So am
    sign = "-";
    value = -value;
  } //Het kiem tra so am
  snprintf(buffer, size, "%s%ld.%ld", sign, (long)(value/10), (long)(value%10));
} //Het ham format_tenths

static void send_data(uint32_t sequence, const char *sensor_name, int16_t temperature_tenths, uint16_t humidity_tenths){ //Gui $DATA giong sensor node, ten cam bien co tien to MESH_
  char temperature_text[8]; //Vi du "-40.0"
  char humidity_text[8]; //Vi du "100.0"

  format_tenths(temperature_text, sizeof(temperature_text), temperature_tenths);
  format_tenths(humidity_text, sizeof(humidity_text), humidity_tenths);
  send_frame("DATA,%lu,%s,%s,%s", (unsigned long)sequence, sensor_name, temperature_text, humidity_text); //Vi du "$DATA,476,MESH_DHT22,28.6,63.4*XX"
} //Het ham send_data

static bool update_sequence(uint16_t low_counter, uint32_t *sequence){ //Mo rong bo dem 16 bit thanh 32 bit va dem goi mat, tra ve false neu goi trung hoac cu
  uint16_t difference; //Khoang cach toi goi truoc theo 16 bit

  if (!has_sequence){ //Goi dau tien tu luc server khoi dong
    has_sequence = true;
    last_sequence = low_counter; //Lay lam moc
    *sequence = last_sequence;
    return true;
  } //Het kiem tra goi dau
  difference = (uint16_t)(low_counter - (uint16_t)last_sequence); //Phep tru 16 bit tu xu ly truong hop tran 65535 -> 0
  if ((difference==0) || (difference>=SEQUENCE_HALF_RANGE)){ //Trung goi truoc hoac la goi cu den tre
    statistics.duplicate_count++;
    return false;
  } //Het kiem tra trung
  if (difference>SEQUENCE_RESTART_LIMIT){ //Sensor node vua khoi dong lai, bo dem nhay toi khoang danh truoc moi
    statistics.restart_count++;
    send_frame("STATUS,SENSOR NODE RESTARTED"); //Khong tinh la mat goi
  } else {
    statistics.lost_count += difference - 1; //Moi gia tri bi bo qua la 1 goi mat tren duong sensor -> client -> server
  } //Het kiem tra khoi dong lai
  last_sequence += difference; //Bo dem 32 bit tang dung bang khoang cach
  *sequence = last_sequence;
  return true;
} //Het ham update_sequence

static void handle_sensor_message(const uint8_t *data, uint8_t length, uint8_t nonrelayed){ //Goi 8 byte: 6 byte so do nen + 2 byte thap bo dem
  sensor_readings_t readings; //So do sau khi giai nen
  uint32_t sequence; //Bo dem 32 bit, dung lam so thu tu trong dong DATA
  uint16_t low_counter; //2 byte thap bo dem cua sensor node

  if (length!=SECURE_SENSOR_PAYLOAD_LENGTH){ //Sai do dai
    statistics.invalid_count++;
    return;
  } //Het kiem tra do dai
  if (!sensor_packet_unpack(data, &readings)){ //Sai phien ban nen
    statistics.invalid_count++;
    return;
  } //Het kiem tra giai nen
  low_counter = (uint16_t)data[6] | ((uint16_t)data[7]<<8); //Byte 6-7 little-endian
  if (!update_sequence(low_counter, &sequence)){ //Goi trung: bo qua, khong ghi 2 lan vao database
    return;
  } //Het kiem tra bo dem
  statistics.received_count++;
  latest_readings = readings; //Luu de app.c hien len LCD
  has_readings = true;
  if (nonrelayed==0){ //Goi da duoc it nhat 1 node chuyen tiep
    statistics.relayed_count++;
  } //Het kiem tra relay
  if (readings.dht22_valid){ //Chi gui cam bien co so do hop le
    send_data(sequence, "MESH_DHT22", readings.dht22_temperature_tenths, readings.dht22_humidity_tenths);
  } //Het kiem tra DHT22
  if (readings.aht20_valid){
    send_data(sequence, "MESH_AHT20", readings.aht20_temperature_tenths, readings.aht20_humidity_tenths);
  } //Het kiem tra AHT20
} //Het ham handle_sensor_message

static void handle_ping_response(const uint8_t *data, uint8_t length){ //Client tra lai 2 byte so thu tu ping
  uint16_t sequence; //So thu tu trong goi tra loi
  uint64_t elapsed_milliseconds; //Thoi gian khu hoi

  if ((length!=MESH_GATEWAY_PING_LENGTH) || (!ping_pending)){ //Sai do dai hoac khong cho tra loi nao
    return;
  } //Het kiem tra
  sequence = (uint16_t)data[0] | ((uint16_t)data[1]<<8); //Little-endian
  if (sequence!=ping_sequence){ //Tra loi cua lan ping cu den tre
    return;
  } //Het kiem tra so thu tu
  sl_sleeptimer_tick64_to_ms(sl_sleeptimer_get_tick_count64() - ping_sent_tick, &elapsed_milliseconds); //Doi so tick da troi qua sang ms
  ping_pending = false;
  statistics.ping_received_count++;
  statistics.last_round_trip_milliseconds = (uint32_t)elapsed_milliseconds;
  statistics.total_round_trip_milliseconds += (uint32_t)elapsed_milliseconds;
} //Het ham handle_ping_response

void mesh_gateway_init(void){
  memset(&statistics, 0, sizeof(statistics)); //Xoa thong ke
  has_sequence = false;
  ping_pending = false;
  has_readings = false;
  send_frame("STATUS,MESH SERVER STARTED"); //Ung dung PC hien o thanh trang thai
} //Het ham mesh_gateway_init

bool mesh_gateway_handle_message(uint8_t opcode, const uint8_t *data, uint8_t length, uint8_t nonrelayed){
  if (opcode==secure_sensor_status){ //So do tu client
    handle_sensor_message(data, length, nonrelayed);
    return true;
  } //Het kiem tra so do
  if (opcode==ping_response){ //Client tra loi ping
    handle_ping_response(data, length);
    return true;
  } //Het kiem tra ping
  return false; //Opcode cua Lab 6, de code cu xu ly
} //Het ham mesh_gateway_handle_message

void mesh_gateway_prepare_ping(uint8_t payload[MESH_GATEWAY_PING_LENGTH]){
  ping_sequence++; //Moi lan ping 1 so moi, tra loi cu den tre se bi bo qua
  payload[0] = (uint8_t)(ping_sequence&0xFF);
  payload[1] = (uint8_t)(ping_sequence>>8);
  ping_sent_tick = sl_sleeptimer_get_tick_count64(); //Bat dau do thoi gian
  ping_pending = true;
  statistics.ping_sent_count++;
} //Het ham mesh_gateway_prepare_ping

uint32_t mesh_gateway_get_loss_tenths(void){
  uint32_t expected = statistics.received_count + statistics.lost_count; //Tong so goi le ra phai nhan

  if (expected==0){ //Chua nhan goi nao
    return 0;
  } //Het kiem tra chia 0
  return statistics.lost_count*1000/expected; //Ti le mat goi nhan 10, tinh bang so nguyen
} //Het ham mesh_gateway_get_loss_tenths

bool mesh_gateway_get_latest_readings(sensor_readings_t *readings){
  if (!has_readings){ //Chua co so do
    return false;
  } //Het kiem tra
  *readings = latest_readings;
  return true;
} //Het ham mesh_gateway_get_latest_readings

void mesh_gateway_send_statistics(void){
  uint32_t loss_tenths = mesh_gateway_get_loss_tenths(); //Ti le mat goi nhan 10, vi du 25 la 2.5 %
  uint32_t average_round_trip = 0; //Thoi gian khu hoi trung binh

  if (statistics.ping_received_count>0){
    average_round_trip = statistics.total_round_trip_milliseconds/statistics.ping_received_count;
  } //Het kiem tra chia 0
  send_frame("MESH,RECEIVED=%lu,LOST=%lu,LOSS=%lu.%lu,DUPLICATE=%lu,RELAYED=%lu,RESTART=%lu,PING=%lu/%lu,RTT=%lu,AVERAGE_RTT=%lu", (unsigned long)statistics.received_count, (unsigned long)statistics.lost_count, (unsigned long)(loss_tenths/10), (unsigned long)(loss_tenths%10), (unsigned long)statistics.duplicate_count, (unsigned long)statistics.relayed_count, (unsigned long)statistics.restart_count, (unsigned long)statistics.ping_received_count, (unsigned long)statistics.ping_sent_count, (unsigned long)statistics.last_round_trip_milliseconds, (unsigned long)average_round_trip); //Do tre 1 chieu xap xi RTT/2
} //Het ham mesh_gateway_send_statistics

const mesh_gateway_statistics_t *mesh_gateway_get_statistics(void){
  return &statistics;
} //Het ham mesh_gateway_get_statistics
