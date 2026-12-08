package com.nguyenquoctruong.blesensorscanner //Goi chua unit test

import com.nguyenquoctruong.blesensorscanner.data.CsvExporter //Lop can kiem tra
import com.nguyenquoctruong.blesensorscanner.data.EncryptedHistoryPoint //Diem lich su goi ma hoa
import com.nguyenquoctruong.blesensorscanner.data.SensorHistoryPoint //Diem lich su
import org.junit.Assert.assertEquals //Ham so sanh gia tri
import org.junit.Assert.assertTrue //Ham kiem tra dieu kien dung
import org.junit.Test //Chu thich danh dau ham test

class CsvExporterTest{ //Kiem tra noi dung CSV co cot cho ca 2 cam bien, co trang thai va loai goi
    private val columnCount = CsvExporter.CSV_HEADER.split(",").size //So cot theo tieu de

    @Test //Danh dau ham test
    fun columnsForBothSensors(){ //Dong goi thuong co du cot, cam bien loi de o trong
        val points = listOf( //2 diem mau
            SensorHistoryPoint(0L, 0x03, 25.3, 60.5, 25.1, 61.2, 7, -60), //Ca 2 hop le
            SensorHistoryPoint(2_000L, 0x01, 25.4, 60.4, null, null, 8, -62) //AHT20 loi
        ) //Het listOf
        val lines = CsvExporter.buildCsv(points).trim().lines() //Tach tung dong
        assertEquals(CsvExporter.CSV_HEADER, lines[0]) //Dong dau la tieu de
        assertEquals(12, columnCount) //10 cot cu va 2 cot moi
        assertEquals(columnCount, lines[1].split(",").size) //Du cot
        assertTrue(lines[1].endsWith(",3,1,25.3,60.5,1,25.1,61.2,7,-60,plain,")) //Gia tri ca 2 cam bien, co 3, loai goi plain
        assertTrue(lines[2].endsWith(",1,1,25.4,60.4,0,,,8,-62,plain,")) //AHT20 loi: valid 0 va 2 o trong
    } //Het ham columnsForBothSensors

    @Test //Danh dau ham test
    fun encryptedRowsAreMixedByTime(){ //Goi ma hoa nam dung thu tu thoi gian, cot so do de trong
        val points = listOf(SensorHistoryPoint(0L, 0x03, 25.3, 60.5, 25.1, 61.2, 7, -60), SensorHistoryPoint(9_000L, 0x03, 25.4, 60.4, 25.2, 61.0, 20, -61)) //Truoc va sau doan SECURE
        val encryptedPoints = listOf(EncryptedHistoryPoint(4_000L, 4_294_967_295L, -65)) //1 goi ma hoa o giua
        val lines = CsvExporter.buildCsv(points, encryptedPoints).trim().lines() //Tach tung dong
        assertEquals(4, lines.size) //Tieu de va 3 goi
        assertEquals(columnCount, lines[2].split(",").size) //Dong ma hoa cung so cot
        assertTrue(lines[2].endsWith(",,,,,,,,,-65,encrypted,4294967295")) //8 cot trong, RSSI, loai goi va bo dem khong am
        assertTrue(lines[3].endsWith(",20,-61,plain,")) //Goi thuong sau do van dung
    } //Het ham encryptedRowsAreMixedByTime
} //Het lop CsvExporterTest
