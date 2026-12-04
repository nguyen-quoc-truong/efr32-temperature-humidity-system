#include <errno.h> //Bien errno khi fopen loi
#include <stdio.h> //Ham snprintf, fopen, fprintf, fclose
#include <string.h> //Ham strlen, strchr, strerror, strcat
#include <wchar.h> //Ham wcsrchr
#include <windows.h> //Ham GetModuleFileNameW, WideCharToMultiByte
#include <sqlite3.h> //Thu vien SQLite
#include "database.h" //Khai bao cac ham cua module nay

#define ERROR_TEXT_LENGTH 512 //Do dai toi da chuoi loi
#define BUSY_TIMEOUT_MILLISECONDS 2000 //Cho toi da 2 s neu file DB dang bi chuong trinh khac khoa
#define FILTER_CLAUSE " WHERE (?1 IS NULL OR timestamp>=datetime('now', 'localtime', ?1)) AND (?2 IS NULL OR sensor=?2)" //Loc khoang thoi gian va cam bien bang tham so, khong ghep chuoi

static sqlite3 *database = NULL; //Ket noi DB dang mo
static sqlite3_stmt *insert_measurement_statement = NULL; //Cau lenh INSERT measurements chuan bi san
static sqlite3_stmt *insert_event_statement = NULL; //Cau lenh INSERT events chuan bi san
static char last_error[ERROR_TEXT_LENGTH] = ""; //Loi gan nhat

static const char *const CREATE_TABLES_SQL = //Tao bang va chi muc neu chua co
  "CREATE TABLE IF NOT EXISTS measurements (" //Bang du lieu do
  "id INTEGER PRIMARY KEY AUTOINCREMENT, " //Khoa chinh tu tang
  "timestamp TEXT NOT NULL, " //'YYYY-MM-DD HH:MM:SS' gio dia phuong
  "sensor TEXT NOT NULL, " //Ten cam bien
  "temperature REAL NOT NULL, " //Nhiet do
  "humidity REAL NOT NULL);" //Do am
  "CREATE INDEX IF NOT EXISTS index_measurements_timestamp ON measurements(timestamp);" //Chi muc de loc theo thoi gian nhanh
  "CREATE TABLE IF NOT EXISTS events (" //Bang su kien
  "id INTEGER PRIMARY KEY AUTOINCREMENT, " //Khoa chinh tu tang
  "timestamp TEXT NOT NULL, " //Thoi diem
  "direction TEXT NOT NULL, " //'RX' hoac 'TX'
  "message TEXT NOT NULL);"; //CONFIG, OK, ERROR va cac lenh da gui

static void set_error(const char *context){ //Ghi loi gan nhat kem thong bao cua SQLite
  if (database==NULL){ //Chua co ket noi
    snprintf(last_error, sizeof(last_error), "%s: database is not open", context); //Khong goi sqlite3_errmsg voi NULL
  } else { //Co ket noi
    snprintf(last_error, sizeof(last_error), "%s: %s", context, sqlite3_errmsg(database)); //Kem noi dung loi SQLite
  } //Het kiem tra ket noi
} //Het ham set_error

static bool check_open(void){ //Kiem tra DB da mo truoc khi truy van
  if (database==NULL){ //Chua mo
    set_error("Database error"); //Ghi loi
    return false; //Khong truy van
  } //Het kiem tra
  return true; //Da mo
} //Het ham check_open

static bool bind_optional_text(sqlite3_stmt *statement, int position, const char *text){ //Gan chuoi, NULL thi gan NULL de bo dieu kien loc
  if (text==NULL){ //Khong loc
    return sqlite3_bind_null(statement, position)==SQLITE_OK; //Gan NULL
  } //Het kiem tra NULL
  return sqlite3_bind_text(statement, position, text, -1, SQLITE_TRANSIENT)==SQLITE_OK; //SQLite tu chep chuoi
} //Het ham bind_optional_text

