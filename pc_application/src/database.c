#include <errno.h> //Bien errno khi fopen loi
#include <stdio.h> //Ham snprintf, fopen, fprintf, fclose
#include <string.h> //Ham strlen, strchr, strerror, strcat
#include <wchar.h> //Ham wcsrchr
#include <windows.h> //Ham GetModuleFileNameW, WideCharToMultiByte
#include <sqlite3.h> //Thu vien SQLite
#include "database.h" //Khai bao cac ham cua module nay

#define ERROR_TEXT_LENGTH 512 //Do dai toi da chuoi loi
#define BUSY_TIMEOUT_MILLISECONDS 2000 //Cho toi da 2 s neu file DB dang bi chuong trinh khac khoa
#define UPGRADE_MESSAGE_LENGTH 256 //Do dai toi da thong bao nang cap schema
#define FILTER_CLAUSE " WHERE (?1 IS NULL OR timestamp>=datetime('now', 'localtime', ?1)) AND (?2 IS NULL OR sensor=?2)" //Loc khoang thoi gian va cam bien bang tham so, khong ghep chuoi
#define RANGE_CLAUSE " WHERE (?1 IS NULL OR timestamp>=datetime('now', 'localtime', ?1))" //Chi loc khoang thoi gian, dung cho bang rejected_measurements
#define STRINGIFY_VALUE(value) #value //Doi doi so macro thanh chuoi
#define STRINGIFY(value) STRINGIFY_VALUE(value) //Mo macro truoc roi moi doi thanh chuoi, dung cho PRAGMA user_version
#define SCHEMA_VERSION_UNIQUE 1 //Phien ban schema bat dau co chi muc UNIQUE, DB cu hon phai xoa ban ghi trung truoc
#define COLUMN_LIST_LENGTH 64 //Du cho "sequence, synced"
#define MESH_STATISTICS_COLUMN_COUNT 10 //So cot so cua bang mesh_statistics, khong tinh id va timestamp

static const char *const PAIR_FROM_SQL = //Ghep moi ban ghi cam bien 1 (?2) voi ban ghi cam bien 2 (?3) gan nhat, lech toi da 1 s, la cung 1 lan do
  " FROM measurements AS first" //Ban ghi cam bien 1
  " JOIN measurements AS second ON second.id=(" //Ban ghi cam bien 2 duoc chon boi truy van con
  "SELECT candidate.id FROM measurements AS candidate" //Cac ung vien cua cam bien 2
  " WHERE candidate.sensor=?3" //Dung ten cam bien 2
  " AND candidate.timestamp BETWEEN datetime(first.timestamp, '-1 seconds') AND datetime(first.timestamp, '+1 seconds')" //Lech toi da 1 s, dung chi muc (sensor, timestamp)
  " ORDER BY abs(julianday(candidate.timestamp) - julianday(first.timestamp)), candidate.timestamp DESC" //Gan nhat truoc, bang nhau thi lay ban ghi sau vi AHT20 gui sau DHT22 80 ms
  " LIMIT 1)" //Chi 1 ban ghi, tranh 1 lan do bi dem 2 lan
  " WHERE first.sensor=?2" //Dung ten cam bien 1
  " AND (?1 IS NULL OR first.timestamp>=datetime('now', 'localtime', ?1))"; //Khoang thoi gian da chon

static sqlite3 *database = NULL; //Ket noi DB dang mo
static sqlite3_stmt *insert_measurement_statement = NULL; //Cau lenh INSERT measurements chuan bi san
static sqlite3_stmt *insert_rejected_statement = NULL; //Cau lenh INSERT rejected_measurements chuan bi san
static sqlite3_stmt *insert_event_statement = NULL; //Cau lenh INSERT events chuan bi san
static sqlite3_stmt *insert_mesh_statement = NULL; //Cau lenh INSERT mesh_statistics chuan bi san
static long long duplicate_count = 0; //So ban ghi trung da bo qua tu luc mo chuong trinh
static _Thread_local char last_error[ERROR_TEXT_LENGTH] = ""; //Loi gan nhat, moi thread 1 ban de thread dong bo khong ghi de loi cua thread giao dien
static char upgrade_message[UPGRADE_MESSAGE_LENGTH] = ""; //Mo ta nang cap schema lan mo gan nhat

static const char *const CREATE_TABLES_SQL = //Tao bang chua co, DB moi co san cot sequence
  "CREATE TABLE IF NOT EXISTS measurements (" //Bang du lieu do
  "id INTEGER PRIMARY KEY AUTOINCREMENT, " //Khoa chinh tu tang
  "timestamp TEXT NOT NULL, " //'YYYY-MM-DD HH:MM:SS' gio dia phuong
  "sensor TEXT NOT NULL, " //Ten cam bien
  "temperature REAL NOT NULL, " //Nhiet do
  "humidity REAL NOT NULL, " //Do am
  "sequence INTEGER, " //So thu tu chu ky do lay tu dong DATA, ban ghi cua phien ban cu la NULL
  "synced INTEGER NOT NULL DEFAULT 0);" //0 chua dong bo, 1 da len cloud, 2 cloud tu choi
  "CREATE TABLE IF NOT EXISTS events (" //Bang su kien
  "id INTEGER PRIMARY KEY AUTOINCREMENT, " //Khoa chinh tu tang
  "timestamp TEXT NOT NULL, " //Thoi diem
  "direction TEXT NOT NULL, " //'RX' hoac 'TX'
  "message TEXT NOT NULL);" //CONFIG, OK, ERROR, STATUS va cac lenh da gui
  "CREATE TABLE IF NOT EXISTS rejected_measurements (" //Bang dong DATA bi loai
  "id INTEGER PRIMARY KEY AUTOINCREMENT, " //Khoa chinh tu tang
  "timestamp TEXT NOT NULL, " //Thoi diem nhan
  "raw_line TEXT NOT NULL, " //Dong goc board gui
  "reason TEXT NOT NULL);" //Ly do loai
  "CREATE TABLE IF NOT EXISTS mesh_statistics (" //Bang thong ke mang mesh, moi dong MESH 1 ban ghi, khong dong bo len cloud
  "id INTEGER PRIMARY KEY AUTOINCREMENT, " //Khoa chinh tu tang
  "timestamp TEXT NOT NULL, " //'YYYY-MM-DD HH:MM:SS' gio dia phuong, cung dinh dang measurements
  "received_count INTEGER NOT NULL, " //So goi nhan
  "lost_count INTEGER NOT NULL, " //So goi mat
  "loss_tenths INTEGER NOT NULL, " //Ty le mat goi, phan nghin
  "duplicate_count INTEGER NOT NULL, " //So goi trung
  "relayed_count INTEGER NOT NULL, " //So goi chuyen tiep
  "restart_count INTEGER NOT NULL, " //So lan sensor_node khoi dong lai
  "ping_received_count INTEGER NOT NULL, " //So ping duoc tra loi
  "ping_sent_count INTEGER NOT NULL, " //So ping da gui
  "round_trip_milliseconds INTEGER NOT NULL, " //RTT gan nhat
  "average_round_trip_milliseconds INTEGER NOT NULL);"; //RTT trung binh

