package com.nguyenquoctruong.blesensorscanner.ui.theme //Goi chua theme cua app

import androidx.compose.foundation.isSystemInDarkTheme //Doc che do sang toi cua he thong
import androidx.compose.foundation.shape.RoundedCornerShape //Hinh bo goc
import androidx.compose.material3.MaterialTheme //Theme Material 3
import androidx.compose.material3.Shapes //Bo hinh dang cua theme
import androidx.compose.material3.darkColorScheme //Tao bang mau toi
import androidx.compose.material3.lightColorScheme //Tao bang mau sang
import androidx.compose.runtime.Composable //Danh dau ham giao dien
import androidx.compose.ui.graphics.Color //Kieu mau
import androidx.compose.ui.unit.dp //Don vi kich thuoc

private val LightColors = lightColorScheme( //Bang mau sang tu dinh nghia, khong lay theo hinh nen
    primary = BrandBlue, //Mau chinh
    onPrimary = Color.White, //Chu tren mau chinh
    primaryContainer = Color(0xFFDBE7FE), //Nen nhat cua mau chinh
    onPrimaryContainer = Color(0xFF0B2A6B), //Chu tren nen nhat mau chinh
    secondary = BrandTeal, //Mau phu
    onSecondary = Color.White, //Chu tren mau phu
    secondaryContainer = Color(0xFFCCF5EF), //Nen nhat mau phu
    onSecondaryContainer = Color(0xFF053B35), //Chu tren nen nhat mau phu
    tertiary = Color(0xFF0284C7), //Mau thu ba xanh nuoc bien
    onTertiary = Color.White, //Chu tren mau thu ba
    background = LightBackground, //Nen man hinh
    onBackground = LightOnSurface, //Chu tren nen man hinh
    surface = LightSurface, //Nen card
    onSurface = LightOnSurface, //Chu tren card
    surfaceVariant = LightSurfaceVariant, //Nen phu
    onSurfaceVariant = LightOnSurfaceVariant, //Chu phu
    outline = LightOutline, //Duong vien
    outlineVariant = LightOutlineVariant, //Duong vien mo
    surfaceContainerLowest = Color.White, //Lop nen thap nhat
    surfaceContainerLow = Color(0xFFF8FAFD), //Lop nen thap, dung cho bottom sheet
    surfaceContainer = Color(0xFFF1F4F9), //Lop nen vua
    surfaceContainerHigh = Color(0xFFEBEFF6), //Lop nen cao
    surfaceContainerHighest = Color(0xFFE4E9F2), //Lop nen cao nhat
    error = Color(0xFFDC2626), //Mau loi
    onError = Color.White, //Chu tren mau loi
    errorContainer = Color(0xFFFEE2E2), //Nen nhat mau loi
    onErrorContainer = Color(0xFF7F1D1D) //Chu tren nen loi
) //Het LightColors

private val DarkColors = darkColorScheme( //Bang mau toi tu dinh nghia
    primary = BrandBlueBright, //Mau chinh sang hon de noi tren nen toi
    onPrimary = Color(0xFF0B1E45), //Chu tren mau chinh
    primaryContainer = Color(0xFF1E3A8A), //Nen dam cua mau chinh
    onPrimaryContainer = Color(0xFFDBEAFE), //Chu tren nen mau chinh
    secondary = BrandTealBright, //Mau phu sang
    onSecondary = Color(0xFF042F2B), //Chu tren mau phu
    secondaryContainer = Color(0xFF134E4A), //Nen dam mau phu
    onSecondaryContainer = Color(0xFFCCFBF1), //Chu tren nen mau phu
    tertiary = Color(0xFF38BDF8), //Mau thu ba
    onTertiary = Color(0xFF082F49), //Chu tren mau thu ba
    background = DarkBackground, //Nen man hinh
    onBackground = DarkOnSurface, //Chu tren nen man hinh
    surface = DarkSurface, //Nen card
    onSurface = DarkOnSurface, //Chu tren card
    surfaceVariant = DarkSurfaceVariant, //Nen phu
    onSurfaceVariant = DarkOnSurfaceVariant, //Chu phu
    outline = DarkOutline, //Duong vien
    outlineVariant = DarkOutlineVariant, //Duong vien mo
    surfaceContainerLowest = Color(0xFF0B1220), //Lop nen thap nhat
    surfaceContainerLow = Color(0xFF172133), //Lop nen thap, dung cho bottom sheet
    surfaceContainer = DarkSurface, //Lop nen vua
    surfaceContainerHigh = Color(0xFF253247), //Lop nen cao
    surfaceContainerHighest = Color(0xFF2E3B52), //Lop nen cao nhat
    error = Color(0xFFF87171), //Mau loi
    onError = Color(0xFF450A0A), //Chu tren mau loi
    errorContainer = Color(0xFF4C1D1D), //Nen dam mau loi
    onErrorContainer = Color(0xFFFECACA) //Chu tren nen loi
) //Het DarkColors

private val AppShapes = Shapes( //Bo goc lon theo phong cach dashboard
    extraSmall = RoundedCornerShape(8.dp), //Tooltip, nhan nho
    small = RoundedCornerShape(12.dp), //Nut, chip
    medium = RoundedCornerShape(16.dp), //O thong ke
    large = RoundedCornerShape(24.dp), //Card
    extraLarge = RoundedCornerShape(28.dp) //Bottom sheet, hop thoai
) //Het AppShapes

@Composable //Ham giao dien
fun BleSensorScannerTheme( //Theme cua app, tat dynamic color de mau luon nhat quan khi chup hinh bao cao
    darkTheme: Boolean = isSystemInDarkTheme(), //Theo che do sang toi cua he thong
    content: @Composable () -> Unit //Noi dung ben trong theme
){ //Bat dau than ham BleSensorScannerTheme
    MaterialTheme( //Ap dung theme Material 3
        colorScheme = if (darkTheme){ DarkColors } else { LightColors }, //Chon bang mau
        typography = Typography, //Kieu chu trong Type.kt
        shapes = AppShapes, //Bo goc lon
        content = content //Noi dung
    ) //Het MaterialTheme
} //Het ham BleSensorScannerTheme
