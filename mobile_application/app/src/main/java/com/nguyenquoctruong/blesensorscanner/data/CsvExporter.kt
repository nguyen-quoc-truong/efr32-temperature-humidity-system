package com.nguyenquoctruong.blesensorscanner.data //Goi chua mo hinh du lieu

import android.content.Context //Ngu canh de lay cacheDir va mo Intent
import android.content.Intent //Intent chia se file
import androidx.core.content.FileProvider //Tao dia chi content:// an toan cho file
import java.io.File //Doi tuong file
import java.time.Instant //Moc thoi gian
import java.time.ZoneId //Mui gio cua may
import java.time.format.DateTimeFormatter //Dinh dang thoi gian
import java.util.Locale //Locale.US de so thuc luon dung dau cham

object CsvExporter{ //Xuat lich su cam bien ra file CSV va chia se
    private const val EXPORT_DIRECTORY = "exports" //Thu muc con trong cacheDir, khop voi file_paths.xml
    const val CSV_HEADER = "time,status_flags,dht22_valid,dht22_temperature_celsius,dht22_humidity_percent,aht20_valid,aht20_temperature_celsius,aht20_humidity_percent,counter,rssi_dbm,packet_type,encrypted_counter" //Dong tieu de cot, cot moi them vao cuoi de cot cu giu nguyen vi tri
    private const val PACKET_TYPE_PLAIN = "plain" //Gia tri cot packet_type cua goi thuong
    private const val PACKET_TYPE_ENCRYPTED = "encrypted" //Gia tri cot packet_type cua goi ma hoa
    private val ROW_TIME_FORMATTER: DateTimeFormatter = DateTimeFormatter.ofPattern("yyyy-MM-dd HH:mm:ss.SSS") //Thoi gian moi dong
    private val FILE_TIME_FORMATTER: DateTimeFormatter = DateTimeFormatter.ofPattern("yyyyMMdd_HHmmss") //Thoi gian trong ten file

    private fun formatTime(timeMillis: Long, formatter: DateTimeFormatter): String{ //Doi moc thoi gian theo mui gio may
        return Instant.ofEpochMilli(timeMillis).atZone(ZoneId.systemDefault()).format(formatter) //Chuyen sang gio dia phuong roi dinh dang
    } //Het ham formatTime

    private fun formatValue(value: Double?): String{ //So 1 chu so thap phan, null thi o trong
        if (value==null){ //Cam bien khong hop le
            return "" //O trong de phan mem bang tinh hieu la thieu du lieu
        } //Het if null
        return String.format(Locale.US, "%.1f", value) //Dau cham thap phan
    } //Het ham formatValue

    private fun formatValid(value: Double?): String{ //Cot hop le: 1 co so do, 0 khong co
        return if (value!=null){ "1" } else { "0" } //Doi sang 1 hoac 0
    } //Het ham formatValid

    private fun buildPlainRow(point: SensorHistoryPoint): String{ //Dong cua goi thuong
        return listOf( //Cac cot theo dung thu tu CSV_HEADER
            formatTime(point.timeMillis, ROW_TIME_FORMATTER), //Cot time
            point.statusFlags.toString(), //Cot status_flags: 0..3
            formatValid(point.dht22TemperatureCelsius), //Cot dht22_valid
            formatValue(point.dht22TemperatureCelsius), //Cot nhiet do DHT22
            formatValue(point.dht22HumidityPercent), //Cot do am DHT22
            formatValid(point.aht20TemperatureCelsius), //Cot aht20_valid
            formatValue(point.aht20TemperatureCelsius), //Cot nhiet do AHT20
            formatValue(point.aht20HumidityPercent), //Cot do am AHT20
            point.counter.toString(), //Cot bo dem goi thuong
            point.rssi.toString(), //Cot RSSI
            PACKET_TYPE_PLAIN, //Cot packet_type
            "" //Goi thuong khong co encrypted_counter
        ).joinToString(",") //Ghep bang dau phay
    } //Het ham buildPlainRow

    private fun buildEncryptedRow(point: EncryptedHistoryPoint): String{ //Dong cua goi ma hoa: khong biet co trang thai va so do nen de trong
        return listOf( //Cac cot theo dung thu tu CSV_HEADER
            formatTime(point.timeMillis, ROW_TIME_FORMATTER), //Cot time
            "", //Cot status_flags nam trong ban ma
            "", //Cot dht22_valid nam trong ban ma
            "", //Cot nhiet do DHT22 nam trong ban ma
            "", //Cot do am DHT22 nam trong ban ma
            "", //Cot aht20_valid nam trong ban ma
            "", //Cot nhiet do AHT20 nam trong ban ma
            "", //Cot do am AHT20 nam trong ban ma
            "", //Cot bo dem 16 bit chi co trong goi thuong
            point.rssi.toString(), //Cot RSSI
            PACKET_TYPE_ENCRYPTED, //Cot packet_type
            point.counter.toString() //Cot encrypted_counter
        ).joinToString(",") //Ghep bang dau phay
    } //Het ham buildEncryptedRow

    fun buildCsv(points: List<SensorHistoryPoint>, encryptedPoints: List<EncryptedHistoryPoint> = emptyList()): String{ //Tao noi dung CSV, tron 2 loai goi theo thoi gian
        val plainRows = points.map{ point -> point.timeMillis to buildPlainRow(point) } //Thoi gian va dong cua goi thuong
        val encryptedRows = encryptedPoints.map{ point -> point.timeMillis to buildEncryptedRow(point) } //Thoi gian va dong cua goi ma hoa
        val builder = StringBuilder() //Bo ghep chuoi
        builder.append(CSV_HEADER).append('\n') //Dong tieu de
        for (row in (plainRows + encryptedRows).sortedBy{ entry -> entry.first }){ //Moi goi 1 dong, cu truoc moi sau
            builder.append(row.second).append('\n') //Ghi dong
        } //Het vong for
        return builder.toString() //Tra ve noi dung
    } //Het ham buildCsv

    fun writeCsvFile(context: Context, points: List<SensorHistoryPoint>, encryptedPoints: List<EncryptedHistoryPoint>): File{ //Ghi file cacheDir/exports/sensor_node_<thoi gian>.csv, co the nem IOException
        val directory = File(context.cacheDir, EXPORT_DIRECTORY) //Thu muc xuat
        directory.mkdirs() //Tao thu muc neu chua co
        val fileName = "sensor_node_" + formatTime(System.currentTimeMillis(), FILE_TIME_FORMATTER) + ".csv" //Ten file theo thoi diem xuat
        val file = File(directory, fileName) //Doi tuong file
        file.writeText(buildCsv(points, encryptedPoints), Charsets.UTF_8) //Ghi noi dung
        return file //Tra ve file da ghi
    } //Het ham writeCsvFile

    fun shareFile(context: Context, file: File, chooserTitle: String){ //Mo hop chon app de chia se file CSV
        val uri = FileProvider.getUriForFile(context, context.packageName + ".fileprovider", file) //Dia chi content://, authority khop manifest
        val intent = Intent(Intent.ACTION_SEND) //Intent gui 1 file
        intent.type = "text/csv" //Kieu noi dung
        intent.putExtra(Intent.EXTRA_STREAM, uri) //File dinh kem
        intent.putExtra(Intent.EXTRA_SUBJECT, file.name) //Tieu de cho app email
        intent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION) //Cho app nhan quyen doc file tam thoi
        context.startActivity(Intent.createChooser(intent, chooserTitle)) //Hien hop chon app
    } //Het ham shareFile
} //Het object CsvExporter
