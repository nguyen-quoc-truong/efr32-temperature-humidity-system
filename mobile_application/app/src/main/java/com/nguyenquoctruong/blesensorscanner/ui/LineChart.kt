package com.nguyenquoctruong.blesensorscanner.ui //Goi chua giao dien Compose

import androidx.compose.animation.core.Animatable //Gia tri dong dieu khien bang coroutine
import androidx.compose.animation.core.FastOutSlowInEasing //Duong cong toc do nhanh roi cham dan
import androidx.compose.animation.core.animateFloatAsState //Gia tri dong toi gia tri moi
import androidx.compose.animation.core.tween //Hieu ung theo thoi gian
import androidx.compose.foundation.Canvas //Ve tu do bang Canvas, khong dung thu vien do thi ngoai
import androidx.compose.foundation.gestures.detectHorizontalDragGestures //Bat thao tac keo ngang
import androidx.compose.foundation.gestures.detectTapGestures //Bat thao tac cham
import androidx.compose.foundation.layout.Arrangement //Sap xep khoang cach
import androidx.compose.foundation.layout.Box //Xep chong de hien chu Waiting for data
import androidx.compose.foundation.layout.Column //Xep doc
import androidx.compose.foundation.layout.Row //Xep ngang
import androidx.compose.foundation.layout.fillMaxSize //Chiem toan bo
import androidx.compose.foundation.layout.fillMaxWidth //Chiem het chieu ngang
import androidx.compose.foundation.layout.height //Chieu cao co dinh
import androidx.compose.foundation.layout.padding //Khoang dem
import androidx.compose.foundation.layout.size //Kich thuoc co dinh
import androidx.compose.material3.MaterialTheme //Mau va kieu chu cua theme
import androidx.compose.material3.Surface //Nen cho ban xem truoc
import androidx.compose.material3.Text //Hien thi chu
import androidx.compose.runtime.Composable //Danh dau ham giao dien
import androidx.compose.runtime.LaunchedEffect //Chay coroutine gan voi giao dien
import androidx.compose.runtime.getValue //Cho phep dung "by" de doc State
import androidx.compose.runtime.mutableStateOf //Tao State
import androidx.compose.runtime.remember //Giu gia tri qua cac lan ve lai
import androidx.compose.runtime.setValue //Cho phep dung "by" de ghi State
import androidx.compose.ui.Alignment //Can chinh
import androidx.compose.ui.Modifier //Bo chinh sua giao dien
import androidx.compose.ui.geometry.CornerRadius //Bo goc tooltip
import androidx.compose.ui.geometry.Offset //Toa do ve
import androidx.compose.ui.geometry.Size //Kich thuoc ve
import androidx.compose.ui.graphics.Brush //Gradient to vung duoi duong
import androidx.compose.ui.graphics.Color //Kieu mau
import androidx.compose.ui.graphics.PathEffect //Net dut cho luoi
import androidx.compose.ui.graphics.StrokeCap //Bo tron dau net
import androidx.compose.ui.graphics.StrokeJoin //Bo tron goc net
import androidx.compose.ui.graphics.drawscope.DrawScope //Pham vi ve cua Canvas
import androidx.compose.ui.graphics.drawscope.Stroke //Kieu net ve
import androidx.compose.ui.graphics.drawscope.clipRect //Cat phan ve trong vung do thi
import androidx.compose.ui.input.pointer.pointerInput //Nhan thao tac cham
import androidx.compose.ui.res.stringResource //Doc chuoi tu strings.xml
import androidx.compose.ui.text.AnnotatedString //Chu nhieu mau cho tooltip
import androidx.compose.ui.text.SpanStyle //Kieu cho tung doan chu
import androidx.compose.ui.text.TextMeasurer //Do kich thuoc chu de ve tren Canvas
import androidx.compose.ui.text.TextStyle //Kieu chu nhan truc
import androidx.compose.ui.text.buildAnnotatedString //Tao chu nhieu mau
import androidx.compose.ui.text.drawText //Ve chu tren Canvas
import androidx.compose.ui.text.font.FontWeight //Do dam chu
import androidx.compose.ui.text.rememberTextMeasurer //Tao TextMeasurer giu qua cac lan ve
import androidx.compose.ui.text.withStyle //Ap kieu cho doan chu
import androidx.compose.ui.unit.Dp //Kieu kich thuoc dp
import androidx.compose.ui.unit.dp //Don vi kich thuoc
import com.nguyenquoctruong.blesensorscanner.R //Tai nguyen cua app
import com.nguyenquoctruong.blesensorscanner.data.SensorHistoryPoint //Diem lich su cam bien
import com.nguyenquoctruong.blesensorscanner.ui.theme.ChartHumidity //Mau duong do am
import com.nguyenquoctruong.blesensorscanner.ui.theme.ChartTemperature //Mau duong nhiet do
import com.nguyenquoctruong.blesensorscanner.ui.components.LightDarkPreviews //Chu thich xem truoc sang toi
import com.nguyenquoctruong.blesensorscanner.ui.components.sampleSensorHistory //Du lieu mau
import com.nguyenquoctruong.blesensorscanner.ui.components.smoothPath //Duong cong Bezier dung chung voi sparkline
import com.nguyenquoctruong.blesensorscanner.ui.theme.BleSensorScannerTheme //Theme cho ban xem truoc
import com.nguyenquoctruong.blesensorscanner.ui.theme.TABULAR_FIGURES //Chu so deu nhau
import kotlinx.coroutines.delay //Cho truoc khi an tooltip
import java.time.Instant //Moc thoi gian, co san tu API 26
import java.time.ZoneId //Mui gio cua may
import java.time.format.DateTimeFormatter //Dinh dang gio phut giay
import kotlin.math.abs //Gia tri tuyet doi de tim diem gan nhat

