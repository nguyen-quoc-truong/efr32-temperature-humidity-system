#include <math.h> //Ham floor, log10, pow, fabs
#include <stdio.h> //Ham snprintf, sscanf
#include <stdlib.h> //Ham calloc, free
#include <string.h> //Ham memcpy, strlen
#include "chart.h" //Khai bao cac ham cua module nay

#define CHART_DIVISIONS 5 //So khoang chia truc doc, 2 truc dung chung luoi
#define CHART_MAXIMUM_TIME_DIVISIONS 8 //So khoang chia truc thoi gian toi da
#define CHART_GAP_PERIOD_MULTIPLIER 3LL //2 diem cach nhau qua 3 lan chu ky do thi ngat duong
#define CHART_MARKER_LIMIT 120 //It diem hon muc nay thi ve them cham tai moi diem
#define CHART_SINGLE_POINT_SPAN_SECONDS 30 //Chi co 1 thoi diem thi mo rong truc thoi gian 30 s moi ben
#define TEMPERATURE_MINIMUM_SPAN 1.0 //Khoang nhiet do nho nhat tren truc, tranh phong to nhieu
#define HUMIDITY_MINIMUM_SPAN 2.0 //Khoang do am nho nhat tren truc
#define AXIS_MARGIN_RATIO 0.1 //Le tren duoi bang 10% khoang du lieu
#define SECONDS_PER_DAY 86400LL //So giay trong 1 ngay
#define SECONDS_PER_HOUR 3600LL //So giay trong 1 gio
#define CHART_COLOR_TEMPERATURE RGB(214, 39, 40) //Mau duong nhiet do, do
#define CHART_COLOR_HUMIDITY RGB(31, 119, 180) //Mau duong do am, xanh duong
#define CHART_COLOR_GRID RGB(210, 210, 210) //Mau luoi, xam nhat
#define CHART_COLOR_AXIS RGB(90, 90, 90) //Mau khung va chu truc
#define CHART_COLOR_BACKGROUND RGB(255, 255, 255) //Mau nen do thi

typedef struct{ //Du lieu rieng cua moi control do thi
  chart_point_t points[CHART_MAXIMUM_POINTS]; //Cac diem, cu nhat truoc
  long long seconds[CHART_MAXIMUM_POINTS]; //Thoi diem moi diem doi ra giay, dung cho truc ngang
  int count; //So diem dang co
  unsigned long period_milliseconds; //Chu ky do hien tai, dung tinh nguong ngat duong
  char title[CHART_TITLE_LENGTH]; //Tieu de
  HFONT font; //Font cua so cha gui qua WM_SETFONT
} chart_data_t; //Trang thai 1 do thi

typedef struct{ //Pham vi 1 truc doc
  double minimum; //Gia tri tai day truc
  double step; //Gia tri moi khoang chia
} axis_range_t; //Ket qua tinh truc

typedef struct{ //Vung ve du lieu
  int left; //Bien trai
  int top; //Bien tren
  int right; //Bien phai
  int bottom; //Bien duoi
} plot_area_t; //Toa do diem anh vung ve

static long long days_from_civil(int year, int month, int day){ //So ngay tu 1970-01-01, thuat toan Howard Hinnant
  int era; //Chu ky 400 nam
  int year_of_era; //Nam trong chu ky, 0 den 399
  int shifted_month; //Thang tinh tu thang 3, de thang 2 nam cuoi nam
  int day_of_year; //Ngay trong nam tinh tu 1/3
  int day_of_era; //Ngay trong chu ky 400 nam

  if (month<=2){ //Thang 1, 2 tinh vao nam truoc
    year -= 1; //Lui 1 nam
  } //Het kiem tra thang
  era = year/400; //Nam deu duong nen chia nguyen dung
  year_of_era = year - era*400; //Nam trong chu ky
  if (month>2){ //Thang 3 den 12
    shifted_month = month - 3; //Thang 3 thanh 0
  } else { //Thang 1, 2
    shifted_month = month + 9; //Thang 1 thanh 10
  } //Het doi thang
  day_of_year = (153*shifted_month + 2)/5 + day - 1; //So ngay tu 1/3
  day_of_era = year_of_era*365 + year_of_era/4 - year_of_era/100 + day_of_year; //Them ngay nhuan
  return (long long)era*146097 + day_of_era - 719468; //146097 ngay moi 400 nam, 719468 la 1970-01-01
} //Het ham days_from_civil

