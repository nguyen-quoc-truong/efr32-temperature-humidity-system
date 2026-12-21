package com.nguyenquoctruong.blesensorscanner.data //Goi chua mo hinh du lieu

import kotlin.random.Random //Bo sinh so ngau nhien cua Kotlin

private val SENSOR_NODE_NAME_BYTES = "Sensor Node".toByteArray(Charsets.US_ASCII) //Ten firmware dat trong goi, 11 ky tu
private val ENCRYPTED_NAME_BYTES = "SensorS".toByteArray(Charsets.US_ASCII) //Ten firmware dat trong goi ma hoa, 7 ky tu
const val ADVERTISING_PACKET_LENGTH = 31 //Goi quang ba moi dai 31 byte, bang gioi han legacy advertising

fun buildAdvertisingPacket( //Tao goi 31 byte giong het firmware ble_advertising.c
    statusFlags: Int, //Byte co: bit 0 DHT22, bit 1 AHT20
    dht22TemperatureTenths: Int, //Nhiet do DHT22 x10
    dht22HumidityTenths: Int, //Do am DHT22 x10
    aht20TemperatureTenths: Int, //Nhiet do AHT20 x10
    aht20HumidityTenths: Int, //Do am AHT20 x10
    counter: Int //Bo dem chu ky do
): ByteArray{ //Bat dau than ham buildAdvertisingPacket
    val packet = ByteArray(ADVERTISING_PACKET_LENGTH) //Goi quang ba 31 byte
    packet[0] = 0x02 //Flags: dai 2
    packet[1] = ADVERTISING_TYPE_FLAGS.toByte() //Flags: loai 0x01
    packet[2] = 0x06 //Flags: LE General Discoverable, khong ho tro BR/EDR
    packet[3] = 0x0C //Ten: dai 12 = 1 byte loai + 11 ky tu
    packet[4] = ADVERTISING_TYPE_COMPLETE_LOCAL_NAME.toByte() //Ten: loai 0x09
    SENSOR_NODE_NAME_BYTES.copyInto(packet, destinationOffset = 5) //Chep 11 ky tu ten vao byte 5..15
    packet[16] = 0x0E //Manufacturer data: dai 14
    packet[17] = ADVERTISING_TYPE_MANUFACTURER_SPECIFIC_DATA.toByte() //Manufacturer data: loai 0xFF
    putUInt16LittleEndian(packet, 18, SensorAdvertisementParser.COMPANY_IDENTIFIER) //Ma cong ty 0xFFFF
    packet[20] = (statusFlags and 0xFF).toByte() //Byte co trang thai cam bien
    putUInt16LittleEndian(packet, 21, dht22TemperatureTenths) //Nhiet do DHT22, so am tu thanh dang bu 2
    putUInt16LittleEndian(packet, 23, dht22HumidityTenths) //Do am DHT22
    putUInt16LittleEndian(packet, 25, aht20TemperatureTenths) //Nhiet do AHT20
    putUInt16LittleEndian(packet, 27, aht20HumidityTenths) //Do am AHT20
    putUInt16LittleEndian(packet, 29, counter) //Bo dem chu ky do
    return packet //Tra ve goi hoan chinh
} //Het ham buildAdvertisingPacket