data class ChartPoint(val timeMillis: Long, val value: Double?) //Mot diem tren do thi: thoi gian va gia tri, null la thieu du lieu (duong bi ngat tai do)

enum class ChartAxis{ //Truc Y ma duong do thi dung
    LEFT, //Truc ben trai
    RIGHT //Truc ben phai
} //Het enum ChartAxis

data class ChartSeries( //Mot duong tren do thi
    val label: String, //Chu thich
    val color: Color, //Mau duong
    val points: List<ChartPoint>, //Cac diem theo thu tu thoi gian
    val axis: ChartAxis = ChartAxis.LEFT, //Truc Y su dung
    val dashed: Boolean = false, //Ve net dut (dung cho AHT20), net dut khong to vung duoi duong cho do roi
    val valueFormatter: (Double) -> String = { value -> "%.1f".format(value) } //Dinh dang gia tri trong tooltip
){ //Bat dau than lop ChartSeries
    val validPoints: List<ChartPoint> //Cac diem co gia tri
        get() = points.filter{ point -> point.value!=null } //Bo diem thieu du lieu
} //Het lop ChartSeries

private data class AxisRange(val minimum: Double, val maximum: Double) //Khoang gia tri cua 1 truc Y

private data class ChartColors( //Mau lay tu theme de ve tren Canvas
    val grid: Color, //Luoi ngang
    val guide: Color, //Duong doc khi cham
    val tooltipBackground: Color, //Nen tooltip
    val knob: Color //Vien cham tron
) //Het lop ChartColors

private const val GRID_LEVELS = 4 //4 khoang chia, tuc 5 muc nhan truc Y
private const val AXIS_MARGIN_RATIO = 0.12 //Le tren duoi 12 % khoang du lieu
private const val AXIS_ANIMATION_MILLIS = 400 //Thoi gian truc Y co gian
private const val REVEAL_ANIMATION_MILLIS = 450 //Thoi gian doan moi nhat chay toi diem moi
private const val TOOLTIP_HIDE_MILLIS = 3_000L //Tooltip tu an sau 3 s khong cham
private val TIME_FORMATTER: DateTimeFormatter = DateTimeFormatter.ofPattern("HH:mm:ss") //Nhan truc X dang gio:phut:giay

private fun axisRange(values: List<Double>): AxisRange?{ //Tinh khoang truc Y tu du lieu, co le tren duoi
    if (values.isEmpty()){ //Khong co du lieu
        return null //Khong ve truc nay
    } //Het if rong
    var minimum = values.min() //Gia tri nho nhat
    var maximum = values.max() //Gia tri lon nhat
    if (maximum - minimum<0.001){ //Moi diem bang nhau, tranh chia cho 0
        minimum -= 1.0 //Mo rong xuong 1 don vi
        maximum += 1.0 //Mo rong len 1 don vi
    } //Het if bang nhau
    val margin = (maximum - minimum)*AXIS_MARGIN_RATIO //Le tren duoi
    return AxisRange(minimum - margin, maximum + margin) //Khoang truc co le
} //Het ham axisRange

