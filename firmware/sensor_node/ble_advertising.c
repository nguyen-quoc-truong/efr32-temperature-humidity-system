#include <string.h> //Ham memcpy
#include "sl_bt_api.h" //Cac ham sl_bt_advertiser_..., sl_bt_legacy_advertiser_..., sl_bt_system_get_identity_address
#include "app_assert.h" //Macro app_assert_status
#include "nvm3_default.h" //Luu bo dem bao mat vao flash
#include "sensor_packet.h" //Nen so do thanh 6 byte
#include "advertising_crypto.h" //Ma hoa AES-CCM
#include "ble_advertising.h"

#define COMPANY_IDENTIFIER 0xFFFF //Ma cong ty dung cho thu nghiem (khong thuoc cong ty nao)
#define SENSOR_FLAGS_INDEX 20 //Goi thuong: byte co trang thai cam bien
#define SENSOR_FLAG_DHT22_VALID 0x01 //Bit 0: so do DHT22 hop le
#define SENSOR_FLAG_AHT20_VALID 0x02 //Bit 1: so do AHT20 hop le
#define DHT22_TEMPERATURE_INDEX 21 //Goi thuong: vi tri byte thap nhiet do DHT22
#define DHT22_HUMIDITY_INDEX 23 //Goi thuong: vi tri byte thap do am DHT22
#define AHT20_TEMPERATURE_INDEX 25 //Goi thuong: vi tri byte thap nhiet do AHT20
#define AHT20_HUMIDITY_INDEX 27 //Goi thuong: vi tri byte thap do am AHT20
#define COUNT_INDEX 29 //Goi thuong: vi tri byte thap bo dem chu ky do
#define SECURE_HEADER 0x81 //Goi ma hoa: bit 7 = 1 de app doc goi thuong biet ma bo qua, bit 0-6 = phien ban 1
#define SECURE_ADDITIONAL_DATA_INDEX 14 //Goi ma hoa: phan duoc xac thuc nhung khong ma hoa (company, header, bo dem) bat dau tu byte 14
#define SECURE_ADDITIONAL_DATA_LENGTH 7 //Company 2 + header 1 + bo dem 4
#define SECURE_HEADER_INDEX 16 //Goi ma hoa: vi tri header
#define SECURE_COUNTER_INDEX 17 //Goi ma hoa: vi tri byte thap bo dem 32 bit
#define SECURE_CIPHERTEXT_INDEX 21 //Goi ma hoa: 6 byte ban ma roi 4 byte tag
#define SECURE_COUNTER_KEY 0x01001 //Khoa NVM3 luu gioi han bo dem bao mat
#define SECURE_COUNTER_RESERVE 1000 //Moi lan ghi flash danh truoc 1000 gia tri, giam so lan ghi
#define SECURE_PACKET_LENGTH 31 //Goi quang ba legacy dai 31 byte
#define ATTACK_CYCLES 3 //Lenh TEST phat goi tan cong trong 3 chu ky do roi tu quay ve goi that
#define ATTACK_COUNTER_OFFSET 500 //Goi gia dung bo dem lon hon bo dem that de client khong bo qua nhu goi trung
#define REPLAY_SNAPSHOT_INTERVAL 5 //Cu 5 goi ma hoa thi luu lai 1 goi cu de dung cho TEST REPLAY

static uint8_t advertising_set_handle = 0xFF; //Handle cua advertising set, 0xFF la chua tao
static bool advertising_started = false; //Da bat dau quang ba chua
static uint32_t advertising_interval_milliseconds = 1000; //Chu ky quang ba mac dinh 1 s
static advertising_mode_t advertising_mode = ADVERTISING_MODE_PLAIN; //Che do goi dang phat
static uint16_t packet_count = 0; //Goi thuong: dem so chu ky do da phat
static uint32_t secure_counter = 0; //Goi ma hoa: bo dem 32 bit, khong bao gio lap lai ke ca khi reset
static uint32_t secure_counter_limit = 0; //Gia tri lon nhat da danh truoc trong flash
static uint8_t own_address[ADVERTISING_CRYPTO_ADDRESS_LENGTH]; //Dia chi Bluetooth cua board, dung trong nonce
static sensor_readings_t current_readings; //So do moi nhat, dung de nen khi phat goi ma hoa
static bool secure_packet_valid = false; //secure_data da duoc ma hoa it nhat 1 lan
static uint8_t replay_data[SECURE_PACKET_LENGTH]; //Ban sao 1 goi ma hoa cu, gia lap ke tan cong da ghi lai goi
static bool replay_saved = false; //Da co goi cu de phat lai chua
static uint8_t attack_data[SECURE_PACKET_LENGTH]; //Goi dang dung de thu tan cong
static uint32_t attack_cycles_remaining = 0; //So chu ky do con phat goi tan cong

