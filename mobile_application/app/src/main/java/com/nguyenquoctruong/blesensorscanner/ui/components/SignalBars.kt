package com.nguyenquoctruong.blesensorscanner.ui.components //Goi chua cac thanh phan giao dien dung chung

import androidx.compose.foundation.Canvas //Ve tu do
import androidx.compose.foundation.layout.size //Kich thuoc co dinh
import androidx.compose.material3.MaterialTheme //Mau cua theme
import androidx.compose.runtime.Composable //Danh dau ham giao dien
import androidx.compose.ui.Modifier //Bo chinh sua giao dien
import androidx.compose.ui.geometry.CornerRadius //Bo goc vach song
import androidx.compose.ui.geometry.Offset //Toa do ve
import androidx.compose.ui.geometry.Size //Kich thuoc ve
import androidx.compose.ui.res.stringResource //Doc chuoi tu strings.xml
import androidx.compose.ui.semantics.contentDescription //Mo ta cho trinh doc man hinh
import androidx.compose.ui.semantics.semantics //Gan thong tin tro nang
import androidx.compose.ui.unit.dp //Don vi kich thuoc
import com.nguyenquoctruong.blesensorscanner.R //Tai nguyen cua app
import com.nguyenquoctruong.blesensorscanner.ui.theme.rssiColor //Mau theo muc RSSI

const val SIGNAL_BAR_COUNT = 4 //So vach song

fun signalLevel(rssi: Int): Int{ //Doi RSSI thanh so vach song 0..4
    return when { //Xet tung nguong
        rssi>=-60 -> 4 //Rat manh
        rssi>=-70 -> 3 //Manh
        rssi>=-80 -> 2 //Trung binh
        rssi>=-90 -> 1 //Yeu
        else -> 0 //Rat yeu
    } //Het when nguong
} //Het ham signalLevel

@Composable //Ham giao dien
fun SignalBars(rssi: Int, modifier: Modifier = Modifier){ //Bieu tuong 4 vach song to mau xanh, vang, do theo RSSI
    val level = signalLevel(rssi) //So vach to mau
    val activeColor = rssiColor(rssi) //Mau vach sang theo muc tin hieu
    val inactiveColor = MaterialTheme.colorScheme.outlineVariant //Mau vach chua dat
    val description = stringResource(R.string.signal_description, level) //Mo ta cho trinh doc man hinh
    Canvas(modifier = modifier.size(width = 22.dp, height = 18.dp).semantics{ contentDescription = description }){ //Vung ve
        val gap = size.width*0.12f //Khoang cach giua cac vach
        val barWidth = (size.width - gap*(SIGNAL_BAR_COUNT - 1))/SIGNAL_BAR_COUNT //Do rong moi vach
        val corner = CornerRadius(barWidth/2, barWidth/2) //Bo tron dau vach
        for (index in 0 until SIGNAL_BAR_COUNT){ //Ve tung vach
            val barHeight = size.height*(index + 2)/(SIGNAL_BAR_COUNT + 1) //Vach sau cao hon vach truoc, vach dau van du thay
            drawRoundRect( //Ve vach bo goc
                color = if (index<level){ activeColor } else { inactiveColor }, //To mau theo muc
                topLeft = Offset(index*(barWidth + gap), size.height - barHeight), //Day vach nam sat duoi
                size = Size(barWidth, barHeight), //Kich thuoc vach
                cornerRadius = corner //Bo goc
            ) //Het drawRoundRect
        } //Het vong for
    } //Het Canvas
} //Het ham SignalBars