private fun formatTime(timeMillis: Long): String{ //Doi moc thoi gian thanh HH:mm:ss theo mui gio may
    return Instant.ofEpochMilli(timeMillis).atZone(ZoneId.systemDefault()).toLocalTime().format(TIME_FORMATTER) //Chuyen sang gio dia phuong roi dinh dang
} //Het ham formatTime

@Composable //Ham giao dien
fun LineChart( //Do thi duong cong dung chung cho nhiet do, do am va RSSI
    series: List<ChartSeries>, //Cac duong can ve
    modifier: Modifier = Modifier, //Bo chinh sua tu ben ngoai
    chartHeight: Dp = 240.dp, //Chieu cao vung ve
    leftDecimals: Int = 1, //So chu so thap phan nhan truc trai
    rightDecimals: Int = 1 //So chu so thap phan nhan truc phai
){ //Bat dau than ham LineChart
    val textMeasurer = rememberTextMeasurer() //Do chu de can le nhan truc
    val labelStyle = MaterialTheme.typography.labelSmall.copy(color = MaterialTheme.colorScheme.onSurfaceVariant, fontFeatureSettings = TABULAR_FIGURES) //Kieu chu nhan, mau theo theme sang toi
    val tooltipStyle = MaterialTheme.typography.labelMedium.copy(color = MaterialTheme.colorScheme.inverseOnSurface, fontFeatureSettings = TABULAR_FIGURES) //Kieu chu tooltip
    val colors = ChartColors( //Mau tu theme
        grid = MaterialTheme.colorScheme.outlineVariant, //Luoi mo
        guide = MaterialTheme.colorScheme.outline, //Duong doc
        tooltipBackground = MaterialTheme.colorScheme.inverseSurface, //Nen tooltip tuong phan
        knob = MaterialTheme.colorScheme.surface //Vien cham tron
    ) //Het ChartColors
    val hasEnoughData = series.any{ line -> line.validPoints.size>=2 } //Can it nhat 2 diem co gia tri moi ve duoc duong

    val leftTarget = axisRange(series.filter{ line -> line.axis==ChartAxis.LEFT }.flatMap{ line -> line.points.mapNotNull{ point -> point.value } }) //Khoang truc trai can toi, bo diem thieu
    val rightTarget = axisRange(series.filter{ line -> line.axis==ChartAxis.RIGHT }.flatMap{ line -> line.points.mapNotNull{ point -> point.value } }) //Khoang truc phai can toi, bo diem thieu
    val leftMinimum by animateFloatAsState(targetValue = (leftTarget?.minimum ?: 0.0).toFloat(), animationSpec = tween(AXIS_ANIMATION_MILLIS), label = "leftMinimum") //Day truc trai co gian muot
    val leftMaximum by animateFloatAsState(targetValue = (leftTarget?.maximum ?: 1.0).toFloat(), animationSpec = tween(AXIS_ANIMATION_MILLIS), label = "leftMaximum") //Dinh truc trai co gian muot
    val rightMinimum by animateFloatAsState(targetValue = (rightTarget?.minimum ?: 0.0).toFloat(), animationSpec = tween(AXIS_ANIMATION_MILLIS), label = "rightMinimum") //Day truc phai co gian muot
    val rightMaximum by animateFloatAsState(targetValue = (rightTarget?.maximum ?: 1.0).toFloat(), animationSpec = tween(AXIS_ANIMATION_MILLIS), label = "rightMaximum") //Dinh truc phai co gian muot

    val newestTime = series.maxOfOrNull{ line -> line.points.lastOrNull()?.timeMillis ?: 0L } ?: 0L //Thoi diem diem moi nhat
    val reveal = remember{ Animatable(1f) } //Tien do doan cuoi chay toi diem moi
    LaunchedEffect(newestTime){ //Moi khi co diem moi
        reveal.snapTo(0f) //Bat dau tu diem truoc
        reveal.animateTo(1f, animationSpec = tween(durationMillis = REVEAL_ANIMATION_MILLIS, easing = FastOutSlowInEasing)) //Duong keo dai muot toi diem moi
    } //Het LaunchedEffect diem moi

    var selectedX by remember{ mutableStateOf<Float?>(null) } //Vi tri ngon tay tren truc X, null la khong chon
    LaunchedEffect(selectedX){ //Moi khi vi tri chon doi
        if (selectedX!=null){ //Dang chon
            delay(TOOLTIP_HIDE_MILLIS) //Cho 3 s khong cham
            selectedX = null //An tooltip
        } //Het if dang chon
    } //Het LaunchedEffect tooltip

    Column(modifier = modifier.fillMaxWidth(), verticalArrangement = Arrangement.spacedBy(10.dp)){ //Vung ve va chu thich xep doc
        Box(modifier = Modifier.fillMaxWidth().height(chartHeight), contentAlignment = Alignment.Center){ //Vung ve
            if (hasEnoughData){ //Du du lieu
                Canvas( //Vung ve tu do
                    modifier = Modifier //Chuoi chinh sua
                        .fillMaxSize() //Chiem het vung ve
                        .pointerInput(Unit){ detectTapGestures{ offset -> selectedX = offset.x } } //Cham de xem gia tri
                        .pointerInput(Unit){ //Keo ngang de do theo, keo doc van cuon trang
                            detectHorizontalDragGestures( //Bat keo ngang
                                onDragStart = { offset -> selectedX = offset.x }, //Bat dau keo
                                onHorizontalDrag = { change, _ -> //Dang keo
                                    selectedX = change.position.x //Cap nhat vi tri
                                    change.consume() //Khong cho thao tac lan ra ngoai
                                } //Het onHorizontalDrag
                            ) //Het detectHorizontalDragGestures
                        } //Het pointerInput keo
                ){ //Bat dau ve
                    val leftRange = if (leftTarget!=null){ AxisRange(leftMinimum.toDouble(), leftMaximum.toDouble()) } else { null } //Khoang truc trai dang dong
                    val rightRange = if (rightTarget!=null){ AxisRange(rightMinimum.toDouble(), rightMaximum.toDouble()) } else { null } //Khoang truc phai dang dong
                    drawChart(series, leftRange, rightRange, reveal.value, selectedX, textMeasurer, labelStyle, tooltipStyle, colors, leftDecimals, rightDecimals) //Ve toan bo do thi
                } //Het Canvas
            } else { //0 hoac 1 diem
                Text(text = stringResource(R.string.chart_waiting), style = MaterialTheme.typography.bodyMedium, color = MaterialTheme.colorScheme.onSurfaceVariant) //Bao dang cho du lieu
            } //Het if du du lieu
        } //Het Box vung ve
        for (line in series){ //Chu thich tung duong
            Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)){ //Mau net va ten
                LegendLine(color = line.color, dashed = line.dashed) //Doan net mau: lien hoac dut giong tren do thi
                Text(text = line.label, style = MaterialTheme.typography.bodySmall, color = MaterialTheme.colorScheme.onSurfaceVariant) //Ten duong
            } //Het Row chu thich
        } //Het vong for chu thich
    } //Het Column
} //Het ham LineChart

