#ifndef MESH_GATEWAY_H //Chong include file nay 2 lan
#define MESH_GATEWAY_H
#include <stdbool.h> //Kieu bool
#include <stdint.h> //Kieu uint8_t, uint16_t, uint32_t
#include "sensor_packet.h" //Kieu sensor_readings_t
#define MESH_GATEWAY_PING_PERIOD_MILLISECONDS 10000 //Moi 10 s ping client 1 lan va bao thong ke len PC
#define MESH_GATEWAY_PING_LENGTH 2 //Ping mang 2 byte so thu tu
typedef struct{
  uint32_t received_count; //So goi so do hop le da nhan qua mesh
  uint32_t lost_count; //So goi bi mat, tinh tu khoang trong cua bo dem sensor node
  uint32_t duplicate_count; //So goi trung hoac den tre bi bo
  uint32_t relayed_count; //So goi da di qua it nhat 1 node relay
  uint32_t restart_count; //So lan sensor node khoi dong lai (bo dem nhay xa)
  uint32_t invalid_count; //So goi sai do dai hoac sai phien ban nen
  uint32_t ping_sent_count; //So lan ping da gui
  uint32_t ping_received_count; //So lan ping co tra loi
  uint32_t last_round_trip_milliseconds; //Thoi gian khu hoi cua lan ping gan nhat
  uint32_t total_round_trip_milliseconds; //Tong thoi gian khu hoi, de tinh trung binh
} mesh_gateway_statistics_t; //Thong ke duong truyen mesh
void mesh_gateway_init(void); //Xoa thong ke, bao PC server da khoi dong
bool mesh_gateway_handle_message(uint8_t opcode, const uint8_t *data, uint8_t length, uint8_t nonrelayed); //Xu ly ban tin cua Cau 3, tra ve true neu da xu ly
void mesh_gateway_prepare_ping(uint8_t payload[MESH_GATEWAY_PING_LENGTH]); //Tao goi ping moi va bat dau do thoi gian
void mesh_gateway_send_statistics(void); //Gui dong $MESH,... len PC
uint32_t mesh_gateway_get_loss_tenths(void); //Ti le mat goi nhan 10, vi du 24 la 2.4 %
bool mesh_gateway_get_latest_readings(sensor_readings_t *readings); //So do moi nhat, false neu chua nhan goi nao
const mesh_gateway_statistics_t *mesh_gateway_get_statistics(void); //Tra ve thong ke hien tai
#endif