static uint8_t plain_data[] = { //Goi thuong 31 byte (Cau 1)
  0x02, 0x01, 0x06, //Flags: dai 2, loai 0x01, gia tri 0x06 (LE General Discoverable, khong ho tro BR/EDR)
  0x0C, 0x09, 'S', 'e', 'n', 's', 'o', 'r', ' ', 'N', 'o', 'd', 'e', //Ten day du: dai 12, loai 0x09, 11 ky tu
  0x0E, 0xFF, //Manufacturer data: dai 14, loai 0xFF
  (uint8_t)(COMPANY_IDENTIFIER&0xFF), (uint8_t)(COMPANY_IDENTIFIER>>8), //Ma cong ty, byte thap truoc (little-endian)
  0x00, //Co trang thai cam bien: bit 0 DHT22, bit 1 AHT20
  0x00, 0x00, //Nhiet do DHT22 x10, int16 little-endian
  0x00, 0x00, //Do am DHT22 x10, uint16 little-endian
  0x00, 0x00, //Nhiet do AHT20 x10, int16 little-endian
  0x00, 0x00, //Do am AHT20 x10, uint16 little-endian
  0x00, 0x00 //Bo dem chu ky do, uint16 little-endian
};

static uint8_t secure_data[] = { //Goi ma hoa 31 byte (Cau 3)
  0x02, 0x01, 0x06, //Flags
  0x08, 0x09, 'S', 'e', 'n', 's', 'o', 'r', 'S', //Ten day du: dai 8, loai 0x09, 7 ky tu "SensorS"
  0x12, 0xFF, //Manufacturer data: dai 18, loai 0xFF
  (uint8_t)(COMPANY_IDENTIFIER&0xFF), (uint8_t)(COMPANY_IDENTIFIER>>8), //Ma cong ty
  SECURE_HEADER, //Header goi ma hoa
  0x00, 0x00, 0x00, 0x00, //Bo dem 32 bit little-endian, de ro de ben nhan tao nonce
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, //6 byte ban ma (so do da nen)
  0x00, 0x00, 0x00, 0x00 //4 byte tag xac thuc
};

static void put_uint16(uint32_t index, uint16_t value){ //Ghi so 16 bit vao goi thuong theo kieu little-endian
  plain_data[index] = (uint8_t)(value&0xFF); //Byte thap
  plain_data[index + 1] = (uint8_t)(value>>8); //Byte cao
} //Het ham put_uint16

static uint32_t milliseconds_to_units(uint32_t interval_milliseconds){ //Doi ms sang don vi 0.625 ms cua BLE
  return interval_milliseconds*8/5; //1 ms = 1.6 don vi = 8/5
} //Het ham milliseconds_to_units

static void reserve_secure_counter(void){ //Danh truoc 1000 gia tri bo dem va ghi gioi han vao flash
  secure_counter_limit = secure_counter + SECURE_COUNTER_RESERVE; //Gioi han moi
  nvm3_writeData(nvm3_defaultHandle, SECURE_COUNTER_KEY, &secure_counter_limit, sizeof(secure_counter_limit)); //Sau reset se bat dau tu gioi han nay, khong dung lai gia tri cu
} //Het ham reserve_secure_counter

