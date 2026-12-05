#ifndef ADVERTISING_CRYPTO_H //Chong include file nay 2 lan
#define ADVERTISING_CRYPTO_H
#include <stdbool.h> //Kieu bool
#include <stddef.h> //Kieu size_t
#include <stdint.h> //Kieu uint8_t, uint32_t
#include "sl_status.h" //Kieu sl_status_t
#define ADVERTISING_CRYPTO_ADDRESS_LENGTH 6 //Dia chi Bluetooth 6 byte
#define ADVERTISING_CRYPTO_NONCE_LENGTH 13 //Nonce cua AES-CCM dai 13 byte
#define ADVERTISING_CRYPTO_TAG_LENGTH 4 //Ma xac thuc rut gon 4 byte cho vua goi quang ba
sl_status_t advertising_crypto_init(void); //Khoi tao PSA Crypto va nap khoa AES
void advertising_crypto_build_nonce(const uint8_t address[ADVERTISING_CRYPTO_ADDRESS_LENGTH], uint32_t counter, uint8_t nonce[ADVERTISING_CRYPTO_NONCE_LENGTH]); //Nonce = dia chi + bo dem + "SEC"
sl_status_t advertising_crypto_encrypt(const uint8_t nonce[ADVERTISING_CRYPTO_NONCE_LENGTH], const uint8_t *additional_data, size_t additional_length, const uint8_t *plaintext, size_t plaintext_length, uint8_t *output); //output = ban ma (plaintext_length byte) + tag (4 byte)
sl_status_t advertising_crypto_decrypt(const uint8_t nonce[ADVERTISING_CRYPTO_NONCE_LENGTH], const uint8_t *additional_data, size_t additional_length, const uint8_t *input, size_t input_length, uint8_t *plaintext); //input = ban ma + tag; sai tag tra ve SL_STATUS_INVALID_SIGNATURE
bool advertising_crypto_self_test(void); //Ma hoa 1 vector mau va so voi ket qua tinh san tren may tinh
#endif
