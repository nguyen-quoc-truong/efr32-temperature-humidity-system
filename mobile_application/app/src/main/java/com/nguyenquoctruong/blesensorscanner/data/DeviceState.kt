package com.nguyenquoctruong.blesensorscanner.data //Goi chua mo hinh du lieu

class ReceivedAdvertisement( //Mot lan nhan quang ba, dung chung cho quet that va demo mode
    val address: String, //Dia chi MAC cua thiet bi phat
    val deviceName: String?, //Ten trong goi quang ba, co the null
    val rssi: Int, //Cuong do tin hieu luc nhan (dBm)
    val timeMillis: Long, //Thoi diem nhan theo dong ho he thong
    val bytes: ByteArray, //Toan bo goi quang ba (scanRecord.bytes)
    val manufacturerData: ByteArray? //Du lieu nha san xuat 0xFFFF da bo ma cong ty
) //Het lop ReceivedAdvertisement

data class SensorHistoryPoint( //Mot diem lich su khi co goi du lieu moi
    val timeMillis: Long, //Thoi diem nhan goi
    val statusFlags: Int, //Byte co trang thai cam bien
    val dht22TemperatureCelsius: Double?, //Nhiet do DHT22, null khi khong hop le
    val dht22HumidityPercent: Double?, //Do am DHT22, null khi khong hop le
    val aht20TemperatureCelsius: Double?, //Nhiet do AHT20, null khi khong hop le
    val aht20HumidityPercent: Double?, //Do am AHT20, null khi khong hop le
    val counter: Int, //Bo dem chu ky do
    val rssi: Int, //RSSI luc nhan goi do
    val afterInterruption: Boolean = false //Diem dau tien sau doan board phat goi ma hoa, do thi phai ngat duong truoc diem nay
){ //Bat dau than lop SensorHistoryPoint
    val primaryTemperatureCelsius: Double? //Nhiet do uu tien cho sparkline: DHT22, loi thi AHT20
        get() = dht22TemperatureCelsius ?: aht20TemperatureCelsius //Chon cam bien con hop le
} //Het lop SensorHistoryPoint

data class EncryptedHistoryPoint( //Mot diem lich su goi ma hoa, chi co bo dem vi khong giai ma duoc so do
    val timeMillis: Long, //Thoi diem nhan goi
    val counter: Long, //Bo dem 32 bit khong dau
    val rssi: Int //RSSI luc nhan goi do
) //Het lop EncryptedHistoryPoint

data class RssiHistoryPoint( //Mot diem lich su RSSI, them moi lan nhan quang ba
    val timeMillis: Long, //Thoi diem nhan
    val rssi: Int //Cuong do tin hieu (dBm)
) //Het lop RssiHistoryPoint

data class SensorStatistics( //Thong ke MIN MAX AVG cua 1 cam bien tren cac goi du lieu moi
    val count: Int = 0, //So goi da cong vao
    val temperatureMinimumTenths: Int = 0, //Nhiet do nho nhat x10
    val temperatureMaximumTenths: Int = 0, //Nhiet do lon nhat x10
    val temperatureSumTenths: Long = 0, //Tong nhiet do x10 de tinh trung binh
    val humidityMinimumTenths: Int = 0, //Do am nho nhat x10
    val humidityMaximumTenths: Int = 0, //Do am lon nhat x10
    val humiditySumTenths: Long = 0 //Tong do am x10 de tinh trung binh
){ //Bat dau than lop SensorStatistics
    fun add(reading: SensorReading): SensorStatistics{ //Tra ve thong ke moi da cong them 1 so do
        val temperature = reading.temperatureTenths //Nhiet do so do moi
        val humidity = reading.humidityTenths //Do am so do moi
        if (count==0){ //So do dau tien
            return SensorStatistics(1, temperature, temperature, temperature.toLong(), humidity, humidity, humidity.toLong()) //Min max deu bang gia tri dau
        } //Het if so do dau tien
        return SensorStatistics( //Cap nhat tung truong
            count = count + 1, //Them 1 so do
            temperatureMinimumTenths = minOf(temperatureMinimumTenths, temperature), //Cap nhat min nhiet do
            temperatureMaximumTenths = maxOf(temperatureMaximumTenths, temperature), //Cap nhat max nhiet do
            temperatureSumTenths = temperatureSumTenths + temperature, //Cong don nhiet do
            humidityMinimumTenths = minOf(humidityMinimumTenths, humidity), //Cap nhat min do am
            humidityMaximumTenths = maxOf(humidityMaximumTenths, humidity), //Cap nhat max do am
            humiditySumTenths = humiditySumTenths + humidity //Cong don do am
        ) //Het khoi tao SensorStatistics
    } //Het ham add

    val temperatureAverageCelsius: Double //Nhiet do trung binh do C
        get() = if (count==0){ 0.0 } else { temperatureSumTenths/10.0/count } //Tranh chia cho 0
    val humidityAveragePercent: Double //Do am trung binh phan tram
        get() = if (count==0){ 0.0 } else { humiditySumTenths/10.0/count } //Tranh chia cho 0
} //Het lop SensorStatistics

