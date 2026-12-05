#include <stdio.h> //Ham snprintf
#include <stdlib.h> //Ham malloc, free
#include <string.h> //Ham strlen, strncmp, strstr, memmove
#include <wchar.h> //Ham wcsrchr, wcslen
#include <windows.h> //Ham GetPrivateProfileStringW, GetComputerNameA
#include "cloud_settings.h" //Khai bao cac ham cua module nay

#define SETTINGS_SECTION L"Cloud" //Ten muc trong file .ini
#define PATH_MAXIMUM_LENGTH 2048 //Do dai toi da duong dan file .ini
#define VALUE_MAXIMUM_LENGTH CLOUD_API_KEY_LENGTH //Bo dem doc 1 gia tri, du cho gia tri dai nhat
#define HTTPS_PREFIX "https://" //URL Supabase bat buoc HTTPS
#define LOCAL_HTTP_PREFIX "http://localhost" //Chi cho phep HTTP voi may chu thu nghiem tren may nay
#define LOCAL_ADDRESS_HTTP_PREFIX "http://127.0.0.1" //Dia chi may nay dang so
#define SECRET_KEY_PREFIX "sb_secret_" //Khoa bi mat kieu moi, khong duoc dung trong ung dung
#define PUBLISHABLE_KEY_PREFIX "sb_publishable_" //Khoa cong khai kieu moi
#define JWT_PREFIX "eyJ" //Khoa JWT kieu cu (anon hoac service_role), ma base64 cua '{"'
#define SERVICE_ROLE_TEXT "service_role" //Vai tro trong phan payload cua khoa service_role
#define JWT_PAYLOAD_MAXIMUM_LENGTH 768 //Phan payload JWT sau khi giai ma, khoa that chi khoang 150 byte

static bool build_settings_path(wchar_t *path, size_t size){ //Duong dan cloud_settings.ini canh file .exe, dung ban W de giu dung thu muc tieng Viet
  DWORD length = GetModuleFileNameW(NULL, path, (DWORD)size); //Duong dan file .exe
  wchar_t *separator; //Dau '\' cuoi cung

  if ((length==0) || (length>=size)){ //Loi hoac bi cat
    return false; //That bai
  } //Het kiem tra
  separator = wcsrchr(path, L'\\'); //Tim dau '\' cuoi
  if (separator==NULL){ //Duong dan la
    return false; //That bai
  } //Het kiem tra dau '\'
  separator[1] = L'\0'; //Giu thu muc
  if (wcslen(path) + strlen(CLOUD_SETTINGS_FILE_NAME) + 1>size){ //Khong du cho ten file
    return false; //That bai
  } //Het kiem tra do dai
  if (MultiByteToWideChar(CP_UTF8, 0, CLOUD_SETTINGS_FILE_NAME, -1, separator + 1, (int)(size - (size_t)(separator + 1 - path)))==0){ //Them ten file
    return false; //That bai
  } //Het kiem tra doi ma
  return true; //Thanh cong
} //Het ham build_settings_path

static void read_value(const wchar_t *path, const wchar_t *key, char *buffer, size_t size){ //Doc 1 gia tri, khong co thi chuoi rong
  wchar_t wide_value[VALUE_MAXIMUM_LENGTH]; //Gia tri UTF-16

  GetPrivateProfileStringW(SETTINGS_SECTION, key, L"", wide_value, VALUE_MAXIMUM_LENGTH, path); //Khong co file hoac khoa thi tra chuoi rong
  if (WideCharToMultiByte(CP_UTF8, 0, wide_value, -1, buffer, (int)size, NULL, NULL)==0){ //Doi ma loi hoac qua dai
    buffer[0] = '\0'; //Coi nhu chua dien
  } //Het kiem tra doi ma
} //Het ham read_value

static bool write_value(const wchar_t *path, const wchar_t *key, const char *value){ //Ghi 1 gia tri
  wchar_t wide_value[VALUE_MAXIMUM_LENGTH]; //Gia tri UTF-16

  if (MultiByteToWideChar(CP_UTF8, 0, value, -1, wide_value, VALUE_MAXIMUM_LENGTH)==0){ //Doi ma loi
    return false; //That bai
  } //Het kiem tra doi ma
  return WritePrivateProfileStringW(SETTINGS_SECTION, key, wide_value, path)!=FALSE; //Tao file neu chua co
} //Het ham write_value

static void trim(char *text){ //Bo dau cach, tab dau va cuoi chuoi
  size_t length = strlen(text); //Do dai
  size_t start = 0; //So ky tu trang dau chuoi

  while ((length>0) && ((text[length - 1]==' ') || (text[length - 1]=='\t'))){ //Ky tu trang cuoi
    length--; //Bo
  } //Het vong lap cuoi
  text[length] = '\0'; //Cat
  while ((text[start]==' ') || (text[start]=='\t')){ //Ky tu trang dau
    start++; //Bo
  } //Het vong lap dau
  if (start>0){ //Co ky tu trang dau
    memmove(text, text + start, length - start + 1); //Doi len, ke ca '\0'
  } //Het kiem tra
} //Het ham trim

