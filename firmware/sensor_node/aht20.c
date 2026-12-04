#include "sl_sleeptimer.h" //Timer 1 lan de cho do xong ma khong chan vong lap chinh
#include "i2c_bus.h" //Driver I2C dung ngat
#include "aht20.h"

#define AHT20_COMMAND_STATUS 0x71 //Lenh doc thanh ghi trang thai
#define AHT20_COMMAND_INITIALIZE 0xBE //Lenh khoi tao, hieu chuan
#define AHT20_COMMAND_MEASURE 0xAC //Lenh bat dau do
#define AHT20_COMMAND_SOFT_RESET 0xBA //Lenh reset mem
#define AHT20_STATUS_BUSY 0x80 //Bit 7 trang thai: dang do
#define AHT20_STATUS_CALIBRATED 0x08 //Bit 3 trang thai: da hieu chuan
#define AHT20_RESULT_LENGTH 7 //Trang thai + 5 byte du lieu + CRC

static sl_sleeptimer_timer_handle_t measurement_timer; //Timer cho 80 ms
static volatile bool result_ready = false; //Bat len trong callback khi du thoi gian do

static void measurement_timer_callback(sl_sleeptimer_timer_handle_t *handle, void *data){ //Chay trong ngat sau 80 ms
  (void)handle; //Khong dung, tranh canh bao
  (void)data; //Khong dung, tranh canh bao
  result_ready = true; //Chi bat co
} //Het ham measurement_timer_callback
static uint8_t calculate_crc8(const uint8_t *data, uint32_t length){ //CRC-8 cua AHT20: da thuc 0x31 (x^8 + x^5 + x^4 + 1), gia tri dau 0xFF
  uint8_t crc = 0xFF; //Gia tri khoi dau theo datasheet
  uint32_t i; //Bien dem byte
  uint32_t bit; //Bien dem bit

  for (i = 0; i<length; i++){ //Duyet tung byte
    crc ^= data[i]; //Dua byte vao thanh ghi CRC
    for (bit = 0; bit<8; bit++){ //Duyet 8 bit
      if (crc&0x80){ //Bit cao nhat la 1
        crc = (uint8_t)((crc<<1)^0x31); //Dich trai roi XOR voi da thuc
      } else {
        crc = (uint8_t)(crc<<1); //Chi dich trai
      } //Het kiem tra bit cao
    } //Het vong bit
  } //Het vong byte
  return crc;
} //Het ham calculate_crc8

static sl_status_t read_status(uint8_t *status){ //Doc 1 byte trang thai
  uint8_t command = AHT20_COMMAND_STATUS; //Lenh 0x71

  return i2c_bus_write_read(AHT20_ADDRESS, &command, 1, status, 1);
} //Het ham read_status
sl_status_t aht20_init(void){
  uint8_t status; //Thanh ghi trang thai
  uint8_t initialize_command[3] = {AHT20_COMMAND_INITIALIZE, 0x08, 0x00}; //Lenh hieu chuan theo datasheet
  uint8_t reset_command = AHT20_COMMAND_SOFT_RESET; //Lenh reset mem
  sl_status_t result; //Ket qua goi ham

  i2c_bus_init(); //Khoi tao bus I2C
  result = i2c_bus_write(AHT20_ADDRESS, &reset_command, 1); //Reset mem de bat dau tu trang thai sach
  if (result!=SL_STATUS_OK){ //Khong co ACK: chua cam cam bien hoac sai day
    return result;
  } //Het kiem tra reset
  sl_sleeptimer_delay_millisecond(20); //Datasheet: cho 20 ms sau reset mem
  result = read_status(&status); //Doc trang thai
  if (result!=SL_STATUS_OK){
    return result;
  } //Het kiem tra doc trang thai
  if ((status&AHT20_STATUS_CALIBRATED)==0){ //Chua hieu chuan
    result = i2c_bus_write(AHT20_ADDRESS, initialize_command, sizeof(initialize_command)); //Gui lenh hieu chuan
    if (result!=SL_STATUS_OK){
      return result;
    } //Het kiem tra gui lenh hieu chuan
    sl_sleeptimer_delay_millisecond(10); //Cho hieu chuan xong
    result = read_status(&status); //Doc lai de xac nhan
    if (result!=SL_STATUS_OK){
      return result;
    } //Het kiem tra doc lai
    if ((status&AHT20_STATUS_CALIBRATED)==0){ //Van chua hieu chuan
      return SL_STATUS_NOT_INITIALIZED; //Cam bien loi
    } //Het kiem tra hieu chuan lan 2
  } //Het kiem tra hieu chuan
  return SL_STATUS_OK;
} //Het ham aht20_init
sl_status_t aht20_start_measurement(void){
  uint8_t command[3] = {AHT20_COMMAND_MEASURE, 0x33, 0x00}; //Lenh do theo datasheet
  sl_status_t result; //Ket qua gui lenh

  result_ready = false; //Ha co truoc khi do moi
  result = i2c_bus_write(AHT20_ADDRESS, command, sizeof(command)); //Gui lenh do
  if (result!=SL_STATUS_OK){
    return result;
  } //Het kiem tra gui lenh
  return sl_sleeptimer_start_timer_ms(&measurement_timer, AHT20_MEASUREMENT_TIME_MILLISECONDS, measurement_timer_callback, NULL, 0, 0); //80 ms sau callback bat co, vong lap chinh van chay
} //Het ham aht20_start_measurement

bool aht20_is_result_ready(void){
  return result_ready;
} //Het ham aht20_is_result_ready
sl_status_t aht20_read_result(aht20_data_t *data){
  uint8_t bytes[AHT20_RESULT_LENGTH]; //Trang thai, 5 byte du lieu, CRC
  uint32_t raw_humidity; //Do am tho 20 bit
  uint32_t raw_temperature; //Nhiet do tho 20 bit
  sl_status_t result; //Ket qua doc

  result_ready = false; //Da lay ket qua thi ha co
  result = i2c_bus_read(AHT20_ADDRESS, bytes, AHT20_RESULT_LENGTH); //Doc 7 byte
  if (result!=SL_STATUS_OK){
    return result;
  } //Het kiem tra doc
  if (bytes[0]&AHT20_STATUS_BUSY){ //Cam bien chua do xong
    return SL_STATUS_BUSY;
  } //Het kiem tra ban
  if (calculate_crc8(bytes, 6)!=bytes[6]){ //CRC tinh tren 6 byte dau phai bang byte cuoi
    return SL_STATUS_FAIL; //Du lieu bi sai tren duong truyen
  } //Het kiem tra CRC
  raw_humidity = ((uint32_t)bytes[1]<<12) | ((uint32_t)bytes[2]<<4) | ((uint32_t)bytes[3]>>4); //Ghep 20 bit do am
  raw_temperature = (((uint32_t)bytes[3]&0x0F)<<16) | ((uint32_t)bytes[4]<<8) | (uint32_t)bytes[5]; //Ghep 20 bit nhiet do
  data->humidity_tenths = (uint16_t)((((uint64_t)raw_humidity*1000) + (1UL<<19))>>20); //RH% = raw/2^20*100, nhan 10, cong 2^19 de lam tron
  data->temperature_tenths = (int16_t)(((((uint64_t)raw_temperature*2000) + (1UL<<19))>>20) - 500); //T = raw/2^20*200 - 50, nhan 10
  return SL_STATUS_OK;
} //Het ham aht20_read_result