private fun DrawScope.drawChart( //Ve do thi trong Canvas
    series: List<ChartSeries>, //Cac duong can ve
    leftRange: AxisRange?, //Khoang truc trai
    rightRange: AxisRange?, //Khoang truc phai
    reveal: Float, //Tien do doan moi nhat 0..1
    selectedX: Float?, //Vi tri ngon tay
    textMeasurer: TextMeasurer, //Do chu
    labelStyle: TextStyle, //Kieu chu nhan
    tooltipStyle: TextStyle, //Kieu chu tooltip
    colors: ChartColors, //Mau theo theme
    leftDecimals: Int, //So le nhan trai
    rightDecimals: Int //So le nhan phai
){ //Bat dau than ham drawChart
    val allPoints = series.flatMap{ line -> line.validPoints } //Moi diem co gia tri de tinh truc thoi gian
    val timeMinimum = allPoints.minOf{ point -> point.timeMillis } //Thoi diem dau
    val timeMaximum = maxOf(allPoints.maxOf{ point -> point.timeMillis }, timeMinimum + 1) //Thoi diem cuoi, cong 1 tranh chia cho 0

    val leftLabels = (0..GRID_LEVELS).map{ level -> levelLabel(leftRange, level, leftDecimals) } //Nhan truc trai tu duoi len
    val rightLabels = (0..GRID_LEVELS).map{ level -> levelLabel(rightRange, level, rightDecimals) } //Nhan truc phai tu duoi len
    val labelGap = 6.dp.toPx() //Khoang cach giua nhan va vung ve
    val textHeight = textMeasurer.measure("0", labelStyle).size.height.toFloat() //Chieu cao 1 dong chu
    val leftMargin = leftLabels.maxOf{ label -> textMeasurer.measure(label, labelStyle).size.width }.toFloat() + labelGap //Le trai du rong cho nhan dai nhat
    val rightMargin = if (rightRange!=null){ rightLabels.maxOf{ label -> textMeasurer.measure(label, labelStyle).size.width }.toFloat() + labelGap } else { labelGap*2 } //Le phai cho nhan truc phai hoac nhan thoi gian
    val plotLeft = leftMargin //Bien trai vung ve
    val plotRight = size.width - rightMargin //Bien phai vung ve
    val plotTop = textHeight/2 //Bien tren, chua cho nua nhan tren cung
    val plotBottom = size.height - textHeight - labelGap //Bien duoi, chua cho nhan thoi gian
    val plotWidth = plotRight - plotLeft //Chieu rong vung ve
    val plotHeight = plotBottom - plotTop //Chieu cao vung ve
    val dash = PathEffect.dashPathEffect(floatArrayOf(4.dp.toPx(), 4.dp.toPx())) //Net dut cho luoi
    val lineDash = PathEffect.dashPathEffect(floatArrayOf(8.dp.toPx(), 5.dp.toPx())) //Net dut dai hon cho duong AHT20

    fun xOf(timeMillis: Long): Float{ //Doi thoi gian sang toa do x
        return plotLeft + (timeMillis - timeMinimum).toFloat()/(timeMaximum - timeMinimum)*plotWidth //Ti le tren truc thoi gian
    } //Het ham xOf

    fun yOf(value: Double, range: AxisRange): Float{ //Doi gia tri sang toa do y
        return plotBottom - ((value - range.minimum)/(range.maximum - range.minimum)).toFloat()*plotHeight //Truc Y man hinh huong xuong nen lay plotBottom tru di
    } //Het ham yOf

    for (level in 0..GRID_LEVELS){ //Ve luoi ngang va nhan truc Y
        val y = plotBottom - plotHeight*level/GRID_LEVELS //Toa do y cua muc
        drawLine(color = colors.grid, start = Offset(plotLeft, y), end = Offset(plotRight, y), strokeWidth = 1.dp.toPx(), pathEffect = if (level==0){ null } else { dash }) //Duong day lien, cac duong khac net dut
        val leftLayout = textMeasurer.measure(leftLabels[level], labelStyle) //Do nhan trai
        drawText(leftLayout, topLeft = Offset(plotLeft - labelGap - leftLayout.size.width, y - leftLayout.size.height/2f)) //Nhan trai can phai sat vung ve
        if (rightRange!=null){ //Co truc phai
            val rightLayout = textMeasurer.measure(rightLabels[level], labelStyle) //Do nhan phai
            drawText(rightLayout, topLeft = Offset(plotRight + labelGap, y - rightLayout.size.height/2f)) //Nhan phai sat vung ve
        } //Het if truc phai
    } //Het vong for luoi

    for (step in 0..2){ //3 nhan thoi gian: dau, giua, cuoi
        val fraction = step/2f //Vi tri 0, 0.5, 1
        val timeMillis = timeMinimum + ((timeMaximum - timeMinimum)*fraction).toLong() //Thoi diem tai vi tri do
        val layout = textMeasurer.measure(formatTime(timeMillis), labelStyle) //Do nhan
        val x = (plotLeft + plotWidth*fraction - layout.size.width/2f).coerceIn(0f, size.width - layout.size.width) //Can giua nhung khong tran ra ngoai
        drawText(layout, topLeft = Offset(x, plotBottom + labelGap)) //Ve nhan duoi truc X
    } //Het vong for nhan thoi gian

    clipRect(left = plotLeft, top = 0f, right = plotRight, bottom = plotBottom){ //Chi ve duong trong vung do thi
        for (line in series){ //Ve tung duong
            val range = if (line.axis==ChartAxis.LEFT){ leftRange } else { rightRange } //Truc Y cua duong nay
            if (range==null){ //Duong khong co truc
                continue //Bo qua duong nay
            } //Het if khong co truc
            val runs = splitIntoRuns(line.points) //Cac doan lien tuc, ngat tai diem cam bien khong hop le
            runs.forEachIndexed{ runIndex, run -> //Ve tung doan
                val offsets = run.map{ point -> Offset(xOf(point.timeMillis), yOf(point.value ?: 0.0, range)) }.toMutableList() //Doi diem sang toa do, run chi chua diem co gia tri
                val isNewestRun = (runIndex==runs.size - 1) && (run.last()===line.points.last()) //Doan cuoi va dang chua diem moi nhat
                if ((isNewestRun) && (offsets.size>=2)){ //Chi doan moi nhat moi chay hieu ung
                    val lastIndex = offsets.size - 1 //Chi so diem moi nhat
                    offsets[lastIndex] = Offset(offsets[lastIndex - 1].x + (offsets[lastIndex].x - offsets[lastIndex - 1].x)*reveal, offsets[lastIndex - 1].y + (offsets[lastIndex].y - offsets[lastIndex - 1].y)*reveal) //Diem moi chay dan tu diem truoc toi vi tri that
                } //Het if doan moi nhat
                if (offsets.size==1){ //Doan chi co 1 diem
                    drawCircle(color = line.color, radius = 3.dp.toPx(), center = offsets[0]) //Ve cham de khong mat diem le
                    return@forEachIndexed //Sang doan tiep theo
                } //Het if 1 diem
                val linePath = smoothPath(offsets) //Duong cong
                if (!line.dashed){ //Net lien moi to vung duoi de do thi 4 duong khong bi roi
                    val areaPath = smoothPath(offsets) //Ban sao de dong thanh vung
                    areaPath.lineTo(offsets.last().x, plotBottom) //Xuong day
                    areaPath.lineTo(offsets.first().x, plotBottom) //Sang trai
                    areaPath.close() //Dong vung
                    drawPath(path = areaPath, brush = Brush.verticalGradient(colors = listOf(line.color.copy(alpha = 0.30f), Color.Transparent), startY = plotTop, endY = plotBottom)) //To gradient doc mo dan xuong day
                } //Het if net lien
                drawPath(path = linePath, color = line.color, style = Stroke(width = 2.75.dp.toPx(), cap = StrokeCap.Round, join = StrokeJoin.Round, pathEffect = if (line.dashed){ lineDash } else { null })) //Ve duong day 2.75 dp, bo tron, AHT20 net dut
                if (isNewestRun){ //Doan chua diem moi nhat
                    drawCircle(color = line.color, radius = 3.5.dp.toPx()*reveal, center = offsets.last()) //Cham diem moi lon dan
                } //Het if doan moi nhat
            } //Het forEachIndexed doan
        } //Het vong for duong
    } //Het clipRect

    if (selectedX==null){ //Khong cham
        return //Khong ve tooltip
    } //Het if khong cham
    val touchX = selectedX.coerceIn(plotLeft, plotRight) //Gioi han trong vung ve
    val touchTime = timeMinimum + ((touchX - plotLeft)/plotWidth*(timeMaximum - timeMinimum)).toLong() //Thoi diem tai vi tri ngon tay
    val selections = series.mapNotNull{ line -> //Diem gan nhat cua tung duong
        val range = if (line.axis==ChartAxis.LEFT){ leftRange } else { rightRange } //Truc Y cua duong
        val nearest = line.validPoints.minByOrNull{ point -> abs(point.timeMillis - touchTime) } //Diem co gia tri gan thoi diem cham nhat
        val nearestValue = nearest?.value //Gia tri cua diem gan nhat
        if ((range==null) || (nearest==null) || (nearestValue==null)){ //Khong co diem
            null //Bo qua
        } else { //Co diem
            Triple(line, nearest, Offset(xOf(nearest.timeMillis), yOf(nearestValue, range))) //Duong, diem, toa do
        } //Het if co diem
    } //Het mapNotNull
    if (selections.isEmpty()){ //Khong tim thay diem nao
        return //Khong ve tooltip
    } //Het if rong
    val guideX = selections.first().third.x //Duong doc qua diem gan nhat cua duong dau
    drawLine(color = colors.guide, start = Offset(guideX, plotTop), end = Offset(guideX, plotBottom), strokeWidth = 1.dp.toPx(), pathEffect = dash) //Duong doc net dut
    for (selection in selections){ //Cham tron tai tung diem chon
        drawCircle(color = colors.knob, radius = 6.dp.toPx(), center = selection.third) //Vien cham
        drawCircle(color = selection.first.color, radius = 4.dp.toPx(), center = selection.third) //Long cham theo mau duong
    } //Het vong for cham
    val tooltipText = buildTooltipText(selections.first().second.timeMillis, selections.map{ selection -> selection.first.color to selection.first.valueFormatter(selection.second.value ?: 0.0) }) //Noi dung tooltip, diem da chon luon co gia tri
    val tooltipLayout = textMeasurer.measure(tooltipText, tooltipStyle) //Do kich thuoc tooltip
    val padding = 8.dp.toPx() //Le trong tooltip
    val tooltipWidth = tooltipLayout.size.width + padding*2 //Chieu rong tooltip
    val tooltipHeight = tooltipLayout.size.height + padding*2 //Chieu cao tooltip
    val preferredLeft = guideX + 12.dp.toPx() //Uu tien dat ben phai duong doc
    val tooltipLeft = if (preferredLeft + tooltipWidth>size.width){ guideX - 12.dp.toPx() - tooltipWidth } else { preferredLeft } //Khong du cho thi dat ben trai
    val tooltipTop = plotTop //Dat sat mep tren vung ve
    drawRoundRect(color = colors.tooltipBackground, topLeft = Offset(tooltipLeft.coerceAtLeast(0f), tooltipTop), size = Size(tooltipWidth, tooltipHeight), cornerRadius = CornerRadius(10.dp.toPx(), 10.dp.toPx())) //Nen tooltip bo goc
    drawText(tooltipLayout, topLeft = Offset(tooltipLeft.coerceAtLeast(0f) + padding, tooltipTop + padding)) //Chu tooltip
} //Het ham drawChart

