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

data class SensorAdvertisement( //Du lieu cam bien da giai ma tu 1 goi quang ba 31 byte
    val statusFlags: Int, //Byte co trang thai: bit 0 DHT22 hop le, bit 1 AHT20 hop le
    val dht22: SensorReading?, //So do DHT22 (1-Wire), null khi bit hop le bang 0
    val aht20: SensorReading?, //So do AHT20 (I2C), null khi bit hop le bang 0
    val counter: Int //Bo dem chu ky do 0..65535, tang 1 moi chu ky do
){ //Bat dau than lop SensorAdvertisement
    val primaryReading: SensorReading? //So do uu tien hien thi: DHT22, neu DHT22 loi thi lay AHT20
        get() = dht22 ?: aht20 //Toan tu elvis chon cam bien con hop le
} //Het lop SensorAdvertisement