static bool bind_filters(sqlite3_stmt *statement, const char *range_modifier, const char *sensor){ //Gan 2 tham so ?1, ?2 cua FILTER_CLAUSE
  return (bind_optional_text(statement, 1, range_modifier)) && (bind_optional_text(statement, 2, sensor)); //?1 khoang thoi gian, ?2 cam bien
} //Het ham bind_filters

static void copy_column_text(sqlite3_stmt *statement, int column, char *buffer, size_t size){ //Chep cot chuoi, cot NULL thanh chuoi rong
  const unsigned char *text = sqlite3_column_text(statement, column); //Con tro do SQLite quan ly

  if (text==NULL){ //Cot NULL
    buffer[0] = '\0'; //Chuoi rong
    return; //Xong
  } //Het kiem tra NULL
  snprintf(buffer, size, "%s", (const char *)text); //Chep, qua dai thi cat
} //Het ham copy_column_text

bool database_build_default_path(char *path, size_t size){ //Duong dan measurements.db canh file .exe
  wchar_t wide_path[DATABASE_PATH_MAXIMUM_LENGTH]; //Duong dan .exe dang UTF-16, dung ban W de giu dung ten thu muc tieng Viet
  wchar_t *separator; //Dau '\' cuoi cung
  DWORD length; //So ky tu GetModuleFileNameW ghi

  length = GetModuleFileNameW(NULL, wide_path, DATABASE_PATH_MAXIMUM_LENGTH); //Lay duong dan file .exe dang chay
  if ((length==0) || (length>=DATABASE_PATH_MAXIMUM_LENGTH)){ //Loi hoac duong dan bi cat
    snprintf(last_error, sizeof(last_error), "GetModuleFileName failed"); //Ghi loi
    return false; //That bai
  } //Het kiem tra GetModuleFileNameW
  separator = wcsrchr(wide_path, L'\\'); //Tim dau '\' cuoi
  if (separator==NULL){ //Duong dan la
    snprintf(last_error, sizeof(last_error), "Unexpected executable path"); //Ghi loi
    return false; //That bai
  } //Het kiem tra dau '\'
  separator[1] = L'\0'; //Giu thu muc, bo ten file .exe
  if (WideCharToMultiByte(CP_UTF8, 0, wide_path, -1, path, (int)size, NULL, NULL)==0){ //SQLite tren Windows can duong dan UTF-8
    snprintf(last_error, sizeof(last_error), "Cannot convert database path"); //Ghi loi
    return false; //That bai
  } //Het kiem tra doi ma
  if (strlen(path) + strlen(DATABASE_FILE_NAME)>=size){ //Khong du cho them ten file
    snprintf(last_error, sizeof(last_error), "Database path too long"); //Ghi loi
    return false; //That bai
  } //Het kiem tra do dai
  strcat(path, DATABASE_FILE_NAME); //Them ten file DB, da kiem tra du cho
  return true; //Thanh cong
} //Het ham database_build_default_path

bool database_open(const char *path){ //Mo DB va chuan bi cau lenh
  if (database!=NULL){ //Da mo roi
    return true; //Khong mo lai
  } //Het kiem tra da mo
  if (sqlite3_open_v2(path, &database, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL)!=SQLITE_OK){ //Mo, chua co thi tao file
    set_error("Cannot open database"); //sqlite3_open_v2 van tra handle de lay loi
    database_close(); //Giai phong handle loi
    return false; //That bai
  } //Het kiem tra mo DB
  if (sqlite3_busy_timeout(database, BUSY_TIMEOUT_MILLISECONDS)!=SQLITE_OK){ //Cho khi file bi khoa thay vi bao loi ngay
    set_error("Cannot set busy timeout"); //Ghi loi
    database_close(); //Dong DB
    return false; //That bai
  } //Het kiem tra busy timeout
  if (sqlite3_exec(database, CREATE_TABLES_SQL, NULL, NULL, NULL)!=SQLITE_OK){ //Tao bang, chuoi SQL co dinh khong chua du lieu nguoi dung
    set_error("Cannot create tables"); //Ghi loi
    database_close(); //Dong DB
    return false; //That bai
  } //Het kiem tra tao bang
  if (sqlite3_prepare_v2(database, "INSERT INTO measurements (timestamp, sensor, temperature, humidity) VALUES (?1, ?2, ?3, ?4);", -1, &insert_measurement_statement, NULL)!=SQLITE_OK){ //Chuan bi 1 lan, dung lai cho moi ban ghi
    set_error("Cannot prepare insert measurement"); //Ghi loi
    database_close(); //Dong DB
    return false; //That bai
  } //Het kiem tra chuan bi insert measurements
  if (sqlite3_prepare_v2(database, "INSERT INTO events (timestamp, direction, message) VALUES (?1, ?2, ?3);", -1, &insert_event_statement, NULL)!=SQLITE_OK){ //Chuan bi insert events
    set_error("Cannot prepare insert event"); //Ghi loi
    database_close(); //Dong DB
    return false; //That bai
  } //Het kiem tra chuan bi insert events
  return true; //Mo thanh cong
} //Het ham database_open