static void civil_from_days(long long days, int *year, int *month, int *day){ //Nguoc lai days_from_civil
  long long era; //Chu ky 400 nam
  long long day_of_era; //Ngay trong chu ky
  long long year_of_era; //Nam trong chu ky
  long long day_of_year; //Ngay trong nam tinh tu 1/3
  long long month_index; //Thang tinh tu thang 3

  days += 719468; //Doi goc ve 0000-03-01
  era = days/146097; //Chu ky 400 nam
  day_of_era = days - era*146097; //Ngay trong chu ky
  year_of_era = (day_of_era - day_of_era/1460 + day_of_era/36524 - day_of_era/146096)/365; //Nam trong chu ky
  day_of_year = day_of_era - (365*year_of_era + year_of_era/4 - year_of_era/100); //Ngay trong nam
  month_index = (5*day_of_year + 2)/153; //Thang tinh tu thang 3
  *day = (int)(day_of_year - (153*month_index + 2)/5 + 1); //Ngay trong thang
  if (month_index<10){ //Thang 3 den 12
    *month = (int)(month_index + 3); //Doi ve thang thuong
  } else { //Thang 1, 2
    *month = (int)(month_index - 9); //Doi ve thang thuong
  } //Het doi thang
  *year = (int)(year_of_era + era*400); //Nam
  if (*month<=2){ //Thang 1, 2 thuoc nam sau
    (*year)++; //Tang nam
  } //Het kiem tra thang
} //Het ham civil_from_days

static long long timestamp_to_seconds(const char *timestamp, bool *valid){ //Doi 'YYYY-MM-DD HH:MM:SS' sang giay
  int year; //Nam
  int month; //Thang
  int day; //Ngay
  int hour; //Gio
  int minute; //Phut
  int second; //Giay

  *valid = false; //Mac dinh sai
  if (sscanf(timestamp, "%d-%d-%d %d:%d:%d", &year, &month, &day, &hour, &minute, &second)!=6){ //Phai doc du 6 so
    return 0; //Sai dinh dang
  } //Het kiem tra sscanf
  if ((year<1970) || (month<1) || (month>12) || (day<1) || (day>31)){ //Ngay vo ly
    return 0; //Sai dinh dang
  } //Het kiem tra ngay
  *valid = true; //Dung dinh dang
  return days_from_civil(year, month, day)*SECONDS_PER_DAY + hour*SECONDS_PER_HOUR + minute*60 + second; //Tong so giay
} //Het ham timestamp_to_seconds

static void format_time_label(long long seconds, long long span, char *buffer, size_t size){ //Nhan truc thoi gian, chi tiet theo do dai khoang
  long long days = seconds/SECONDS_PER_DAY; //So ngay
  long long remainder = seconds%SECONDS_PER_DAY; //So giay trong ngay
  int hour = (int)(remainder/SECONDS_PER_HOUR); //Gio
  int minute = (int)(remainder%SECONDS_PER_HOUR/60); //Phut
  int second = (int)(remainder%60); //Giay
  int year; //Nam
  int month; //Thang
  int day; //Ngay

  if (span<SECONDS_PER_HOUR){ //Duoi 1 gio
    snprintf(buffer, size, "%02d:%02d:%02d", hour, minute, second); //Hien ca giay
  } else if (span<=SECONDS_PER_DAY + 2*SECONDS_PER_HOUR){ //Khoang 1 ngay
    snprintf(buffer, size, "%02d:%02d", hour, minute); //Gio phut
  } else { //Nhieu ngay
    civil_from_days(days, &year, &month, &day); //Lay ngay thang
    snprintf(buffer, size, "%02d-%02d %02d:%02d", month, day, hour, minute); //Thang-ngay gio:phut
  } //Het chon dinh dang
} //Het ham format_time_label