fun buildEncryptedAdvertisingPacket( //Tao goi ma hoa 31 byte dung dinh dang secure_data cua firmware
    counter: Long, //Bo dem 32 bit khong dau
    ciphertext: ByteArray, //6 byte ban ma
    tag: ByteArray //4 byte tag xac thuc
): ByteArray{ //Bat dau than ham buildEncryptedAdvertisingPacket
    val packet = ByteArray(ADVERTISING_PACKET_LENGTH) //Goi quang ba 31 byte
    packet[0] = 0x02 //Flags: dai 2
    packet[1] = ADVERTISING_TYPE_FLAGS.toByte() //Flags: loai 0x01
    packet[2] = 0x06 //Flags: LE General Discoverable, khong ho tro BR/EDR
    packet[3] = 0x08 //Ten: dai 8 = 1 byte loai + 7 ky tu
    packet[4] = ADVERTISING_TYPE_COMPLETE_LOCAL_NAME.toByte() //Ten: loai 0x09
    ENCRYPTED_NAME_BYTES.copyInto(packet, destinationOffset = 5) //Chep 7 ky tu ten vao byte 5..11
    packet[12] = 0x12 //Manufacturer data: dai 18
    packet[13] = ADVERTISING_TYPE_MANUFACTURER_SPECIFIC_DATA.toByte() //Manufacturer data: loai 0xFF
    putUInt16LittleEndian(packet, 14, SensorAdvertisementParser.COMPANY_IDENTIFIER) //Ma cong ty 0xFFFF
    packet[16] = (SensorAdvertisementParser.ENCRYPTED_FLAG or SensorAdvertisementParser.ENCRYPTED_FORMAT_VERSION).toByte() //Header 0x81
    putUInt16LittleEndian(packet, 17, (counter and 0xFFFF).toInt()) //16 bit thap cua bo dem
    putUInt16LittleEndian(packet, 19, ((counter shr 16) and 0xFFFF).toInt()) //16 bit cao cua bo dem
    ciphertext.copyInto(packet, destinationOffset = 21) //6 byte ban ma vao byte 21..26
    tag.copyInto(packet, destinationOffset = 27) //4 byte tag vao byte 27..30
    return packet //Tra ve goi hoan chinh
} //Het ham buildEncryptedAdvertisingPacket

private fun putUInt16LittleEndian(packet: ByteArray, index: Int, value: Int){ //Ghi so 16 bit vao goi, byte thap truoc giong put_uint16 cua firmware
    packet[index] = (value and 0xFF).toByte() //Byte thap
    packet[index + 1] = ((value shr 8) and 0xFF).toByte() //Byte cao
} //Het ham putUInt16LittleEndian

class DemoPacket( //Mot goi quang ba gia lap
    val bytes: ByteArray, //31 byte goi quang ba
    val rssi: Int //Cuong do tin hieu gia lap (dBm)
) //Het lop DemoPacket

class DemoAdvertisementGenerator(private val random: Random = Random.Default){ //Sinh goi quang ba gia de thu app khi chua co board
    companion object{ //Hang so dung chung
        const val DEMO_ADDRESS = "00:00:00:00:00:01" //Dia chi MAC gia cua thiet bi demo
        private const val TICKS_PER_MEASUREMENT = 2 //Quang ba moi 1 s, do moi 2 s giong firmware mac dinh
        private const val SKIP_PROBABILITY = 0.1 //Xac suat co y bo qua 1 gia tri bo dem de thu tinh mat goi
        private const val AHT20_FAILURE_PROBABILITY = 0.08 //Xac suat AHT20 bat dau mat ket noi o moi lan do
        private const val AHT20_TEMPERATURE_OFFSET_TENTHS = -3 //AHT20 doc thap hon DHT22 khoang 0.3 do C
        private const val AHT20_HUMIDITY_OFFSET_TENTHS = 12 //AHT20 doc cao hon DHT22 khoang 1.2 %
    } //Het companion object

    private var tickCount = 0 //So lan da phat goi
    private var counter = 0 //Bo dem chu ky do hien tai
    private var dht22TemperatureTenths = 275 //Nhiet do DHT22 bat dau 27.5 do C
    private var dht22HumidityTenths = 620 //Do am DHT22 bat dau 62.0 %
    private var aht20TemperatureTenths = 272 //Nhiet do AHT20, giu gia tri cu khi mat cam bien giong firmware
    private var aht20HumidityTenths = 632 //Do am AHT20, giu gia tri cu khi mat cam bien giong firmware
    private var aht20OfflineMeasurements = 0 //So lan do con lai ma AHT20 dang mat ket noi
    private var encryptedCounter = 0L //Bo dem 32 bit cua goi ma hoa, doc lap voi bo dem goi thuong
    private var statusFlags = SensorAdvertisementParser.FLAG_DHT22_VALID or SensorAdvertisementParser.FLAG_AHT20_VALID //Ca 2 cam bien hop le luc dau