static const char *const CREATE_INDEXES_SQL = //Tao chi muc, chay sau khi da xoa ban ghi trung
  "CREATE INDEX IF NOT EXISTS index_measurements_timestamp ON measurements(timestamp);" //Loc theo thoi gian nhanh
  "CREATE UNIQUE INDEX IF NOT EXISTS index_measurements_unique ON measurements(sensor, timestamp);" //Chong ghi trung, INSERT OR IGNORE dua vao chi muc nay
  "CREATE INDEX IF NOT EXISTS index_rejected_timestamp ON rejected_measurements(timestamp);" //Lay dong bi loai moi nhat nhanh
  "CREATE INDEX IF NOT EXISTS index_measurements_synced ON measurements(synced);" //Thread dong bo tim ban ghi synced = 0 nhanh
  "CREATE INDEX IF NOT EXISTS index_mesh_statistics_timestamp ON mesh_statistics(timestamp);"; //Xuat CSV mesh theo khoang thoi gian nhanh

static const char *const REMOVE_DUPLICATES_SQL = //Xoa ban ghi trung cua DB cu, giu ban ghi id nho nhat
  "DELETE FROM measurements WHERE id NOT IN (SELECT MIN(id) FROM measurements GROUP BY sensor, timestamp);"; //Moi cap (sensor, timestamp) con 1 dong

static void set_connection_error(sqlite3 *connection, const char *context){ //Ghi loi gan nhat kem thong bao SQLite cua 1 ket noi bat ky
  if (connection==NULL){ //Chua co ket noi
    snprintf(last_error, sizeof(last_error), "%s: database is not open", context); //Khong goi sqlite3_errmsg voi NULL
  } else { //Co ket noi
    snprintf(last_error, sizeof(last_error), "%s: %s", context, sqlite3_errmsg(connection)); //Kem noi dung loi SQLite
  } //Het kiem tra ket noi
} //Het ham set_connection_error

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

static bool execute_sql(const char *sql, const char *context){ //Chay chuoi SQL co dinh, khong chua du lieu nguoi dung
  if (sqlite3_exec(database, sql, NULL, NULL, NULL)!=SQLITE_OK){ //Chay loi
    set_error(context); //Ghi loi kem noi dung SQLite
    return false; //That bai
  } //Het kiem tra chay
  return true; //Thanh cong
} //Het ham execute_sql

static bool read_integer(const char *sql, int *value, const char *context){ //Chay truy van tra 1 so nguyen, vi du PRAGMA user_version
  sqlite3_stmt *statement = NULL; //Cau lenh
  bool success = false; //Ket qua

  if (sqlite3_prepare_v2(database, sql, -1, &statement, NULL)!=SQLITE_OK){ //Chuan bi loi
    set_error(context); //Ghi loi
    return false; //That bai
  } //Het kiem tra chuan bi
  if (sqlite3_step(statement)==SQLITE_ROW){ //Co 1 dong ket qua
    *value = sqlite3_column_int(statement, 0); //Doc so
    success = true; //Thanh cong
  } else { //Loi
    set_error(context); //Ghi loi
  } //Het kiem tra ket qua
  sqlite3_finalize(statement); //Giai phong
  return success; //Tra ket qua
} //Het ham read_integer

static bool add_column_if_missing(const char *column, const char *alter_sql, bool *added){ //Them cot neu bang measurements chua co, dung trong transaction cua upgrade_schema
  char sql[256]; //Cau lenh dem cot
  int present = 0; //So cot trung ten

  *added = false; //Mac dinh khong them
  snprintf(sql, sizeof(sql), "SELECT COUNT(*) FROM pragma_table_info('measurements') WHERE name='%s';", column); //Ten cot la hang so trong code, khong phai du lieu nguoi dung
  if (read_integer(sql, &present, "Cannot read table columns")==false){ //Doc danh sach cot
    return false; //That bai
  } //Het kiem tra doc cot
  if (present>0){ //Da co cot
    return true; //Khong can them
  } //Het kiem tra cot
  if (execute_sql(alter_sql, "Cannot add column")==false){ //Them cot, ban ghi cu nhan gia tri mac dinh
    return false; //That bai
  } //Het kiem tra ALTER TABLE
  *added = true; //Ghi nhan de bao
  return true; //Thanh cong
} //Het ham add_column_if_missing

static void append_column_name(char *list, size_t size, const char *column){ //Them ten cot vao danh sach "a, b" cho thong bao
  size_t length = strlen(list); //Do dai hien tai

  snprintf(list + length, size - length, "%s%s", (length>0) ? ", " : "", column); //Them dau phay neu da co ten truoc
} //Het ham append_column_name

static bool table_exists(const char *table, bool *exists){ //Kiem tra bang da co trong file DB
  char sql[256]; //Cau lenh dem bang
  int count = 0; //So bang trung ten

  *exists = false; //Mac dinh chua co
  snprintf(sql, sizeof(sql), "SELECT COUNT(*) FROM sqlite_master WHERE type='table' AND name='%s';", table); //Ten bang la hang so trong code, khong phai du lieu nguoi dung
  if (read_integer(sql, &count, "Cannot read table list")==false){ //Doc danh sach bang
    return false; //That bai
  } //Het kiem tra doc bang
  *exists = count>0; //Co bang
  return true; //Thanh cong
} //Het ham table_exists

