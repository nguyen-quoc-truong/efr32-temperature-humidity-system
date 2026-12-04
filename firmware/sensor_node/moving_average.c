#include "moving_average.h"

void moving_average_init(moving_average_t *filter, uint32_t window){
  uint32_t i; //Bien dem

  if (window<1){ //Gioi han duoi, 1 la khong loc
    window = 1;
  }
  if (window>MOVING_AVERAGE_MAXIMUM_WINDOW){ //Gioi han tren theo kich thuoc bo dem
    window = MOVING_AVERAGE_MAXIMUM_WINDOW;
  }
  filter->window = window;
  filter->count = 0; //Chua co mau nao
  filter->index = 0;
  filter->sum = 0;
  for (i = 0; i<MOVING_AVERAGE_MAXIMUM_WINDOW; i++){ //Xoa bo dem
    filter->samples[i] = 0;
  }
}

int32_t moving_average_add(moving_average_t *filter, int32_t sample){
  int32_t half; //Nua so mau, dung de lam tron

  if (filter->count==filter->window){ //Bo dem da day
    filter->sum -= filter->samples[filter->index]; //Bo mau cu nhat ra khoi tong
  } else {
    filter->count++; //Chua day thi tang so mau
  }
  filter->samples[filter->index] = sample; //Ghi de mau moi vao cho mau cu nhat
  filter->sum += sample; //Cong mau moi vao tong
  filter->index++; //Dich vi tri ghi
  if (filter->index==filter->window){ //Het bo dem thi quay ve dau (bo dem vong)
    filter->index = 0;
  }
  half = (int32_t)(filter->count/2);
  if (filter->sum<0){ //Lam tron ve phia xa so 0 cho ca so am
    return (filter->sum - half)/(int32_t)filter->count;
  }
  return (filter->sum + half)/(int32_t)filter->count; //Chia lay trung binh co lam tron, vi du 25.25 thanh 25.3
}
