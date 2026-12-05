#include "sensor_packet.h"

#define TEMPERATURE_OFFSET_TENTHS 400 //Cong 40.0 do de -40.0 thanh 0, khong phai luu dau
#define TEMPERATURE_MINIMUM_TENTHS -400 //-40.0 do C, gioi han duoi cua ca 2 cam bien
#define TEMPERATURE_MAXIMUM_TENTHS 850 //85.0 do C, gioi han tren cua AHT20
#define HUMIDITY_MAXIMUM_TENTHS 1000 //100.0 %
#define TEMPERATURE_BITS 11 //0 den 1250 can 11 bit (toi da 2047)
#define HUMIDITY_BITS 10 //0 den 1000 can 10 bit (toi da 1023)

static uint64_t put_bits(uint64_t accumulator, uint32_t *position, uint32_t value, uint32_t bit_count){ //Ghi bit_count bit thap cua value vao accumulator tai vi tri position
  accumulator |= ((uint64_t)(value&((1UL<<bit_count) - 1)))<<*position; //Che lay dung so bit roi dich vao cho
  *position += bit_count; //Vi tri ghi tiep theo
  return accumulator;
} //Het ham put_bits

static uint32_t get_bits(uint64_t accumulator, uint32_t *position, uint32_t bit_count){ //Doc bit_count bit tai vi tri position
  uint32_t value = (uint32_t)((accumulator>>*position)&((1UL<<bit_count) - 1)); //Dich xuong roi che

  *position += bit_count; //Vi tri doc tiep theo
  return value;
} //Het ham get_bits

static uint32_t encode_temperature(int16_t temperature_tenths){ //Gioi han pham vi roi cong do lech de thanh so khong am
  if (temperature_tenths<TEMPERATURE_MINIMUM_TENTHS){
    temperature_tenths = TEMPERATURE_MINIMUM_TENTHS;
  } //Het gioi han duoi
  if (temperature_tenths>TEMPERATURE_MAXIMUM_TENTHS){
    temperature_tenths = TEMPERATURE_MAXIMUM_TENTHS;
  } //Het gioi han tren
  return (uint32_t)(temperature_tenths + TEMPERATURE_OFFSET_TENTHS); //0 den 1250
} //Het ham encode_temperature

static uint32_t encode_humidity(uint16_t humidity_tenths){ //Gioi han 0 den 1000
  if (humidity_tenths>HUMIDITY_MAXIMUM_TENTHS){
    humidity_tenths = HUMIDITY_MAXIMUM_TENTHS;
  } //Het gioi han tren
  return humidity_tenths;
} //Het ham encode_humidity

void sensor_packet_pack(const sensor_readings_t *readings, uint8_t packed[SENSOR_PACKET_PACKED_LENGTH]){
  uint64_t accumulator = 0; //Chua 48 bit truoc khi tach thanh byte
  uint32_t position = 0; //Vi tri bit dang ghi
  uint32_t i; //Bien dem

  accumulator = put_bits(accumulator, &position, SENSOR_PACKET_FORMAT_VERSION, 4); //Bit 0-3: phien ban
  accumulator = put_bits(accumulator, &position, readings->dht22_valid ? 1 : 0, 1); //Bit 4: DHT22 hop le
  accumulator = put_bits(accumulator, &position, readings->aht20_valid ? 1 : 0, 1); //Bit 5: AHT20 hop le
  accumulator = put_bits(accumulator, &position, encode_temperature(readings->dht22_temperature_tenths), TEMPERATURE_BITS); //Bit 6-16
  accumulator = put_bits(accumulator, &position, encode_humidity(readings->dht22_humidity_tenths), HUMIDITY_BITS); //Bit 17-26
  accumulator = put_bits(accumulator, &position, encode_temperature(readings->aht20_temperature_tenths), TEMPERATURE_BITS); //Bit 27-37
  accumulator = put_bits(accumulator, &position, encode_humidity(readings->aht20_humidity_tenths), HUMIDITY_BITS); //Bit 38-47
  for (i = 0; i<SENSOR_PACKET_PACKED_LENGTH; i++){ //Tach 48 bit thanh 6 byte, byte thap truoc
    packed[i] = (uint8_t)(accumulator>>(8*i)); //Lay byte thu i
  } //Het vong tach byte
} //Het ham sensor_packet_pack

bool sensor_packet_unpack(const uint8_t packed[SENSOR_PACKET_PACKED_LENGTH], sensor_readings_t *readings){
  uint64_t accumulator = 0; //Ghep 6 byte lai thanh 48 bit
  uint32_t position = 0; //Vi tri bit dang doc
  uint32_t i; //Bien dem

  for (i = 0; i<SENSOR_PACKET_PACKED_LENGTH; i++){ //Ghep byte, byte thap truoc
    accumulator |= ((uint64_t)packed[i])<<(8*i); //Dat byte thu i vao dung cho
  } //Het vong ghep byte
  if (get_bits(accumulator, &position, 4)!=SENSOR_PACKET_FORMAT_VERSION){ //Sai phien ban dinh dang
    return false;
  } //Het kiem tra phien ban
  readings->dht22_valid = (get_bits(accumulator, &position, 1)==1); //Bit 4
  readings->aht20_valid = (get_bits(accumulator, &position, 1)==1); //Bit 5
  readings->dht22_temperature_tenths = (int16_t)((int32_t)get_bits(accumulator, &position, TEMPERATURE_BITS) - TEMPERATURE_OFFSET_TENTHS); //Tru do lech de ra so am dung
  readings->dht22_humidity_tenths = (uint16_t)get_bits(accumulator, &position, HUMIDITY_BITS);
  readings->aht20_temperature_tenths = (int16_t)((int32_t)get_bits(accumulator, &position, TEMPERATURE_BITS) - TEMPERATURE_OFFSET_TENTHS);
  readings->aht20_humidity_tenths = (uint16_t)get_bits(accumulator, &position, HUMIDITY_BITS);
  return true;
} //Het ham sensor_packet_unpack