void ble_advertising_init(void){
  uint32_t stored_limit; //Gioi han doc tu flash

  if (nvm3_readData(nvm3_defaultHandle, SECURE_COUNTER_KEY, &stored_limit, sizeof(stored_limit))==ECODE_NVM3_OK){ //Da tung chay
    secure_counter = stored_limit; //Bat dau tu gioi han cu, lon hon moi gia tri da phat truoc khi reset
  } else {
    secure_counter = 0; //Lan dau chay
  } //Het kiem tra doc flash
  reserve_secure_counter(); //Danh truoc khoang moi
} //Het ham ble_advertising_init

static const uint8_t *active_packet(uint32_t *length){ //Tra ve goi cua che do hien tai va do dai
  if (advertising_mode==ADVERTISING_MODE_SECURE){
    *length = sizeof(secure_data);
    return secure_data;
  } //Het kiem tra che do
  *length = sizeof(plain_data);
  return plain_data;
} //Het ham active_packet

static bool build_secure_packet(void){ //Nen, tang bo dem, ma hoa vao secure_data
  uint8_t packed[SENSOR_PACKET_PACKED_LENGTH]; //So do da nen
  uint8_t nonce[ADVERTISING_CRYPTO_NONCE_LENGTH]; //Nonce cua lan ma hoa nay

  if (secure_packet_valid && ((secure_counter%REPLAY_SNAPSHOT_INTERVAL)==0)){ //Luu goi hien tai truoc khi tao goi moi, nen goi luu luon cu hon goi dang phat
    memcpy(replay_data, secure_data, sizeof(replay_data)); //Giong ke tan cong thu lai 1 goi that
    replay_saved = true;
  } //Het kiem tra luu goi cu
  secure_counter++; //Moi goi 1 gia tri moi: khong bao gio ma hoa 2 noi dung khac nhau voi cung nonce
  if (secure_counter>=secure_counter_limit){ //Da dung het khoang danh truoc
    reserve_secure_counter(); //Ghi khoang moi vao flash
  } //Het kiem tra khoang
  secure_data[SECURE_COUNTER_INDEX] = (uint8_t)(secure_counter&0xFF); //Ghi bo dem dang ro
  secure_data[SECURE_COUNTER_INDEX + 1] = (uint8_t)((secure_counter>>8)&0xFF);
  secure_data[SECURE_COUNTER_INDEX + 2] = (uint8_t)((secure_counter>>16)&0xFF);
  secure_data[SECURE_COUNTER_INDEX + 3] = (uint8_t)((secure_counter>>24)&0xFF);
  sensor_packet_pack(&current_readings, packed); //9 byte so do nen con 6 byte
  advertising_crypto_build_nonce(own_address, secure_counter, nonce); //Dia chi + bo dem + "SEC"
  if (advertising_crypto_encrypt(nonce, &secure_data[SECURE_ADDITIONAL_DATA_INDEX], SECURE_ADDITIONAL_DATA_LENGTH, packed, sizeof(packed), &secure_data[SECURE_CIPHERTEXT_INDEX])!=SL_STATUS_OK){ //Ban ma + tag ghi thang vao goi
    return false;
  } //Het kiem tra ma hoa
  secure_packet_valid = true;
  return true;
} //Het ham build_secure_packet

