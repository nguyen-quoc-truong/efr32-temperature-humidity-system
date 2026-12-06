#ifndef I2C_BUS_H //Chong include file nay 2 lan
#define I2C_BUS_H
#include <stdint.h> //Kieu uint8_t, uint16_t
#include "sl_status.h" //Kieu sl_status_t
#include "em_gpio.h" //Kieu GPIO_Port_TypeDef, gpioPortC
#define I2C_BUS_SCL_PORT gpioPortB //Chan SCL: PB00 (chan 7 header EXP, chung voi nut BTN0)
#define I2C_BUS_SCL_PIN 0
#define I2C_BUS_SDA_PORT gpioPortB //Chan SDA: PB01 (chan 9 header EXP, chung voi nut BTN1)
#define I2C_BUS_SDA_PIN 1
#define I2C_BUS_TIMEOUT_MILLISECONDS 20 //Thoi gian toi da cho 1 lan truyen I2C
void i2c_bus_init(void); //Giai phong bus, cau hinh chan, bat I2C0 va ngat
sl_status_t i2c_bus_write(uint8_t address, const uint8_t *data, uint16_t length); //Ghi length byte toi thiet bi co dia chi 7 bit address
sl_status_t i2c_bus_read(uint8_t address, uint8_t *data, uint16_t length); //Doc length byte tu thiet bi
sl_status_t i2c_bus_write_read(uint8_t address, const uint8_t *write_data, uint16_t write_length, uint8_t *read_data, uint16_t read_length); //Ghi roi doc lien (repeated start)
#endif
