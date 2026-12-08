#include <string.h> //Ham memcpy, memcmp, memset
#include "nvm3_default.h" //Luu bo dem goi hop le gan nhat vao flash
#include "secure_receiver.h"

#define AD_TYPE_MANUFACTURER_DATA 0xFF //Loai AD structure chua du lieu nha san xuat
#define SECURE_MANUFACTURER_LENGTH 18 //Byte do dai cua AD structure: 1 loai + 2 company + 1 header + 4 bo dem + 6 ban ma + 4 tag
#define COMPANY_IDENTIFIER 0xFFFF //Ma cong ty giong sensor node
#define SECURE_HEADER 0x81 //Header goi ma hoa giong sensor node
#define ADDITIONAL_DATA_LENGTH 7 //Company 2 + header 1 + bo dem 4: duoc xac thuc nhung khong ma hoa
#define HEADER_OFFSET 2 //Vi tri header tinh tu byte dau cua company
#define COUNTER_OFFSET 3 //Vi tri byte thap bo dem tinh tu byte dau cua company
#define CIPHERTEXT_OFFSET 7 //Vi tri ban ma tinh tu byte dau cua company
#define CIPHERTEXT_LENGTH (SENSOR_PACKET_PACKED_LENGTH + ADVERTISING_CRYPTO_TAG_LENGTH) //6 byte ban ma + 4 byte tag
#define REPLAY_STATE_KEY 0x01002 //Khoa NVM3 luu dia chi va bo dem goi hop le gan nhat (vung khoa cua ung dung, khong trung stack)
#define REPLAY_STATE_SAVE_INTERVAL 10 //Cu 10 goi hop le moi ghi flash 1 lan, giam mon flash

typedef struct{
  uint8_t address[ADVERTISING_CRYPTO_ADDRESS_LENGTH]; //Dia chi sensor node
  uint32_t counter; //Bo dem goi hop le da luu
} replay_state_t; //Trang thai chong phat lai luu trong flash

static uint8_t last_address[ADVERTISING_CRYPTO_ADDRESS_LENGTH]; //Dia chi sensor node cua goi hop le gan nhat
static uint32_t last_counter = 0; //Bo dem cua goi hop le gan nhat
static bool has_last_counter = false; //Da nhan goi hop le nao chua
static secure_receiver_statistics_t statistics; //Thong ke goi
static uint32_t saved_counter = 0; //Bo dem da ghi vao flash lan gan nhat

static void save_replay_state(void){ //Ghi dia chi va bo dem hien tai vao flash
  replay_state_t state; //Du lieu se ghi

  memset(&state, 0, sizeof(state)); //Xoa ca byte dem trong struct
  memcpy(state.address, last_address, sizeof(state.address));
  state.counter = last_counter;
  if (nvm3_writeData(nvm3_defaultHandle, REPLAY_STATE_KEY, &state, sizeof(state))==ECODE_NVM3_OK){ //Ghi thanh cong
    saved_counter = last_counter; //Moc cho lan ghi tiep theo
  } //Het kiem tra ghi
} //Het ham save_replay_state

static void load_replay_state(void){ //Doc trang thai da luu, giu chong phat lai ca khi client khoi dong lai
  replay_state_t state; //Du lieu doc duoc

  if (nvm3_readData(nvm3_defaultHandle, REPLAY_STATE_KEY, &state, sizeof(state))!=ECODE_NVM3_OK){ //Lan dau chay hoac vua factory reset
    return;
  } //Het kiem tra doc
  memcpy(last_address, state.address, sizeof(last_address));
  last_counter = state.counter; //Goi co bo dem nho hon hoac bang gia tri nay bi coi la phat lai
  saved_counter = state.counter;
  has_last_counter = true;
} //Het ham load_replay_state

static const uint8_t *find_secure_data(const uint8_t *data, uint8_t length){ //Duyet cac AD structure, tra ve con tro toi byte company cua goi ma hoa hoac NULL
  uint8_t index = 0; //Vi tri AD structure dang xet
  uint8_t field_length; //Do dai AD structure (khong tinh chinh byte nay)

  while ((uint16_t)index + 1<length){ //Can it nhat byte do dai va byte loai
    field_length = data[index]; //Byte dau la do dai
    if ((field_length==0) || ((uint16_t)index + field_length>=length)){ //Do dai 0 hoac vuot qua cuoi goi: goi hong
      return NULL;
    } //Het kiem tra do dai
    if ((data[index + 1]==AD_TYPE_MANUFACTURER_DATA) && (field_length==SECURE_MANUFACTURER_LENGTH)){ //Dung loai va dung do dai goi ma hoa
      const uint8_t *company = &data[index + 2]; //Byte dau cua company
      if ((company[0]==(COMPANY_IDENTIFIER&0xFF)) && (company[1]==(COMPANY_IDENTIFIER>>8)) && (company[HEADER_OFFSET]==SECURE_HEADER)){ //Dung company va header
        return company;
      } //Het kiem tra company va header
    } //Het kiem tra loai
    index += field_length + 1; //Sang AD structure tiep theo
  } //Het vong duyet
  return NULL; //Khong co goi ma hoa
} //Het ham find_secure_data

