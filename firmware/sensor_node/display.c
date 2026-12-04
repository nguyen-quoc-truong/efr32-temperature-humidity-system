#include <stdio.h> //Ham snprintf
#include "display.h" //Khai bao cua module nay
#include "sl_board_control.h" //Ham sl_board_enable_display
#include "dmd.h" //Driver man hinh Memory LCD
#include "glib.h" //Thu vien ve chu va hinh

#define DISPLAY_ERROR_LINE 13 //Dong hien thong bao loi

static GLIB_Context_t glib_context; //Trang thai ve: mau, font, bo dem

static void format_tenths(char *buffer, uint32_t size, int32_t value){ //Doi so nhan 10 thanh chuoi dang "25.3" hoac "-5.2"
  const char *sign = ""; //Dau, mac dinh khong co

  if (value<0){ //So am
    sign = "-";
    value = -value; //Doi sang duong de tach phan nguyen va phan le
  } //Het kiem tra so am
  snprintf(buffer, size, "%s%ld.%ld", sign, (long)(value/10), (long)(value%10)); //Phan nguyen chia 10, phan le du 10
} //Het ham format_tenths

static void draw_line(const char *text, int32_t line){ //Ve 1 dong chu canh trai, le 5 diem anh
  GLIB_drawStringOnLine(&glib_context, text, line, GLIB_ALIGN_LEFT, 5, 0, true);
} //Het ham draw_line

static void draw_sensor(const char *title, int32_t first_line, bool valid, int16_t temperature_tenths, uint16_t humidity_tenths){ //Ve 3 dong cua 1 cam bien: ten, nhiet do, do am
  char number[12]; //Chuoi so dang "25.3"
  char line[24]; //Chuoi 1 dong

  draw_line(title, first_line); //Dong ten cam bien
  if (!valid){ //Chua co du lieu hoac cam bien loi
    draw_line("  Not available", first_line + 1);
    return; //Khong ve nhiet do, do am
  } //Het kiem tra hop le
  format_tenths(number, sizeof(number), temperature_tenths); //Doi nhiet do ra chuoi
  snprintf(line, sizeof(line), "  Temp: %s C", number); //Thut vao 2 ky tu cho de nhin
  draw_line(line, first_line + 1); //Dong nhiet do
  format_tenths(number, sizeof(number), humidity_tenths); //Doi do am ra chuoi
  snprintf(line, sizeof(line), "  Humi: %s %%", number); //%% de in ra dau %
  draw_line(line, first_line + 2); //Dong do am
} //Het ham draw_sensor

void display_init(void){
  sl_board_enable_display(); //Keo chan DISP_ENABLE (PD04) len 1 de cap nguon cho LCD
  DMD_init(0); //Khoi tao driver man hinh Memory LCD
  GLIB_contextInit(&glib_context); //Khoi tao context ve
  glib_context.backgroundColor = White; //Nen trang
  glib_context.foregroundColor = Black; //Chu den
  GLIB_clear(&glib_context); //Xoa bo dem
  GLIB_setFont(&glib_context, (GLIB_Font_t *)&GLIB_FontNormal8x8); //Font 8x8, 16 ky tu moi dong
  GLIB_drawStringOnLine(&glib_context, "Sensor Node", 0, GLIB_ALIGN_CENTER, 0, 0, true); //Tieu de dong 0
  GLIB_drawStringOnLine(&glib_context, "Waiting data...", 6, GLIB_ALIGN_CENTER, 0, 0, true); //Cho lan do dau tien
  DMD_updateDisplay(); //Day noi dung bo dem ra man hinh
} //Het ham display_init

void display_update(const display_values_t *values){
  char line[24]; //Chuoi 1 dong

  GLIB_clear(&glib_context); //Xoa noi dung cu
  GLIB_setFont(&glib_context, (GLIB_Font_t *)&GLIB_FontNormal8x8); //Font 8x8
  GLIB_drawStringOnLine(&glib_context, "Sensor Node", 0, GLIB_ALIGN_CENTER, 0, 0, true); //Tieu de dong 0
  draw_sensor("DHT22 (1-Wire)", 2, values->dht22_valid, values->dht22_temperature_tenths, values->dht22_humidity_tenths); //Dong 2 den 4
  draw_sensor("AHT20 (I2C)", 6, values->aht20_valid, values->aht20_temperature_tenths, values->aht20_humidity_tenths); //Dong 6 den 8
  snprintf(line, sizeof(line), "Period: %lu ms", (unsigned long)values->period_milliseconds); //Chu ky doc cam bien
  draw_line(line, 10); //Dong 10
  snprintf(line, sizeof(line), "Filter: %lu", (unsigned long)values->filter_window); //So mau loc
  draw_line(line, 11); //Dong 11
  DMD_updateDisplay(); //Day bo dem ra man hinh
} //Het ham display_update

void display_show_error(const char *message){
  GLIB_setFont(&glib_context, (GLIB_Font_t *)&GLIB_FontNormal8x8); //Font 8x8
  GLIB_drawStringOnLine(&glib_context, "                ", DISPLAY_ERROR_LINE, GLIB_ALIGN_LEFT, 0, 0, true); //Xoa dong loi bang 16 dau cach
  draw_line(message, DISPLAY_ERROR_LINE); //Ve thong bao loi, cac gia tri khac giu nguyen
  DMD_updateDisplay(); //Day bo dem ra man hinh
} //Het ham display_show_error