static axis_range_t compute_axis(double data_minimum, double data_maximum, double minimum_span, bool clamp_at_zero){ //Tinh truc doc co le va buoc chia tron
  static const double nice_steps[] = {1.0, 2.0, 2.5, 5.0}; //Buoc chia dep nhan voi 10 mu n
  axis_range_t axis; //Ket qua
  double center; //Giua khoang du lieu
  double span = data_maximum - data_minimum; //Do rong du lieu
  double low; //Day can phu
  double high; //Dinh can phu
  double magnitude; //10 mu n
  int decade; //Lan thu bac 10
  int index; //Chi so buoc chia

  if (span<minimum_span){ //Du lieu gan nhu khong doi hoac chi 1 diem
    center = (data_minimum + data_maximum)/2.0; //Giu tam
    data_minimum = center - minimum_span/2.0; //Mo rong xuong
    data_maximum = center + minimum_span/2.0; //Mo rong len
    span = minimum_span; //Do rong moi
  } //Het kiem tra khoang nho
  low = data_minimum - span*AXIS_MARGIN_RATIO; //Le duoi
  high = data_maximum + span*AXIS_MARGIN_RATIO; //Le tren
  if ((clamp_at_zero) && (low<0.0) && (data_minimum>=0.0)){ //Do am khong am
    low = 0.0; //Bat dau tu 0
  } //Het kiem tra kep 0
  magnitude = pow(10.0, floor(log10((high - low)/CHART_DIVISIONS))); //Bac 10 cua buoc tho
  axis.minimum = low; //Gia tri phong khi khong tim duoc buoc
  axis.step = (high - low)/CHART_DIVISIONS; //Buoc tho phong khi khong tim duoc buoc dep
  for (decade = 0; decade<3; decade++){ //Thu bac 10 hien tai va 2 bac lon hon
    for (index = 0; index<(int)(sizeof(nice_steps)/sizeof(nice_steps[0])); index++){ //Thu tung buoc dep tu nho den lon
      double step = nice_steps[index]*magnitude; //Buoc dang thu
      double minimum = floor(low/step)*step; //Day truc lam tron xuong theo buoc

      if (minimum + step*CHART_DIVISIONS>=high){ //Du phu ca khoang
        axis.minimum = minimum; //Chon day nay
        axis.step = step; //Chon buoc nay
        return axis; //Buoc nho nhat phu duoc, do thi chi tiet nhat
      } //Het kiem tra phu
    } //Het vong lap buoc dep
    magnitude *= 10.0; //Sang bac 10 lon hon
  } //Het vong lap bac 10
  return axis; //Dung buoc tho
} //Het ham compute_axis

static int axis_decimals(double step){ //So chu so thap phan du de phan biet cac nhan
  if (fabs(step - floor(step + 0.5))<0.001){ //Buoc nguyen
    return 0; //Khong can thap phan
  } //Het kiem tra buoc nguyen
  if (fabs(step*10.0 - floor(step*10.0 + 0.5))<0.001){ //Buoc 0.5, 0.2...
    return 1; //1 chu so
  } //Het kiem tra 1 chu so
  return 2; //Buoc 0.25...
} //Het ham axis_decimals

static int map_value(double value, double value_low, double value_high, int pixel_low, int pixel_high){ //Doi gia tri sang toa do diem anh
  if (value_high==value_low){ //Khoang rong, tranh chia 0
    return (pixel_low + pixel_high)/2; //Ve o giua
  } //Het kiem tra chia 0
  return pixel_low + (int)((value - value_low)/(value_high - value_low)*(pixel_high - pixel_low)); //Noi suy tuyen tinh
} //Het ham map_value

static void draw_text(HDC device_context, int x, int y, UINT alignment, COLORREF color, const char *text){ //Ve chu tai 1 diem voi kieu can le cho truoc
  SetTextAlign(device_context, alignment); //Can le theo diem x, y
  SetTextColor(device_context, color); //Mau chu
  TextOut(device_context, x, y, text, (int)strlen(text)); //Ve chu
} //Het ham draw_text

static void draw_legend_line(HDC device_context, int x, int y, int length, COLORREF color, int pen_width){ //Ve doan mau ngan trong chu thich
  HPEN pen = CreatePen(PS_SOLID, pen_width, color); //But cung mau duong du lieu
  HGDIOBJ old_pen = SelectObject(device_context, pen); //Chon but, nho but cu

  MoveToEx(device_context, x, y, NULL); //Diem dau
  LineTo(device_context, x + length, y); //Diem cuoi
  SelectObject(device_context, old_pen); //Tra but cu
  DeleteObject(pen); //Xoa but
} //Het ham draw_legend_line

static void draw_series(HDC device_context, const chart_data_t *data, const plot_area_t *area, bool temperature_series, const axis_range_t *axis, long long time_low, long long time_high, COLORREF color, int pen_width){ //Ve 1 duong du lieu
  HPEN pen = CreatePen(PS_SOLID, pen_width, color); //But ve duong
  HBRUSH brush = CreateSolidBrush(color); //To cham tai moi diem
  HGDIOBJ old_pen = SelectObject(device_context, pen); //Chon but
  HGDIOBJ old_brush = SelectObject(device_context, brush); //Chon co to
  double axis_high = axis->minimum + axis->step*CHART_DIVISIONS; //Gia tri tai dinh truc
  int marker_size = pen_width + 1; //Nua canh cham, theo do day but nen tu co gian theo DPI
  int index; //Chi so diem
  int x; //Toa do ngang
  int y; //Toa do doc
  double value; //Gia tri cua diem

  for (index = 0; index<data->count; index++){ //Duyet tung diem
    if (temperature_series){ //Duong nhiet do
      value = data->points[index].temperature; //Lay nhiet do
    } else { //Duong do am
      value = data->points[index].humidity; //Lay do am
    } //Het chon gia tri
    x = map_value((double)data->seconds[index], (double)time_low, (double)time_high, area->left, area->right); //Truc ngang theo thoi gian that
    y = map_value(value, axis->minimum, axis_high, area->bottom, area->top); //Truc doc, gia tri lon o tren
    if ((index==0) || ((data->seconds[index] - data->seconds[index - 1])*1000LL>CHART_GAP_PERIOD_MULTIPLIER*(long long)data->period_milliseconds)){ //Diem dau hoac cach diem truoc qua 3 lan chu ky do
      MoveToEx(device_context, x, y, NULL); //Bat dau doan moi, khong noi qua khoang trong
    } else { //Diem tiep theo
      LineTo(device_context, x, y); //Noi voi diem truoc
    } //Het kiem tra ngat duong
    if (data->count<=CHART_MARKER_LIMIT){ //It diem, ve cham cho de nhin, xu ly duoc truong hop 1 diem
      Rectangle(device_context, x - marker_size, y - marker_size, x + marker_size + 1, y + marker_size + 1); //Cham vuong
      MoveToEx(device_context, x, y, NULL); //Rectangle khong doi vi tri but nhung dat lai cho chac
    } //Het kiem tra ve cham
  } //Het vong lap diem
  SelectObject(device_context, old_brush); //Tra co to cu
  SelectObject(device_context, old_pen); //Tra but cu
  DeleteObject(brush); //Xoa co to
  DeleteObject(pen); //Xoa but
} //Het ham draw_series