void ble_advertising_start(void){
  sl_status_t status; //Ket qua goi ham BLE
  uint32_t interval_units = milliseconds_to_units(advertising_interval_milliseconds); //Chu ky theo don vi 0.625 ms
  bd_addr address; //Dia chi Bluetooth cua board
  uint8_t address_type; //Loai dia chi (public hoac random)
  const uint8_t *packet; //Goi dang dung
  uint32_t length; //Do dai goi

  status = sl_bt_system_get_identity_address(&address, &address_type); //Lay dia chi de tao nonce
  app_assert_status(status);
  memcpy(own_address, address.addr, sizeof(own_address)); //Thu tu byte giong dia chi client nhan duoc khi quet
  if (advertising_mode==ADVERTISING_MODE_SECURE){ //Che do ma hoa: tao goi hop le ngay tu dau, khong phat goi toan so 0
    build_secure_packet(); //Luc nay chua co so do, 2 bit hop le = 0
  } //Het kiem tra che do
  status = sl_bt_advertiser_create_set(&advertising_set_handle); //Tao advertising set
  app_assert_status(status);
  status = sl_bt_advertiser_set_timing(advertising_set_handle, interval_units, interval_units, 0, 0); //min = max = chu ky, quang ba mai mai
  app_assert_status(status);
  packet = active_packet(&length); //Goi cua che do hien tai
  status = sl_bt_legacy_advertiser_set_data(advertising_set_handle, sl_bt_advertiser_advertising_data_packet, length, packet); //Nap goi
  app_assert_status(status);
  status = sl_bt_legacy_advertiser_start(advertising_set_handle, sl_bt_legacy_advertiser_non_connectable); //Chi quang ba, khong cho ket noi
  app_assert_status(status);
  advertising_started = true; //Danh dau da quang ba
} //Het ham ble_advertising_start

void ble_advertising_set_mode(advertising_mode_t mode){
  advertising_mode = mode; //Goi moi se duoc dung o lan commit tiep theo (toi da 1 chu ky do)
} //Het ham ble_advertising_set_mode

void ble_advertising_set_dht22(bool valid, int16_t temperature_tenths, uint16_t humidity_tenths){
  current_readings.dht22_valid = valid; //Luu cho goi ma hoa
  if (valid){ //Co so do moi
    current_readings.dht22_temperature_tenths = temperature_tenths;
    current_readings.dht22_humidity_tenths = humidity_tenths;
    plain_data[SENSOR_FLAGS_INDEX] |= SENSOR_FLAG_DHT22_VALID; //Bat bit hop le trong goi thuong
    put_uint16(DHT22_TEMPERATURE_INDEX, (uint16_t)temperature_tenths); //So am giu nguyen dang bu 2
    put_uint16(DHT22_HUMIDITY_INDEX, humidity_tenths);
  } else {
    plain_data[SENSOR_FLAGS_INDEX] &= (uint8_t)~SENSOR_FLAG_DHT22_VALID; //Tat bit hop le, ben nhan bo qua 4 byte DHT22
  } //Het kiem tra hop le
} //Het ham ble_advertising_set_dht22

void ble_advertising_set_aht20(bool valid, int16_t temperature_tenths, uint16_t humidity_tenths){
  current_readings.aht20_valid = valid; //Luu cho goi ma hoa
  if (valid){ //Co so do moi
    current_readings.aht20_temperature_tenths = temperature_tenths;
    current_readings.aht20_humidity_tenths = humidity_tenths;
    plain_data[SENSOR_FLAGS_INDEX] |= SENSOR_FLAG_AHT20_VALID; //Bat bit hop le trong goi thuong
    put_uint16(AHT20_TEMPERATURE_INDEX, (uint16_t)temperature_tenths); //So am giu nguyen dang bu 2
    put_uint16(AHT20_HUMIDITY_INDEX, humidity_tenths);
  } else {
    plain_data[SENSOR_FLAGS_INDEX] &= (uint8_t)~SENSOR_FLAG_AHT20_VALID; //Tat bit hop le, ben nhan bo qua 4 byte AHT20
  } //Het kiem tra hop le
} //Het ham ble_advertising_set_aht20

void ble_advertising_commit(void){
  sl_status_t status; //Ket qua goi ham BLE
  const uint8_t *packet; //Goi se phat
  uint32_t length; //Do dai goi

  packet_count++; //Goi thuong: moi chu ky do tang 1 lan
  put_uint16(COUNT_INDEX, packet_count); //Ghi bo dem goi thuong
  if (!advertising_started){ //Stack chua boot, chua co dia chi va advertising set
    return;
  } //Het kiem tra da quang ba
  if (attack_cycles_remaining>0){ //Dang thu tan cong: phat goi gia hoac goi cu thay cho goi that
    attack_cycles_remaining--;
    packet = attack_data;
    length = sizeof(attack_data);
  } else {
    if ((advertising_mode==ADVERTISING_MODE_SECURE) && (!build_secure_packet())){ //Ma hoa loi
      return; //Giu goi cu, khong phat goi sai
    } //Het kiem tra tao goi ma hoa
    packet = active_packet(&length); //Goi cua che do hien tai
  } //Het kiem tra thu tan cong
  status = sl_bt_legacy_advertiser_set_data(advertising_set_handle, sl_bt_advertiser_advertising_data_packet, length, packet); //Nap goi moi, dang quang ba van nap duoc
  app_assert_status(status);
} //Het ham ble_advertising_commit