void cloud_settings_normalize(cloud_settings_t *settings){ //Chuan hoa truoc khi luu va dung
  size_t length; //Do dai URL

  trim(settings->url); //Bo dau cach
  trim(settings->api_key); //Bo dau cach, de dan khoa tu trinh duyet hay dinh
  trim(settings->email); //Bo dau cach
  trim(settings->device_id); //Bo dau cach
  length = strlen(settings->url); //Do dai URL
  while ((length>0) && (settings->url[length - 1]=='/')){ //Dau '/' cuoi
    length--; //Bo de ghep "/rest/v1" khong bi "//"
    settings->url[length] = '\0'; //Cat
  } //Het vong lap
} //Het ham cloud_settings_normalize

bool cloud_settings_load(cloud_settings_t *settings, char *error_text, size_t error_size){ //Doc file cau hinh
  wchar_t path[PATH_MAXIMUM_LENGTH]; //Duong dan file .ini
  DWORD name_length = CLOUD_DEVICE_ID_LENGTH; //Kich thuoc bo dem ten may

  memset(settings, 0, sizeof(*settings)); //Mac dinh rong
  if (build_settings_path(path, PATH_MAXIMUM_LENGTH)==false){ //Khong lay duoc duong dan
    snprintf(error_text, error_size, "Cannot build path of %s", CLOUD_SETTINGS_FILE_NAME); //Ghi loi
    return false; //That bai
  } //Het kiem tra duong dan
  read_value(path, L"Url", settings->url, sizeof(settings->url)); //URL project
  read_value(path, L"ApiKey", settings->api_key, sizeof(settings->api_key)); //Anon key
  read_value(path, L"Email", settings->email, sizeof(settings->email)); //Email
  read_value(path, L"DeviceId", settings->device_id, sizeof(settings->device_id)); //Ma thiet bi
  cloud_settings_normalize(settings); //Chuan hoa
  if ((settings->device_id[0]=='\0') && (GetComputerNameA(settings->device_id, &name_length)==FALSE)){ //Chua dien thi lay ten may tinh
    snprintf(settings->device_id, sizeof(settings->device_id), "pc"); //Khong lay duoc ten may thi dung ten chung
  } //Het kiem tra DeviceId
  error_text[0] = '\0'; //Khong loi
  return true; //Thanh cong, file chua co van la thanh cong
} //Het ham cloud_settings_load

bool cloud_settings_save(const cloud_settings_t *settings, char *error_text, size_t error_size){ //Ghi file cau hinh
  wchar_t path[PATH_MAXIMUM_LENGTH]; //Duong dan file .ini

  if (build_settings_path(path, PATH_MAXIMUM_LENGTH)==false){ //Khong lay duoc duong dan
    snprintf(error_text, error_size, "Cannot build path of %s", CLOUD_SETTINGS_FILE_NAME); //Ghi loi
    return false; //That bai
  } //Het kiem tra duong dan
  if ((write_value(path, L"Url", settings->url)==false) || (write_value(path, L"ApiKey", settings->api_key)==false) || (write_value(path, L"Email", settings->email)==false) || (write_value(path, L"DeviceId", settings->device_id)==false)){ //Ghi 4 khoa, khong co mat khau
    snprintf(error_text, error_size, "Cannot write %s (error %lu)", CLOUD_SETTINGS_FILE_NAME, (unsigned long)GetLastError()); //Vi du thu muc chi doc
    return false; //That bai
  } //Het kiem tra ghi
  error_text[0] = '\0'; //Khong loi
  return true; //Thanh cong
} //Het ham cloud_settings_save

static int base64_value(char character){ //Gia tri 1 ky tu base64url, -1 neu khong phai
  if ((character>='A') && (character<='Z')){ //A-Z la 0-25
    return character - 'A'; //Gia tri
  } //Het kiem tra chu hoa
  if ((character>='a') && (character<='z')){ //a-z la 26-51
    return character - 'a' + 26; //Gia tri
  } //Het kiem tra chu thuong
  if ((character>='0') && (character<='9')){ //0-9 la 52-61
    return character - '0' + 52; //Gia tri
  } //Het kiem tra chu so
  if ((character=='-') || (character=='+')){ //62, base64url dung '-'
    return 62; //Gia tri
  } //Het kiem tra 62
  if ((character=='_') || (character=='/')){ //63, base64url dung '_'
    return 63; //Gia tri
  } //Het kiem tra 63
  return -1; //Ky tu khac, ket thuc phan
} //Het ham base64_value

