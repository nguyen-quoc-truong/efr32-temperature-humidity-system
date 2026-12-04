package com.nguyenquoctruong.blesensorscanner.ui.components //Goi chua cac thanh phan giao dien dung chung

import androidx.compose.animation.core.LinearEasing //Toc do deu cho vong lan toa
import androidx.compose.animation.core.RepeatMode //Kieu lap lai hieu ung
import androidx.compose.animation.core.animateFloat //Gia tri dong lap vo han
import androidx.compose.animation.core.infiniteRepeatable //Lap vo han
import androidx.compose.animation.core.rememberInfiniteTransition //Chuyen dong vo han
import androidx.compose.animation.core.tween //Hieu ung theo thoi gian
import androidx.compose.foundation.Canvas //Ve tu do
import androidx.compose.material3.MaterialTheme //Mau cua theme
import androidx.compose.runtime.Composable //Danh dau ham giao dien
import androidx.compose.ui.Modifier //Bo chinh sua giao dien
import androidx.compose.ui.graphics.Color //Kieu mau
import androidx.compose.ui.graphics.drawscope.Stroke //Net ve vong tron
import androidx.compose.ui.res.stringResource //Doc chuoi tu strings.xml
import androidx.compose.ui.semantics.contentDescription //Mo ta cho trinh doc man hinh
import androidx.compose.ui.semantics.semantics //Gan thong tin tro nang
import androidx.compose.ui.unit.dp //Don vi kich thuoc
import com.nguyenquoctruong.blesensorscanner.R //Tai nguyen cua app

@Composable //Ham giao dien
fun RadarPulse( //Hieu ung radar: cac vong tron lan toa va mo dan khi dang quet
    modifier: Modifier = Modifier, //Bo chinh sua, quyet dinh kich thuoc
    color: Color = MaterialTheme.colorScheme.primary, //Mau vong tron
    ringCount: Int = 3, //So vong tron cung luc
    durationMillis: Int = 1_800, //Thoi gian 1 vong lan het
    showCenterDot: Boolean = true //Ve cham tron o giua
){ //Bat dau than ham RadarPulse
    val transition = rememberInfiniteTransition(label = "radar") //Chuyen dong lap vo han
    val progress = transition.animateFloat( //Tien do 0..1 cua vong lan toa
        initialValue = 0f, //Bat dau o tam
        targetValue = 1f, //Ket thuc o mep
        animationSpec = infiniteRepeatable(animation = tween(durationMillis = durationMillis, easing = LinearEasing), repeatMode = RepeatMode.Restart), //Lap lai tu dau
        label = "radarProgress" //Ten de debug
    ) //Het animateFloat
    val description = stringResource(R.string.scanning_description) //Mo ta cho trinh doc man hinh
    Canvas(modifier = modifier.semantics{ contentDescription = description }){ //Vung ve, doc progress trong luc ve de chi ve lai ma khong tinh toan lai giao dien
        val maximumRadius = size.minDimension/2 //Ban kinh lon nhat
        for (ring in 0 until ringCount){ //Ve tung vong
            val ringProgress = (progress.value + ring.toFloat()/ringCount)%1f //Moi vong lech pha deu nhau
            drawCircle(color = color.copy(alpha = (1f - ringProgress)*0.22f), radius = maximumRadius*ringProgress) //Nen vong mo dan khi lan ra
            drawCircle(color = color.copy(alpha = (1f - ringProgress)*0.6f), radius = maximumRadius*ringProgress, style = Stroke(width = 1.5.dp.toPx())) //Vien vong mo dan
        } //Het vong for
        if (showCenterDot){ //Can cham o giua
            drawCircle(color = color, radius = maximumRadius*0.16f) //Cham tron o tam
        } //Het if cham giua
    } //Het Canvas
} //Het ham RadarPulse
