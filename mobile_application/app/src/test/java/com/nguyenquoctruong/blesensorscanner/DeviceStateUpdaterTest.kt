package com.nguyenquoctruong.blesensorscanner //Goi chua unit test

import com.nguyenquoctruong.blesensorscanner.data.DeviceState //Trang thai thiet bi
import com.nguyenquoctruong.blesensorscanner.data.DeviceUpdate //Ket qua cap nhat
import com.nguyenquoctruong.blesensorscanner.data.EncryptedPacketStatistics //Thong ke goi ma hoa
import com.nguyenquoctruong.blesensorscanner.data.EncryptedSensorAdvertisement //Goi ma hoa
import com.nguyenquoctruong.blesensorscanner.data.PlainSensorAdvertisement //Goi thuong
import com.nguyenquoctruong.blesensorscanner.data.ReceivedAdvertisement //Mot lan nhan quang ba
import com.nguyenquoctruong.blesensorscanner.data.SensorAdvertisementParser //Bo nhan dien goi
import com.nguyenquoctruong.blesensorscanner.data.buildAdvertisingPacket //Tao goi thuong
import com.nguyenquoctruong.blesensorscanner.data.buildEncryptedAdvertisingPacket //Tao goi ma hoa
import com.nguyenquoctruong.blesensorscanner.data.manufacturerDataFromStructures //Lay du lieu nha san xuat
import com.nguyenquoctruong.blesensorscanner.data.parseAdvertisingStructures //Tach AD structure
import com.nguyenquoctruong.blesensorscanner.data.updateDeviceState //Ham can kiem tra
import com.nguyenquoctruong.blesensorscanner.ui.sensorChartPoints //Doi lich su thanh diem do thi
import org.junit.Assert.assertEquals //Ham so sanh gia tri
import org.junit.Assert.assertNotNull //Ham kiem tra khac null
import org.junit.Assert.assertNull //Ham kiem tra bang null
import org.junit.Assert.assertTrue //Ham kiem tra dieu kien dung
import org.junit.Test //Chu thich danh dau ham test

class DeviceStateUpdaterTest{ //Kiem tra trang thai thiet bi khi board doi che do va khi bo dem di lui
    private fun receive(previous: DeviceState?, bytes: ByteArray, name: String, timeMillis: Long): DeviceUpdate{ //Nhan 1 goi nhu ViewModel lam
        val manufacturerData = manufacturerDataFromStructures(parseAdvertisingStructures(bytes), SensorAdvertisementParser.COMPANY_IDENTIFIER) //Phan sau ma cong ty
        val advertisement = ReceivedAdvertisement("C4:4F:33:12:AB:9E", name, -60, timeMillis, bytes, manufacturerData) //Luon cung 1 dia chi MAC
        return updateDeviceState(previous, advertisement, SensorAdvertisementParser.parsePacket(manufacturerData), 0L) //Tinh trang thai moi
    } //Het ham receive

    private fun receivePlain(previous: DeviceState?, counter: Int, timeMillis: Long): DeviceUpdate{ //Nhan 1 goi thuong
        return receive(previous, buildAdvertisingPacket(0x03, 253, 605, 251, 612, counter), "Sensor Node", timeMillis) //DHT22 25.3, AHT20 25.1
    } //Het ham receivePlain

    private fun receiveEncrypted(previous: DeviceState?, counter: Long, timeMillis: Long): DeviceUpdate{ //Nhan 1 goi ma hoa
        return receive(previous, buildEncryptedAdvertisingPacket(counter, ByteArray(6), ByteArray(4)), "SensorS", timeMillis) //Noi dung ban ma khong quan trong
    } //Het ham receiveEncrypted

