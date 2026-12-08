#ifndef SECURE_RECEIVER_H //Chong include file nay 2 lan
#define SECURE_RECEIVER_H
#include <stdbool.h> //Kieu bool
#include <stdint.h> //Kieu uint8_t, uint32_t
#include "sensor_packet.h" //SENSOR_PACKET_PACKED_LENGTH
#include "advertising_crypto.h" //ADVERTISING_CRYPTO_ADDRESS_LENGTH
typedef enum{
  SECURE_RECEIVER_ACCEPTED, //Goi that, bo dem moi: chuyen tiep vao mesh
  SECURE_RECEIVER_NOT_SENSOR, //Khong phai goi ma hoa cua sensor node: bo qua im lang
  SECURE_RECEIVER_DUPLICATE, //Goi da nhan roi (sensor phat lai cung goi moi chu ky quang ba): bo qua im lang
  SECURE_RECEIVER_REPLAY, //Goi that nhung bo dem cu: tan cong phat lai
  SECURE_RECEIVER_FORGED //Sai tag: goi gia mao hoac bi sua
} secure_receiver_result_t; //Ket qua xu ly 1 goi quang ba
typedef struct{
  uint32_t accepted_count; //So goi hop le da chuyen tiep
  uint32_t replay_count; //So goi phat lai bi chan
  uint32_t forged_count; //So goi gia mao bi chan
} secure_receiver_statistics_t; //Thong ke de in log va bao cao
bool secure_receiver_init(void); //Nap khoa AES va chay self test, tra ve true neu ma hoa hoat dong dung
secure_receiver_result_t secure_receiver_process(const uint8_t address[ADVERTISING_CRYPTO_ADDRESS_LENGTH], const uint8_t *data, uint8_t length, uint8_t packed[SENSOR_PACKET_PACKED_LENGTH], uint32_t *counter); //Tim, giai ma va kiem tra 1 goi quang ba
void secure_receiver_clear_saved_state(void); //Xoa bo dem da luu trong flash, goi khi factory reset
const secure_receiver_statistics_t *secure_receiver_get_statistics(void); //Tra ve thong ke hien tai
#endif
