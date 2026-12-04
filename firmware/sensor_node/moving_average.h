#ifndef MOVING_AVERAGE_H //Chong include file nay 2 lan
#define MOVING_AVERAGE_H
#include <stdint.h> //Kieu int32_t, uint32_t
#define MOVING_AVERAGE_MAXIMUM_WINDOW 10 //So mau toi da trong cua so trung binh
typedef struct {
  int32_t samples[MOVING_AVERAGE_MAXIMUM_WINDOW]; //Bo dem vong chua cac mau gan nhat
  uint32_t window; //So mau lay trung binh, 1 la khong loc
  uint32_t count; //So mau dang co trong bo dem, toi da bang window
  uint32_t index; //Vi tri se ghi mau tiep theo
  int32_t sum; //Tong cac mau dang co, de khong phai cong lai moi lan
} moving_average_t; //Trang thai 1 bo loc trung binh truot
void moving_average_init(moving_average_t *filter, uint32_t window); //Xoa bo loc va dat so mau lay trung binh
int32_t moving_average_add(moving_average_t *filter, int32_t sample); //Them 1 mau moi, tra ve gia tri trung binh
#endif
