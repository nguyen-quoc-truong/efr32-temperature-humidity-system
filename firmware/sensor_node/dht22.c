#include "dht22.h" //Khai bao cua module nay
#include "em_cmu.h" //Bat clock cho GPIO
#include "em_core.h" //Tat va bat ngat (CORE_ENTER_ATOMIC)
#include "em_gpio.h" //Cau hinh va doc ghi chan GPIO

#define DHT22_PORT gpioPortC //Chan DATA noi vao PC01 (chan 6 header EXP)
#define DHT22_PIN 1 //So thu tu chan trong port C
#define DHT22_TIMEOUT_MICROSECONDS 100 //Thoi gian cho toi da moi lan doi muc
#define DHT22_BIT_THRESHOLD_MICROSECONDS 40 //Muc 1 dai hon nguong nay la bit 1

static uint32_t cycles_per_microsecond; //So chu ky CPU trong 1 micro giay

static void cycle_counter_init(void) //Bat bo dem chu ky CPU (DWT) de do thoi gian
{
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk; //Bat khoi trace de dung duoc DWT
  DWT->CYCCNT = 0; //Dat bo dem ve 0
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk; //Bat bo dem, moi chu ky CPU tang 1
  cycles_per_microsecond = SystemCoreClockGet()/1000000; //Tan so CPU chia 1 trieu
}

static void delay_microseconds(uint32_t microseconds) //Cho dung so micro giay
{
  uint32_t start = DWT->CYCCNT; //Moc thoi gian bat dau
  uint32_t cycles = microseconds*cycles_per_microsecond; //Doi micro giay ra so chu ky

  while ((DWT->CYCCNT - start)<cycles) { //Chua du so chu ky thi cho tiep
  }
}

static int32_t wait_for_level(unsigned int level) //Cho DATA doi sang muc level, tra ve so micro giay da cho
{
  uint32_t start = DWT->CYCCNT; //Moc thoi gian bat dau cho
  uint32_t timeout_cycles = DHT22_TIMEOUT_MICROSECONDS*cycles_per_microsecond; //Gioi han cho tinh theo chu ky

  while (GPIO_PinInGet(DHT22_PORT, DHT22_PIN)!=level) { //Chan chua doi muc thi cho tiep
    if ((DWT->CYCCNT - start) > timeout_cycles) { //Cho qua lau
      return -1; //Bao loi: cam bien khong tra loi
    }
  }
  return (int32_t)((DWT->CYCCNT - start)/cycles_per_microsecond); //So micro giay da cho
}

void dht22_init(void)
{
  cycle_counter_init(); //Bat bo dem micro giay
  CMU_ClockEnable(cmuClock_GPIO, true); //Cap clock cho khoi GPIO
  GPIO_PinModeSet(DHT22_PORT, DHT22_PIN, gpioModeWiredAndPullUp, 1); //Cuc mo, co dien tro keo len, muc nghi la 1
}

sl_status_t dht22_read(dht22_data_t *data)
{
  uint8_t bytes[5] = {0, 0, 0, 0, 0}; //5 byte nhan duoc: 2 do am, 2 nhiet do, 1 checksum
  int32_t high_time; //Do dai doan muc 1 cua moi bit (micro giay)
  uint16_t temperature_raw; //Nhiet do chua tinh dau
  uint8_t i; //Chi so bit 0..39
  sl_status_t status = SL_STATUS_OK; //Ket qua doc, mac dinh la thanh cong
  CORE_DECLARE_IRQ_STATE; //Bien luu trang thai ngat
  GPIO_PinOutClear(DHT22_PORT, DHT22_PIN); //Buoc 1: keo DATA xuong 0 de bao bat dau
  delay_microseconds(2000); //Giu muc 0 trong 2 ms (datasheet yeu cau toi thieu 1 ms)
  CORE_ENTER_ATOMIC(); //Tat ngat de do do rong xung chinh xac (khoang 5 ms)
  GPIO_PinOutSet(DHT22_PORT, DHT22_PIN); //Tha DATA, dien tro keo len ve muc 1
  if ((wait_for_level(0)<0) || (wait_for_level(1)<0) || (wait_for_level(0)<0)) { //Buoc 2: cam bien tra loi 0 roi 1, moi doan khoang 80 us
    status = SL_STATUS_TIMEOUT; //Khong thay tra loi
  }

  for (i=0; (i<40) && (status==SL_STATUS_OK); i++) { //Buoc 3: doc 40 bit
    if (wait_for_level(1)<0) { //Cho het doan 0 dai 50 us o dau moi bit
      status = SL_STATUS_TIMEOUT;
    } else {
      high_time = wait_for_level(0); //Do do dai doan muc 1
      if (high_time<0) { //Doan muc 1 qua dai, loi
        status = SL_STATUS_TIMEOUT;
      } else {
        bytes[i/8] = (uint8_t)(bytes[i/8]<<1); //Dich trai de chua cho cho bit moi
        if (high_time>DHT22_BIT_THRESHOLD_MICROSECONDS) { //Muc 1 dai khoang 70 us
           bytes[i/8] |= 1; //Ghi bit 1, nguoc lai giu bit 0 (muc 1 dai 26-28 us)
        }
      }
    }
  }
  CORE_EXIT_ATOMIC(); //Bat lai ngat

  if (status!=SL_STATUS_OK) { //Co loi khi doc
    return status;
  }

  if ((uint8_t)(bytes[0] + bytes[1] + bytes[2] + bytes[3])!=bytes[4]) { //Buoc 4: checksum la 8 bit thap cua tong 4 byte dau
    return SL_STATUS_FAIL; //Sai checksum, du lieu bi nhieu
  }

  data->humidity_tenths = (uint16_t)((bytes[0]<<8) | bytes[1]); //Buoc 5: ghep 2 byte dau thanh do am x10
  temperature_raw = (uint16_t)(((bytes[2]&0x7F)<<8) | bytes[3]); //Ghep 2 byte nhiet do, bo bit dau
  if (bytes[2]&0x80) { //Bit cao nhat la 1 thi nhiet do am
      data->temperature_tenths = -(int16_t)temperature_raw; //Doi dau thanh so am
  } else {
    data->temperature_tenths = (int16_t)temperature_raw;
  }
  return SL_STATUS_OK; //Doc thanh cong
}