static void draw_chart(HDC device_context, int width, int height, const chart_data_t *data){ //Ve toan bo do thi vao device context
  RECT client = {0, 0, width, height}; //Toan vung control
  TEXTMETRIC text_metrics; //Kich thuoc font
  SIZE value_label_size; //Kich thuoc nhan truc doc rong nhat
  SIZE time_label_size; //Kich thuoc nhan truc thoi gian rong nhat
  plot_area_t area; //Vung ve du lieu
  HBRUSH background_brush; //Co to nen
  HPEN grid_pen; //But ve luoi
  HPEN axis_pen; //But ve khung
  HGDIOBJ old_pen; //But cu cua device context
  HGDIOBJ old_brush; //Co to cu
  axis_range_t temperature_axis; //Truc nhiet do ben trai
  axis_range_t humidity_axis; //Truc do am ben phai
  long long time_low; //Thoi diem tai bien trai
  long long time_high; //Thoi diem tai bien phai
  double temperature_minimum; //Nhiet do nho nhat trong du lieu
  double temperature_maximum; //Nhiet do lon nhat
  double humidity_minimum; //Do am nho nhat
  double humidity_maximum; //Do am lon nhat
  char label[64]; //Chuoi nhan
  int line_height; //Chieu cao 1 dong chu
  int padding; //Khoang dem, theo chieu cao chu nen co gian theo DPI
  int pen_width; //Do day duong du lieu
  int time_divisions; //So khoang chia truc thoi gian
  int index; //Chi so
  int x; //Toa do ngang
  int y; //Toa do doc
  int temperature_decimals; //So le nhan nhiet do
  int humidity_decimals; //So le nhan do am

  background_brush = CreateSolidBrush(CHART_COLOR_BACKGROUND); //Nen trang
  FillRect(device_context, &client, background_brush); //To nen, thay cho WM_ERASEBKGND
  DeleteObject(background_brush); //Xoa co to
  FrameRect(device_context, &client, (HBRUSH)GetStockObject(GRAY_BRUSH)); //Vien control
  if (data->font!=NULL){ //Cha da gui font
    SelectObject(device_context, data->font); //Dung cung font voi cac control khac
  } //Het kiem tra font
  SetBkMode(device_context, TRANSPARENT); //Chu khong co nen
  GetTextMetrics(device_context, &text_metrics); //Lay chieu cao chu
  line_height = text_metrics.tmHeight; //Chieu cao 1 dong
  padding = line_height/2; //Khoang dem bang nua dong
  pen_width = line_height/8; //Duong day hon khi DPI cao
  if (pen_width<2){ //Toi thieu 2 diem anh cho de nhin
    pen_width = 2; //Gan toi thieu
  } //Het kiem tra do day
  GetTextExtentPoint32(device_context, "-100.00", 7, &value_label_size); //Nhan truc doc rong nhat co the
  GetTextExtentPoint32(device_context, "00-00 00:00", 11, &time_label_size); //Nhan thoi gian rong nhat
  area.left = padding*2 + value_label_size.cx; //Chua cho nhan nhiet do ben trai
  area.right = width - padding*2 - value_label_size.cx; //Chua cho nhan do am ben phai
  area.top = padding + line_height*2 + padding; //Chua cho tieu de va chu thich
  area.bottom = height - padding - line_height - padding; //Chua cho nhan thoi gian
  draw_text(device_context, padding, padding, TA_LEFT | TA_TOP, CHART_COLOR_AXIS, data->title); //Tieu de goc tren trai
  if ((area.right - area.left<line_height*4) || (area.bottom - area.top<line_height*2)){ //Control qua nho
    return; //Khong du cho ve
  } //Het kiem tra kich thuoc
  draw_legend_line(device_context, area.left, padding + line_height + line_height/2, line_height, CHART_COLOR_TEMPERATURE, pen_width); //Mau chu thich nhiet do
  snprintf(label, sizeof(label), "Temperature (%s)", chart_celsius_unit()); //Chu thich kem don vi do C
  draw_text(device_context, area.left + line_height + padding/2, padding + line_height, TA_LEFT | TA_TOP, CHART_COLOR_TEMPERATURE, label); //Chu thich va don vi truc trai
  draw_text(device_context, area.right - line_height - padding/2, padding + line_height, TA_RIGHT | TA_TOP, CHART_COLOR_HUMIDITY, "Humidity (%)"); //Chu thich va don vi truc phai
  draw_legend_line(device_context, area.right - line_height, padding + line_height + line_height/2, line_height, CHART_COLOR_HUMIDITY, pen_width); //Mau chu thich do am
  grid_pen = CreatePen(PS_DOT, 1, CHART_COLOR_GRID); //Luoi net cham
  axis_pen = CreatePen(PS_SOLID, 1, CHART_COLOR_AXIS); //Khung net lien
  old_pen = SelectObject(device_context, axis_pen); //Chon but khung
  old_brush = SelectObject(device_context, GetStockObject(NULL_BRUSH)); //Khung khong to ben trong
  Rectangle(device_context, area.left, area.top, area.right + 1, area.bottom + 1); //Ve khung vung du lieu
  if (data->count==0){ //Chua co du lieu
    draw_text(device_context, (area.left + area.right)/2, (area.top + area.bottom)/2 - line_height/2, TA_CENTER | TA_TOP, CHART_COLOR_AXIS, "No data"); //Bao khong co du lieu
    SelectObject(device_context, old_brush); //Tra co to cu
    SelectObject(device_context, old_pen); //Tra but cu
    DeleteObject(grid_pen); //Xoa but luoi
    DeleteObject(axis_pen); //Xoa but khung
    return; //Xong
  } //Het truong hop 0 diem
  temperature_minimum = data->points[0].temperature; //Khoi tao bang diem dau
  temperature_maximum = temperature_minimum; //Khoi tao bang diem dau
  humidity_minimum = data->points[0].humidity; //Khoi tao bang diem dau
  humidity_maximum = humidity_minimum; //Khoi tao bang diem dau
  for (index = 1; index<data->count; index++){ //Tim min max
    if (data->points[index].temperature<temperature_minimum){ //Nho hon
      temperature_minimum = data->points[index].temperature; //Cap nhat min
    } //Het kiem tra min nhiet do
    if (data->points[index].temperature>temperature_maximum){ //Lon hon
      temperature_maximum = data->points[index].temperature; //Cap nhat max
    } //Het kiem tra max nhiet do
    if (data->points[index].humidity<humidity_minimum){ //Nho hon
      humidity_minimum = data->points[index].humidity; //Cap nhat min
    } //Het kiem tra min do am
    if (data->points[index].humidity>humidity_maximum){ //Lon hon
      humidity_maximum = data->points[index].humidity; //Cap nhat max
    } //Het kiem tra max do am
  } //Het vong lap min max
  temperature_axis = compute_axis(temperature_minimum, temperature_maximum, TEMPERATURE_MINIMUM_SPAN, false); //Truc nhiet do, cho phep am
  humidity_axis = compute_axis(humidity_minimum, humidity_maximum, HUMIDITY_MINIMUM_SPAN, true); //Truc do am, khong xuong duoi 0
  temperature_decimals = axis_decimals(temperature_axis.step); //So le nhan trai
  humidity_decimals = axis_decimals(humidity_axis.step); //So le nhan phai
  time_low = data->seconds[0]; //Diem cu nhat
  time_high = data->seconds[data->count - 1]; //Diem moi nhat
  if (time_high<=time_low){ //1 diem hoac cung 1 giay
    time_low -= CHART_SINGLE_POINT_SPAN_SECONDS; //Mo rong ben trai
    time_high = time_low + 2*CHART_SINGLE_POINT_SPAN_SECONDS; //Mo rong ben phai, diem nam giua
  } //Het kiem tra khoang thoi gian
  SelectObject(device_context, grid_pen); //Doi sang but luoi
  for (index = 0; index<=CHART_DIVISIONS; index++){ //Duong luoi ngang va nhan 2 truc doc
    y = area.bottom - (area.bottom - area.top)*index/CHART_DIVISIONS; //Vi tri tu duoi len
    if ((index>0) && (index<CHART_DIVISIONS)){ //Bo duong trung khung
      MoveToEx(device_context, area.left + 1, y, NULL); //Dau duong luoi
      LineTo(device_context, area.right, y); //Cuoi duong luoi
    } //Het kiem tra duong bien
    snprintf(label, sizeof(label), "%.*f", temperature_decimals, temperature_axis.minimum + temperature_axis.step*index); //Nhan nhiet do
    draw_text(device_context, area.left - padding/2, y - line_height/2, TA_RIGHT | TA_TOP, CHART_COLOR_TEMPERATURE, label); //Ben trai truc
    snprintf(label, sizeof(label), "%.*f", humidity_decimals, humidity_axis.minimum + humidity_axis.step*index); //Nhan do am
    draw_text(device_context, area.right + padding/2, y - line_height/2, TA_LEFT | TA_TOP, CHART_COLOR_HUMIDITY, label); //Ben phai truc
  } //Het vong lap luoi ngang
  time_divisions = (area.right - area.left)/(time_label_size.cx + line_height*2); //Bao nhieu nhan vua chieu ngang
  if (time_divisions<1){ //Qua hep
    time_divisions = 1; //It nhat 2 nhan o 2 dau
  } //Het kiem tra toi thieu
  if (time_divisions>CHART_MAXIMUM_TIME_DIVISIONS){ //Qua nhieu nhan
    time_divisions = CHART_MAXIMUM_TIME_DIVISIONS; //Gioi han
  } //Het kiem tra toi da
  for (index = 0; index<=time_divisions; index++){ //Duong luoi doc va nhan thoi gian
    x = area.left + (area.right - area.left)*index/time_divisions; //Vi tri tu trai sang
    if ((index>0) && (index<time_divisions)){ //Bo duong trung khung
      MoveToEx(device_context, x, area.top + 1, NULL); //Dau duong luoi
      LineTo(device_context, x, area.bottom); //Cuoi duong luoi
    } //Het kiem tra duong bien
    format_time_label(time_low + (time_high - time_low)*index/time_divisions, time_high - time_low, label, sizeof(label)); //Nhan thoi gian tai vi tri nay
    draw_text(device_context, x, area.bottom + padding/2, TA_CENTER | TA_TOP, CHART_COLOR_AXIS, label); //Duoi truc ngang
  } //Het vong lap luoi doc
  draw_series(device_context, data, &area, false, &humidity_axis, time_low, time_high, CHART_COLOR_HUMIDITY, pen_width); //Ve do am truoc de nhiet do nam tren
  draw_series(device_context, data, &area, true, &temperature_axis, time_low, time_high, CHART_COLOR_TEMPERATURE, pen_width); //Ve nhiet do
  SelectObject(device_context, old_brush); //Tra co to cu
  SelectObject(device_context, old_pen); //Tra but cu
  DeleteObject(grid_pen); //Xoa but luoi
  DeleteObject(axis_pen); //Xoa but khung
} //Het ham draw_chart