data class ComparisonStatistics( //Thong ke do lech DHT22 tru AHT20 tren cac goi ca 2 cam bien deu hop le
    val count: Int = 0, //So goi co ca 2 cam bien hop le
    val temperatureDifferenceSumTenths: Long = 0, //Tong do lech nhiet do x10
    val humidityDifferenceSumTenths: Long = 0 //Tong do lech do am x10
){ //Bat dau than lop ComparisonStatistics
    fun add(dht22: SensorReading, aht20: SensorReading): ComparisonStatistics{ //Cong them 1 cap so do
        return ComparisonStatistics( //Thong ke moi
            count = count + 1, //Them 1 cap
            temperatureDifferenceSumTenths = temperatureDifferenceSumTenths + (dht22.temperatureTenths - aht20.temperatureTenths), //Cong do lech nhiet do
            humidityDifferenceSumTenths = humidityDifferenceSumTenths + (dht22.humidityTenths - aht20.humidityTenths) //Cong do lech do am
        ) //Het khoi tao ComparisonStatistics
    } //Het ham add

    val averageTemperatureDifferenceCelsius: Double? //Do lech nhiet do trung binh, null khi chua co cap nao
        get() = if (count==0){ null } else { temperatureDifferenceSumTenths/10.0/count } //Tranh chia cho 0
    val averageHumidityDifferencePercent: Double? //Do lech do am trung binh, null khi chua co cap nao
        get() = if (count==0){ null } else { humidityDifferenceSumTenths/10.0/count } //Tranh chia cho 0
} //Het lop ComparisonStatistics

data class DeviceState( //Trang thai 1 thiet bi trong danh sach
    val address: String, //Dia chi MAC, dung lam khoa
    val name: String?, //Ten thiet bi, null thi hien Unknown
    val rssi: Int, //RSSI moi nhat (dBm)
    val lastSeenMillis: Long, //Lan cuoi nhan quang ba
    val latestAdvertisement: SensorAdvertisement?, //Goi moi nhat cua Sensor Node (thuong, ma hoa hoac la), null neu khong phai Sensor Node
    val rawBytes: List<Byte>, //Goi quang ba moi nhat, dung List de data class so sanh theo noi dung
    val advertisementCount: Int, //So lan nhan quang ba tu luc bat dau thong ke
    val newPacketCount: Int, //So goi du lieu moi (bo dem doi gia tri)
    val lostPacketCount: Int, //So goi mat uoc luong tu buoc nhay bo dem
    val lastCounter: Int?, //Gia tri bo dem lan truoc, null neu chua nhan goi cam bien nao
    val intervalSumMillis: Long, //Tong khoang thoi gian giua cac lan nhan lien tiep
    val intervalCount: Int, //So khoang thoi gian da cong
    val dht22Statistics: SensorStatistics, //Thong ke MIN MAX AVG cua DHT22
    val aht20Statistics: SensorStatistics, //Thong ke MIN MAX AVG cua AHT20
    val comparisonStatistics: ComparisonStatistics, //Thong ke do lech giua 2 cam bien
    val statisticsStartMillis: Long, //Moc bat dau thong ke
    val encryptedStatistics: EncryptedPacketStatistics = EncryptedPacketStatistics(), //Thong ke bo dem goi ma hoa, giu rieng voi goi thuong
    val plainSequenceInterrupted: Boolean = false //Da nhan goi ma hoa hoac goi la ke tu diem so do gan nhat
){ //Bat dau than lop DeviceState
    val isSensorNode: Boolean //Thiet bi phat goi cua Sensor Node (company 0xFFFF)
        get() = latestAdvertisement!=null //Nhan dien duoc goi 0xFFFF, ke ca goi ma hoa
    val plainAdvertisement: PlainSensorAdvertisement? //Goi moi nhat neu la goi thuong
        get() = latestAdvertisement as? PlainSensorAdvertisement //Null khi board dang phat goi ma hoa
    val packetLossPercent: Double? //Ti le mat goi = lost / (new + lost) x 100
        get(){ //Tinh khi doc
            val total = newPacketCount + lostPacketCount //Tong so goi le ra phai nhan
            if (total==0){ //Chua co goi nao
                return null //Chua tinh duoc
            } //Het if chua co goi
            return lostPacketCount*100.0/total //Phan tram goi mat
        } //Het getter packetLossPercent
    val averageIntervalMillis: Long? //Khoang thoi gian trung binh giua 2 lan nhan quang ba
        get() = if (intervalCount==0){ null } else { intervalSumMillis/intervalCount } //Chua du 2 lan nhan thi null
} //Het lop DeviceState