void database_close(void){ //Dong DB
  sqlite3_finalize(insert_measurement_statement); //Giai phong cau lenh, NULL thi khong lam gi
  insert_measurement_statement = NULL; //Danh dau da giai phong
  sqlite3_finalize(insert_event_statement); //Giai phong cau lenh
  insert_event_statement = NULL; //Danh dau da giai phong
  if (database!=NULL){ //Dang co ket noi
    if (sqlite3_close(database)!=SQLITE_OK){ //Con cau lenh chua finalize
      set_error("Cannot close database"); //Ghi loi de debug
    } //Het kiem tra dong
    database = NULL; //Danh dau da dong
  } //Het kiem tra ket noi
} //Het ham database_close

bool database_is_open(void){ //Kiem tra DB dang mo
  return database!=NULL; //Co ket noi la dang mo
} //Het ham database_is_open

const char *database_last_error(void){ //Tra chuoi loi gan nhat
  return last_error; //Chuoi tinh, khong can giai phong
} //Het ham database_last_error

bool database_insert_measurement(const char *timestamp, const char *sensor, double temperature, double humidity){ //Them 1 ban ghi do
  bool success; //Ket qua

  if ((check_open()==false) || (insert_measurement_statement==NULL)){ //DB chua san sang
    return false; //That bai
  } //Het kiem tra DB
  success = (sqlite3_bind_text(insert_measurement_statement, 1, timestamp, -1, SQLITE_TRANSIENT)==SQLITE_OK) && (sqlite3_bind_text(insert_measurement_statement, 2, sensor, -1, SQLITE_TRANSIENT)==SQLITE_OK) && (sqlite3_bind_double(insert_measurement_statement, 3, temperature)==SQLITE_OK) && (sqlite3_bind_double(insert_measurement_statement, 4, humidity)==SQLITE_OK) && (sqlite3_step(insert_measurement_statement)==SQLITE_DONE); //Gan 4 tham so roi chay, dung lai o buoc loi dau tien
  if (success==false){ //Co buoc loi
    set_error("Insert measurement failed"); //Ghi loi truoc khi reset
  } //Het kiem tra loi
  sqlite3_reset(insert_measurement_statement); //San sang cho lan sau
  sqlite3_clear_bindings(insert_measurement_statement); //Xoa tham so cu
  return success; //Tra ket qua
} //Het ham database_insert_measurement

bool database_insert_event(const char *timestamp, const char *direction, const char *message){ //Them 1 su kien
  bool success; //Ket qua

  if ((check_open()==false) || (insert_event_statement==NULL)){ //DB chua san sang
    return false; //That bai
  } //Het kiem tra DB
  success = (sqlite3_bind_text(insert_event_statement, 1, timestamp, -1, SQLITE_TRANSIENT)==SQLITE_OK) && (sqlite3_bind_text(insert_event_statement, 2, direction, -1, SQLITE_TRANSIENT)==SQLITE_OK) && (sqlite3_bind_text(insert_event_statement, 3, message, -1, SQLITE_TRANSIENT)==SQLITE_OK) && (sqlite3_step(insert_event_statement)==SQLITE_DONE); //Gan 3 tham so roi chay
  if (success==false){ //Co buoc loi
    set_error("Insert event failed"); //Ghi loi
  } //Het kiem tra loi
  sqlite3_reset(insert_event_statement); //San sang cho lan sau
  sqlite3_clear_bindings(insert_event_statement); //Xoa tham so cu
  return success; //Tra ket qua
} //Het ham database_insert_event

