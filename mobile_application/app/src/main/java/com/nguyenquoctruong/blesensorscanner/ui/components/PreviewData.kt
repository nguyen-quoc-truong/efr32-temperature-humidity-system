package com.nguyenquoctruong.blesensorscanner.ui.components //Goi chua cac thanh phan giao dien dung chung

import android.content.res.Configuration //Hang so che do toi cho @Preview
import androidx.compose.ui.tooling.preview.Preview //Chu thich xem truoc trong Android Studio
import com.nguyenquoctruong.blesensorscanner.data.DeviceState //Trang thai thiet bi
import com.nguyenquoctruong.blesensorscanner.data.RssiHistoryPoint //Diem lich su RSSI
import com.nguyenquoctruong.blesensorscanner.data.ComparisonStatistics //Thong ke do lech 2 cam bien
import com.nguyenquoctruong.blesensorscanner.data.EncryptedPacketStatistics //Thong ke goi ma hoa
import com.nguyenquoctruong.blesensorscanner.data.EncryptedSensorAdvertisement //Goi ma hoa
import com.nguyenquoctruong.blesensorscanner.data.PlainSensorAdvertisement //Goi thuong
import com.nguyenquoctruong.blesensorscanner.data.SensorHistoryPoint //Diem lich su cam bien
import com.nguyenquoctruong.blesensorscanner.data.SensorReading //So do 1 cam bien
import com.nguyenquoctruong.blesensorscanner.data.SensorStatistics //Thong ke MIN MAX AVG
import com.nguyenquoctruong.blesensorscanner.data.UnknownSensorAdvertisement //Goi la
import com.nguyenquoctruong.blesensorscanner.data.buildAdvertisingPacket //Tao goi 31 byte mau
import com.nguyenquoctruong.blesensorscanner.data.buildEncryptedAdvertisingPacket //Tao goi ma hoa mau
import kotlin.math.cos //Ham cos tao du lieu mau
import kotlin.math.sin //Ham sin tao du lieu mau

@Preview(name = "Light", showBackground = true, backgroundColor = 0xFFF5F7FB) //Xem truoc che do sang
@Preview(name = "Dark", showBackground = true, backgroundColor = 0xFF0F172A, uiMode = Configuration.UI_MODE_NIGHT_YES or Configuration.UI_MODE_TYPE_NORMAL) //Xem truoc che do toi
annotation class LightDarkPreviews //Chu thich gop 2 ban xem truoc sang va toi

const val PREVIEW_NOW_MILLIS = 1_767_225_600_000L //Moc thoi gian co dinh de ban xem truoc khong doi moi lan ve

fun sampleSensorHistory(count: Int = 60): List<SensorHistoryPoint>{ //Lich su cam bien mau dang song nhe, AHT20 mat trong 1 doan
    return (0 until count).map{ index -> //Tao tung diem
        val dht22Temperature = 26.5 + 1.2*sin(index/8.0) //Nhiet do DHT22 dao dong quanh 26.5 do C
        val dht22Humidity = 61.0 + 4.0*cos(index/10.0) //Do am DHT22 dao dong quanh 61 %
        val aht20Missing = index in 30..34 //AHT20 mat ket noi trong 5 lan do de thay duong bi ngat
        SensorHistoryPoint( //Mot diem
            timeMillis = PREVIEW_NOW_MILLIS - (count - index)*2_000L, //Moi diem cach 2 s
            statusFlags = if (aht20Missing){ 0x01 } else { 0x03 }, //Co trang thai
            dht22TemperatureCelsius = dht22Temperature, //Nhiet do DHT22
            dht22HumidityPercent = dht22Humidity, //Do am DHT22
            aht20TemperatureCelsius = if (aht20Missing){ null } else { dht22Temperature - 0.3 }, //AHT20 thap hon 0.3 do C
            aht20HumidityPercent = if (aht20Missing){ null } else { dht22Humidity + 1.2 }, //AHT20 cao hon 1.2 %
            counter = 100 + index, //Bo dem tang dan
            rssi = -62 - (index%7) //RSSI dao dong
        ) //Het SensorHistoryPoint
    } //Het map
} //Het ham sampleSensorHistory

fun sampleRssiHistory(count: Int = 120): List<RssiHistoryPoint>{ //Lich su RSSI mau
    return (0 until count).map{ index -> //Tao tung diem
        RssiHistoryPoint(PREVIEW_NOW_MILLIS - (count - index)*1_000L, -64 + (6*sin(index/6.0)).toInt()) //Moi diem cach 1 s
    } //Het map
} //Het ham sampleRssiHistory