private fun splitIntoRuns(points: List<ChartPoint>): List<List<ChartPoint>>{ //Chia duong thanh cac doan lien tuc, ngat o diem null
    val runs = mutableListOf<List<ChartPoint>>() //Danh sach doan
    var current = mutableListOf<ChartPoint>() //Doan dang gom
    for (point in points){ //Duyet theo thu tu thoi gian
        if (point.value==null){ //Cam bien khong hop le tai thoi diem nay
            if (current.isNotEmpty()){ //Dang co doan
                runs.add(current) //Ket thuc doan
                current = mutableListOf() //Bat dau doan moi
            } //Het if dang co doan
        } else { //Co gia tri
            current.add(point) //Them vao doan hien tai
        } //Het if null
    } //Het vong for
    if (current.isNotEmpty()){ //Doan cuoi chua dong
        runs.add(current) //Them doan cuoi
    } //Het if doan cuoi
    return runs //Tra ve cac doan
} //Het ham splitIntoRuns

@Composable //Ham giao dien
private fun LegendLine(color: Color, dashed: Boolean){ //Doan net mau trong chu thich, lien hoac dut
    Canvas(modifier = Modifier.size(width = 24.dp, height = 10.dp)){ //Vung ve nho
        drawLine( //Ve doan ngang giua vung
            color = color, //Mau duong
            start = Offset(0f, size.height/2), //Diem dau
            end = Offset(size.width, size.height/2), //Diem cuoi
            strokeWidth = 3.dp.toPx(), //Do day giong do thi
            cap = StrokeCap.Round, //Bo tron dau net
            pathEffect = if (dashed){ PathEffect.dashPathEffect(floatArrayOf(5.dp.toPx(), 4.dp.toPx())) } else { null } //Net dut cho AHT20
        ) //Het drawLine
    } //Het Canvas
} //Het ham LegendLine