bool database_count_measurements(long long *count){ //Dem tong so ban ghi
  sqlite3_stmt *statement = NULL; //Cau lenh dem
  bool success = false; //Ket qua

  *count = 0; //Mac dinh 0
  if (check_open()==false){ //DB chua mo
    return false; //That bai
  } //Het kiem tra DB
  if (sqlite3_prepare_v2(database, "SELECT COUNT(*) FROM measurements;", -1, &statement, NULL)!=SQLITE_OK){ //Chuan bi cau lenh
    set_error("Count failed"); //Ghi loi
    return false; //That bai
  } //Het kiem tra chuan bi
  if (sqlite3_step(statement)==SQLITE_ROW){ //Co 1 dong ket qua
    *count = sqlite3_column_int64(statement, 0); //Doc so dem
    success = true; //Thanh cong
  } else { //Loi
    set_error("Count failed"); //Ghi loi
  } //Het kiem tra ket qua
  sqlite3_finalize(statement); //Giai phong cau lenh
  return success; //Tra ket qua
} //Het ham database_count_measurements

bool database_query_statistics(const char *range_modifier, const char *sensor, database_statistics_t *statistics){ //Thong ke bang SQL
  sqlite3_stmt *statement = NULL; //Cau lenh thong ke
  bool success = false; //Ket qua

  memset(statistics, 0, sizeof(*statistics)); //Mac dinh 0 mau
  if (check_open()==false){ //DB chua mo
    return false; //That bai
  } //Het kiem tra DB
  if (sqlite3_prepare_v2(database, "SELECT COUNT(*), MIN(temperature), MAX(temperature), AVG(temperature), MIN(humidity), MAX(humidity), AVG(humidity) FROM measurements" FILTER_CLAUSE ";", -1, &statement, NULL)!=SQLITE_OK){ //Mot cau lenh tinh het
    set_error("Statistics query failed"); //Ghi loi
    return false; //That bai
  } //Het kiem tra chuan bi
  if (bind_filters(statement, range_modifier, sensor)==false){ //Gan tham so loc
    set_error("Statistics query failed"); //Ghi loi
    sqlite3_finalize(statement); //Giai phong
    return false; //That bai
  } //Het kiem tra gan tham so
  if (sqlite3_step(statement)==SQLITE_ROW){ //Ham gop luon tra 1 dong
    statistics->sample_count = sqlite3_column_int64(statement, 0); //So mau
    statistics->temperature_minimum = sqlite3_column_double(statement, 1); //MIN nhiet do, NULL thanh 0 khi khong co mau
    statistics->temperature_maximum = sqlite3_column_double(statement, 2); //MAX nhiet do
    statistics->temperature_average = sqlite3_column_double(statement, 3); //AVG nhiet do
    statistics->humidity_minimum = sqlite3_column_double(statement, 4); //MIN do am
    statistics->humidity_maximum = sqlite3_column_double(statement, 5); //MAX do am
    statistics->humidity_average = sqlite3_column_double(statement, 6); //AVG do am
    success = true; //Thanh cong
  } else { //Loi
    set_error("Statistics query failed"); //Ghi loi
  } //Het kiem tra ket qua
  sqlite3_finalize(statement); //Giai phong cau lenh
  return success; //Tra ket qua
} //Het ham database_query_statistics

