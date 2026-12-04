package com.nguyenquoctruong.blesensorscanner.ui.components //Goi chua cac thanh phan giao dien dung chung

import androidx.compose.animation.core.FastOutSlowInEasing //Duong cong toc do nhanh roi cham dan
import androidx.compose.animation.core.animateFloatAsState //Gia tri dong toi gia tri moi
import androidx.compose.animation.core.tween //Hieu ung theo thoi gian
import androidx.compose.foundation.Canvas //Ve tu do
import androidx.compose.foundation.layout.Arrangement //Sap xep khoang cach
import androidx.compose.foundation.layout.Box //Xep chong cung vung ve va chu
import androidx.compose.foundation.layout.Column //Xep doc
import androidx.compose.foundation.layout.Row //Xep ngang
import androidx.compose.foundation.layout.aspectRatio //Giu hinh vuong
import androidx.compose.foundation.layout.fillMaxSize //Chiem toan bo
import androidx.compose.foundation.layout.fillMaxWidth //Chiem het chieu ngang
import androidx.compose.foundation.layout.padding //Khoang dem
import androidx.compose.foundation.layout.size //Kich thuoc co dinh
import androidx.compose.foundation.layout.width //Chieu rong co dinh
import androidx.compose.material.icons.Icons //Bo icon Material
import androidx.compose.material.icons.filled.Thermostat //Icon nhiet ke
import androidx.compose.material.icons.filled.WaterDrop //Icon giot nuoc
import androidx.compose.material3.Icon //Hien icon
import androidx.compose.material3.MaterialTheme //Mau va kieu chu cua theme
import androidx.compose.material3.Surface //Nen cho ban xem truoc
import androidx.compose.material3.Text //Hien thi chu
import androidx.compose.runtime.Composable //Danh dau ham giao dien
import androidx.compose.runtime.getValue //Cho phep dung "by" de doc State
import androidx.compose.ui.Alignment //Can chinh
import androidx.compose.ui.Modifier //Bo chinh sua giao dien
import androidx.compose.ui.geometry.Offset //Toa do ve
import androidx.compose.ui.geometry.Size //Kich thuoc ve
import androidx.compose.ui.graphics.Brush //Gradient cho cung
import androidx.compose.ui.graphics.Color //Kieu mau
import androidx.compose.ui.graphics.StrokeCap //Bo tron dau cung
import androidx.compose.ui.graphics.drawscope.Stroke //Net ve cung
import androidx.compose.ui.graphics.drawscope.rotate //Xoay vung ve
import androidx.compose.ui.graphics.vector.ImageVector //Kieu icon
import androidx.compose.ui.semantics.clearAndSetSemantics //Gop toan bo gauge thanh 1 mo ta
import androidx.compose.ui.semantics.contentDescription //Mo ta cho trinh doc man hinh
import androidx.compose.ui.unit.sp //Don vi co chu
import androidx.compose.ui.unit.dp //Don vi kich thuoc
import com.nguyenquoctruong.blesensorscanner.ui.theme.BleSensorScannerTheme //Theme cho ban xem truoc
import com.nguyenquoctruong.blesensorscanner.ui.theme.MeasurementLargeStyle //Kieu chu so do lon
import com.nguyenquoctruong.blesensorscanner.ui.theme.humidityColor //Mau theo do am
import com.nguyenquoctruong.blesensorscanner.ui.theme.temperatureColor //Mau theo nhiet do
import kotlin.math.cos //Tinh vi tri nut tron tren cung
import kotlin.math.sin //Tinh vi tri nut tron tren cung

private const val GAUGE_START_ANGLE = 150f //Goc bat dau cung, do theo chieu kim dong ho tu huong 3 gio
private const val GAUGE_SWEEP_ANGLE = 240f //Do dai cung 240 do
private const val GAUGE_ANIMATION_MILLIS = 600 //Thoi gian cung chay toi gia tri moi
const val TEMPERATURE_GAUGE_MINIMUM = -10.0 //Thang nhiet do thap nhat
const val TEMPERATURE_GAUGE_MAXIMUM = 50.0 //Thang nhiet do cao nhat
const val HUMIDITY_GAUGE_MINIMUM = 0.0 //Thang do am thap nhat
const val HUMIDITY_GAUGE_MAXIMUM = 100.0 //Thang do am cao nhat