fun sampleSensorDevice(lastSeenMillis: Long = PREVIEW_NOW_MILLIS - 2_000L, aht20Valid: Boolean = true): DeviceState{ //Sensor Node mau, co the tat AHT20 de xem truong hop mat cam bien
    val flags = if (aht20Valid){ 0x03 } else { 0x01 } //Co trang thai
    val aht20 = if (aht20Valid){ SensorReading(temperatureTenths = 260, humidityTenths = 617) } else { null } //AHT20 26.0 do C, 61.7 % hoac null
    val advertisement = PlainSensorAdvertisement(statusFlags = flags, dht22 = SensorReading(temperatureTenths = 263, humidityTenths = 605), aht20 = aht20, counter = 123) //DHT22 26.3 do C, 60.5 %, goi 123
    return DeviceState( //Trang thai mau
        address = "C4:4F:33:12:AB:9E", //MAC mau
        name = "Sensor Node", //Ten trong goi
        rssi = -58, //Tin hieu manh
        lastSeenMillis = lastSeenMillis, //Lan cuoi thay
        latestAdvertisement = advertisement, //Du lieu cam bien
        rawBytes = buildAdvertisingPacket(flags, 263, 605, 260, 617, 123).toList(), //Goi 31 byte that
        advertisementCount = 248, //So lan nhan quang ba
        newPacketCount = 123, //So goi moi
        lostPacketCount = 2, //So goi mat
        lastCounter = 123, //Bo dem cuoi
        intervalSumMillis = 247_000L, //Tong khoang thoi gian
        intervalCount = 247, //So khoang
        dht22Statistics = SensorStatistics(123, 248, 279, 32_349L, 570, 652, 74_415L), //Min max avg mau DHT22
        aht20Statistics = SensorStatistics(118, 245, 276, 30_680L, 582, 664, 72_865L), //Min max avg mau AHT20
        comparisonStatistics = ComparisonStatistics(118, 354L, -1_416L), //Do lech trung binh +0.3 do C va -1.2 %
        statisticsStartMillis = PREVIEW_NOW_MILLIS - 250_000L //Bat dau thong ke 250 s truoc
    ) //Het DeviceState
} //Het ham sampleSensorDevice

fun sampleEncryptedDevice(counterWentBackwards: Boolean = false): DeviceState{ //Board mau dang phat goi ma hoa, co the kem canh bao bo dem di lui
    val ciphertext = byteArrayOf(0x3A, 0x91.toByte(), 0x5C, 0x07, 0xE2.toByte(), 0x4B) //6 byte ban ma mau
    val tag = byteArrayOf(0x19, 0xC8.toByte(), 0x6D, 0x2F) //4 byte tag mau
    val packetTimes = (0 until 28).map{ index -> PREVIEW_NOW_MILLIS - index*2_000L }.reversed() //28 goi moi trong 1 phut gan nhat
    return sampleSensorDevice().copy( //Giu MAC, RSSI va lich su so do nhu luc phat goi thuong
        name = "SensorS", //Ten trong goi ma hoa
        latestAdvertisement = EncryptedSensorAdvertisement(formatVersion = 1, counter = 2_048L, ciphertext = ciphertext, tag = tag), //Goi ma hoa, bo dem 2048
        rawBytes = buildEncryptedAdvertisingPacket(2_048L, ciphertext, tag).toList(), //Goi 31 byte that
        encryptedStatistics = EncryptedPacketStatistics(lastCounter = 2_048L, highestCounter = 2_048L, newPacketTimes = packetTimes, backwardsCount = if (counterWentBackwards){ 1 } else { 0 }, lastBackwardsCounter = if (counterWentBackwards){ 2_031L } else { null }) //Thong ke mau
    ) //Het copy
} //Het ham sampleEncryptedDevice

fun sampleUnknownPacketDevice(): DeviceState{ //Board mau phat goi phien ban la
    return sampleSensorDevice().copy(name = "SensorS", latestAdvertisement = UnknownSensorAdvertisement(header = 0x82, length = 15)) //Header 0x82 la phien ban 2
} //Het ham sampleUnknownPacketDevice

fun sampleOtherDevice(address: String, name: String?, rssi: Int, lastSeenMillis: Long = PREVIEW_NOW_MILLIS - 1_000L): DeviceState{ //Thiet bi BLE khac mau
    return DeviceState( //Trang thai mau
        address = address, //MAC
        name = name, //Ten, co the null
        rssi = rssi, //RSSI
        lastSeenMillis = lastSeenMillis, //Lan cuoi thay
        latestAdvertisement = null, //Khong phai Sensor Node
        rawBytes = emptyList(), //Khong can goi tho
        advertisementCount = 10, //So lan nhan
        newPacketCount = 0, //Khong co goi cam bien
        lostPacketCount = 0, //Khong co goi mat
        lastCounter = null, //Khong co bo dem
        intervalSumMillis = 0L, //Khong tinh khoang
        intervalCount = 0, //Khong tinh khoang
        dht22Statistics = SensorStatistics(), //Thong ke DHT22 rong
        aht20Statistics = SensorStatistics(), //Thong ke AHT20 rong
        comparisonStatistics = ComparisonStatistics(), //Thong ke do lech rong
        statisticsStartMillis = PREVIEW_NOW_MILLIS - 60_000L //Bat dau 60 s truoc
    ) //Het DeviceState
} //Het ham sampleOtherDevice
