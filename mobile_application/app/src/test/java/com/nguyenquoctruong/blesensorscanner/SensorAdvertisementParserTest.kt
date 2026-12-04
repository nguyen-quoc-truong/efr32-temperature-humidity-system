package com.nguyenquoctruong.blesensorscanner //Goi chua unit test

import com.nguyenquoctruong.blesensorscanner.data.SensorAdvertisementParser //Lop can kiem tra
import org.junit.Assert.assertEquals //Ham so sanh gia tri
import org.junit.Assert.assertNotNull //Ham kiem tra khac null
import org.junit.Assert.assertNull //Ham kiem tra bang null
import org.junit.Test //Chu thich danh dau ham test

class SensorAdvertisementParserTest{ //Kiem tra bo giai ma du lieu nha san xuat 11 byte
    private val delta = 0.0001 //Sai so cho phep khi so sanh so thuc

    private fun bytesOf(vararg values: Int): ByteArray{ //Tao mang byte tu cac so nguyen cho de viet
        return ByteArray(values.size){ index -> values[index].toByte() } //Doi tung so sang Byte
    } //Het ham bytesOf

    private fun manufacturerData(flags: Int, dht22Temperature: Int, dht22Humidity: Int, aht20Temperature: Int, aht20Humidity: Int, counter: Int): ByteArray{ //Tao mang 11 byte dung thu tu firmware
        return bytesOf( //Thu tu: co, DHT22, AHT20, bo dem, moi so 16 bit byte thap truoc
            flags, //Byte co
            dht22Temperature and 0xFF, (dht22Temperature shr 8) and 0xFF, //Nhiet do DHT22
            dht22Humidity and 0xFF, (dht22Humidity shr 8) and 0xFF, //Do am DHT22
            aht20Temperature and 0xFF, (aht20Temperature shr 8) and 0xFF, //Nhiet do AHT20
            aht20Humidity and 0xFF, (aht20Humidity shr 8) and 0xFF, //Do am AHT20
            counter and 0xFF, (counter shr 8) and 0xFF //Bo dem
        ) //Het bytesOf
    } //Het ham manufacturerData

    @Test //Danh dau ham test
    fun bothSensorsValid(){ //Co 0x03: ca 2 cam bien hop le
        val result = SensorAdvertisementParser.parseManufacturerData(bytesOf(0x03, 0xFD, 0x00, 0x5D, 0x02, 0xFB, 0x00, 0x64, 0x02, 0x07, 0x00)) //DHT22 25.3/60.5, AHT20 25.1/61.2, bo dem 7
        assertNotNull(result) //Phai giai ma duoc
        assertEquals(0x03, result!!.statusFlags) //Giu nguyen byte co
        assertEquals(25.3, result.dht22!!.temperatureCelsius, delta) //Nhiet do DHT22
        assertEquals(60.5, result.dht22!!.humidityPercent, delta) //Do am DHT22
        assertEquals(25.1, result.aht20!!.temperatureCelsius, delta) //Nhiet do AHT20
        assertEquals(61.2, result.aht20!!.humidityPercent, delta) //Do am AHT20
        assertEquals(7, result.counter) //Bo dem
    } //Het ham bothSensorsValid

    @Test //Danh dau ham test
    fun onlyDht22Valid(){ //Co 0x01: AHT20 loi, 4 byte AHT20 la gia tri cu phai bi bo qua
        val result = SensorAdvertisementParser.parseManufacturerData(manufacturerData(0x01, 253, 605, 999, 999, 8)) //Byte AHT20 khac 0 de chac chan khong bi doc
        assertNotNull(result!!.dht22) //DHT22 co so do
        assertNull(result.aht20) //AHT20 phai null du byte khac 0
        assertEquals(result.dht22, result.primaryReading) //So do uu tien la DHT22
    } //Het ham onlyDht22Valid

