#include <string.h> //Ham memcpy, memcmp
#include "psa/crypto.h" //PSA Crypto API: psa_aead_encrypt, psa_aead_decrypt
#include "security_configuration.h" //Khoa va hau to nonce
#include "advertising_crypto.h"

#define AEAD_ALGORITHM PSA_ALG_AEAD_WITH_SHORTENED_TAG(PSA_ALG_CCM, ADVERTISING_CRYPTO_TAG_LENGTH) //AES-CCM voi tag 4 byte

static psa_key_id_t key_identifier = 0; //Khoa da nap vao PSA, 0 la chua nap

sl_status_t advertising_crypto_init(void){
  const uint8_t key[16] = SECURITY_ADVERTISING_KEY; //Khoa AES-128
  psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT; //Thuoc tinh khoa

  if (psa_crypto_init()!=PSA_SUCCESS){ //Goi nhieu lan van an toan (stack Bluetooth co the da goi)
    return SL_STATUS_FAIL;
  } //Het kiem tra khoi tao
  if (key_identifier!=0){ //Da nap khoa roi
    return SL_STATUS_OK;
  } //Het kiem tra da nap
  psa_set_key_type(&attributes, PSA_KEY_TYPE_AES); //Khoa AES
  psa_set_key_bits(&attributes, 128); //128 bit
  psa_set_key_usage_flags(&attributes, PSA_KEY_USAGE_ENCRYPT | PSA_KEY_USAGE_DECRYPT); //Dung de ma hoa va giai ma
  psa_set_key_algorithm(&attributes, AEAD_ALGORITHM); //Chi dung voi AES-CCM tag 4 byte
  psa_set_key_lifetime(&attributes, PSA_KEY_LIFETIME_VOLATILE); //Khoa nam trong RAM, nap lai moi lan khoi dong
  if (psa_import_key(&attributes, key, sizeof(key), &key_identifier)!=PSA_SUCCESS){ //Nap khoa vao PSA
    key_identifier = 0;
    return SL_STATUS_FAIL;
  } //Het kiem tra nap khoa
  return SL_STATUS_OK;
} //Het ham advertising_crypto_init

void advertising_crypto_build_nonce(const uint8_t address[ADVERTISING_CRYPTO_ADDRESS_LENGTH], uint32_t counter, uint8_t nonce[ADVERTISING_CRYPTO_NONCE_LENGTH]){
  const uint8_t suffix[3] = SECURITY_NONCE_SUFFIX; //"SEC"

  memcpy(nonce, address, ADVERTISING_CRYPTO_ADDRESS_LENGTH); //Byte 0-5: dia chi Bluetooth cua sensor node, moi thiet bi 1 nonce rieng
  nonce[6] = (uint8_t)(counter&0xFF); //Byte 6-9: bo dem 32 bit, little-endian, khong bao gio lap lai
  nonce[7] = (uint8_t)((counter>>8)&0xFF);
  nonce[8] = (uint8_t)((counter>>16)&0xFF);
  nonce[9] = (uint8_t)((counter>>24)&0xFF);
  memcpy(&nonce[10], suffix, sizeof(suffix)); //Byte 10-12: hang so
} //Het ham advertising_crypto_build_nonce

sl_status_t advertising_crypto_encrypt(const uint8_t nonce[ADVERTISING_CRYPTO_NONCE_LENGTH], const uint8_t *additional_data, size_t additional_length, const uint8_t *plaintext, size_t plaintext_length, uint8_t *output){
  size_t output_length; //So byte ghi ra thuc te

  if (key_identifier==0){ //Chua khoi tao
    return SL_STATUS_NOT_INITIALIZED;
  } //Het kiem tra khoi tao
  if (psa_aead_encrypt(key_identifier, AEAD_ALGORITHM, nonce, ADVERTISING_CRYPTO_NONCE_LENGTH, additional_data, additional_length, plaintext, plaintext_length, output, plaintext_length + ADVERTISING_CRYPTO_TAG_LENGTH, &output_length)!=PSA_SUCCESS){ //Ma hoa va tinh tag
    return SL_STATUS_FAIL;
  } //Het kiem tra ma hoa
  return SL_STATUS_OK;
} //Het ham advertising_crypto_encrypt

