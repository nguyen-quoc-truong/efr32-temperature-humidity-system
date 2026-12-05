#ifndef CLOUD_DIALOGS_H //Chong include file nay 2 lan
#define CLOUD_DIALOGS_H //Danh dau da include

#include <stdbool.h> //Kieu bool
#include <stddef.h> //Kieu size_t
#include <windows.h> //Kieu HWND, HFONT, HINSTANCE
#include "cloud_settings.h" //Kieu cloud_settings_t
#include "cloud_sync.h" //Kieu ket qua Verify va Download

typedef enum{ //Nut nguoi dung bam de dong hop thoai Cloud settings
  CLOUD_SETTINGS_DIALOG_CANCELLED, //Cancel hoac nut X, khong doi gi
  CLOUD_SETTINGS_DIALOG_SAVED, //Save: cau hinh hop le da chep vao settings
  CLOUD_SETTINGS_DIALOG_LOGIN //Login: cau hinh hop le va mat khau da chep vao password
} cloud_settings_dialog_result_t; //Ket qua hop thoai

bool cloud_dialogs_register(HINSTANCE instance); //Dang ky 3 lop cua so hop thoai, goi 1 lan luc khoi dong
cloud_settings_dialog_result_t cloud_settings_dialog_show(HWND owner, HFONT font, int dpi, cloud_settings_t *settings, char *password, size_t password_size); //Hop thoai modal sua Url, ApiKey, Email, DeviceId va nhap mat khau (ES_PASSWORD)
void cloud_verify_dialog_show(HWND owner, HFONT font, int dpi, const cloud_verify_result_t *result); //Bang ket qua Verify cloud: ngay, local, cloud, OK/MISMATCH
void cloud_download_dialog_show(HWND owner, HFONT font, int dpi, const cloud_download_result_t *result); //Cua so ListView cac ban ghi tai tu cloud

#endif //Het CLOUD_DIALOGS_H