private fun buildTooltipText(timeMillis: Long, values: List<Pair<Color, String>>): AnnotatedString{ //Tao chu tooltip: dong thoi gian va moi dong 1 gia tri co cham mau
    return buildAnnotatedString{ //Bo tao chu nhieu kieu
        withStyle(SpanStyle(fontWeight = FontWeight.Bold)){ //Thoi gian in dam
            append(formatTime(timeMillis)) //Gio phut giay
        } //Het withStyle thoi gian
        for (value in values){ //Tung gia tri
            append('\n') //Xuong dong
            withStyle(SpanStyle(color = value.first)){ //Cham theo mau duong
                append("● ") //Cham tron
            } //Het withStyle cham
            append(value.second) //Gia tri kem don vi
        } //Het vong for
    } //Het buildAnnotatedString
} //Het ham buildTooltipText

private fun levelLabel(range: AxisRange?, level: Int, decimals: Int): String{ //Tao chu nhan cho 1 muc luoi
    if (range==null){ //Khong co truc
        return "" //Nhan rong
    } //Het if khong co truc
    val value = range.minimum + (range.maximum - range.minimum)*level/GRID_LEVELS //Gia tri tai muc
    return "%.${decimals}f".format(value) //Dinh dang so chu so thap phan
} //Het ham levelLabel