static void paint_chart(HWND window, const chart_data_t *data){ //Ve qua bo dem trong bo nho roi chep ra man hinh, khong nhap nhay
  PAINTSTRUCT paint; //Thong tin ve
  HDC window_device_context; //Device context cua cua so
  HDC memory_device_context; //Device context trong bo nho
  HBITMAP bitmap; //Anh dem
  HGDIOBJ old_bitmap; //Anh cu cua memory DC
  HGDIOBJ old_font; //Font cu cua memory DC
  RECT client; //Kich thuoc vung ve
  int width; //Chieu rong
  int height; //Chieu cao

  window_device_context = BeginPaint(window, &paint); //Bat dau ve
  if (window_device_context==NULL){ //Khong lay duoc DC
    return; //Bo lan ve nay
  } //Het kiem tra BeginPaint
  GetClientRect(window, &client); //Kich thuoc control
  width = client.right - client.left; //Chieu rong
  height = client.bottom - client.top; //Chieu cao
  if ((width<=0) || (height<=0)){ //Control dang an hoac thu nho
    EndPaint(window, &paint); //Ket thuc ve
    return; //Khong ve
  } //Het kiem tra kich thuoc
  memory_device_context = CreateCompatibleDC(window_device_context); //DC trong bo nho
  bitmap = CreateCompatibleBitmap(window_device_context, width, height); //Anh dem cung dinh dang man hinh
  if ((memory_device_context==NULL) || (bitmap==NULL)){ //Thieu tai nguyen GDI
    old_font = SelectObject(window_device_context, GetStockObject(DEFAULT_GUI_FONT)); //Nho font cu de tra lai
    draw_chart(window_device_context, width, height, data); //Ve thang len man hinh, co the nhap nhay nhung van hien
    SelectObject(window_device_context, old_font); //Tra font cu
  } else { //Du tai nguyen
    old_bitmap = SelectObject(memory_device_context, bitmap); //Gan anh dem vao memory DC
    old_font = SelectObject(memory_device_context, GetStockObject(DEFAULT_GUI_FONT)); //Nho font cu, draw_chart se doi font
    draw_chart(memory_device_context, width, height, data); //Ve vao bo nho
    BitBlt(window_device_context, 0, 0, width, height, memory_device_context, 0, 0, SRCCOPY); //Chep 1 lan ra man hinh
    SelectObject(memory_device_context, old_font); //Tra font cu
    SelectObject(memory_device_context, old_bitmap); //Tra anh cu truoc khi xoa
  } //Het kiem tra tai nguyen
  if (bitmap!=NULL){ //Da tao anh dem
    DeleteObject(bitmap); //Xoa anh dem
  } //Het kiem tra anh dem
  if (memory_device_context!=NULL){ //Da tao memory DC
    DeleteDC(memory_device_context); //Xoa memory DC
  } //Het kiem tra memory DC
  EndPaint(window, &paint); //Ket thuc ve
} //Het ham paint_chart