fun temperatureGradient(): List<Color>{ //Day mau gradient cho gauge nhiet do, lay mau tu temperatureColor
    return listOf(-10.0, 12.0, 22.0, 29.0, 34.0, 50.0).map{ celsius -> temperatureColor(celsius) } //Xanh lam, xanh la, cam, do theo thang
} //Het ham temperatureGradient

fun humidityGradient(): List<Color>{ //Day mau gradient cho gauge do am
    return listOf(0.0, 50.0, 100.0).map{ percent -> humidityColor(percent) } //Tu nhat toi dam
} //Het ham humidityGradient

@Composable //Ham giao dien
fun ArcGauge( //Dong ho vong cung 240 do tu ve bang Canvas
    value: Double?, //Gia tri hien tai, null la chua co du lieu
    minimum: Double, //Dau thang
    maximum: Double, //Cuoi thang
    valueText: String, //So da dinh dang
    unit: String, //Don vi
    label: String, //Ten dai luong
    icon: ImageVector, //Icon dai luong
    gradientColors: List<Color>, //Day mau gradient cua phan cung da dat
    accentColor: Color, //Mau nhan cua icon va nut tron
    footer: String?, //Dong nho duoi so, vi du Min Max
    modifier: Modifier = Modifier //Bo chinh sua tu ben ngoai
){ //Bat dau than ham ArcGauge
    val fraction = if (value==null){ 0f } else { ((value - minimum)/(maximum - minimum)).coerceIn(0.0, 1.0).toFloat() } //Ti le 0..1 tren thang
    val animatedFraction by animateFloatAsState(targetValue = fraction, animationSpec = tween(durationMillis = GAUGE_ANIMATION_MILLIS, easing = FastOutSlowInEasing), label = "gaugeFraction") //Cung chay muot toi gia tri moi
    val trackColor = MaterialTheme.colorScheme.surfaceVariant //Mau ranh cung chua dat
    val knobColor = MaterialTheme.colorScheme.surface //Mau vien nut tron
    val description = "$label $valueText $unit" //Mo ta gop cho trinh doc man hinh
    val colorStops = buildGradientStops(gradientColors) //Diem dung gradient trai tren 240 do
    Box(modifier = modifier.aspectRatio(1f).clearAndSetSemantics{ contentDescription = description }, contentAlignment = Alignment.Center){ //Vung vuong chua cung va chu
        Canvas(modifier = Modifier.fillMaxSize()){ //Vung ve cung
            val strokeWidth = size.minDimension*0.085f //Do day cung theo kich thuoc
            val diameter = size.minDimension - strokeWidth*1.4f //Duong kinh, chua cho nut tron
            val topLeft = Offset((size.width - diameter)/2, (size.height - diameter)/2) //Goc tren trai hinh vuong chua cung
            val arcSize = Size(diameter, diameter) //Kich thuoc hinh vuong chua cung
            drawArc(color = trackColor, startAngle = GAUGE_START_ANGLE, sweepAngle = GAUGE_SWEEP_ANGLE, useCenter = false, topLeft = topLeft, size = arcSize, style = Stroke(width = strokeWidth, cap = StrokeCap.Round)) //Ranh cung nen
            if ((value!=null) && (animatedFraction>0.001f)){ //Co du lieu de ve phan da dat
                rotate(degrees = GAUGE_START_ANGLE){ //Xoay de goc 0 cua gradient trung diem dau cung
                    drawArc(brush = Brush.sweepGradient(colorStops = colorStops, center = center), startAngle = 0f, sweepAngle = GAUGE_SWEEP_ANGLE*animatedFraction, useCenter = false, topLeft = topLeft, size = arcSize, style = Stroke(width = strokeWidth, cap = StrokeCap.Round)) //Phan cung da dat to gradient
                } //Het rotate
                val angle = Math.toRadians((GAUGE_START_ANGLE + GAUGE_SWEEP_ANGLE*animatedFraction).toDouble()) //Goc cua dau cung theo radian
                val knobCenter = Offset(center.x + diameter/2*cos(angle).toFloat(), center.y + diameter/2*sin(angle).toFloat()) //Vi tri nut tron
                drawCircle(color = knobColor, radius = strokeWidth*0.7f, center = knobCenter) //Vien nut tron
                drawCircle(color = accentColor, radius = strokeWidth*0.42f, center = knobCenter) //Long nut tron
            } //Het if co du lieu
        } //Het Canvas
        Column(modifier = Modifier.fillMaxWidth(0.68f), horizontalAlignment = Alignment.CenterHorizontally, verticalArrangement = Arrangement.spacedBy(2.dp)){ //Chu o giua cung
            Icon(imageVector = icon, contentDescription = label, tint = accentColor, modifier = Modifier.size(20.dp)) //Icon dai luong
            Row(verticalAlignment = Alignment.Bottom){ //So va don vi
                AnimatedNumber(value = value ?: 0.0, text = valueText, style = MeasurementLargeStyle, color = MaterialTheme.colorScheme.onSurface, modifier = Modifier.weight(1f, fill = false)) //So lon, tu co neu chat
                Text(text = unit, style = MaterialTheme.typography.titleMedium, color = MaterialTheme.colorScheme.onSurfaceVariant, modifier = Modifier.padding(start = 2.dp, bottom = 8.dp)) //Don vi nho sat ben
            } //Het Row so
            if (footer!=null){ //Co dong Min Max
                AutoSizeText(text = footer, style = MaterialTheme.typography.labelSmall, color = MaterialTheme.colorScheme.onSurfaceVariant, minimumFontSize = 9.sp) //Dong nho duoi so, tu co de giu 1 dong khong chen vao nhan
            } //Het if footer
        } //Het Column chu giua
        Text(text = label, style = MaterialTheme.typography.labelLarge, color = MaterialTheme.colorScheme.onSurfaceVariant, modifier = Modifier.align(Alignment.BottomCenter)) //Ten dai luong o khe ho duoi cung
    } //Het Box
} //Het ham ArcGauge