    @Test //Danh dau ham test
    fun plainToSecureAndBack(){ //Cung MAC doi PLAIN, SECURE, PLAIN: kieu hien thi doi dung, thong ke so do cu van giu, khong tinh mat goi oan
        val plain = receivePlain(receivePlain(null, 10, 1_000L).device, 11, 3_000L) //2 goi thuong
        assertNotNull(plain.sensorPoint) //Co diem lich su so do
        val secure = receiveEncrypted(plain.device, 1_001L, 5_000L) //Board chuyen sang SECURE
        assertTrue(secure.device.latestAdvertisement is EncryptedSensorAdvertisement) //Hien kieu ma hoa
        assertEquals("SensorS", secure.device.name) //Ten doi theo goi
        assertNull(secure.device.plainAdvertisement) //Khong con so do hien tai
        assertNull(secure.sensorPoint) //Khong them diem so do gia
        assertEquals(1_001L, secure.encryptedPoint!!.counter) //Co diem lich su goi ma hoa
        assertEquals(2, secure.device.dht22Statistics.count) //Thong ke so do cu van giu
        val back = receivePlain(secure.device, 40, 65_000L) //Board quay ve PLAIN, bo dem goi thuong da tang trong luc SECURE
        assertTrue(back.device.latestAdvertisement is PlainSensorAdvertisement) //Hien lai kieu thuong
        assertTrue(!plain.sensorPoint!!.afterInterruption) //Chuoi goi thuong lien tuc thi do thi noi binh thuong
        assertEquals(listOf(25.3, null, 25.3), sensorChartPoints(listOf(plain.sensorPoint!!, back.sensorPoint!!)){ point -> point.dht22TemperatureCelsius }.map{ point -> point.value }) //Do thi bi ngat o doan SECURE, khong ve so do khong co that
        assertEquals(3, back.device.newPacketCount) //Dem tiep goi moi
        assertEquals(0, back.device.lostPacketCount) //Doan SECURE khong phai la mat goi
        assertEquals(3, back.device.dht22Statistics.count) //Thong ke noi tiep
        assertEquals(1, receivePlain(back.device, 42, 67_000L).device.lostPacketCount) //Sau do mat goi that van tinh dung
    } //Het ham plainToSecureAndBack

    @Test //Danh dau ham test
    fun duplicateEncryptedPacketIsIgnored(){ //Goi trung cung bo dem chi dem 1 lan
        val first = receiveEncrypted(null, 5L, 1_000L) //Goi dau
        val duplicate = receiveEncrypted(first.device, 5L, 2_000L) //Quang ba lap lai
        assertNull(duplicate.encryptedPoint) //Khong them diem lich su
        assertEquals(1, duplicate.device.encryptedStatistics.newPacketsPerMinute(2_000L)) //Chi 1 goi moi
        assertEquals(2, duplicate.device.advertisementCount) //So lan nhan quang ba van tinh
    } //Het ham duplicateEncryptedPacketIsIgnored

    @Test //Danh dau ham test
    fun replayedCounterRaisesWarning(){ //Bo dem nho hon bo dem lon nhat da thay
        var statistics = EncryptedPacketStatistics().add(20L, 1_000L).add(21L, 3_000L) //2 goi that
        assertEquals(0, statistics.backwardsCount) //Chua co canh bao
        statistics = statistics.add(15L, 5_000L).add(15L, 6_000L) //Goi cu bi phat lai, quang ba 2 lan
        assertEquals(1, statistics.backwardsCount) //Goi trung chi tinh 1 lan
        assertEquals(15L, statistics.lastBackwardsCounter) //Nho bo dem bi lui
        assertEquals(21L, statistics.highestCounter) //Bo dem lon nhat khong bi keo xuong
        statistics = statistics.add(21L, 7_000L).add(22L, 9_000L) //Goi that quay lai
        assertEquals(1, statistics.backwardsCount) //Khong bao them
        assertEquals(3, statistics.newPacketsPerMinute(9_000L)) //20, 21, 22, khong dem 21 hai lan
    } //Het ham replayedCounterRaisesWarning

    @Test //Danh dau ham test
    fun newPacketRateUsesOneMinuteWindow(){ //So goi moi chi tinh trong 60 s gan nhat
        var statistics = EncryptedPacketStatistics() //Bat dau rong
        for (index in 0L until 100L){ //100 goi, moi goi cach 2 s
            statistics = statistics.add(index, index*2_000L) //Bo dem tang dan
        } //Het vong for
        assertEquals(30, statistics.newPacketsPerMinute(198_000L)) //60 s chia 2 s
        assertEquals(30, statistics.newPacketTimes.size) //Danh sach khong dai mai
        assertEquals(0, statistics.newPacketsPerMinute(300_000L)) //Mat tin hieu thi ve 0
    } //Het ham newPacketRateUsesOneMinuteWindow
} //Het lop DeviceStateUpdaterTest
