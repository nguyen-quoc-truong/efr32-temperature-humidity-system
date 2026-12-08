package com.nguyenquoctruong.blesensorscanner.ui.theme //Goi chua theme cua app

import androidx.compose.ui.graphics.Color //Kieu mau cua Compose
import androidx.compose.ui.graphics.lerp //Noi suy giua 2 mau

val BrandBlue = Color(0xFF2563EB) //Mau chinh xanh duong cong nghe (light)
val BrandBlueBright = Color(0xFF60A5FA) //Mau chinh sang hon cho nen toi
val BrandTeal = Color(0xFF14B8A6) //Mau phu xanh ngoc (light)
val BrandTealBright = Color(0xFF2DD4BF) //Mau phu sang hon cho nen toi

val LightBackground = Color(0xFFF5F7FB) //Nen xam rat nhat
val LightSurface = Color(0xFFFFFFFF) //Nen card trang
val LightSurfaceVariant = Color(0xFFE8EDF5) //Nen phu nhat
val LightOnSurface = Color(0xFF0F172A) //Chu chinh tren nen sang
val LightOnSurfaceVariant = Color(0xFF475569) //Chu phu, do tuong phan 7.5:1 tren nen trang
val LightOutline = Color(0xFF94A3B8) //Duong vien
val LightOutlineVariant = Color(0xFFE2E8F0) //Duong luoi, vien mo

val DarkBackground = Color(0xFF0F172A) //Nen toi
val DarkSurface = Color(0xFF1E293B) //Nen card toi
val DarkSurfaceVariant = Color(0xFF273449) //Nen phu toi
val DarkOnSurface = Color(0xFFF1F5F9) //Chu chinh tren nen toi
val DarkOnSurfaceVariant = Color(0xFF94A3B8) //Chu phu, do tuong phan tren 5:1 voi card toi
val DarkOutline = Color(0xFF64748B) //Duong vien toi
val DarkOutlineVariant = Color(0xFF334155) //Duong luoi toi

val TemperatureCold = Color(0xFF3B82F6) //Nhiet do duoi 20 do C: xanh lam
val TemperatureComfort = Color(0xFF22C55E) //Nhiet do 20..28 do C: xanh la
val TemperatureWarm = Color(0xFFF97316) //Nhiet do 28..32 do C: cam
val TemperatureHot = Color(0xFFEF4444) //Nhiet do tren 32 do C: do
val HumidityDry = Color(0xFF7DD3FC) //Do am thap: xanh nuoc bien nhat
val HumidityWet = Color(0xFF0369A1) //Do am cao: xanh nuoc bien dam
val SignalGood = Color(0xFF22C55E) //Tin hieu tot: xanh la
val SignalFair = Color(0xFFCA8A04) //Tin hieu trung binh: vang dam de du tuong phan tren nen trang
val SignalWeak = Color(0xFFEF4444) //Tin hieu yeu: do

val EncryptedAccent = Color(0xFF6366F1) //Goi ma hoa: tim cham, hai hoa voi xanh duong cua theme va khac mau nhiet do, do am
val ChartTemperature = Color(0xFFF97316) //Duong nhiet do tren do thi: cam, ro tren ca nen sang va toi
val ChartHumidity = Color(0xFF0EA5E9) //Duong do am tren do thi: xanh nuoc bien

val StructureColors = listOf( //Mau to tung AD structure trong bang du lieu tho
    Color(0xFF3B82F6), //Xanh lam
    Color(0xFF14B8A6), //Xanh ngoc
    Color(0xFFF59E0B), //Ho phach
    Color(0xFFA855F7), //Tim
    Color(0xFFEC4899) //Hong
) //Het danh sach StructureColors

fun temperatureColor(celsius: Double): Color{ //Mau theo nhiet do: lanh xanh lam, de chiu xanh la, am cam, nong do
    return when { //Xet tung nguong
        celsius<20.0 -> TemperatureCold //Duoi 20 do C
        celsius<=28.0 -> TemperatureComfort //20..28 do C
        celsius<=32.0 -> TemperatureWarm //28..32 do C
        else -> TemperatureHot //Tren 32 do C
    } //Het when nguong nhiet do
} //Het ham temperatureColor

fun humidityColor(percent: Double): Color{ //Mau theo do am: kho thi nhat, am thi dam
    val fraction = (percent/100.0).coerceIn(0.0, 1.0).toFloat() //Doi phan tram sang 0..1, chan ngoai pham vi
    return lerp(HumidityDry, HumidityWet, fraction) //Noi suy giua mau nhat va mau dam
} //Het ham humidityColor

fun rssiColor(rssi: Int): Color{ //Mau theo cuong do tin hieu
    return when { //Xet tung nguong
        rssi>-60 -> SignalGood //Manh hon -60 dBm
        rssi>=-75 -> SignalFair //-60..-75 dBm
        else -> SignalWeak //Yeu hon -75 dBm
    } //Het when nguong RSSI
} //Het ham rssiColor

fun packetLossColor(percent: Double): Color{ //Mau theo ti le mat goi
    return when { //Xet tung nguong
        percent<1.0 -> SignalGood //Duoi 1 %: tot
        percent<=5.0 -> SignalFair //1..5 %: chap nhan duoc
        else -> SignalWeak //Tren 5 %: kem
    } //Het when nguong mat goi
} //Het ham packetLossColor