static bool upgrade_schema(void){ //Tao bang moi va nang cap DB cu len DATABASE_SCHEMA_VERSION trong 1 transaction
  int version = 0; //PRAGMA user_version hien tai
  int removed_count = 0; //So ban ghi trung da xoa
  bool measurements_existed = false; //File da co bang measurements, tuc la DB cu chu khong phai DB moi tao
  bool mesh_existed = false; //File da co bang mesh_statistics
  bool added_sequence = false; //Da them cot sequence
  bool added_synced = false; //Da them cot synced
  char added_columns[COLUMN_LIST_LENGTH] = ""; //Ten cac cot vua them, cho thong bao

  upgrade_message[0] = '\0'; //Chua nang cap gi
  if (read_integer("PRAGMA user_version;", &version, "Cannot read schema version")==false){ //Doc phien ban schema
    return false; //That bai
  } //Het kiem tra doc phien ban
  if (execute_sql("BEGIN IMMEDIATE;", "Cannot start upgrade")==false){ //Khoa ghi ngay, loi giua chung thi ROLLBACK, DB cu khong hong
    return false; //That bai
  } //Het kiem tra BEGIN
  if ((table_exists("measurements", &measurements_existed)==false) || (table_exists("mesh_statistics", &mesh_existed)==false)){ //Ghi nhan bang nao da co truoc khi tao
    execute_sql("ROLLBACK;", "Rollback failed"); //Huy transaction
    return false; //That bai
  } //Het kiem tra danh sach bang
  if ((execute_sql(CREATE_TABLES_SQL, "Cannot create tables")==false) || (add_column_if_missing("sequence", "ALTER TABLE measurements ADD COLUMN sequence INTEGER;", &added_sequence)==false) || (add_column_if_missing("synced", "ALTER TABLE measurements ADD COLUMN synced INTEGER NOT NULL DEFAULT 0;", &added_synced)==false)){ //Tao bang chua co, them cot cua schema 1 va 2, ban ghi cu co synced = 0 nen se duoc dong bo
    execute_sql("ROLLBACK;", "Rollback failed"); //Huy thay doi
    return false; //That bai
  } //Het kiem tra tao bang va them cot
  if (version<SCHEMA_VERSION_UNIQUE){ //DB cu chua co chi muc UNIQUE, co the dang co ban ghi trung
    if (execute_sql(REMOVE_DUPLICATES_SQL, "Cannot remove duplicate rows")==false){ //Xoa trung, giu id nho nhat
      execute_sql("ROLLBACK;", "Rollback failed"); //Huy thay doi
      return false; //That bai
    } //Het kiem tra xoa trung
    removed_count = sqlite3_changes(database); //So dong vua xoa
  } //Het kiem tra phien ban
  if ((execute_sql(CREATE_INDEXES_SQL, "Cannot create indexes")==false) || (execute_sql("PRAGMA user_version=" STRINGIFY(DATABASE_SCHEMA_VERSION) ";", "Cannot write schema version")==false)){ //Tao chi muc UNIQUE sau khi het trung, chi muc synced, ghi phien ban
    execute_sql("ROLLBACK;", "Rollback failed"); //Huy thay doi
    return false; //That bai
  } //Het kiem tra chi muc
  if (execute_sql("COMMIT;", "Cannot commit upgrade")==false){ //Ghi xuong file
    execute_sql("ROLLBACK;", "Rollback failed"); //Huy thay doi
    return false; //That bai
  } //Het kiem tra COMMIT
  if (added_sequence){ //Vua them cot sequence
    append_column_name(added_columns, sizeof(added_columns), "sequence"); //Ghi ten
  } //Het kiem tra sequence
  if (added_synced){ //Vua them cot synced
    append_column_name(added_columns, sizeof(added_columns), "synced"); //Ghi ten
  } //Het kiem tra synced
  if ((version<DATABASE_SCHEMA_VERSION) && ((added_columns[0]!='\0') || (removed_count>0) || ((measurements_existed) && (mesh_existed==false)))){ //Co nang cap DB cu, DB moi tao thi khong bao
    snprintf(upgrade_message, sizeof(upgrade_message), "Database upgraded from schema %d to %d: column(s) added: %s, table(s) added: %s, %d duplicate row(s) removed", version, DATABASE_SCHEMA_VERSION, (added_columns[0]!='\0') ? added_columns : "none", ((measurements_existed) && (mesh_existed==false)) ? "mesh_statistics" : "none", removed_count); //Mo ta de ghi log, vi du "Database upgraded from schema 2 to 3: ..."
  } //Het kiem tra co nang cap
  return true; //Thanh cong
} //Het ham upgrade_schema

const char *database_upgrade_message(void){ //Mo ta nang cap lan mo gan nhat
  return upgrade_message; //Chuoi tinh, rong neu khong nang cap
} //Het ham database_upgrade_message

bool database_open(const char *path){ //Mo DB, nang cap schema va chuan bi cau lenh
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
  if (upgrade_schema()==false){ //Tao bang, nang cap DB cu
    database_close(); //Dong DB, last_error da co noi dung
    return false; //That bai
  } //Het kiem tra nang cap
  if (execute_sql("PRAGMA journal_mode=WAL;", "Cannot enable WAL")==false){ //WAL cho thread dong bo doc trong luc thread giao dien ghi, it bi khoa
    last_error[0] = '\0'; //Khong bat buoc, o dia mang co the khong ho tro, van chay voi journal mac dinh
  } //Het kiem tra WAL
  if (sqlite3_prepare_v2(database, "INSERT OR IGNORE INTO measurements (timestamp, sensor, temperature, humidity, sequence) VALUES (?1, ?2, ?3, ?4, ?5);", -1, &insert_measurement_statement, NULL)!=SQLITE_OK){ //Trung (sensor, timestamp) thi bo qua, khong bao loi
    set_error("Cannot prepare insert measurement"); //Ghi loi
    database_close(); //Dong DB
    return false; //That bai
  } //Het kiem tra chuan bi insert measurements
  if (sqlite3_prepare_v2(database, "INSERT INTO rejected_measurements (timestamp, raw_line, reason) VALUES (?1, ?2, ?3);", -1, &insert_rejected_statement, NULL)!=SQLITE_OK){ //Chuan bi insert dong bi loai
    set_error("Cannot prepare insert rejected"); //Ghi loi
    database_close(); //Dong DB
    return false; //That bai
  } //Het kiem tra chuan bi insert rejected_measurements
  if (sqlite3_prepare_v2(database, "INSERT INTO events (timestamp, direction, message) VALUES (?1, ?2, ?3);", -1, &insert_event_statement, NULL)!=SQLITE_OK){ //Chuan bi insert events
    set_error("Cannot prepare insert event"); //Ghi loi
    database_close(); //Dong DB
    return false; //That bai
  } //Het kiem tra chuan bi insert events
  if (sqlite3_prepare_v2(database, "INSERT INTO mesh_statistics (timestamp, received_count, lost_count, loss_tenths, duplicate_count, relayed_count, restart_count, ping_received_count, ping_sent_count, round_trip_milliseconds, average_round_trip_milliseconds) VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, ?9, ?10, ?11);", -1, &insert_mesh_statement, NULL)!=SQLITE_OK){ //Chuan bi insert mesh_statistics
    set_error("Cannot prepare insert mesh statistics"); //Ghi loi
    database_close(); //Dong DB
    return false; //That bai
  } //Het kiem tra chuan bi insert mesh_statistics
  return true; //Mo thanh cong
} //Het ham database_open

