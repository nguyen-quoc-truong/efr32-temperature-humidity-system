package com.nguyenquoctruong.blesensorscanner.ui.theme //Goi chua theme cua app

import androidx.compose.material3.Typography //Bo kieu chu Material 3
import androidx.compose.ui.text.TextStyle //Kieu chu
import androidx.compose.ui.text.font.FontWeight //Do dam chu
import androidx.compose.ui.unit.sp //Don vi co chu

const val TABULAR_FIGURES = "tnum" //Tinh nang font: chu so rong bang nhau de so khong nhay khi cap nhat

val Typography = Typography( //Bo kieu chu cua app, chi doi cac kieu can dung
    headlineMedium = TextStyle(fontWeight = FontWeight.Bold, fontSize = 28.sp, lineHeight = 36.sp), //Tieu de LargeTopAppBar khi mo rong
    titleLarge = TextStyle(fontWeight = FontWeight.SemiBold, fontSize = 22.sp, lineHeight = 28.sp), //Tieu de thanh tieu de khi thu gon
    titleMedium = TextStyle(fontWeight = FontWeight.SemiBold, fontSize = 16.sp, lineHeight = 24.sp, letterSpacing = 0.15.sp), //Tieu de card
    titleSmall = TextStyle(fontWeight = FontWeight.SemiBold, fontSize = 14.sp, lineHeight = 20.sp, letterSpacing = 0.1.sp), //Tieu de nho
    bodyLarge = TextStyle(fontWeight = FontWeight.Normal, fontSize = 16.sp, lineHeight = 24.sp, letterSpacing = 0.5.sp), //Noi dung lon
    bodyMedium = TextStyle(fontWeight = FontWeight.Normal, fontSize = 14.sp, lineHeight = 20.sp, letterSpacing = 0.25.sp), //Noi dung vua
    bodySmall = TextStyle(fontWeight = FontWeight.Normal, fontSize = 12.sp, lineHeight = 16.sp, letterSpacing = 0.4.sp), //Noi dung nho
    labelLarge = TextStyle(fontWeight = FontWeight.Medium, fontSize = 14.sp, lineHeight = 20.sp, letterSpacing = 0.1.sp), //Chu tren nut
    labelMedium = TextStyle(fontWeight = FontWeight.Medium, fontSize = 13.sp, lineHeight = 18.sp, letterSpacing = 0.4.sp), //Nhan nho
    labelSmall = TextStyle(fontWeight = FontWeight.Medium, fontSize = 12.sp, lineHeight = 16.sp, letterSpacing = 0.4.sp) //Nhan nho nhat, toi thieu 12 sp
) //Het Typography

val MeasurementLargeStyle = TextStyle( //So do lon o giua dong ho gauge
    fontWeight = FontWeight.Bold, //Chu dam
    fontSize = 44.sp, //Co chu lon
    lineHeight = 48.sp, //Chieu cao dong
    letterSpacing = (-0.5).sp, //Khit chu so lai mot chut
    fontFeatureSettings = TABULAR_FIGURES //Chu so deu nhau
) //Het MeasurementLargeStyle

val MeasurementMediumStyle = TextStyle( //So do tren card danh sach
    fontWeight = FontWeight.Bold, //Chu dam
    fontSize = 40.sp, //Co chu lon
    lineHeight = 44.sp, //Chieu cao dong
    letterSpacing = (-0.5).sp, //Khit chu so lai mot chut
    fontFeatureSettings = TABULAR_FIGURES //Chu so deu nhau
) //Het MeasurementMediumStyle