    fun nextPacket(): DemoPacket{ //Tao goi tiep theo, goi moi 1 s
        if (tickCount%TICKS_PER_MEASUREMENT==0){ //Den luc board gia do xong
            measure() //Cap nhat gia tri va bo dem
        } //Het if den luc do
        tickCount += 1 //Dem so lan phat
        val bytes = buildAdvertisingPacket(statusFlags, dht22TemperatureTenths, dht22HumidityTenths, aht20TemperatureTenths, aht20HumidityTenths, counter) //Dua qua cung dinh dang goi that
        return DemoPacket(bytes, nextRssi()) //Tra ve goi gia
    } //Het ham nextPacket

    fun nextEncryptedPacket(): DemoPacket{ //Tao goi ma hoa gia tiep theo, goi moi 1 s
        encryptedCounter += 1 //Tang moi giay, khong bao gio lap lai
        val ciphertext = random.nextBytes(SensorAdvertisementParser.CIPHERTEXT_LENGTH) //Ban ma that trong nhu so ngau nhien
        val tag = random.nextBytes(SensorAdvertisementParser.TAG_LENGTH) //Tag gia, dien thoai khong kiem tra duoc
        return DemoPacket(buildEncryptedAdvertisingPacket(encryptedCounter, ciphertext, tag), nextRssi()) //Tra ve goi gia
    } //Het ham nextEncryptedPacket

    private fun nextRssi(): Int{ //RSSI gia cho moi goi
        return random.nextInt(-80, -49) //Ngau nhien -80..-50 dBm, chan tren khong tinh
    } //Het ham nextRssi

    private fun measure(){ //Gia lap 1 chu ky do cua ca 2 cam bien
        dht22TemperatureTenths = (dht22TemperatureTenths + random.nextInt(-3, 4)).coerceIn(250, 300) //Di bo ngau nhien trong 25..30 do C
        dht22HumidityTenths = (dht22HumidityTenths + random.nextInt(-5, 6)).coerceIn(550, 700) //Di bo ngau nhien trong 55..70 %
        if ((aht20OfflineMeasurements==0) && (random.nextDouble()<AHT20_FAILURE_PROBABILITY)){ //AHT20 bat dau mat ket noi
            aht20OfflineMeasurements = random.nextInt(2, 6) //Mat trong 2..5 lan do
        } //Het if bat dau mat
        if (aht20OfflineMeasurements>0){ //AHT20 dang mat
            aht20OfflineMeasurements -= 1 //Dem nguoc
            statusFlags = SensorAdvertisementParser.FLAG_DHT22_VALID //Chi DHT22 hop le, 4 byte AHT20 giu gia tri cu
        } else { //AHT20 doc binh thuong
            aht20TemperatureTenths = dht22TemperatureTenths + AHT20_TEMPERATURE_OFFSET_TENTHS + random.nextInt(-1, 2) //Lech nhe so voi DHT22
            aht20HumidityTenths = (dht22HumidityTenths + AHT20_HUMIDITY_OFFSET_TENTHS + random.nextInt(-3, 4)).coerceIn(0, 1000) //Lech nhe so voi DHT22
            statusFlags = SensorAdvertisementParser.FLAG_DHT22_VALID or SensorAdvertisementParser.FLAG_AHT20_VALID //Ca 2 hop le
        } //Het if AHT20 mat
        val step = if (random.nextDouble()<SKIP_PROBABILITY){ 2 } else { 1 } //Thinh thoang nhay 2 de gia lap mat 1 goi
        counter = (counter + step)%SensorAdvertisementParser.COUNTER_MODULO //Tang bo dem, quay vong sau 65535
    } //Het ham measure
} //Het lop DemoAdvertisementGenerator
