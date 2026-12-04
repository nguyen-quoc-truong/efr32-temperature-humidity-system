package com.nguyenquoctruong.blesensorscanner.ui.components //Goi chua cac thanh phan giao dien dung chung

import androidx.compose.foundation.Canvas //Ve tu do
import androidx.compose.runtime.Composable //Danh dau ham giao dien
import androidx.compose.ui.Modifier //Bo chinh sua giao dien
import androidx.compose.ui.geometry.Offset //Toa do ve
import androidx.compose.ui.graphics.Brush //Gradient to vung duoi duong
import androidx.compose.ui.graphics.Color //Kieu mau
import androidx.compose.ui.graphics.Path //Duong cong
import androidx.compose.ui.graphics.StrokeCap //Bo tron dau net
import androidx.compose.ui.graphics.StrokeJoin //Bo tron goc net
import androidx.compose.ui.graphics.drawscope.Stroke //Kieu net ve
import androidx.compose.ui.unit.dp //Don vi kich thuoc
import kotlin.math.sqrt //Can bac hai cho dieu kien Fritsch-Carlson

fun smoothPath(points: List<Offset>): Path{ //Duong cong monotone cubic (Fritsch-Carlson): muot qua tung diem va khong vot qua gia tri that
    val path = Path() //Duong ket qua
    if (points.isEmpty()){ //Khong co diem
        return path //Duong rong
    } //Het if rong
    path.moveTo(points[0].x, points[0].y) //Dat but o diem dau
    val count = points.size //So diem
    if (count==1){ //Chi 1 diem
        return path //Khong co doan nao
    } //Het if 1 diem
    val slopes = FloatArray(count - 1) //Do doc tung doan
    for (index in 0 until count - 1){ //Tinh do doc
        val deltaX = points[index + 1].x - points[index].x //Khoang cach ngang
        slopes[index] = if (deltaX==0f){ 0f } else { (points[index + 1].y - points[index].y)/deltaX } //Tranh chia cho 0 khi 2 diem trung hoanh do
    } //Het vong for do doc
    val tangents = FloatArray(count) //Tiep tuyen tai tung diem
    tangents[0] = slopes[0] //Diem dau theo doan dau
    tangents[count - 1] = slopes[count - 2] //Diem cuoi theo doan cuoi
    for (index in 1 until count - 1){ //Diem giua
        tangents[index] = if (slopes[index - 1]*slopes[index]<=0f){ 0f } else { (slopes[index - 1] + slopes[index])/2 } //Dinh hoac day thi tiep tuyen nam ngang, con lai lay trung binh
    } //Het vong for tiep tuyen
    for (index in 0 until count - 1){ //Gioi han tiep tuyen de duong khong vot
        if (slopes[index]==0f){ //Doan nam ngang
            tangents[index] = 0f //Giu phang dau doan
            tangents[index + 1] = 0f //Giu phang cuoi doan
        } else { //Doan co do doc
            val alpha = tangents[index]/slopes[index] //Ti le tiep tuyen dau
            val beta = tangents[index + 1]/slopes[index] //Ti le tiep tuyen cuoi
            val sum = alpha*alpha + beta*beta //Dieu kien Fritsch-Carlson
            if (sum>9f){ //Tiep tuyen qua lon se lam duong vot
                val scale = 3f/sqrt(sum) //He so thu nho
                tangents[index] = scale*alpha*slopes[index] //Thu nho tiep tuyen dau
                tangents[index + 1] = scale*beta*slopes[index] //Thu nho tiep tuyen cuoi
            } //Het if qua lon
        } //Het if doan nam ngang
    } //Het vong for gioi han
    for (index in 0 until count - 1){ //Ve tung doan Bezier
        val start = points[index] //Diem dau doan
        val end = points[index + 1] //Diem cuoi doan
        val third = (end.x - start.x)/3 //Mot phan ba khoang ngang
        path.cubicTo(start.x + third, start.y + tangents[index]*third, end.x - third, end.y - tangents[index + 1]*third, end.x, end.y) //Diem dieu khien theo tiep tuyen Hermite
    } //Het vong for ve
    return path //Tra ve duong cong
} //Het ham smoothPath

@Composable //Ham giao dien
fun Sparkline(values: List<Double>, color: Color, modifier: Modifier = Modifier){ //Do thi nho khong truc cho card danh sach
    Canvas(modifier = modifier){ //Vung ve
        if (values.size<2){ //Chua du 2 diem
            return@Canvas //Khong ve gi
        } //Het if it diem
        var minimum = values.min() //Gia tri nho nhat
        var maximum = values.max() //Gia tri lon nhat
        if (maximum - minimum<0.5){ //Gia tri gan nhu khong doi
            minimum -= 0.25 //Mo rong khoang de duong nam giua
            maximum += 0.25 //Mo rong khoang de duong nam giua
        } //Het if khoang hep
        val strokeWidth = 2.dp.toPx() //Do day net
        val usableHeight = size.height - strokeWidth*2 //Chua le tren duoi cho net khong bi cat
        val points = values.mapIndexed{ index, value -> //Doi gia tri sang toa do
            Offset(size.width*index/(values.size - 1), strokeWidth + usableHeight*(1f - ((value - minimum)/(maximum - minimum)).toFloat())) //X deu nhau, Y lat nguoc vi truc Y man hinh huong xuong
        } //Het mapIndexed
        val line = smoothPath(points) //Duong cong
        val area = smoothPath(points) //Ban sao de dong thanh vung
        area.lineTo(points.last().x, size.height) //Xuong day
        area.lineTo(points.first().x, size.height) //Sang trai
        area.close() //Dong vung
        drawPath(path = area, brush = Brush.verticalGradient(colors = listOf(color.copy(alpha = 0.25f), Color.Transparent))) //To gradient mo dan xuong duoi
        drawPath(path = line, color = color, style = Stroke(width = strokeWidth, cap = StrokeCap.Round, join = StrokeJoin.Round)) //Ve duong
        drawCircle(color = color, radius = strokeWidth*1.4f, center = points.last()) //Cham o diem moi nhat
    } //Het Canvas
} //Het ham Sparkline
