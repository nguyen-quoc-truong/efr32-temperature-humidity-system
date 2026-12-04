#include <stdbool.h> //Kieu bool
#include "em_cmu.h" //Ham CMU_ClockEnable
#include "em_i2c.h" //Ham I2C_Init, I2C_TransferInit, I2C_Transfer
#include "sl_sleeptimer.h" //Ham doc tick de tinh timeout
#include "sl_udelay.h" //Ham sl_udelay_wait dung khi giai phong bus
#include "i2c_bus.h"

static volatile I2C_TransferReturn_TypeDef transfer_result = i2cTransferDone; //Ket qua lan truyen, cap nhat trong ngat
static volatile bool transfer_active = false; //Dang co lan truyen chay trong ngat

void I2C0_IRQHandler(void){ //Ngat I2C0: moi su kien ACK, NACK, nhan byte... deu vao day
  I2C_TransferReturn_TypeDef result = I2C_Transfer(I2C0); //Chay tiep may trang thai cua emlib

  if (result!=i2cTransferInProgress){ //Lan truyen da ket thuc (xong hoac loi)
    transfer_result = result; //Luu ket qua cho ham dang cho
    transfer_active = false; //Bao cho ham dang cho biet da xong
  } //Het kiem tra ket thuc
} //Het ham I2C0_IRQHandler
static void bus_recover(void){ //Neu thiet bi giu SDA o muc 0 (vi bi reset giua chung), tao 9 xung SCL de no nha bus
  uint32_t i; //Bien dem

  GPIO_PinModeSet(I2C_BUS_SCL_PORT, I2C_BUS_SCL_PIN, gpioModeWiredAndPullUp, 1); //SCL tam thoi la GPIO open-drain, muc 1
  GPIO_PinModeSet(I2C_BUS_SDA_PORT, I2C_BUS_SDA_PIN, gpioModeWiredAndPullUp, 1); //SDA open-drain, muc 1 de doc
  for (i = 0; i<9; i++){ //Toi da 9 xung theo chuan I2C
    if (GPIO_PinInGet(I2C_BUS_SDA_PORT, I2C_BUS_SDA_PIN)==1){ //SDA da ve 1 thi bus da ranh
      break; //Khong can tao them xung
    } //Het kiem tra SDA
    GPIO_PinOutClear(I2C_BUS_SCL_PORT, I2C_BUS_SCL_PIN); //Keo SCL xuong
    sl_udelay_wait(5); //Nua chu ky 100 kHz
    GPIO_PinOutSet(I2C_BUS_SCL_PORT, I2C_BUS_SCL_PIN); //Tha SCL len
    sl_udelay_wait(5); //Nua chu ky con lai
  } //Het vong tao xung
} //Het ham bus_recover
void i2c_bus_init(void){
  I2C_Init_TypeDef init = I2C_INIT_DEFAULT; //Cau hinh mac dinh: master, 100 kHz

  CMU_ClockEnable(cmuClock_GPIO, true); //Bat clock GPIO
  CMU_ClockEnable(cmuClock_I2C0, true); //Bat clock I2C0
  bus_recover(); //Giai phong bus neu dang bi treo
  GPIO_PinModeSet(I2C_BUS_SCL_PORT, I2C_BUS_SCL_PIN, gpioModeWiredAndPullUpFilter, 1); //SCL open-drain, keo len noi, loc nhieu
  GPIO_PinModeSet(I2C_BUS_SDA_PORT, I2C_BUS_SDA_PIN, gpioModeWiredAndPullUpFilter, 1); //SDA open-drain, keo len noi, loc nhieu
  GPIO->I2CROUTE[0].SCLROUTE = ((uint32_t)I2C_BUS_SCL_PORT<<_GPIO_I2C_SCLROUTE_PORT_SHIFT) | ((uint32_t)I2C_BUS_SCL_PIN<<_GPIO_I2C_SCLROUTE_PIN_SHIFT); //Noi tin hieu SCL cua I2C0 ra PC04
  GPIO->I2CROUTE[0].SDAROUTE = ((uint32_t)I2C_BUS_SDA_PORT<<_GPIO_I2C_SDAROUTE_PORT_SHIFT) | ((uint32_t)I2C_BUS_SDA_PIN<<_GPIO_I2C_SDAROUTE_PIN_SHIFT); //Noi tin hieu SDA cua I2C0 ra PC05
  GPIO->I2CROUTE[0].ROUTEEN = GPIO_I2C_ROUTEEN_SCLPEN | GPIO_I2C_ROUTEEN_SDAPEN; //Cho phep 2 chan tren
  I2C_Init(I2C0, &init); //Khoi tao I2C0 o che do master
  NVIC_ClearPendingIRQ(I2C0_IRQn); //Xoa ngat cu neu co
  NVIC_EnableIRQ(I2C0_IRQn); //Bat ngat I2C0 trong NVIC (emlib chi bat ngat trong ngoai vi)
} //Het ham i2c_bus_init
static sl_status_t transfer(I2C_TransferSeq_TypeDef *sequence){ //Bat dau 1 lan truyen va cho ngat bao xong, co timeout
  uint32_t start_tick; //Tick luc bat dau
  uint32_t timeout_ticks = sl_sleeptimer_ms_to_tick(I2C_BUS_TIMEOUT_MILLISECONDS); //Doi timeout sang tick

  transfer_active = true; //Danh dau dang truyen truoc khi bat dau de ngat khong bi lo
  transfer_result = I2C_TransferInit(I2C0, sequence); //Gui START + dia chi, cac buoc sau chay trong ngat
  if (transfer_result!=i2cTransferInProgress){ //Loi ngay tu dau (vi du sai tham so)
    transfer_active = false;
  } //Het kiem tra loi ban dau
  start_tick = sl_sleeptimer_get_tick_count(); //Moc thoi gian de tinh timeout
  while (transfer_active){ //Cho ngat bao ket thuc
    if ((sl_sleeptimer_get_tick_count() - start_tick)>timeout_ticks){ //Qua thoi gian cho phep
      I2C0->CMD = I2C_CMD_ABORT; //Huy lan truyen dang treo
      NVIC_DisableIRQ(I2C0_IRQn); //Tam tat ngat de doi bien an toan
      transfer_active = false;
      NVIC_EnableIRQ(I2C0_IRQn); //Bat lai ngat
      return SL_STATUS_TIMEOUT; //Bao het thoi gian
    } //Het kiem tra timeout
  } //Het vong cho
  switch (transfer_result){ //Doi ma loi cua emlib sang sl_status_t
    case i2cTransferDone:
      return SL_STATUS_OK; //Truyen thanh cong
    case i2cTransferNack:
      return SL_STATUS_NOT_FOUND; //Thiet bi khong tra loi ACK: chua cam hoac sai dia chi
    default:
      return SL_STATUS_IO; //Loi bus, mat quyen dieu khien bus...
  } //Het switch doi ma loi
} //Het ham transfer
sl_status_t i2c_bus_write(uint8_t address, const uint8_t *data, uint16_t length){
  I2C_TransferSeq_TypeDef sequence; //Mo ta lan truyen

  sequence.addr = (uint16_t)(address<<1); //emlib can dia chi da dich trai 1 bit
  sequence.flags = I2C_FLAG_WRITE; //Chi ghi
  sequence.buf[0].data = (uint8_t *)data; //Du lieu can ghi
  sequence.buf[0].len = length;
  sequence.buf[1].data = NULL; //Khong dung bo dem thu 2
  sequence.buf[1].len = 0;
  return transfer(&sequence);
} //Het ham i2c_bus_write