static bool jwt_has_service_role(const char *key){ //Giai ma phan payload (giua 2 dau cham) cua JWT va tim "service_role"
  char payload[JWT_PAYLOAD_MAXIMUM_LENGTH]; //Payload da giai ma
  const char *cursor = strchr(key, '.'); //Dau cham thu nhat
  size_t length = 0; //So byte da giai ma
  unsigned int bits = 0; //Bo dem bit
  int bit_count = 0; //So bit dang co
  int value; //Gia tri 1 ky tu

  if (cursor==NULL){ //Khong phai JWT
    return false; //Khong biet vai tro
  } //Het kiem tra dau cham
  cursor++; //Ky tu dau payload
  while ((value = base64_value(*cursor))>=0){ //Den dau cham thu 2 hoac het chuoi
    bits = (bits<<6) | (unsigned int)value; //Them 6 bit
    bit_count += 6; //Tang so bit
    if (bit_count>=8){ //Du 1 byte
      bit_count -= 8; //Lay 8 bit cao
      if (length + 1<sizeof(payload)){ //Con cho
        payload[length] = (char)((bits>>bit_count) & 0xFF); //Byte giai ma
        length++; //Them 1 byte
      } //Het kiem tra cho
    } //Het kiem tra du byte
    cursor++; //Ky tu sau
  } //Het vong lap giai ma
  payload[length] = '\0'; //Ket thuc chuoi
  return strstr(payload, SERVICE_ROLE_TEXT)!=NULL; //Payload JSON co "role":"service_role"
} //Het ham jwt_has_service_role

static bool is_device_id_valid(const char *device_id){ //Ma thiet bi chi gom chu cai, chu so, '-', '_', '.'
  if (device_id[0]=='\0'){ //Rong
    return false; //Khong hop le
  } //Het kiem tra rong
  while (*device_id!='\0'){ //Duyet tung ky tu
    if (((*device_id<'A') || (*device_id>'Z')) && ((*device_id<'a') || (*device_id>'z')) && ((*device_id<'0') || (*device_id>'9')) && (*device_id!='-') && (*device_id!='_') && (*device_id!='.')){ //Ky tu khac
      return false; //Khong hop le
    } //Het kiem tra ky tu
    device_id++; //Ky tu sau
  } //Het vong lap
  return true; //Hop le
} //Het ham is_device_id_valid

bool cloud_settings_validate(const cloud_settings_t *settings, char *error_text, size_t error_size){ //Kiem tra cau hinh truoc khi luu
  if ((strncmp(settings->url, HTTPS_PREFIX, strlen(HTTPS_PREFIX))!=0) && (strncmp(settings->url, LOCAL_HTTP_PREFIX, strlen(LOCAL_HTTP_PREFIX))!=0) && (strncmp(settings->url, LOCAL_ADDRESS_HTTP_PREFIX, strlen(LOCAL_ADDRESS_HTTP_PREFIX))!=0)){ //Khong phai HTTPS, chi may chu thu tren may nay duoc dung HTTP
    snprintf(error_text, error_size, "Url must start with https:// (for example https://xxxx.supabase.co)"); //Ghi loi
    return false; //Khong hop le
  } //Het kiem tra URL
  if (strncmp(settings->api_key, SECRET_KEY_PREFIX, strlen(SECRET_KEY_PREFIX))==0){ //Khoa bi mat kieu moi
    snprintf(error_text, error_size, "ApiKey is a secret key. Use the publishable key (sb_publishable_...) instead"); //Ghi loi
    return false; //Khong hop le
  } //Het kiem tra khoa bi mat
  if ((strncmp(settings->api_key, JWT_PREFIX, strlen(JWT_PREFIX))==0) && (jwt_has_service_role(settings->api_key))){ //Khoa JWT cu co vai tro service_role
    snprintf(error_text, error_size, "ApiKey is a service_role key. Use the anon key instead"); //Ghi loi
    return false; //Khong hop le
  } //Het kiem tra service_role
  if ((strncmp(settings->api_key, PUBLISHABLE_KEY_PREFIX, strlen(PUBLISHABLE_KEY_PREFIX))!=0) && (strncmp(settings->api_key, JWT_PREFIX, strlen(JWT_PREFIX))!=0)){ //Khong phai 2 dang khoa cong khai
    snprintf(error_text, error_size, "ApiKey must be a publishable key (sb_publishable_...) or an anon key (eyJ...)"); //Ghi loi
    return false; //Khong hop le
  } //Het kiem tra dang khoa
  if (is_device_id_valid(settings->device_id)==false){ //Ma thiet bi rong hoac co ky tu la
    snprintf(error_text, error_size, "DeviceId may only contain letters, digits, '-', '_' and '.'"); //Ghi loi
    return false; //Khong hop le
  } //Het kiem tra DeviceId
  error_text[0] = '\0'; //Khong loi
  return true; //Hop le
} //Het ham cloud_settings_validate

bool cloud_settings_is_complete(const cloud_settings_t *settings){ //Da du thong tin de dong bo
  return (settings->url[0]!='\0') && (settings->api_key[0]!='\0') && (settings->device_id[0]!='\0'); //Email kiem tra luc dang nhap
} //Het ham cloud_settings_is_complete
