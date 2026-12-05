#ifndef CONFIGURATION_STORAGE_H //Chong include file nay 2 lan
#define CONFIGURATION_STORAGE_H
#include <stdbool.h> //Kieu bool
#include "sl_status.h" //Kieu sl_status_t
#include "system_configuration.h" //Kieu system_configuration_t
bool configuration_storage_is_valid(const system_configuration_t *configuration); //Kiem tra moi truong nam trong pham vi cho phep
sl_status_t configuration_storage_load(system_configuration_t *configuration); //Doc cau hinh tu flash; khong co hoac hong thi giu nguyen configuration va tra ve loi
sl_status_t configuration_storage_save(const system_configuration_t *configuration); //Ghi cau hinh vao flash
#endif