static LRESULT CALLBACK chart_window_procedure(HWND window, UINT message, WPARAM word_parameter, LPARAM long_parameter){ //Xu ly su kien cua control do thi
  chart_data_t *data = (chart_data_t *)GetWindowLongPtr(window, GWLP_USERDATA); //Du lieu rieng, NULL truoc WM_NCCREATE

  switch (message){ //Chon theo su kien
    case WM_NCCREATE: //Su kien dau tien khi tao cua so
      data = (chart_data_t *)calloc(1, sizeof(chart_data_t)); //Cap phat du lieu rieng, gan het bang 0
      if (data==NULL){ //Het bo nho
        return FALSE; //CreateWindow tra ve NULL
      } //Het kiem tra calloc
      snprintf(data->title, sizeof(data->title), "Chart"); //Tieu de mac dinh
      data->period_milliseconds = CHART_DEFAULT_PERIOD_MILLISECONDS; //Chu ky mac dinh khi chua nhan CONFIG
      SetWindowLongPtr(window, GWLP_USERDATA, (LONG_PTR)data); //Gan du lieu vao cua so
      break; //De DefWindowProc xu ly tiep
    case WM_NCDESTROY: //Su kien cuoi cung khi huy cua so
      free(data); //Giai phong du lieu rieng
      SetWindowLongPtr(window, GWLP_USERDATA, 0); //Xoa con tro
      break; //De DefWindowProc xu ly tiep
    case WM_ERASEBKGND: //Windows muon xoa nen
      return 1; //Bao da xoa, nen duoc to trong WM_PAINT de khong nhap nhay
    case WM_PAINT: //Can ve lai
      if (data!=NULL){ //Co du lieu
        paint_chart(window, data); //Ve qua bo dem
        return 0; //Da xu ly
      } //Het kiem tra du lieu
      break; //Khong co du lieu thi de mac dinh
    case WM_SETFONT: //Cua so cha gui font
      if (data!=NULL){ //Co du lieu
        data->font = (HFONT)word_parameter; //Luu font
        if (LOWORD(long_parameter)!=0){ //Yeu cau ve lai ngay
          InvalidateRect(window, NULL, FALSE); //Ve lai
        } //Het kiem tra ve lai
      } //Het kiem tra du lieu
      return 0; //Da xu ly
    case WM_GETFONT: //Hoi font hien tai
      if (data!=NULL){ //Co du lieu
        return (LRESULT)data->font; //Tra font
      } //Het kiem tra du lieu
      return 0; //Chua co font
    case WM_SIZE: //Doi kich thuoc
      InvalidateRect(window, NULL, FALSE); //Ve lai theo kich thuoc moi
      return 0; //Da xu ly
    default: //Su kien khac
      break; //De mac dinh
  } //Het switch su kien
  return DefWindowProc(window, message, word_parameter, long_parameter); //Xu ly mac dinh
} //Het ham chart_window_procedure