sl_status_t advertising_crypto_decrypt(const uint8_t nonce[ADVERTISING_CRYPTO_NONCE_LENGTH], const uint8_t *additional_data, size_t additional_length, const uint8_t *input, size_t input_length, uint8_t *plaintext){
  size_t plaintext_length; //So byte giai ma duoc
  psa_status_t status; //Ket qua PSA

  if (key_identifier==0){ //Chua khoi tao
    return SL_STATUS_NOT_INITIALIZED;
  } //Het kiem tra khoi tao
  if (input_length<ADVERTISING_CRYPTO_TAG_LENGTH){ //Ngan hon ca tag
    return SL_STATUS_INVALID_PARAMETER;
  } //Het kiem tra do dai
  status = psa_aead_decrypt(key_identifier, AEAD_ALGORITHM, nonce, ADVERTISING_CRYPTO_NONCE_LENGTH, additional_data, additional_length, input, input_length, plaintext, input_length - ADVERTISING_CRYPTO_TAG_LENGTH, &plaintext_length); //Giai ma va kiem tag
  if (status==PSA_ERROR_INVALID_SIGNATURE){ //Tag sai: goi gia mao hoac bi sua
    return SL_STATUS_INVALID_SIGNATURE;
  } //Het kiem tra tag
  if (status!=PSA_SUCCESS){
    return SL_STATUS_FAIL;
  } //Het kiem tra loi khac
  return SL_STATUS_OK;
} //Het ham advertising_crypto_decrypt

bool advertising_crypto_self_test(void){
  const uint8_t address[ADVERTISING_CRYPTO_ADDRESS_LENGTH] = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66}; //Dia chi mau
  const uint8_t additional_data[7] = {0xFF, 0xFF, 0x02, 0x07, 0x00, 0x00, 0x00}; //Du lieu xac thuc mau (company, header, counter = 7)
  const uint8_t plaintext[6] = {0x51, 0x00, 0x00, 0x00, 0x00, 0x00}; //Ban ro mau
  const uint8_t expected[10] = {0x7A, 0x4B, 0x3E, 0x98, 0x10, 0x62, 0x7E, 0x0D, 0x7E, 0xCA}; //Ket qua tinh bang thu vien cryptography cua Python
  uint8_t nonce[ADVERTISING_CRYPTO_NONCE_LENGTH]; //Nonce mau
  uint8_t output[10]; //Ban ma + tag
  uint8_t decrypted[6]; //Giai ma lai

  advertising_crypto_build_nonce(address, 7, nonce); //Bo dem = 7
  if (advertising_crypto_encrypt(nonce, additional_data, sizeof(additional_data), plaintext, sizeof(plaintext), output)!=SL_STATUS_OK){
    return false;
  } //Het kiem tra ma hoa
  if (memcmp(output, expected, sizeof(expected))!=0){ //Phai trung tung byte voi ket qua tren may tinh
    return false;
  } //Het so sanh ma hoa
  if (advertising_crypto_decrypt(nonce, additional_data, sizeof(additional_data), output, sizeof(output), decrypted)!=SL_STATUS_OK){
    return false;
  } //Het kiem tra giai ma
  if (memcmp(decrypted, plaintext, sizeof(plaintext))!=0){ //Giai ma phai ra dung ban ro ban dau
    return false;
  } //Het so sanh giai ma
  output[0] ^= 0x01; //Sua 1 bit de gia lap goi bi gia mao
  return advertising_crypto_decrypt(nonce, additional_data, sizeof(additional_data), output, sizeof(output), decrypted)==SL_STATUS_INVALID_SIGNATURE; //Goi bi sua phai bi tu choi
} //Het ham advertising_crypto_self_test
