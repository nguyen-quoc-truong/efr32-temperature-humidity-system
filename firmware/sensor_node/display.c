#include <stdio.h> //Ham snprintf
#include "display.h" //Khai bao cua module nay
#include "sl_board_control.h" //Ham sl_board_enable_display
#include "dmd.h" //Driver man hinh Memory LCD
#include "glib.h" //Thu vien ve chu va hinh

static GLIB_Context_t glib_context; //Trang thai ve: mau, font, bo dem

static void format_tenths(char *buffer, uint32_t size, int32_t value){ //Doi so nhan 10 thanh chuoi dang "25.3" hoac "-5.2"
  int32_t magnitude = value; //Gia tri tuyet doi
  const char *sign = ""; //Dau, mac dinh khong co

  if (value<0) { //So am
    sign = "-";
    magnitude = -value; //Doi sang duong de tach phan nguyen va phan le
  }
  snprintf(buffer, size, "%s%ld.%ld", sign, (long)(magnitude/10), (long)(magnitude%10)); //Phan nguyen chia 10, phan le du 10
}

void display_init(void){
  sl_board_enable_display(); //Keo chan DISP_ENABLE (PD04) len 1 de cap nguon cho LCD
  DMD_init(0); //Khoi tao driver man hinh Memory LCD
  GLIB_contextInit(&glib_context); //Khoi tao context ve
  glib_context.backgroundColor = White; //Nen trang
  glib_context.foregroundColor = Black; //Chu den
  GLIB_clear(&glib_context); //Xoa bo dem
  GLIB_setFont(&glib_context, (GLIB_Font_t *)&GLIB_FontNormal8x8); //Font 8x8, 16 ky tu moi dong
  GLIB_drawStringOnLine(&glib_context, "Sensor Node", 0, GLIB_ALIGN_CENTER, 0, 0, true); //Tieu de dong 0
  GLIB_drawStringOnLine(&glib_context, "Waiting data...", 5, GLIB_ALIGN_CENTER, 0, 0, true); //Cho lan do dau tien
  DMD_updateDisplay(); //Day noi dung bo dem ra man hinh
}

void display_show_measurement(int16_t temperature_tenths, uint16_t humidity_tenths, uint32_t period_milliseconds, uint32_t filter_window){
  char number[12]; //Chuoi so dang "25.3"
  char line[24]; //Chuoi 1 dong hien thi

  GLIB_clear(&glib_context); //Xoa noi dung cu
  GLIB_setFont(&glib_context, (GLIB_Font_t *)&GLIB_FontNormal8x8); //Font 8x8
  GLIB_drawStringOnLine(&glib_context, "Sensor Node", 0, GLIB_ALIGN_CENTER, 0, 0, true); //Tieu de dong 0

  format_tenths(number, sizeof(number), temperature_tenths); //Doi nhiet do ra chuoi
  snprintf(line, sizeof(line), "Temp: %s C", number); //Ghep thanh dong nhiet do
  GLIB_drawStringOnLine(&glib_context, line, 3, GLIB_ALIGN_LEFT, 5, 0, true); //Dong 3: nhiet do, le trai 5 diem anh

  format_tenths(number, sizeof(number), humidity_tenths); //Doi do am ra chuoi
  snprintf(line, sizeof(line), "Humi: %s %%", number); //%% de in ra dau %
  GLIB_drawStringOnLine(&glib_context, line, 5, GLIB_ALIGN_LEFT, 5, 0, true); //Dong 5: do am

  snprintf(line, sizeof(line), "Period: %lu ms", (unsigned long)period_milliseconds); //Chu ky doc cam bien
  GLIB_drawStringOnLine(&glib_context, line, 8, GLIB_ALIGN_LEFT, 5, 0, true); //Dong 8: chu ky doc

  snprintf(line, sizeof(line), "Filter: %lu", (unsigned long)filter_window); //So mau loc trung binh
  GLIB_drawStringOnLine(&glib_context, line, 9, GLIB_ALIGN_LEFT, 5, 0, true); //Dong 9: bo loc

  DMD_updateDisplay(); //Day bo dem ra man hinh
}

void display_show_error(const char *message){
  GLIB_setFont(&glib_context, (GLIB_Font_t *)&GLIB_FontNormal8x8); //Font 8x8
  GLIB_drawStringOnLine(&glib_context, "                ", 11, GLIB_ALIGN_LEFT, 0, 0, true); //Xoa dong 11 bang 16 dau cach
  GLIB_drawStringOnLine(&glib_context, message, 11, GLIB_ALIGN_LEFT, 5, 0, true); //Dong 11: thong bao loi, giu nguyen gia tri do cu
  DMD_updateDisplay(); //Day bo dem ra man hinh
}