bool chart_register(HINSTANCE instance){ //Dang ky lop cua so do thi
  WNDCLASS window_class = {0}; //Mo ta lop cua so

  window_class.style = CS_HREDRAW | CS_VREDRAW; //Ve lai toan bo khi doi kich thuoc
  window_class.lpfnWndProc = chart_window_procedure; //Ham xu ly su kien
  window_class.hInstance = instance; //Chuong trinh so huu
  window_class.hCursor = LoadCursor(NULL, IDC_ARROW); //Con tro mui ten
  window_class.hbrBackground = NULL; //Khong de Windows to nen, tranh nhap nhay
  window_class.lpszClassName = CHART_CLASS_NAME; //Ten lop
  return RegisterClass(&window_class)!=0; //0 la loi
} //Het ham chart_register

void chart_set_points(HWND chart, const chart_point_t *points, int count){ //Thay du lieu do thi
  chart_data_t *data = (chart_data_t *)GetWindowLongPtr(chart, GWLP_USERDATA); //Du lieu rieng
  long long previous_seconds = 0; //Thoi diem diem truoc, dung khi timestamp sai
  bool valid; //Timestamp dung dinh dang
  int index; //Chi so diem

  if (data==NULL){ //Control chua tao xong
    return; //Khong lam gi
  } //Het kiem tra du lieu
  if (count<0){ //So diem sai
    count = 0; //Coi nhu khong co diem
  } //Het kiem tra so am
  if (count>CHART_MAXIMUM_POINTS){ //Qua nhieu diem
    points += count - CHART_MAXIMUM_POINTS; //Giu cac diem moi nhat o cuoi mang
    count = CHART_MAXIMUM_POINTS; //Gioi han
  } //Het kiem tra toi da
  if (count>0){ //Co diem
    memcpy(data->points, points, sizeof(chart_point_t)*(size_t)count); //Chep du lieu
  } //Het kiem tra co diem
  data->count = count; //So diem moi
  for (index = 0; index<count; index++){ //Doi thoi diem sang giay
    data->seconds[index] = timestamp_to_seconds(data->points[index].timestamp, &valid); //Doi chuoi thoi gian
    if ((valid==false) || ((index>0) && (data->seconds[index]<previous_seconds))){ //Sai dinh dang hoac lui thoi gian
      data->seconds[index] = previous_seconds; //Dung thoi diem truoc de truc ngang luon tang
    } //Het kiem tra hop le
    previous_seconds = data->seconds[index]; //Nho cho diem sau
  } //Het vong lap doi thoi diem
  InvalidateRect(chart, NULL, FALSE); //Ve lai
} //Het ham chart_set_points