int database_query_history(const char *range_modifier, const char *sensor, database_measurement_t *rows, int maximum_rows){ //Lich su moi nhat truoc
  sqlite3_stmt *statement = NULL; //Cau lenh truy van
  int count = 0; //So dong da doc
  int step_result; //Ket qua sqlite3_step

  if (check_open()==false){ //DB chua mo
    return -1; //Bao loi
  } //Het kiem tra DB
  if (sqlite3_prepare_v2(database, "SELECT timestamp, sensor, temperature, humidity FROM measurements" FILTER_CLAUSE " ORDER BY timestamp DESC, id DESC LIMIT ?3;", -1, &statement, NULL)!=SQLITE_OK){ //Moi nhat truoc, gioi han so dong
    set_error("History query failed"); //Ghi loi
    return -1; //Bao loi
  } //Het kiem tra chuan bi
  if ((bind_filters(statement, range_modifier, sensor)==false) || (sqlite3_bind_int(statement, 3, maximum_rows)!=SQLITE_OK)){ //Gan tham so loc va gioi han
    set_error("History query failed"); //Ghi loi
    sqlite3_finalize(statement); //Giai phong
    return -1; //Bao loi
  } //Het kiem tra gan tham so
  step_result = sqlite3_step(statement); //Doc dong dau
  while ((step_result==SQLITE_ROW) && (count<maximum_rows)){ //Con dong va con cho
    copy_column_text(statement, 0, rows[count].timestamp, sizeof(rows[count].timestamp)); //Cot thoi gian
    copy_column_text(statement, 1, rows[count].sensor, sizeof(rows[count].sensor)); //Cot cam bien
    rows[count].temperature = sqlite3_column_double(statement, 2); //Cot nhiet do
    rows[count].humidity = sqlite3_column_double(statement, 3); //Cot do am
    count++; //Them 1 dong
    step_result = sqlite3_step(statement); //Doc dong tiep
  } //Het vong lap doc dong
  if ((step_result!=SQLITE_DONE) && (step_result!=SQLITE_ROW)){ //Dung vi loi chu khong phai het dong
    set_error("History query failed"); //Ghi loi
    count = -1; //Bao loi
  } //Het kiem tra loi
  sqlite3_finalize(statement); //Giai phong cau lenh
  return count; //Tra so dong
} //Het ham database_query_history

int database_query_sensors(char names[][PROTOCOL_SENSOR_NAME_MAXIMUM_LENGTH], int maximum_count){ //Cac ten cam bien khac nhau trong DB
  sqlite3_stmt *statement = NULL; //Cau lenh truy van
  int count = 0; //So ten da doc
  int step_result; //Ket qua sqlite3_step

  if (check_open()==false){ //DB chua mo
    return -1; //Bao loi
  } //Het kiem tra DB
  if (sqlite3_prepare_v2(database, "SELECT DISTINCT sensor FROM measurements ORDER BY sensor LIMIT ?1;", -1, &statement, NULL)!=SQLITE_OK){ //Sap xep theo ten
    set_error("Sensor query failed"); //Ghi loi
    return -1; //Bao loi
  } //Het kiem tra chuan bi
  if (sqlite3_bind_int(statement, 1, maximum_count)!=SQLITE_OK){ //Gioi han so ten
    set_error("Sensor query failed"); //Ghi loi
    sqlite3_finalize(statement); //Giai phong
    return -1; //Bao loi
  } //Het kiem tra gan tham so
  step_result = sqlite3_step(statement); //Doc dong dau
  while ((step_result==SQLITE_ROW) && (count<maximum_count)){ //Con dong va con cho
    copy_column_text(statement, 0, names[count], PROTOCOL_SENSOR_NAME_MAXIMUM_LENGTH); //Chep ten
    count++; //Them 1 ten
    step_result = sqlite3_step(statement); //Doc dong tiep
  } //Het vong lap doc ten
  if ((step_result!=SQLITE_DONE) && (step_result!=SQLITE_ROW)){ //Dung vi loi
    set_error("Sensor query failed"); //Ghi loi
    count = -1; //Bao loi
  } //Het kiem tra loi
  sqlite3_finalize(statement); //Giai phong cau lenh
  return count; //Tra so ten
} //Het ham database_query_sensors

