package com.nguyenquoctruong.blesensorscanner.data //Goi chua mo hinh du lieu

private const val COUNTER_RESTART_THRESHOLD = 32_768 //Buoc nhay lon hon nua vong coi la board khoi dong lai, khong tinh mat goi

class DeviceUpdate( //Ket qua xu ly 1 lan nhan quang ba
    val device: DeviceState, //Trang thai moi cua thiet bi
    val sensorPoint: SensorHistoryPoint?, //Diem lich su so do can them, null neu khong co so do moi
    val encryptedPoint: EncryptedHistoryPoint? //Diem lich su goi ma hoa can them, null neu goi trung hoac khong phai goi ma hoa
) //Het lop DeviceUpdate

fun updateDeviceState( //Tinh trang thai moi tu trang thai cu va 1 goi, Kotlin thuan de unit test duoc viec doi che do PLAIN va SECURE
    previous: DeviceState?, //Trang thai cu, null neu lan dau thay thiet bi
    advertisement: ReceivedAdvertisement, //Goi vua nhan
    packet: SensorAdvertisement?, //Goi da nhan dien, null neu khong phai goi cua Sensor Node
    scanStartMillis: Long //Moc bat dau phien quet, dung de khong tinh khoang nghi vao trung binh
): DeviceUpdate{ //Bat dau than ham updateDeviceState
    val now = advertisement.timeMillis //Thoi diem nhan
    var newPacketCount = previous?.newPacketCount ?: 0 //So goi moi hien tai
    var lostPacketCount = previous?.lostPacketCount ?: 0 //So goi mat hien tai
    var lastCounter = previous?.lastCounter //Bo dem goi thuong lan truoc
    var dht22Statistics = previous?.dht22Statistics ?: SensorStatistics() //Thong ke DHT22 hien tai
    var aht20Statistics = previous?.aht20Statistics ?: SensorStatistics() //Thong ke AHT20 hien tai
    var comparisonStatistics = previous?.comparisonStatistics ?: ComparisonStatistics() //Thong ke do lech hien tai
    var encryptedStatistics = previous?.encryptedStatistics ?: EncryptedPacketStatistics() //Thong ke goi ma hoa hien tai
    var plainSequenceInterrupted = previous?.plainSequenceInterrupted ?: false //Chuoi goi thuong co bi ngat boi goi ma hoa khong
    var sensorPoint: SensorHistoryPoint? = null //Diem so do moi neu co
    var encryptedPoint: EncryptedHistoryPoint? = null //Diem goi ma hoa moi neu co
    if ((packet is PlainSensorAdvertisement) && (packet.counter!=lastCounter)){ //Goi thuong co bo dem doi la co lan do moi
        if ((lastCounter!=null) && (!plainSequenceInterrupted)){ //Chuoi goi thuong lien tuc moi tinh mat goi, vi bo dem goi thuong van tang trong luc board phat goi ma hoa
            val difference = SensorAdvertisementParser.counterDifference(lastCounter, packet.counter) //Buoc nhay, xu ly quay vong
            if ((difference>1) && (difference<COUNTER_RESTART_THRESHOLD)){ //Nhay hon 1 buoc la co goi bi mat
                lostPacketCount += difference - 1 //Cong so goi bi bo qua
            } //Het if mat goi
        } //Het if tinh mat goi
        newPacketCount += 1 //Dem goi moi
        lastCounter = packet.counter //Nho bo dem
        val dht22 = packet.dht22 //So do DHT22 hoac null
        val aht20 = packet.aht20 //So do AHT20 hoac null
        if (dht22!=null){ //DHT22 hop le
            dht22Statistics = dht22Statistics.add(dht22) //Cap nhat MIN MAX AVG cua DHT22
        } //Het if DHT22
        if (aht20!=null){ //AHT20 hop le
            aht20Statistics = aht20Statistics.add(aht20) //Cap nhat MIN MAX AVG cua AHT20
        } //Het if AHT20
        if ((dht22!=null) && (aht20!=null)){ //Ca 2 hop le moi so sanh duoc
            comparisonStatistics = comparisonStatistics.add(dht22, aht20) //Cong do lech DHT22 tru AHT20
        } //Het if ca 2 hop le
        sensorPoint = SensorHistoryPoint( //Diem lich su, cam bien khong hop le de null
            timeMillis = now, //Thoi diem nhan
            statusFlags = packet.statusFlags, //Byte co trang thai
            dht22TemperatureCelsius = dht22?.temperatureCelsius, //Nhiet do DHT22
            dht22HumidityPercent = dht22?.humidityPercent, //Do am DHT22
            aht20TemperatureCelsius = aht20?.temperatureCelsius, //Nhiet do AHT20
            aht20HumidityPercent = aht20?.humidityPercent, //Do am AHT20
            counter = packet.counter, //Bo dem
            rssi = advertisement.rssi, //RSSI luc nhan
            afterInterruption = plainSequenceInterrupted //Do thi khong noi duong qua doan khong doc duoc so do
        ) //Het SensorHistoryPoint
        plainSequenceInterrupted = false //Chuoi goi thuong lien tuc tro lai
    } else if ((packet is EncryptedSensorAdvertisement) && (packet.counter!=encryptedStatistics.lastCounter)){ //Goi ma hoa co bo dem khac goi truoc
        encryptedStatistics = encryptedStatistics.add(packet.counter, now) //Dem goi moi hoac ghi nhan bo dem di lui
        encryptedPoint = EncryptedHistoryPoint(now, packet.counter, advertisement.rssi) //Luu ca goi di lui de xem lai trong CSV
    } //Het if loai goi
    if ((packet is EncryptedSensorAdvertisement) || (packet is UnknownSensorAdvertisement)){ //Goi khong doc duoc so do
        plainSequenceInterrupted = true //Danh dau de goi thuong tiep theo khong tinh mat goi va ngat duong do thi
    } //Het if goi khong doc duoc so do
    var intervalSumMillis = previous?.intervalSumMillis ?: 0L //Tong khoang thoi gian
    var intervalCount = previous?.intervalCount ?: 0 //So khoang thoi gian
    if ((previous!=null) && (previous.lastSeenMillis>=scanStartMillis) && (previous.lastSeenMillis>=previous.statisticsStartMillis)){ //Lan nhan truoc cung phien quet, khong tinh khoang nghi
        intervalSumMillis += now - previous.lastSeenMillis //Cong khoang thoi gian tu lan truoc
        intervalCount += 1 //Dem them 1 khoang
    } //Het if tinh khoang thoi gian
    val device = DeviceState( //Trang thai moi cua thiet bi
        address = advertisement.address, //Dia chi MAC
        name = advertisement.deviceName ?: previous?.name, //Goi scan response co the khong co ten, giu ten cu
        rssi = advertisement.rssi, //RSSI moi
        lastSeenMillis = now, //Lan cuoi thay
        latestAdvertisement = packet ?: previous?.latestAdvertisement, //Doi kieu hien thi theo goi moi nhat, goi khong co du lieu 0xFFFF thi giu goi cu
        rawBytes = advertisement.bytes.toList(), //Goi tho moi nhat
        advertisementCount = (previous?.advertisementCount ?: 0) + 1, //Dem lan nhan quang ba
        newPacketCount = newPacketCount, //So goi moi
        lostPacketCount = lostPacketCount, //So goi mat
        lastCounter = lastCounter, //Bo dem goi thuong lan truoc
        intervalSumMillis = intervalSumMillis, //Tong khoang thoi gian
        intervalCount = intervalCount, //So khoang thoi gian
        dht22Statistics = dht22Statistics, //Thong ke DHT22
        aht20Statistics = aht20Statistics, //Thong ke AHT20
        comparisonStatistics = comparisonStatistics, //Thong ke do lech
        statisticsStartMillis = previous?.statisticsStartMillis ?: now, //Moc thong ke giu nguyen
        encryptedStatistics = encryptedStatistics, //Thong ke goi ma hoa
        plainSequenceInterrupted = plainSequenceInterrupted //Trang thai chuoi goi thuong
    ) //Het khoi tao DeviceState
    return DeviceUpdate(device, sensorPoint, encryptedPoint) //Tra ve trang thai va cac diem lich su can them
} //Het ham updateDeviceState
