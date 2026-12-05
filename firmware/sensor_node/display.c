#include <stdio.h> //Ham snprintf
#include "display.h" //Khai bao cua module nay
#include "sl_board_control.h" //Ham sl_board_enable_display
#include "dmd.h" //Driver man hinh Memory LCD
#include "glib.h" //Thu vien ve chu va hinh

#define DISPLAY_ERROR_LINE 13 //Dong hien thong bao loi

static GLIB_Context_t glib_context; //Trang thai ve: mau, font, bo dem
static const char *sensor_mode_texts[] = {"All", "DHT22", "AHT20"}; //Chu hien thi cua sensor_mode_t
static const char *display_mode_texts[] = {"All", "Temp", "Humi"}; //Chu hien thi cua display_mode_t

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

static void draw_sensor(const char *title, int32_t first_line, bool enabled, bool valid, int16_t temperature_tenths, uint16_t humidity_tenths, display_mode_t display_mode){ //Ve phan cua 1 cam bien theo che do hien thi
  char number[12]; //Chuoi so dang "25.3"
  char line[24]; //Chuoi 1 dong
  int32_t next_line = first_line + 1; //Dong se ve tiep theo

  draw_line(title, first_line); //Dong ten cam bien
  if (!enabled){ //PC da tat cam bien nay bang SET SENSOR
    draw_line("  Disabled", next_line);
    return;
  } //Het kiem tra bat tat
  if (!valid){ //Chua co du lieu hoac cam bien loi
    draw_line("  Not available", next_line);
    return;
  } //Het kiem tra hop le
  if (display_mode!=DISPLAY_MODE_HUMIDITY){ //Che do ALL hoac TEMPERATURE thi ve nhiet do
    format_tenths(number, sizeof(number), temperature_tenths); //Doi nhiet do ra chuoi
    snprintf(line, sizeof(line), "  Temp: %s C", number); //Thut vao 2 ky tu cho de nhin
    draw_line(line, next_line);
    next_line++; //Dong do am (neu co) ve ngay ben duoi
  } //Het ve nhiet do
  if (display_mode!=DISPLAY_MODE_TEMPERATURE){ //Che do ALL hoac HUMIDITY thi ve do am
    format_tenths(number, sizeof(number), humidity_tenths); //Doi do am ra chuoi
    snprintf(line, sizeof(line), "  Humi: %s %%", number); //%% de in ra dau %
    draw_line(line, next_line);
  } //Het ve do am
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

void display_update(const display_values_t *values, const system_configuration_t *configuration){
  char line[24]; //Chuoi 1 dong
  bool dht22_enabled = (configuration->sensor_mode!=SENSOR_MODE_AHT20); //ALL hoac DHT22
  bool aht20_enabled = (configuration->sensor_mode!=SENSOR_MODE_DHT22); //ALL hoac AHT20

  GLIB_clear(&glib_context); //Xoa noi dung cu
  GLIB_setFont(&glib_context, (GLIB_Font_t *)&GLIB_FontNormal8x8); //Font 8x8
  GLIB_drawStringOnLine(&glib_context, "Sensor Node", 0, GLIB_ALIGN_CENTER, 0, 0, true); //Tieu de dong 0
  draw_sensor("DHT22 (1-Wire)", 2, dht22_enabled, values->dht22_valid, values->dht22_temperature_tenths, values->dht22_humidity_tenths, configuration->display_mode); //Dong 2 den 4
  draw_sensor("AHT20 (I2C)", 6, aht20_enabled, values->aht20_valid, values->aht20_temperature_tenths, values->aht20_humidity_tenths, configuration->display_mode); //Dong 6 den 8
  snprintf(line, sizeof(line), "Period: %lu ms", (unsigned long)configuration->period_milliseconds); //Chu ky doc cam bien
  draw_line(line, 10); //Dong 10
  snprintf(line, sizeof(line), "Filter: %lu", (unsigned long)configuration->filter_window); //So mau loc
  draw_line(line, 11); //Dong 11
  snprintf(line, sizeof(line), "Mode: %s/%s", sensor_mode_texts[configuration->sensor_mode], display_mode_texts[configuration->display_mode]); //Vi du "Mode: All/Temp"
  draw_line(line, 12); //Dong 12
  DMD_updateDisplay(); //Day bo dem ra man hinh
} //Het ham display_update

void display_show_error(const char *message){
  GLIB_setFont(&glib_context, (GLIB_Font_t *)&GLIB_FontNormal8x8); //Font 8x8
  GLIB_drawStringOnLine(&glib_context, "                ", DISPLAY_ERROR_LINE, GLIB_ALIGN_LEFT, 0, 0, true); //Xoa dong loi bang 16 dau cach
  draw_line(message, DISPLAY_ERROR_LINE); //Ve thong bao loi, cac gia tri khac giu nguyen
  DMD_updateDisplay(); //Day bo dem ra man hinh
} //Het ham display_show_error