void chart_set_title(HWND chart, const char *title){ //Doi tieu de
  chart_data_t *data = (chart_data_t *)GetWindowLongPtr(chart, GWLP_USERDATA); //Du lieu rieng

  if (data==NULL){ //Control chua tao xong
    return; //Khong lam gi
  } //Het kiem tra du lieu
  snprintf(data->title, sizeof(data->title), "%s", title); //Chep tieu de
  InvalidateRect(chart, NULL, FALSE); //Ve lai
} //Het ham chart_set_title

void chart_set_period(HWND chart, unsigned long period_milliseconds){ //Doi chu ky do, nguong ngat duong la 3 lan chu ky
  chart_data_t *data = (chart_data_t *)GetWindowLongPtr(chart, GWLP_USERDATA); //Du lieu rieng

  if (data==NULL){ //Control chua tao xong
    return; //Khong lam gi
  } //Het kiem tra du lieu
  if (period_milliseconds==0){ //Chu ky sai
    period_milliseconds = CHART_DEFAULT_PERIOD_MILLISECONDS; //Dung mac dinh
  } //Het kiem tra chu ky
  if (data->period_milliseconds==period_milliseconds){ //Khong doi
    return; //Khong can ve lai
  } //Het kiem tra thay doi
  data->period_milliseconds = period_milliseconds; //Luu chu ky moi
  InvalidateRect(chart, NULL, FALSE); //Ve lai voi nguong moi
} //Het ham chart_set_period

const char *chart_celsius_unit(void){ //Chuoi "do C" theo code page ANSI, may bat UTF-8 thi dau do la 2 byte, may cp1258 la 1 byte
  static char unit[16] = ""; //Ket qua, chi tinh lan dau
  BOOL used_default_character = FALSE; //Code page khong co dau do
  BOOL *used_default_pointer = &used_default_character; //UTF-8 bat buoc truyen NULL
  UINT code_page = GetACP(); //Code page ANSI cua Windows

  if (unit[0]!='\0'){ //Da tinh roi
    return unit; //Dung lai
  } //Het kiem tra da tinh
  if (code_page==CP_UTF8){ //WideCharToMultiByte bao loi neu truyen co ky tu mac dinh voi UTF-8
    used_default_pointer = NULL; //Khong hoi co ky tu mac dinh
  } //Het kiem tra UTF-8
  if ((WideCharToMultiByte(code_page, 0, L"\x00B0" L"C", -1, unit, (int)sizeof(unit), NULL, used_default_pointer)==0) || (used_default_character)){ //Doi dau do Unicode U+00B0 sang code page hien tai
    snprintf(unit, sizeof(unit), "deg C"); //Code page khong co dau do thi viet chu
  } //Het kiem tra doi ma
  return unit; //Chuoi tinh, khong can giai phong
} //Het ham chart_celsius_unit