    @Test //Danh dau ham test
    fun onlyAht20Valid(){ //Co 0x02: DHT22 loi
        val result = SensorAdvertisementParser.parseManufacturerData(manufacturerData(0x02, 999, 999, 251, 612, 9)) //Byte DHT22 la gia tri cu
        assertNull(result!!.dht22) //DHT22 phai null
        assertEquals(251, result.aht20!!.temperatureTenths) //AHT20 doc dung
        assertEquals(result.aht20, result.primaryReading) //DHT22 loi thi uu tien AHT20
    } //Het ham onlyAht20Valid

    @Test //Danh dau ham test
    fun noSensorValid(){ //Co 0x00: ca 2 loi nhung goi van hop le va bo dem van tang
        val result = SensorAdvertisementParser.parseManufacturerData(manufacturerData(0x00, 253, 605, 251, 612, 10)) //Ca 2 bit tat
        assertNotNull(result) //Goi van giai ma duoc
        assertNull(result!!.dht22) //DHT22 null
        assertNull(result.aht20) //AHT20 null
        assertNull(result.primaryReading) //Khong co so do nao de hien
        assertEquals(10, result.counter) //Bo dem van doc duoc de tinh mat goi
    } //Het ham noSensorValid

    @Test //Danh dau ham test
    fun negativeTemperature(){ //Nhiet do am tren ca 2 cam bien: -5.3 (CB FF) va -10.0 (9C FF)
        val result = SensorAdvertisementParser.parseManufacturerData(bytesOf(0x03, 0xCB, 0xFF, 0x00, 0x00, 0x9C, 0xFF, 0x00, 0x00, 0x00, 0x00)) //Byte thap truoc
        assertEquals(-53, result!!.dht22!!.temperatureTenths) //DHT22 giu dau am
        assertEquals(-5.3, result.dht22!!.temperatureCelsius, delta) //DHT22 do C am
        assertEquals(-10.0, result.aht20!!.temperatureCelsius, delta) //AHT20 do C am
    } //Het ham negativeTemperature

    @Test //Danh dau ham test
    fun zeroTemperatureAndFullHumidity(){ //Nhiet do 0.0 do C va do am 100.0 % (1000 = 0x03E8)
        val result = SensorAdvertisementParser.parseManufacturerData(manufacturerData(0x03, 0, 1000, 0, 1000, 0)) //Gia tri bien
        assertEquals(0.0, result!!.dht22!!.temperatureCelsius, delta) //Nhiet do bang 0
        assertEquals(100.0, result.aht20!!.humidityPercent, delta) //Do am 100 %
        assertEquals(0, result.counter) //Bo dem nho nhat
    } //Het ham zeroTemperatureAndFullHumidity

    @Test //Danh dau ham test
    fun counterMaximum(){ //Bo dem lon nhat 65535, khong duoc thanh so am
        val result = SensorAdvertisementParser.parseManufacturerData(manufacturerData(0x03, 0, 0, 0, 0, 65535)) //Bo dem 0xFFFF
        assertEquals(65535, result!!.counter) //Phai la 65535 chu khong phai -1
    } //Het ham counterMaximum

    @Test //Danh dau ham test
    fun counterWrapAround(){ //Quay vong 65535 ve 0 la nhay 1 buoc
        assertEquals(1, SensorAdvertisementParser.counterDifference(65535, 0)) //Khong duoc tinh la mat goi
    } //Het ham counterWrapAround

    @Test //Danh dau ham test
    fun counterJump(){ //Nhay tu 5 len 8 la mat 2 goi 6 va 7
        assertEquals(3, SensorAdvertisementParser.counterDifference(5, 8)) //Buoc nhay bang 3
    } //Het ham counterJump

    @Test //Danh dau ham test
    fun nullArray(){ //Goi khong co du lieu nha san xuat
        assertNull(SensorAdvertisementParser.parseManufacturerData(null)) //Phai tra ve null, khong crash
    } //Het ham nullArray

    @Test //Danh dau ham test
    fun shortArray(){ //Mang 10 byte, thieu byte cao bo dem
        assertNull(SensorAdvertisementParser.parseManufacturerData(ByteArray(10))) //Phai tra ve null, khong doc vuot mang
    } //Het ham shortArray
} //Het lop SensorAdvertisementParserTest