@LightDarkPreviews //Xem truoc sang va toi
@Composable //Ham giao dien
private fun LineChartPreview(){ //Ban xem truoc do thi 4 duong nhiet do va do am cua 2 cam bien
    val history = sampleSensorHistory() //Du lieu mau, co doan AHT20 bi mat
    BleSensorScannerTheme{ //Theme cua app
        Surface(color = MaterialTheme.colorScheme.surface){ //Nen card
            LineChart(series = sensorHistorySeries(history), modifier = Modifier.padding(16.dp)) //Do thi 2 truc, 4 duong
        } //Het Surface
    } //Het theme
} //Het ham LineChartPreview

fun sensorChartPoints(history: List<SensorHistoryPoint>, valueOf: (SensorHistoryPoint) -> Double?): List<ChartPoint>{ //Doi lich su thanh diem do thi, them diem null de ngat duong o doan board phat goi ma hoa
    return history.flatMap{ point -> //Moi diem lich su thanh 1 hoac 2 diem do thi
        val chartPoint = ChartPoint(point.timeMillis, valueOf(point)) //Diem that
        if (point.afterInterruption){ listOf(ChartPoint(point.timeMillis, null), chartPoint) } else { listOf(chartPoint) } //Diem null dung truoc de ngat duong
    } //Het flatMap
} //Het ham sensorChartPoints

