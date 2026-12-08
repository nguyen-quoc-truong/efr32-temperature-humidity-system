package com.nguyenquoctruong.blesensorscanner //Goi chua unit test

import com.nguyenquoctruong.blesensorscanner.data.DemoAdvertisementGenerator //Bo sinh goi demo
import com.nguyenquoctruong.blesensorscanner.data.EncryptedSensorAdvertisement //Goi ma hoa
import com.nguyenquoctruong.blesensorscanner.data.PlainSensorAdvertisement //Goi thuong
import com.nguyenquoctruong.blesensorscanner.data.SensorAdvertisement //Kieu chung cua goi Sensor Node
import com.nguyenquoctruong.blesensorscanner.data.SensorAdvertisementParser //Bo nhan dien goi
import com.nguyenquoctruong.blesensorscanner.data.UnknownSensorAdvertisement //Goi la
import com.nguyenquoctruong.blesensorscanner.data.buildAdvertisingPacket //Tao goi thuong
import com.nguyenquoctruong.blesensorscanner.data.buildEncryptedAdvertisingPacket //Tao goi ma hoa
import com.nguyenquoctruong.blesensorscanner.data.manufacturerDataFromStructures //Lay du lieu nha san xuat
import com.nguyenquoctruong.blesensorscanner.data.parseAdvertisingStructures //Tach AD structure
import org.junit.Assert.assertArrayEquals //Ham so sanh mang
import org.junit.Assert.assertEquals //Ham so sanh gia tri
import org.junit.Assert.assertNull //Ham kiem tra bang null
import org.junit.Assert.assertTrue //Ham kiem tra dieu kien dung
import org.junit.Test //Chu thich danh dau ham test

class EncryptedAdvertisementTest{ //Kiem tra nhan dien goi ma hoa 31 byte cua Cau 3
    private fun bytesOf(vararg values: Int): ByteArray{ //Tao mang byte tu cac so nguyen cho de viet
        return ByteArray(values.size){ index -> values[index].toByte() } //Doi tung so sang Byte
    } //Het ham bytesOf

    private val samplePacket = bytesOf( //Goi ma hoa mau trong de bai, bo dem 16
        0x02, 0x01, 0x06, //Flags
        0x08, 0x09, 0x53, 0x65, 0x6E, 0x73, 0x6F, 0x72, 0x53, //Ten "SensorS"
        0x12, 0xFF, 0xFF, 0xFF, //Manufacturer data dai 18, cong ty 0xFFFF
        0x81, //Header: goi ma hoa, phien ban 1
        0x10, 0x00, 0x00, 0x00, //Bo dem 16
        0x3A, 0x91, 0x5C, 0x07, 0xE2, 0x4B, //6 byte ban ma
        0x19, 0xC8, 0x6D, 0x2F //4 byte tag
    ) //Het mang samplePacket

    private fun manufacturerDataOf(packet: ByteArray): ByteArray?{ //Phan sau ma cong ty, giong getManufacturerSpecificData
        return manufacturerDataFromStructures(parseAdvertisingStructures(packet), SensorAdvertisementParser.COMPANY_IDENTIFIER) //Tach goi roi bo ma cong ty
    } //Het ham manufacturerDataOf

    private fun parse(packet: ByteArray): SensorAdvertisement?{ //Di tu goi tho toi goi da nhan dien nhu app
        return SensorAdvertisementParser.parsePacket(manufacturerDataOf(packet)) //Cung duong xu ly voi demo mode
    } //Het ham parse

    @Test //Danh dau ham test
    fun sampleEncryptedPacket(){ //Goi mau phai ra bo dem 16 va dung cac byte ban ma, tag
        assertEquals(31, samplePacket.size) //Dung bang gioi han legacy advertising
        val structures = parseAdvertisingStructures(samplePacket) //Tach goi
        assertEquals("SensorS", String(structures[1].data, Charsets.UTF_8)) //Ten goi ma hoa
        val packet = parse(samplePacket) as EncryptedSensorAdvertisement //Phai la goi ma hoa
        assertEquals(1, packet.formatVersion) //Phien ban 1
        assertEquals(16L, packet.counter) //Bo dem 16
        assertArrayEquals(bytesOf(0x3A, 0x91, 0x5C, 0x07, 0xE2, 0x4B), packet.ciphertext) //6 byte ban ma
        assertArrayEquals(bytesOf(0x19, 0xC8, 0x6D, 0x2F), packet.tag) //4 byte tag
        assertNull(SensorAdvertisementParser.parseManufacturerData(manufacturerDataOf(samplePacket))) //Khong duoc doc ban ma nhu nhiet do va do am
    } //Het ham sampleEncryptedPacket

