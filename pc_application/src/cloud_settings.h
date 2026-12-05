#ifndef CLOUD_SETTINGS_H //Chong include file nay 2 lan
#define CLOUD_SETTINGS_H //Danh dau da include

#include <stdbool.h> //Kieu bool
#include <stddef.h> //Kieu size_t

#define CLOUD_SETTINGS_FILE_NAME "cloud_settings.ini" //Ten file cau hinh, nam canh file .exe
#define CLOUD_URL_LENGTH 256 //Do dai toi da URL project, vi du https://abcd.supabase.co
#define CLOUD_API_KEY_LENGTH 1024 //Do dai toi da anon key, khoa JWT cu dai khoang 200 ky tu
#define CLOUD_EMAIL_LENGTH 256 //Do dai toi da email dang nhap
#define CLOUD_DEVICE_ID_LENGTH 64 //Do dai toi da ma thiet bi
#define CLOUD_PASSWORD_LENGTH 128 //Do dai toi da mat khau, chi giu trong bo nho
#define CLOUD_ERROR_TEXT_LENGTH 256 //Do dai toi da thong bao loi cau hinh

typedef struct{ //Cau hinh ket noi Supabase, khong co mat khau
  char url[CLOUD_URL_LENGTH]; //URL project, khong co dau '/' cuoi
  char api_key[CLOUD_API_KEY_LENGTH]; //Publishable hoac anon key, khong bao gio la service_role
  char email[CLOUD_EMAIL_LENGTH]; //Email dang nhap Supabase Auth
  char device_id[CLOUD_DEVICE_ID_LENGTH]; //Ma thiet bi ghi vao cot device_id, mac dinh ten may tinh
} cloud_settings_t; //Noi dung cloud_settings.ini

bool cloud_settings_load(cloud_settings_t *settings, char *error_text, size_t error_size); //Doc file canh .exe, chua co file thi de trong va DeviceId la ten may tinh, false khi khong lay duoc duong dan
bool cloud_settings_save(const cloud_settings_t *settings, char *error_text, size_t error_size); //Ghi file canh .exe, false kem ly do khi ghi loi
void cloud_settings_normalize(cloud_settings_t *settings); //Bo dau cach dau cuoi va dau '/' cuoi URL
bool cloud_settings_validate(const cloud_settings_t *settings, char *error_text, size_t error_size); //Kiem tra URL https, key khong phai secret/service_role, DeviceId chi gom chu so, chu cai, - _ .
bool cloud_settings_is_complete(const cloud_settings_t *settings); //true neu da dien Url, ApiKey va DeviceId

#endif //Het CLOUD_SETTINGS_H