void database_close(void){ //Dong DB
  sqlite3_finalize(insert_measurement_statement); //Giai phong cau lenh, NULL thi khong lam gi
  insert_measurement_statement = NULL; //Danh dau da giai phong
  sqlite3_finalize(insert_rejected_statement); //Giai phong cau lenh
  insert_rejected_statement = NULL; //Danh dau da giai phong
  sqlite3_finalize(insert_event_statement); //Giai phong cau lenh
  insert_event_statement = NULL; //Danh dau da giai phong
  sqlite3_finalize(insert_mesh_statement); //Giai phong cau lenh
  insert_mesh_statement = NULL; //Danh dau da giai phong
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

bool database_validate_measurement(double temperature, double humidity, char *reason, size_t reason_size){ //Kiem tra pham vi truoc khi luu
  if ((temperature<DATABASE_TEMPERATURE_MINIMUM) || (temperature>DATABASE_TEMPERATURE_MAXIMUM)){ //Nhiet do ngoai [-40, 85]
    snprintf(reason, reason_size, "Temperature %.1f out of range [%.0f, %.0f]", temperature, DATABASE_TEMPERATURE_MINIMUM, DATABASE_TEMPERATURE_MAXIMUM); //Ghi ly do kem gia tri
    return false; //Vo ly
  } //Het kiem tra nhiet do
  if ((humidity<DATABASE_HUMIDITY_MINIMUM) || (humidity>DATABASE_HUMIDITY_MAXIMUM)){ //Do am ngoai [0, 100]
    snprintf(reason, reason_size, "Humidity %.1f out of range [%.0f, %.0f]", humidity, DATABASE_HUMIDITY_MINIMUM, DATABASE_HUMIDITY_MAXIMUM); //Ghi ly do kem gia tri
    return false; //Vo ly
  } //Het kiem tra do am
  reason[0] = '\0'; //Khong co ly do
  return true; //Hop le
} //Het ham database_validate_measurement

database_insert_result_t database_insert_measurement(const char *timestamp, const char *sensor, double temperature, double humidity, uint32_t sequence){ //Them 1 ban ghi do, trung thi bo qua
  database_insert_result_t result = DATABASE_INSERT_FAILED; //Ket qua, mac dinh loi
  bool success; //Gan tham so va chay thanh cong

  if ((check_open()==false) || (insert_measurement_statement==NULL)){ //DB chua san sang
    return DATABASE_INSERT_FAILED; //That bai
  } //Het kiem tra DB
  success = (sqlite3_bind_text(insert_measurement_statement, 1, timestamp, -1, SQLITE_TRANSIENT)==SQLITE_OK) && (sqlite3_bind_text(insert_measurement_statement, 2, sensor, -1, SQLITE_TRANSIENT)==SQLITE_OK) && (sqlite3_bind_double(insert_measurement_statement, 3, temperature)==SQLITE_OK) && (sqlite3_bind_double(insert_measurement_statement, 4, humidity)==SQLITE_OK) && (sqlite3_bind_int64(insert_measurement_statement, 5, (sqlite3_int64)sequence)==SQLITE_OK) && (sqlite3_step(insert_measurement_statement)==SQLITE_DONE); //Gan 5 tham so roi chay, dung lai o buoc loi dau tien
  if (success==false){ //Co buoc loi
    set_error("Insert measurement failed"); //Ghi loi truoc khi reset
  } else if (sqlite3_changes(database)==0){ //INSERT OR IGNORE khong them dong nao vi trung chi muc UNIQUE
    duplicate_count++; //Dem ban ghi trung
    result = DATABASE_INSERT_DUPLICATE; //Bao trung
  } else { //Da them 1 dong
    result = DATABASE_INSERT_STORED; //Bao da luu
  } //Het kiem tra ket qua
  sqlite3_reset(insert_measurement_statement); //San sang cho lan sau
  sqlite3_clear_bindings(insert_measurement_statement); //Xoa tham so cu
  return result; //Tra ket qua
} //Het ham database_insert_measurement

bool database_insert_rejected(const char *timestamp, const char *raw_line, const char *reason){ //Luu 1 dong bi loai
  bool success; //Ket qua

  if ((check_open()==false) || (insert_rejected_statement==NULL)){ //DB chua san sang
    return false; //That bai
  } //Het kiem tra DB
  success = (sqlite3_bind_text(insert_rejected_statement, 1, timestamp, -1, SQLITE_TRANSIENT)==SQLITE_OK) && (sqlite3_bind_text(insert_rejected_statement, 2, raw_line, -1, SQLITE_TRANSIENT)==SQLITE_OK) && (sqlite3_bind_text(insert_rejected_statement, 3, reason, -1, SQLITE_TRANSIENT)==SQLITE_OK) && (sqlite3_step(insert_rejected_statement)==SQLITE_DONE); //Gan 3 tham so roi chay
  if (success==false){ //Co buoc loi
    set_error("Insert rejected line failed"); //Ghi loi
  } //Het kiem tra loi
  sqlite3_reset(insert_rejected_statement); //San sang cho lan sau
  sqlite3_clear_bindings(insert_rejected_statement); //Xoa tham so cu
  return success; //Tra ket qua
} //Het ham database_insert_rejected

long long database_duplicate_count(void){ //So ban ghi trung da bo qua
  return duplicate_count; //Dem trong phien chay nay
} //Het ham database_duplicate_count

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

bool database_insert_mesh_statistics(const char *timestamp, const protocol_mesh_statistics_t *statistics){ //Them 1 dong thong ke mesh
  uint32_t values[MESH_STATISTICS_COLUMN_COUNT]; //Gia tri cac cot so, cung thu tu cau lenh INSERT
  bool success; //Ket qua
  int index; //Chi so cot

  if ((check_open()==false) || (insert_mesh_statement==NULL)){ //DB chua san sang
    return false; //That bai
  } //Het kiem tra DB
  values[0] = statistics->received_count; //?2
  values[1] = statistics->lost_count; //?3
  values[2] = statistics->loss_tenths; //?4
  values[3] = statistics->duplicate_count; //?5
  values[4] = statistics->relayed_count; //?6
  values[5] = statistics->restart_count; //?7
  values[6] = statistics->ping_received_count; //?8
  values[7] = statistics->ping_sent_count; //?9
  values[8] = statistics->round_trip_milliseconds; //?10
  values[9] = statistics->average_round_trip_milliseconds; //?11
  success = sqlite3_bind_text(insert_mesh_statement, 1, timestamp, -1, SQLITE_TRANSIENT)==SQLITE_OK; //?1 thoi diem nhan
  for (index = 0; (success) && (index<MESH_STATISTICS_COLUMN_COUNT); index++){ //Gan 10 cot so
    success = sqlite3_bind_int64(insert_mesh_statement, index + 2, (sqlite3_int64)values[index])==SQLITE_OK; //Dung int64 de giu ca gia tri uint32_t lon
  } //Het vong lap gan tham so
  success = (success) && (sqlite3_step(insert_mesh_statement)==SQLITE_DONE); //Chay cau lenh
  if (success==false){ //Co buoc loi
    set_error("Insert mesh statistics failed"); //Ghi loi
  } //Het kiem tra loi
  sqlite3_reset(insert_mesh_statement); //San sang cho lan sau
  sqlite3_clear_bindings(insert_mesh_statement); //Xoa tham so cu
  return success; //Tra ket qua
} //Het ham database_insert_mesh_statistics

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

bool database_count_rejected(const char *range_modifier, long long *count){ //Dem dong bi loai trong khoang
  sqlite3_stmt *statement = NULL; //Cau lenh dem
  bool success = false; //Ket qua

  *count = 0; //Mac dinh 0
  if (check_open()==false){ //DB chua mo
    return false; //That bai
  } //Het kiem tra DB
  if (sqlite3_prepare_v2(database, "SELECT COUNT(*) FROM rejected_measurements" RANGE_CLAUSE ";", -1, &statement, NULL)!=SQLITE_OK){ //Chuan bi cau lenh
    set_error("Count rejected failed"); //Ghi loi
    return false; //That bai
  } //Het kiem tra chuan bi
  if ((bind_optional_text(statement, 1, range_modifier)) && (sqlite3_step(statement)==SQLITE_ROW)){ //Gan khoang thoi gian roi chay
    *count = sqlite3_column_int64(statement, 0); //Doc so dem
    success = true; //Thanh cong
  } else { //Loi
    set_error("Count rejected failed"); //Ghi loi
  } //Het kiem tra ket qua
  sqlite3_finalize(statement); //Giai phong cau lenh
  return success; //Tra ket qua
} //Het ham database_count_rejected

static bool prepare_comparison(const char *select_sql, const char *suffix_sql, const char *range_modifier, const char *first_sensor, const char *second_sensor, sqlite3_stmt **statement){ //Ghep SELECT voi PAIR_FROM_SQL, chuan bi va gan 3 tham so
  char sql[2048]; //Cau lenh day du
  int written = snprintf(sql, sizeof(sql), "%s%s%s", select_sql, PAIR_FROM_SQL, suffix_sql); //Chi ghep chuoi co dinh, du lieu nguoi dung di qua tham so

  if ((written<0) || ((size_t)written>=sizeof(sql))){ //Bo dem khong du
    snprintf(last_error, sizeof(last_error), "Comparison query too long"); //Ghi loi
    return false; //That bai
  } //Het kiem tra do dai
  if (sqlite3_prepare_v2(database, sql, -1, statement, NULL)!=SQLITE_OK){ //Chuan bi loi
    set_error("Comparison query failed"); //Ghi loi
    return false; //That bai
  } //Het kiem tra chuan bi
  if ((bind_optional_text(*statement, 1, range_modifier)==false) || (sqlite3_bind_text(*statement, 2, first_sensor, -1, SQLITE_TRANSIENT)!=SQLITE_OK) || (sqlite3_bind_text(*statement, 3, second_sensor, -1, SQLITE_TRANSIENT)!=SQLITE_OK)){ //Gan khoang, cam bien 1, cam bien 2
    set_error("Comparison query failed"); //Ghi loi
    sqlite3_finalize(*statement); //Giai phong
    *statement = NULL; //Danh dau da giai phong
    return false; //That bai
  } //Het kiem tra gan tham so
  return true; //Thanh cong
} //Het ham prepare_comparison

bool database_query_comparison(const char *range_modifier, const char *first_sensor, const char *second_sensor, database_comparison_t *comparison){ //So sanh 2 cam bien bang SQL JOIN
  sqlite3_stmt *statement = NULL; //Cau lenh truy van
  int step_result; //Ket qua sqlite3_step

  memset(comparison, 0, sizeof(*comparison)); //Mac dinh 0 cap
  if (check_open()==false){ //DB chua mo
    return false; //That bai
  } //Het kiem tra DB
  if (prepare_comparison("SELECT COUNT(*), AVG(first.temperature - second.temperature), AVG(first.humidity - second.humidity)", ";", range_modifier, first_sensor, second_sensor, &statement)==false){ //Trung binh chenh lech trong khoang
    return false; //That bai
  } //Het kiem tra chuan bi
  if (sqlite3_step(statement)!=SQLITE_ROW){ //Ham gop luon tra 1 dong, khong co la loi
    set_error("Comparison query failed"); //Ghi loi
    sqlite3_finalize(statement); //Giai phong
    return false; //That bai
  } //Het kiem tra ket qua
  comparison->pair_count = sqlite3_column_int64(statement, 0); //So cap
  comparison->average_temperature_difference = sqlite3_column_double(statement, 1); //AVG nhiet do, NULL thanh 0 khi khong co cap
  comparison->average_humidity_difference = sqlite3_column_double(statement, 2); //AVG do am
  sqlite3_finalize(statement); //Giai phong cau lenh
  if (comparison->pair_count==0){ //Khong co cap nao
    return true; //Khong can tim cap moi nhat
  } //Het kiem tra so cap
  if (prepare_comparison("SELECT first.timestamp, first.temperature - second.temperature, first.humidity - second.humidity", " ORDER BY first.timestamp DESC, first.id DESC LIMIT 1;", range_modifier, first_sensor, second_sensor, &statement)==false){ //Cap moi nhat
    return false; //That bai
  } //Het kiem tra chuan bi
  step_result = sqlite3_step(statement); //Doc cap moi nhat
  if (step_result==SQLITE_ROW){ //Co cap
    copy_column_text(statement, 0, comparison->latest_timestamp, sizeof(comparison->latest_timestamp)); //Thoi diem
    comparison->latest_temperature_difference = sqlite3_column_double(statement, 1); //Chenh lech nhiet do
    comparison->latest_humidity_difference = sqlite3_column_double(statement, 2); //Chenh lech do am
  } else if (step_result!=SQLITE_DONE){ //Loi
    set_error("Comparison query failed"); //Ghi loi
    sqlite3_finalize(statement); //Giai phong
    return false; //That bai
  } //Het kiem tra ket qua
  sqlite3_finalize(statement); //Giai phong cau lenh
  return true; //Thanh cong
} //Het ham database_query_comparison

int database_query_rejected(database_rejected_t *rows, int maximum_rows){ //Cac dong bi loai moi nhat truoc
  sqlite3_stmt *statement = NULL; //Cau lenh truy van
  int count = 0; //So dong da doc
  int step_result; //Ket qua sqlite3_step

  if (check_open()==false){ //DB chua mo
    return -1; //Bao loi
  } //Het kiem tra DB
  if (sqlite3_prepare_v2(database, "SELECT timestamp, raw_line, reason FROM rejected_measurements ORDER BY id DESC LIMIT ?1;", -1, &statement, NULL)!=SQLITE_OK){ //id tang dan theo thoi gian nhan
    set_error("Rejected query failed"); //Ghi loi
    return -1; //Bao loi
  } //Het kiem tra chuan bi
  if (sqlite3_bind_int(statement, 1, maximum_rows)!=SQLITE_OK){ //Gioi han so dong
    set_error("Rejected query failed"); //Ghi loi
    sqlite3_finalize(statement); //Giai phong
    return -1; //Bao loi
  } //Het kiem tra gan tham so
  step_result = sqlite3_step(statement); //Doc dong dau
  while ((step_result==SQLITE_ROW) && (count<maximum_rows)){ //Con dong va con cho
    copy_column_text(statement, 0, rows[count].timestamp, sizeof(rows[count].timestamp)); //Cot thoi gian
    copy_column_text(statement, 1, rows[count].raw_line, sizeof(rows[count].raw_line)); //Cot dong goc
    copy_column_text(statement, 2, rows[count].reason, sizeof(rows[count].reason)); //Cot ly do
    count++; //Them 1 dong
    step_result = sqlite3_step(statement); //Doc dong tiep
  } //Het vong lap doc dong
  if ((step_result!=SQLITE_DONE) && (step_result!=SQLITE_ROW)){ //Dung vi loi
    set_error("Rejected query failed"); //Ghi loi
    count = -1; //Bao loi
  } //Het kiem tra loi
  sqlite3_finalize(statement); //Giai phong cau lenh
  return count; //Tra so dong
} //Het ham database_query_rejected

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

int database_query_sensors(char names[][DATABASE_SENSOR_NAME_LENGTH], int maximum_count){ //Cac ten cam bien khac nhau trong DB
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
    copy_column_text(statement, 0, names[count], DATABASE_SENSOR_NAME_LENGTH); //Chep ten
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

bool database_export_mesh_csv(const char *file_path, const char *range_modifier, long long *exported_count){ //Xuat bang mesh_statistics ra CSV
  sqlite3_stmt *statement = NULL; //Cau lenh truy van
  FILE *file; //File CSV
  int step_result; //Ket qua sqlite3_step
  bool success = true; //Ket qua
  long long loss_tenths; //Ty le mat goi, phan nghin
  int column; //Chi so cot

  *exported_count = 0; //Chua xuat dong nao
  if (check_open()==false){ //DB chua mo
    return false; //That bai
  } //Het kiem tra DB
  if (sqlite3_prepare_v2(database, "SELECT id, timestamp, received_count, lost_count, loss_tenths, duplicate_count, relayed_count, restart_count, ping_received_count, ping_sent_count, round_trip_milliseconds, average_round_trip_milliseconds FROM mesh_statistics" RANGE_CLAUSE " ORDER BY timestamp ASC, id ASC;", -1, &statement, NULL)!=SQLITE_OK){ //Cu nhat truoc, khong gioi han so dong
    set_error("Export mesh query failed"); //Ghi loi
    return false; //That bai
  } //Het kiem tra chuan bi
  if (bind_optional_text(statement, 1, range_modifier)==false){ //Gan khoang thoi gian
    set_error("Export mesh query failed"); //Ghi loi
    sqlite3_finalize(statement); //Giai phong
    return false; //That bai
  } //Het kiem tra gan tham so
  file = fopen(file_path, "w"); //Tao file, che do van ban de xuong dong kieu Windows
  if (file==NULL){ //Khong tao duoc file
    snprintf(last_error, sizeof(last_error), "Cannot create file: %s", strerror(errno)); //Ghi loi
    sqlite3_finalize(statement); //Giai phong
    return false; //That bai
  } //Het kiem tra fopen
  fputs("id,timestamp,received,lost,loss_percent,duplicate,relayed,restart,ping_received,ping_sent,rtt_milliseconds,average_rtt_milliseconds\n", file); //Dong tieu de
  step_result = sqlite3_step(statement); //Doc dong dau
  while (step_result==SQLITE_ROW){ //Con dong
    fprintf(file, "%lld,", (long long)sqlite3_column_int64(statement, 0)); //Cot id
    write_csv_text(file, (const char *)sqlite3_column_text(statement, 1)); //Cot thoi gian, NOT NULL nen khong rong
    fprintf(file, ",%lld,%lld", (long long)sqlite3_column_int64(statement, 2), (long long)sqlite3_column_int64(statement, 3)); //So goi nhan, so goi mat
    loss_tenths = (long long)sqlite3_column_int64(statement, 4); //Phan nghin
    fprintf(file, ",%lld.%lld", loss_tenths/10, loss_tenths%10); //Doi ve phan tram 1 chu so thap phan, vi du 24 thanh 2.4
    for (column = 5; column<=11; column++){ //7 cot so con lai
      fprintf(file, ",%lld", (long long)sqlite3_column_int64(statement, column)); //Ghi so
    } //Het vong lap cot
    fputc('\n', file); //Het dong
    (*exported_count)++; //Dem dong
    step_result = sqlite3_step(statement); //Doc dong tiep
  } //Het vong lap ghi dong
  if (step_result!=SQLITE_DONE){ //Dung vi loi
    set_error("Export mesh query failed"); //Ghi loi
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
} //Het ham database_export_mesh_csv

database_connection_t *database_open_connection(const char *path){ //Mo them 1 ket noi cho thread khac
  sqlite3 *connection = NULL; //Ket noi moi

  if (sqlite3_threadsafe()==0){ //Thu vien bien dich khong ho tro nhieu thread
    snprintf(last_error, sizeof(last_error), "SQLite library is not thread safe"); //Ghi loi
    return NULL; //Khong mo
  } //Het kiem tra thread safe
  if (sqlite3_open_v2(path, &connection, SQLITE_OPEN_READWRITE | SQLITE_OPEN_FULLMUTEX, NULL)!=SQLITE_OK){ //Khong tao file moi, database_open da tao va nang cap schema
    set_connection_error(connection, "Cannot open database connection"); //sqlite3_open_v2 van tra handle de lay loi
    sqlite3_close(connection); //Giai phong handle loi, NULL thi khong lam gi
    return NULL; //That bai
  } //Het kiem tra mo
  if (sqlite3_busy_timeout(connection, DATABASE_CONNECTION_BUSY_MILLISECONDS)!=SQLITE_OK){ //Cho khi thread giao dien dang ghi
    set_connection_error(connection, "Cannot set busy timeout"); //Ghi loi
    sqlite3_close(connection); //Dong
    return NULL; //That bai
  } //Het kiem tra busy timeout
  return connection; //Ket noi san sang
} //Het ham database_open_connection

void database_close_connection(database_connection_t *connection){ //Dong ket noi rieng
  if (connection==NULL){ //Chua mo
    return; //Khong lam gi
  } //Het kiem tra
  if (sqlite3_close(connection)!=SQLITE_OK){ //Con cau lenh chua finalize
    set_connection_error(connection, "Cannot close database connection"); //Ghi loi de debug
  } //Het kiem tra dong
} //Het ham database_close_connection

int database_fetch_unsynced(database_connection_t *connection, database_sync_row_t *rows, int maximum_rows){ //Lay ban ghi chua dong bo, cu nhat truoc
  sqlite3_stmt *statement = NULL; //Cau lenh truy van
  int count = 0; //So dong da doc
  int step_result; //Ket qua sqlite3_step

  if (connection==NULL){ //Chua mo
    set_connection_error(NULL, "Fetch unsynced failed"); //Ghi loi
    return -1; //Bao loi
  } //Het kiem tra ket noi
  if (sqlite3_prepare_v2(connection, "SELECT id, timestamp, sensor, temperature, humidity, sequence FROM measurements WHERE synced=0 ORDER BY id LIMIT ?1;", -1, &statement, NULL)!=SQLITE_OK){ //Dung chi muc synced
    set_connection_error(connection, "Fetch unsynced failed"); //Ghi loi
    return -1; //Bao loi
  } //Het kiem tra chuan bi
  if (sqlite3_bind_int(statement, 1, maximum_rows)!=SQLITE_OK){ //Gioi han so dong
    set_connection_error(connection, "Fetch unsynced failed"); //Ghi loi
    sqlite3_finalize(statement); //Giai phong
    return -1; //Bao loi
  } //Het kiem tra gan tham so
  step_result = sqlite3_step(statement); //Doc dong dau
  while ((step_result==SQLITE_ROW) && (count<maximum_rows)){ //Con dong va con cho
    rows[count].id = sqlite3_column_int64(statement, 0); //Cot id
    copy_column_text(statement, 1, rows[count].timestamp, sizeof(rows[count].timestamp)); //Cot thoi gian
    copy_column_text(statement, 2, rows[count].sensor, sizeof(rows[count].sensor)); //Cot cam bien
    rows[count].temperature = sqlite3_column_double(statement, 3); //Cot nhiet do
    rows[count].humidity = sqlite3_column_double(statement, 4); //Cot do am
    rows[count].has_sequence = sqlite3_column_type(statement, 5)!=SQLITE_NULL; //Ban ghi cu khong co sequence
    rows[count].sequence = sqlite3_column_int64(statement, 5); //Cot sequence, NULL doc thanh 0
    count++; //Them 1 dong
    step_result = sqlite3_step(statement); //Doc dong tiep
  } //Het vong lap doc dong
  if ((step_result!=SQLITE_DONE) && (step_result!=SQLITE_ROW)){ //Dung vi loi
    set_connection_error(connection, "Fetch unsynced failed"); //Ghi loi
    count = -1; //Bao loi
  } //Het kiem tra loi
  sqlite3_finalize(statement); //Giai phong cau lenh
  return count; //Tra so dong
} //Het ham database_fetch_unsynced

bool database_mark_sync_state(database_connection_t *connection, const long long *identifiers, int count, int state){ //Gan trang thai dong bo cho nhieu ban ghi
  sqlite3_stmt *statement = NULL; //Cau lenh UPDATE
  bool success = true; //Ket qua
  int index; //Chi so id

  if (connection==NULL){ //Chua mo
    set_connection_error(NULL, "Mark synced failed"); //Ghi loi
    return false; //That bai
  } //Het kiem tra ket noi
  if (sqlite3_exec(connection, "BEGIN IMMEDIATE;", NULL, NULL, NULL)!=SQLITE_OK){ //1 transaction cho ca lo, nhanh va khong de lo do dang
    set_connection_error(connection, "Mark synced failed"); //Ghi loi
    return false; //That bai
  } //Het kiem tra BEGIN
  if (sqlite3_prepare_v2(connection, "UPDATE measurements SET synced=?1 WHERE id=?2;", -1, &statement, NULL)!=SQLITE_OK){ //Chuan bi 1 lan, chay nhieu lan
    set_connection_error(connection, "Mark synced failed"); //Ghi loi
    sqlite3_exec(connection, "ROLLBACK;", NULL, NULL, NULL); //Huy transaction
    return false; //That bai
  } //Het kiem tra chuan bi
  for (index = 0; (index<count) && (success); index++){ //Moi id
    success = (sqlite3_bind_int(statement, 1, state)==SQLITE_OK) && (sqlite3_bind_int64(statement, 2, identifiers[index])==SQLITE_OK) && (sqlite3_step(statement)==SQLITE_DONE); //Gan 2 tham so roi chay
    sqlite3_reset(statement); //San sang cho id sau
  } //Het vong lap id
  if (success==false){ //Co buoc loi
    set_connection_error(connection, "Mark synced failed"); //Ghi loi truoc khi ROLLBACK
  } //Het kiem tra loi
  sqlite3_finalize(statement); //Giai phong cau lenh
  if ((success) && (sqlite3_exec(connection, "COMMIT;", NULL, NULL, NULL)!=SQLITE_OK)){ //Ghi xuong file
    set_connection_error(connection, "Mark synced failed"); //Ghi loi
    success = false; //That bai
  } //Het kiem tra COMMIT
  if (success==false){ //Loi o buoc nao do
    sqlite3_exec(connection, "ROLLBACK;", NULL, NULL, NULL); //Huy, cac ban ghi van la synced = 0 va se gui lai, cloud bo qua ban trung
  } //Het kiem tra ROLLBACK
  return success; //Tra ket qua
} //Het ham database_mark_sync_state

bool database_count_sync_states(database_connection_t *connection, database_sync_counts_t *counts){ //Dem theo trang thai dong bo
  sqlite3_stmt *statement = NULL; //Cau lenh dem
  int step_result; //Ket qua sqlite3_step
  long long count; //So ban ghi cua 1 trang thai

  memset(counts, 0, sizeof(*counts)); //Mac dinh 0
  if (connection==NULL){ //Chua mo
    set_connection_error(NULL, "Count sync states failed"); //Ghi loi
    return false; //That bai
  } //Het kiem tra ket noi
  if (sqlite3_prepare_v2(connection, "SELECT synced, COUNT(*) FROM measurements GROUP BY synced;", -1, &statement, NULL)!=SQLITE_OK){ //1 lan quet chi muc synced
    set_connection_error(connection, "Count sync states failed"); //Ghi loi
    return false; //That bai
  } //Het kiem tra chuan bi
  step_result = sqlite3_step(statement); //Doc dong dau
  while (step_result==SQLITE_ROW){ //Moi trang thai
    count = sqlite3_column_int64(statement, 1); //So ban ghi
    switch (sqlite3_column_int(statement, 0)){ //Chon theo gia tri synced
      case DATABASE_SYNC_PENDING: //Chua dong bo
        counts->pending = count; //Ghi
        break; //Het 0
      case DATABASE_SYNC_DONE: //Da dong bo
        counts->synced = count; //Ghi
        break; //Het 1
      case DATABASE_SYNC_REJECTED: //Cloud tu choi
        counts->rejected = count; //Ghi
        break; //Het 2
      default: //Gia tri la, khong xay ra
        break; //Bo qua
    } //Het switch trang thai
    step_result = sqlite3_step(statement); //Dong tiep
  } //Het vong lap
  sqlite3_finalize(statement); //Giai phong cau lenh
  if (step_result!=SQLITE_DONE){ //Dung vi loi
    set_connection_error(connection, "Count sync states failed"); //Ghi loi
    return false; //That bai
  } //Het kiem tra loi
  return true; //Thanh cong
} //Het ham database_count_sync_states

int database_count_synced_per_day(database_connection_t *connection, const char *first_day, database_day_count_t *rows, int maximum_rows){ //So ban ghi da dong bo theo ngay
  sqlite3_stmt *statement = NULL; //Cau lenh truy van
  int count = 0; //So ngay da doc
  int step_result; //Ket qua sqlite3_step

  if (connection==NULL){ //Chua mo
    set_connection_error(NULL, "Count per day failed"); //Ghi loi
    return -1; //Bao loi
  } //Het kiem tra ket noi
  if (sqlite3_prepare_v2(connection, "SELECT substr(timestamp, 1, 10) AS day, COUNT(*) FROM measurements WHERE synced=1 AND timestamp>=?1 GROUP BY day ORDER BY day DESC LIMIT ?2;", -1, &statement, NULL)!=SQLITE_OK){ //'YYYY-MM-DD HH:MM:SS' so sanh chuoi dung thu tu thoi gian
    set_connection_error(connection, "Count per day failed"); //Ghi loi
    return -1; //Bao loi
  } //Het kiem tra chuan bi
  if ((sqlite3_bind_text(statement, 1, first_day, -1, SQLITE_TRANSIENT)!=SQLITE_OK) || (sqlite3_bind_int(statement, 2, maximum_rows)!=SQLITE_OK)){ //Ngay dau va gioi han
    set_connection_error(connection, "Count per day failed"); //Ghi loi
    sqlite3_finalize(statement); //Giai phong
    return -1; //Bao loi
  } //Het kiem tra gan tham so
  step_result = sqlite3_step(statement); //Doc dong dau
  while ((step_result==SQLITE_ROW) && (count<maximum_rows)){ //Con dong va con cho
    copy_column_text(statement, 0, rows[count].day, sizeof(rows[count].day)); //Ngay
    rows[count].count = sqlite3_column_int64(statement, 1); //So ban ghi
    count++; //Them 1 ngay
    step_result = sqlite3_step(statement); //Dong tiep
  } //Het vong lap
  if ((step_result!=SQLITE_DONE) && (step_result!=SQLITE_ROW)){ //Dung vi loi
    set_connection_error(connection, "Count per day failed"); //Ghi loi
    count = -1; //Bao loi
  } //Het kiem tra loi
  sqlite3_finalize(statement); //Giai phong cau lenh
  return count; //Tra so ngay
} //Het ham database_count_synced_per_day
