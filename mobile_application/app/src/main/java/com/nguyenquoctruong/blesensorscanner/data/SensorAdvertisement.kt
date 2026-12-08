package com.nguyenquoctruong.blesensorscanner.data //Goi chua mo hinh du lieu

data class SensorReading( //So do cua 1 cam bien
    val temperatureTenths: Int, //Nhiet do nhan 10, co dau (vi du 253 la 25.3 do C)
    val humidityTenths: Int //Do am nhan 10, khong dau (vi du 605 la 60.5 %)
){ //Bat dau than lop SensorReading
    val temperatureCelsius: Double //Nhiet do theo do C de hien thi
        get() = temperatureTenths/10.0 //Chia 10.0 de ra so thuc
    val humidityPercent: Double //Do am theo phan tram de hien thi
        get() = humidityTenths/10.0 //Chia 10.0 de ra so thuc
} //Het lop SensorReading

sealed class SensorAdvertisement //Goi cua Sensor Node (company 0xFFFF): goi thuong, goi ma hoa hoac goi la

data class PlainSensorAdvertisement( //Goi thuong (Cau 1): du lieu cam bien da giai ma tu goi quang ba 31 byte
    val statusFlags: Int, //Byte co trang thai: bit 0 DHT22 hop le, bit 1 AHT20 hop le
    val dht22: SensorReading?, //So do DHT22 (1-Wire), null khi bit hop le bang 0
    val aht20: SensorReading?, //So do AHT20 (I2C), null khi bit hop le bang 0
    val counter: Int //Bo dem chu ky do 0..65535, tang 1 moi chu ky do
) : SensorAdvertisement(){ //Bat dau than lop PlainSensorAdvertisement
    val primaryReading: SensorReading? //So do uu tien hien thi: DHT22, neu DHT22 loi thi lay AHT20
        get() = dht22 ?: aht20 //Toan tu elvis chon cam bien con hop le
} //Het lop PlainSensorAdvertisement

class EncryptedSensorAdvertisement( //Goi ma hoa (Cau 3): dien thoai khong co khoa nen chi doc duoc phien ban va bo dem
    val formatVersion: Int, //Phien ban dinh dang, bit 0-6 cua header
    val counter: Long, //Bo dem 32 bit khong dau, dung Long de 0xFFFFFFFF khong thanh so am
    val ciphertext: ByteArray, //6 byte so do da ma hoa AES-128-CCM
    val tag: ByteArray //4 byte tag xac thuc
) : SensorAdvertisement(){ //Bat dau than lop EncryptedSensorAdvertisement
    override fun equals(other: Any?): Boolean{ //So sanh theo noi dung mang thay vi theo dia chi
        if (this===other){ //Cung mot doi tuong
            return true //Chac chan bang nhau
        } //Het if cung doi tuong
        if (other !is EncryptedSensorAdvertisement){ //Khac kieu
            return false //Khong the bang nhau
        } //Het if khac kieu
        return (formatVersion==other.formatVersion) && (counter==other.counter) && (ciphertext.contentEquals(other.ciphertext)) && (tag.contentEquals(other.tag)) //So sanh tung truong
    } //Het ham equals

    override fun hashCode(): Int{ //Ma bam phai khop voi equals
        var result = formatVersion //Bat dau tu phien ban
        result = 31*result + counter.hashCode() //Tron them bo dem
        result = 31*result + ciphertext.contentHashCode() //Tron them ban ma
        result = 31*result + tag.contentHashCode() //Tron them tag
        return result //Tra ve ma bam
    } //Het ham hashCode
} //Het lop EncryptedSensorAdvertisement

data class UnknownSensorAdvertisement( //Goi co bit 7 cua header bang 1 nhung sai do dai hoac phien ban la, khong duoc doc nhu goi thuong
    val header: Int, //Byte dau tien sau ma cong ty
    val length: Int //So byte sau ma cong ty
) : SensorAdvertisement() //Het lop UnknownSensorAdvertisement