@Composable //Ham giao dien
fun sensorHistorySeries(history: List<SensorHistoryPoint>): List<ChartSeries>{ //Tao 4 duong: nhiet do va do am cua DHT22 (net lien) va AHT20 (net dut), cung mau theo dai luong
    val dht22Name = stringResource(R.string.sensor_dht22) //Ten DHT22
    val aht20Name = stringResource(R.string.sensor_aht20) //Ten AHT20
    val temperatureFormat = stringResource(R.string.sensor_temperature_value) //Dinh dang tooltip nhiet do
    val humidityFormat = stringResource(R.string.sensor_humidity_value) //Dinh dang tooltip do am
    return listOf( //4 duong
        ChartSeries(stringResource(R.string.legend_dht22_temperature), ChartTemperature, sensorChartPoints(history){ point -> point.dht22TemperatureCelsius }, ChartAxis.LEFT, dashed = false){ value -> String.format(temperatureFormat, dht22Name, value) }, //Nhiet do DHT22 net lien
        ChartSeries(stringResource(R.string.legend_aht20_temperature), ChartTemperature, sensorChartPoints(history){ point -> point.aht20TemperatureCelsius }, ChartAxis.LEFT, dashed = true){ value -> String.format(temperatureFormat, aht20Name, value) }, //Nhiet do AHT20 net dut
        ChartSeries(stringResource(R.string.legend_dht22_humidity), ChartHumidity, sensorChartPoints(history){ point -> point.dht22HumidityPercent }, ChartAxis.RIGHT, dashed = false){ value -> String.format(humidityFormat, dht22Name, value) }, //Do am DHT22 net lien
        ChartSeries(stringResource(R.string.legend_aht20_humidity), ChartHumidity, sensorChartPoints(history){ point -> point.aht20HumidityPercent }, ChartAxis.RIGHT, dashed = true){ value -> String.format(humidityFormat, aht20Name, value) } //Do am AHT20 net dut
    ) //Het listOf
} //Het ham sensorHistorySeries
