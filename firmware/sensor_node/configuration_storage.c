#include "nvm3_default.h" //Bien nvm3_defaultHandle va cac ham nvm3_readData, nvm3_writeData
#include "ble_advertising.h" //Pham vi chu ky quang ba
#include "moving_average.h" //So mau loc toi da
#include "configuration_storage.h"

#define CONFIGURATION_STORAGE_KEY 0x01000 //Khoa doi tuong NVM3, nam trong vung danh cho ung dung (stack Bluetooth dung vung 0x4xxxx)
#define CONFIGURATION_STORAGE_VERSION 2 //Tang khi doi cau truc de khong doc nham du lieu cu (2: them advertising_mode)

typedef struct{
  uint32_t version; //Phien ban cau truc
  system_configuration_t configuration; //Cau hinh that su
} stored_configuration_t; //Doi tuong luu trong NVM3

bool configuration_storage_is_valid(const system_configuration_t *configuration){
  if ((configuration->period_milliseconds<SENSOR_PERIOD_MINIMUM_MILLISECONDS) || (configuration->period_milliseconds>SENSOR_PERIOD_MAXIMUM_MILLISECONDS)){ //Chu ky doc ngoai pham vi
    return false;
  } //Het kiem tra chu ky doc
  if ((configuration->advertising_interval_milliseconds<BLE_ADVERTISING_INTERVAL_MINIMUM_MILLISECONDS) || (configuration->advertising_interval_milliseconds>BLE_ADVERTISING_INTERVAL_MAXIMUM_MILLISECONDS)){ //Chu ky quang ba ngoai pham vi
    return false;
  } //Het kiem tra chu ky quang ba
  if ((configuration->filter_window<1) || (configuration->filter_window>MOVING_AVERAGE_MAXIMUM_WINDOW)){ //So mau loc ngoai pham vi
    return false;
  } //Het kiem tra so mau loc
  if (((uint32_t)configuration->sensor_mode>=SENSOR_MODE_COUNT) || ((uint32_t)configuration->display_mode>=DISPLAY_MODE_COUNT) || ((uint32_t)configuration->advertising_mode>=ADVERTISING_MODE_COUNT)){ //Gia tri enum la
    return false;
  } //Het kiem tra enum
  return true;
} //Het ham configuration_storage_is_valid

sl_status_t configuration_storage_load(system_configuration_t *configuration){
  stored_configuration_t stored; //Ban doc tu flash
  uint32_t object_type; //Loai doi tuong NVM3
  size_t object_size; //Kich thuoc doi tuong da luu
  Ecode_t result; //Ma loi NVM3

  result = nvm3_getObjectInfo(nvm3_defaultHandle, CONFIGURATION_STORAGE_KEY, &object_type, &object_size); //Hoi doi tuong co ton tai khong
  if (result==ECODE_NVM3_ERR_KEY_NOT_FOUND){ //Lan dau chay, chua luu bao gio
    return SL_STATUS_NOT_FOUND;
  } //Het kiem tra ton tai
  if ((result!=ECODE_NVM3_OK) || (object_type!=NVM3_OBJECTTYPE_DATA) || (object_size!=sizeof(stored))){ //Loi doc hoac kich thuoc khac (cau truc cu)
    return SL_STATUS_INVALID_SIGNATURE;
  } //Het kiem tra thong tin doi tuong
  result = nvm3_readData(nvm3_defaultHandle, CONFIGURATION_STORAGE_KEY, &stored, sizeof(stored)); //Doc du lieu
  if (result!=ECODE_NVM3_OK){
    return SL_STATUS_IO;
  } //Het kiem tra doc
  if ((stored.version!=CONFIGURATION_STORAGE_VERSION) || (!configuration_storage_is_valid(&stored.configuration))){ //Sai phien ban hoac gia tri vo ly
    return SL_STATUS_INVALID_SIGNATURE;
  } //Het kiem tra noi dung
  *configuration = stored.configuration; //Chi ghi de khi moi thu deu hop le
  return SL_STATUS_OK;
} //Het ham configuration_storage_load

sl_status_t configuration_storage_save(const system_configuration_t *configuration){
  stored_configuration_t stored; //Ban se ghi

  stored.version = CONFIGURATION_STORAGE_VERSION; //Gan phien ban
  stored.configuration = *configuration; //Chep cau hinh
  if (nvm3_writeData(nvm3_defaultHandle, CONFIGURATION_STORAGE_KEY, &stored, sizeof(stored))!=ECODE_NVM3_OK){ //NVM3 tu lo can bang mon (wear leveling)
    return SL_STATUS_IO;
  } //Het kiem tra ghi
  return SL_STATUS_OK;
} //Het ham configuration_storage_save