    @Test //Danh dau ham test
    fun wrongLengthIsUnknown(){ //Header 0x81 nhung khong dung 15 byte
        val data = manufacturerDataOf(samplePacket)!! //15 byte hop le
        assertEquals(UnknownSensorAdvertisement(0x81, 14), SensorAdvertisementParser.parsePacket(data.copyOf(14))) //Thieu 1 byte
        assertEquals(UnknownSensorAdvertisement(0x81, 16), SensorAdvertisementParser.parsePacket(data.copyOf(16))) //Thua 1 byte
        assertEquals(UnknownSensorAdvertisement(0x81, 1), SensorAdvertisementParser.parsePacket(data.copyOf(1))) //Chi co header, khong duoc doc vuot mang
        assertEquals(UnknownSensorAdvertisement(0x81, 11), SensorAdvertisementParser.parsePacket(data.copyOf(11))) //Dai bang goi thuong van khong duoc doc nhu goi thuong
    } //Het ham wrongLengthIsUnknown

    @Test //Danh dau ham test
    fun otherVersionIsUnknown(){ //Phien ban la
        val packet = samplePacket.copyOf() //Ban sao de sua
        packet[16] = 0x82.toByte() //Phien ban 2
        assertEquals(UnknownSensorAdvertisement(0x82, 15), parse(packet)) //Khong doan noi dung
        packet[16] = 0x80.toByte() //Phien ban 0
        assertEquals(UnknownSensorAdvertisement(0x80, 15), parse(packet)) //Khong doan noi dung
    } //Het ham otherVersionIsUnknown

    @Test //Danh dau ham test
    fun plainPacketStillParses(){ //Goi thuong cu van doc dung qua bo nhan dien moi
        val packet = parse(buildAdvertisingPacket(0x03, 253, 605, 251, 612, 7)) as PlainSensorAdvertisement //Phai la goi thuong
        assertEquals(253, packet.dht22!!.temperatureTenths) //Nhiet do DHT22
        assertEquals(612, packet.aht20!!.humidityTenths) //Do am AHT20
        assertEquals(7, packet.counter) //Bo dem
        assertNull(SensorAdvertisementParser.parsePacket(null)) //Khong co du lieu nha san xuat
        assertNull(SensorAdvertisementParser.parsePacket(ByteArray(0))) //Mang rong khong duoc crash
    } //Het ham plainPacketStillParses

    @Test //Danh dau ham test
    fun maximumCounterIsUnsigned(){ //Bo dem 0xFFFFFFFF phai la so duong
        val packet = samplePacket.copyOf() //Ban sao de sua
        for (index in 17..20){ //4 byte bo dem
            packet[index] = 0xFF.toByte() //Gia tri lon nhat
        } //Het vong for
        assertEquals(4_294_967_295L, (parse(packet) as EncryptedSensorAdvertisement).counter) //Khong duoc thanh -1
    } //Het ham maximumCounterIsUnsigned

    @Test //Danh dau ham test
    fun demoPacketMatchesFirmwareFormat(){ //Goi demo phai dung dinh dang va bo dem tang moi goi
        assertArrayEquals(samplePacket, buildEncryptedAdvertisingPacket(16L, bytesOf(0x3A, 0x91, 0x5C, 0x07, 0xE2, 0x4B), bytesOf(0x19, 0xC8, 0x6D, 0x2F))) //Cung gia tri thi cung tung byte
        val generator = DemoAdvertisementGenerator() //Bo sinh goi demo
        val first = parse(generator.nextEncryptedPacket().bytes) as EncryptedSensorAdvertisement //Goi thu nhat
        val second = parse(generator.nextEncryptedPacket().bytes) as EncryptedSensorAdvertisement //Goi thu hai
        assertEquals(first.counter + 1, second.counter) //Bo dem tang 1
        assertTrue(!first.ciphertext.contentEquals(second.ciphertext)) //Ban ma doi moi goi
    } //Het ham demoPacketMatchesFirmwareFormat
} //Het lop EncryptedAdvertisementTest