static void write_csv_text(FILE *file, const char *text){ //Ghi 1 o chuoi CSV, boc ngoac kep neu chua ky tu dac biet
  if (strpbrk(text, ",\"\r\n")==NULL){ //Khong co ky tu dac biet
    fputs(text, file); //Ghi nguyen van
    return; //Xong
  } //Het kiem tra ky tu dac biet
  fputc('"', file); //Mo ngoac kep
  while (*text!='\0'){ //Duyet tung ky tu
    if (*text=='"'){ //Dau ngoac kep trong noi dung
      fputc('"', file); //CSV nhan doi dau ngoac kep
    } //Het kiem tra ngoac kep
    fputc(*text, file); //Ghi ky tu
    text++; //Sang ky tu sau
  } //Het vong lap ky tu
  fputc('"', file); //Dong ngoac kep
} //Het ham write_csv_text

bool database_export_csv(const char *file_path, const char *range_modifier, const char *sensor, long long *exported_count){ //Xuat CSV
  sqlite3_stmt *statement = NULL; //Cau lenh truy van
  FILE *file; //File CSV
  int step_result; //Ket qua sqlite3_step
  bool success = true; //Ket qua

  *exported_count = 0; //Chua xuat dong nao
  if (check_open()==false){ //DB chua mo
    return false; //That bai
  } //Het kiem tra DB
  if (sqlite3_prepare_v2(database, "SELECT id, timestamp, sensor, temperature, humidity FROM measurements" FILTER_CLAUSE " ORDER BY timestamp ASC, id ASC;", -1, &statement, NULL)!=SQLITE_OK){ //Cu nhat truoc, khong gioi han so dong
    set_error("Export query failed"); //Ghi loi
    return false; //That bai
  } //Het kiem tra chuan bi
  if (bind_filters(statement, range_modifier, sensor)==false){ //Gan tham so loc
    set_error("Export query failed"); //Ghi loi
    sqlite3_finalize(statement); //Giai phong
    return false; //That bai
  } //Het kiem tra gan tham so
  file = fopen(file_path, "w"); //Tao file, che do van ban de xuong dong kieu Windows
  if (file==NULL){ //Khong tao duoc file
    snprintf(last_error, sizeof(last_error), "Cannot create file: %s", strerror(errno)); //Ghi loi
    sqlite3_finalize(statement); //Giai phong
    return false; //That bai
  } //Het kiem tra fopen
  fputs("id,timestamp,sensor,temperature,humidity\n", file); //Dong tieu de
  step_result = sqlite3_step(statement); //Doc dong dau
  while (step_result==SQLITE_ROW){ //Con dong
    fprintf(file, "%lld,", (long long)sqlite3_column_int64(statement, 0)); //Cot id
    write_csv_text(file, (const char *)sqlite3_column_text(statement, 1)); //Cot thoi gian, NOT NULL nen khong rong
    fputc(',', file); //Dau phan cach
    write_csv_text(file, (const char *)sqlite3_column_text(statement, 2)); //Cot cam bien
    fprintf(file, ",%.1f,%.1f\n", sqlite3_column_double(statement, 3), sqlite3_column_double(statement, 4)); //Nhiet do, do am 1 chu so thap phan
    (*exported_count)++; //Dem dong
    step_result = sqlite3_step(statement); //Doc dong tiep
  } //Het vong lap ghi dong
  if (step_result!=SQLITE_DONE){ //Dung vi loi
    set_error("Export query failed"); //Ghi loi
    success = false; //That bai
  } //Het kiem tra loi truy van
  if (ferror(file)!=0){ //Ghi file loi, vi du het dia
    snprintf(last_error, sizeof(last_error), "Cannot write file"); //Ghi loi
    success = false; //That bai
  } //Het kiem tra loi ghi
  if (fclose(file)!=0){ //Dong file loi, du lieu cuoi co the chua ghi
    snprintf(last_error, sizeof(last_error), "Cannot close file: %s", strerror(errno)); //Ghi loi
    success = false; //That bai
  } //Het kiem tra fclose
  sqlite3_finalize(statement); //Giai phong cau lenh
  return success; //Tra ket qua
} //Het ham database_export_csv