bool secure_receiver_init(void){
  memset(&statistics, 0, sizeof(statistics)); //Xoa thong ke
  has_last_counter = false; //Chua nhan goi nao
  load_replay_state(); //Khoi phuc bo dem tu flash neu co
  if (advertising_crypto_init()!=SL_STATUS_OK){ //Nap khoa AES vao PSA
    return false;
  } //Het kiem tra nap khoa
  return advertising_crypto_self_test(); //Ma hoa vector mau, phai ra dung ket qua tinh tren may tinh
} //Het ham secure_receiver_init

secure_receiver_result_t secure_receiver_process(const uint8_t address[ADVERTISING_CRYPTO_ADDRESS_LENGTH], const uint8_t *data, uint8_t length, uint8_t packed[SENSOR_PACKET_PACKED_LENGTH], uint32_t *counter){
  const uint8_t *company; //Byte dau cua phan company trong goi
  uint8_t nonce[ADVERTISING_CRYPTO_NONCE_LENGTH]; //Nonce dung lai giong ben sensor node
  sl_status_t status; //Ket qua giai ma
  bool same_sensor; //Goi den tu cung sensor node voi goi hop le truoc

  company = find_secure_data(data, length); //Tim goi ma hoa
  if (company==NULL){ //Thiet bi BLE khac hoac goi thuong
    return SECURE_RECEIVER_NOT_SENSOR;
  } //Het kiem tra goi ma hoa
  *counter = (uint32_t)company[COUNTER_OFFSET] | ((uint32_t)company[COUNTER_OFFSET + 1]<<8) | ((uint32_t)company[COUNTER_OFFSET + 2]<<16) | ((uint32_t)company[COUNTER_OFFSET + 3]<<24); //Bo dem little-endian
  same_sensor = has_last_counter && (memcmp(address, last_address, ADVERTISING_CRYPTO_ADDRESS_LENGTH)==0); //Cung dia chi voi goi hop le truoc
  if (same_sensor && (*counter==last_counter)){ //Sensor phat lai cung goi trong luc cho chu ky do moi, va moi goi den tren 3 kenh quang ba
    return SECURE_RECEIVER_DUPLICATE; //Bo qua ma khong can giai ma, tiet kiem thoi gian xu ly
  } //Het kiem tra trung
  advertising_crypto_build_nonce(address, *counter, nonce); //Nonce = dia chi vua quet + bo dem + "SEC"
  status = advertising_crypto_decrypt(nonce, company, ADDITIONAL_DATA_LENGTH, &company[CIPHERTEXT_OFFSET], CIPHERTEXT_LENGTH, packed); //Giai ma va kiem tag, tag tinh ca tren company, header, bo dem
  if (status!=SL_STATUS_OK){ //Tag sai: sai khoa, bi sua 1 bit, hoac doi dia chi
    statistics.forged_count++;
    return SECURE_RECEIVER_FORGED;
  } //Het kiem tra tag
  if (same_sensor && (*counter<last_counter)){ //Goi that nhung cu hon goi da nhan: ke tan cong ghi lai roi phat lai
    statistics.replay_count++;
    return SECURE_RECEIVER_REPLAY;
  } //Het kiem tra phat lai
  memcpy(last_address, address, ADVERTISING_CRYPTO_ADDRESS_LENGTH); //Nho sensor node va bo dem moi nhat
  last_counter = *counter;
  has_last_counter = true;
  if ((!same_sensor) || ((last_counter - saved_counter)>=REPLAY_STATE_SAVE_INTERVAL)){ //Sensor moi hoac da du 10 goi tu lan ghi truoc
    save_replay_state(); //Ghi flash
  } //Het kiem tra ghi flash
  statistics.accepted_count++;
  return SECURE_RECEIVER_ACCEPTED;
} //Het ham secure_receiver_process

void secure_receiver_clear_saved_state(void){
  nvm3_deleteObject(nvm3_defaultHandle, REPLAY_STATE_KEY); //Xoa trang thai trong flash, goi khi factory reset
  has_last_counter = false; //Goi hop le tiep theo duoc nhan lam moc moi
} //Het ham secure_receiver_clear_saved_state

const secure_receiver_statistics_t *secure_receiver_get_statistics(void){
  return &statistics;
} //Het ham secure_receiver_get_statistics