sl_status_t ble_advertising_start_attack_test(bool forged){
  uint32_t fake_counter = secure_counter + ATTACK_COUNTER_OFFSET; //Bo dem cua goi gia

  if ((advertising_mode!=ADVERTISING_MODE_SECURE) || (!secure_packet_valid)){ //Chi thu duoc khi dang phat goi ma hoa
    return SL_STATUS_INVALID_STATE;
  } //Het kiem tra che do
  if (forged){ //Goi gia: sua goi that ma khong co khoa de tinh lai tag
    memcpy(attack_data, secure_data, sizeof(attack_data));
    attack_data[SECURE_COUNTER_INDEX] = (uint8_t)(fake_counter&0xFF); //Doi bo dem, client se tao nonce khac nen tag sai
    attack_data[SECURE_COUNTER_INDEX + 1] = (uint8_t)((fake_counter>>8)&0xFF);
    attack_data[SECURE_COUNTER_INDEX + 2] = (uint8_t)((fake_counter>>16)&0xFF);
    attack_data[SECURE_COUNTER_INDEX + 3] = (uint8_t)((fake_counter>>24)&0xFF);
    attack_data[SECURE_CIPHERTEXT_INDEX] ^= 0x01; //Lat them 1 bit ban ma, gia lap sua so do
  } else { //Phat lai: dung nguyen 1 goi that da ghi tu truoc
    if (!replay_saved){ //Chua du 5 goi ma hoa
      return SL_STATUS_NOT_READY;
    } //Het kiem tra goi cu
    memcpy(attack_data, replay_data, sizeof(attack_data));
  } //Het phan loai tan cong
  attack_cycles_remaining = ATTACK_CYCLES; //Bat dau tu chu ky do tiep theo
  return SL_STATUS_OK;
} //Het ham ble_advertising_start_attack_test

sl_status_t ble_advertising_set_interval(uint32_t interval_milliseconds){
  sl_status_t status; //Ket qua goi ham BLE
  uint32_t interval_units; //Chu ky theo don vi 0.625 ms

  if ((interval_milliseconds<BLE_ADVERTISING_INTERVAL_MINIMUM_MILLISECONDS) || (interval_milliseconds>BLE_ADVERTISING_INTERVAL_MAXIMUM_MILLISECONDS)){ //Ngoai pham vi cho phep
    return SL_STATUS_INVALID_PARAMETER;
  } //Het kiem tra pham vi
  advertising_interval_milliseconds = interval_milliseconds; //Luu chu ky moi
  if (!advertising_started){ //Chua quang ba thi ble_advertising_start se dung gia tri moi
    return SL_STATUS_OK;
  } //Het kiem tra da quang ba
  interval_units = milliseconds_to_units(interval_milliseconds);
  status = sl_bt_advertiser_stop(advertising_set_handle); //Phai dung quang ba, timing moi chi co hieu luc khi start lai
  if (status!=SL_STATUS_OK){
    return status;
  } //Het kiem tra dung
  status = sl_bt_advertiser_set_timing(advertising_set_handle, interval_units, interval_units, 0, 0); //Dat chu ky moi
  if (status!=SL_STATUS_OK){
    return status;
  } //Het kiem tra dat chu ky
  return sl_bt_legacy_advertiser_start(advertising_set_handle, sl_bt_legacy_advertiser_non_connectable); //Quang ba lai voi chu ky moi
} //Het ham ble_advertising_set_interval

uint32_t ble_advertising_get_interval(void){
  return advertising_interval_milliseconds;
} //Het ham ble_advertising_get_interval
