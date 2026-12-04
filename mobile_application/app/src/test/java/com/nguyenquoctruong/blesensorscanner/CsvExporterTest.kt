package com.nguyenquoctruong.blesensorscanner //Goi chua unit test

import com.nguyenquoctruong.blesensorscanner.data.CsvExporter //Lop can kiem tra
import com.nguyenquoctruong.blesensorscanner.data.SensorHistoryPoint //Diem lich su
import org.junit.Assert.assertEquals //Ham so sanh gia tri
import org.junit.Assert.assertTrue //Ham kiem tra dieu kien dung
import org.junit.Test //Chu thich danh dau ham test

class CsvExporterTest{ //Kiem tra noi dung CSV co cot cho ca 2 cam bien va co trang thai
    @Test //Danh dau ham test
    fun columnsForBothSensors(){ //Dong du lieu co du 10 cot, cam bien loi de o trong
        val points = listOf( //2 diem mau
            SensorHistoryPoint(0L, 0x03, 25.3, 60.5, 25.1, 61.2, 7, -60), //Ca 2 hop le
            SensorHistoryPoint(2_000L, 0x01, 25.4, 60.4, null, null, 8, -62) //AHT20 loi
        ) //Het listOf
        val lines = CsvExporter.buildCsv(points).trim().lines() //Tach tung dong
        assertEquals(CsvExporter.CSV_HEADER, lines[0]) //Dong dau la tieu de
        assertEquals(10, lines[1].split(",").size) //Du 10 cot
        assertTrue(lines[1].endsWith(",3,1,25.3,60.5,1,25.1,61.2,7,-60")) //Gia tri ca 2 cam bien va co 3
        assertTrue(lines[2].endsWith(",1,1,25.4,60.4,0,,,8,-62")) //AHT20 loi: valid 0 va 2 o trong
    } //Het ham columnsForBothSensors
} //Het lop CsvExporterTest