private fun buildGradientStops(colors: List<Color>): Array<Pair<Float, Color>>{ //Rai day mau tren 240/360 vong, them mau dau o cuoi de dau cung bo tron khong bi lem mau cuoi
    val arcFraction = GAUGE_SWEEP_ANGLE/360f //Phan vong tron ma cung chiem
    val stops = colors.mapIndexed{ index, color -> //Moi mau 1 diem dung
        val position = if (colors.size==1){ 0f } else { arcFraction*index/(colors.size - 1) } //Vi tri deu nhau tren cung
        position to color //Cap vi tri va mau
    }.toMutableList() //Doi sang danh sach sua duoc
    stops.add(1f to colors.first()) //Vung sau cung quay ve mau dau
    return stops.toTypedArray() //Tra ve mang
} //Het ham buildGradientStops

@LightDarkPreviews //Xem truoc sang va toi
@Composable //Ham giao dien
private fun ArcGaugePreview(){ //Ban xem truoc 2 gauge nhiet do va do am
    BleSensorScannerTheme{ //Theme cua app
        Surface(color = MaterialTheme.colorScheme.background){ //Nen man hinh
            Row(modifier = Modifier.padding(16.dp)){ //2 gauge canh nhau
                ArcGauge(value = 26.3, minimum = TEMPERATURE_GAUGE_MINIMUM, maximum = TEMPERATURE_GAUGE_MAXIMUM, valueText = "26.3", unit = "°C", label = "Temperature", icon = Icons.Filled.Thermostat, gradientColors = temperatureGradient(), accentColor = temperatureColor(26.3), footer = "Min 24.8 · Max 27.9", modifier = Modifier.width(170.dp)) //Gauge nhiet do
                ArcGauge(value = 60.5, minimum = HUMIDITY_GAUGE_MINIMUM, maximum = HUMIDITY_GAUGE_MAXIMUM, valueText = "60.5", unit = "%", label = "Humidity", icon = Icons.Filled.WaterDrop, gradientColors = humidityGradient(), accentColor = humidityColor(60.5), footer = "Min 57.0 · Max 65.2", modifier = Modifier.width(170.dp)) //Gauge do am
            } //Het Row
        } //Het Surface
    } //Het theme
} //Het ham ArcGaugePreview