sl_status_t i2c_bus_read(uint8_t address, uint8_t *data, uint16_t length){
  I2C_TransferSeq_TypeDef sequence; //Mo ta lan truyen

  sequence.addr = (uint16_t)(address<<1); //Dia chi da dich trai 1 bit
  sequence.flags = I2C_FLAG_READ; //Chi doc
  sequence.buf[0].data = data; //Noi chua du lieu doc ve
  sequence.buf[0].len = length;
  sequence.buf[1].data = NULL; //Khong dung bo dem thu 2
  sequence.buf[1].len = 0;
  return transfer(&sequence);
} //Het ham i2c_bus_read

sl_status_t i2c_bus_write_read(uint8_t address, const uint8_t *write_data, uint16_t write_length, uint8_t *read_data, uint16_t read_length){
  I2C_TransferSeq_TypeDef sequence; //Mo ta lan truyen

  sequence.addr = (uint16_t)(address<<1); //Dia chi da dich trai 1 bit
  sequence.flags = I2C_FLAG_WRITE_READ; //Ghi xong gui repeated start roi doc
  sequence.buf[0].data = (uint8_t *)write_data; //Phan ghi
  sequence.buf[0].len = write_length;
  sequence.buf[1].data = read_data; //Phan doc
  sequence.buf[1].len = read_length;
  return transfer(&sequence);
} //Het ham i2c_bus_write_read
