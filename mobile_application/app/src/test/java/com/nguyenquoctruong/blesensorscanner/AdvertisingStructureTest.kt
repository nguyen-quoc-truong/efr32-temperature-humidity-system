package com.nguyenquoctruong.blesensorscanner //Goi chua unit test

import com.nguyenquoctruong.blesensorscanner.data.AD_TYPE_COMPLETE_LOCAL_NAME //Loai AD ten day du
import com.nguyenquoctruong.blesensorscanner.data.AD_TYPE_FLAGS //Loai AD Flags
import com.nguyenquoctruong.blesensorscanner.data.AD_TYPE_MANUFACTURER_SPECIFIC_DATA //Loai AD nha san xuat
import com.nguyenquoctruong.blesensorscanner.data.ADVERTISING_PACKET_LENGTH //Do dai goi 31 byte
import com.nguyenquoctruong.blesensorscanner.data.SensorAdvertisementParser //Bo giai ma du lieu cam bien
import com.nguyenquoctruong.blesensorscanner.data.buildAdvertisingPacket //Ham tao goi cua demo mode
import com.nguyenquoctruong.blesensorscanner.data.manufacturerDataFromStructures //Ham lay du lieu nha san xuat
import com.nguyenquoctruong.blesensorscanner.data.parseAdvertisingStructures //Ham can kiem tra
import com.nguyenquoctruong.blesensorscanner.data.toHexString //Ham doi sang hex
import com.nguyenquoctruong.blesensorscanner.data.trimAdvertisingPadding //Ham cat byte 0 dem o cuoi
import org.junit.Assert.assertArrayEquals //Ham so sanh mang
import org.junit.Assert.assertEquals //Ham so sanh gia tri
import org.junit.Assert.assertTrue //Ham kiem tra dieu kien dung
import org.junit.Test //Chu thich danh dau ham test

class AdvertisingStructureTest{ //Kiem tra ham tach AD structure voi goi 31 byte
    private fun bytesOf(vararg values: Int): ByteArray{ //Tao mang byte tu cac so nguyen cho de viet
        return ByteArray(values.size){ index -> values[index].toByte() } //Doi tung so sang Byte
    } //Het ham bytesOf

    private val samplePacket = bytesOf( //Goi 31 byte giong firmware: DHT22 25.3/60.5, AHT20 25.1/61.2, bo dem 7
        0x02, 0x01, 0x06, //Flags
        0x0C, 0x09, 0x53, 0x65, 0x6E, 0x73, 0x6F, 0x72, 0x20, 0x4E, 0x6F, 0x64, 0x65, //Ten "Sensor Node"
        0x0E, 0xFF, 0xFF, 0xFF, //Manufacturer data dai 14, cong ty 0xFFFF
        0x03, //Co: ca 2 cam bien hop le
        0xFD, 0x00, 0x5D, 0x02, //DHT22: 253, 605
        0xFB, 0x00, 0x64, 0x02, //AHT20: 251, 612
        0x07, 0x00 //Bo dem 7
    ) //Het mang samplePacket

    @Test //Danh dau ham test
    fun parseSamplePacket(){ //Tach dung 3 structure cua goi mau
        assertEquals(ADVERTISING_PACKET_LENGTH, samplePacket.size) //Goi mau dung 31 byte
        val structures = parseAdvertisingStructures(samplePacket) //Tach goi
        assertEquals(3, structures.size) //Co 3 structure
        assertEquals(AD_TYPE_FLAGS, structures[0].type) //Structure 1 la Flags
        assertArrayEquals(bytesOf(0x06), structures[0].data) //Gia tri Flags la 0x06
        assertEquals(AD_TYPE_COMPLETE_LOCAL_NAME, structures[1].type) //Structure 2 la ten day du
        assertEquals("Sensor Node", String(structures[1].data, Charsets.UTF_8)) //Ten dung
        assertEquals(AD_TYPE_MANUFACTURER_SPECIFIC_DATA, structures[2].type) //Structure 3 la du lieu nha san xuat
        assertEquals(14, structures[2].length) //Do dai 14 byte
        val manufacturerData = manufacturerDataFromStructures(structures, SensorAdvertisementParser.COMPANY_IDENTIFIER) //Bo ma cong ty
        assertEquals(SensorAdvertisementParser.MANUFACTURER_DATA_LENGTH, manufacturerData!!.size) //Con 11 byte giong getManufacturerSpecificData
        val advertisement = SensorAdvertisementParser.parseManufacturerData(manufacturerData) //Giai ma tiep
        assertEquals(253, advertisement!!.dht22!!.temperatureTenths) //Nhiet do DHT22 25.3 do C
        assertEquals(612, advertisement.aht20!!.humidityTenths) //Do am AHT20 61.2 %
        assertEquals(7, advertisement.counter) //Bo dem 7
    } //Het ham parseSamplePacket

    @Test //Danh dau ham test
    fun trailingZeros(){ //scanRecord.bytes cua Android thuong dem 0 toi 62 byte
        val padded = samplePacket + ByteArray(31) //Them 31 byte 0 o cuoi
        assertEquals(3, parseAdvertisingStructures(padded).size) //Van chi 3 structure, dung khi gap length 0
        assertArrayEquals(samplePacket, trimAdvertisingPadding(padded)) //Cat phan dem xong phai ve dung goi goc, giu byte 0x00 cuoi cua bo dem
    } //Het ham trailingZeros

    @Test //Danh dau ham test
    fun truncatedPacket(){ //Goi bi cat giua structure ten
        val truncated = samplePacket.copyOfRange(0, 10) //Chi giu 10 byte dau
        val structures = parseAdvertisingStructures(truncated) //Khong duoc crash
        assertEquals(1, structures.size) //Chi con Flags la nguyen ven
        assertEquals(AD_TYPE_FLAGS, structures[0].type) //Structure con lai la Flags
    } //Het ham truncatedPacket

    @Test //Danh dau ham test
    fun truncatedManufacturerData(){ //Goi bi cat giua manufacturer data
        assertEquals(2, parseAdvertisingStructures(samplePacket.copyOfRange(0, 17)).size) //Chi con byte length cua manufacturer: giu Flags va ten
        assertEquals(2, parseAdvertisingStructures(samplePacket.copyOfRange(0, 30)).size) //Thieu 1 byte cuoi: bo ca structure manufacturer
        assertTrue(parseAdvertisingStructures(ByteArray(0)).isEmpty()) //Mang rong tra ve danh sach rong
    } //Het ham truncatedManufacturerData

    @Test //Danh dau ham test
    fun demoPacketMatchesFirmwareFormat(){ //Goi demo phai giong het goi that
        assertArrayEquals(samplePacket, buildAdvertisingPacket(0x03, 253, 605, 251, 612, 7)) //Cung gia tri thi cung tung byte
        assertEquals("02 01 06", toHexString(samplePacket.copyOfRange(0, 3))) //Hex chia nhom 2 ky tu
    } //Het ham demoPacketMatchesFirmwareFormat
} //Het lop AdvertisingStructureTest
