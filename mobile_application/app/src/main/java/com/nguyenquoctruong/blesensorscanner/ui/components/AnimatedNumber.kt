package com.nguyenquoctruong.blesensorscanner.ui.components //Goi chua cac thanh phan giao dien dung chung

import android.os.Build //Phien ban Android de chon kieu rung
import android.view.HapticFeedbackConstants //Hang so kieu rung cua View
import android.view.View //View de goi rung
import androidx.compose.animation.AnimatedContent //Doi noi dung co hieu ung
import androidx.compose.animation.SizeTransform //Cat phan truot ra ngoai khung
import androidx.compose.animation.core.tween //Hieu ung theo thoi gian
import androidx.compose.animation.fadeIn //Hien dan
import androidx.compose.animation.fadeOut //Mo dan
import androidx.compose.animation.slideInVertically //Truot vao theo chieu doc
import androidx.compose.animation.slideOutVertically //Truot ra theo chieu doc
import androidx.compose.animation.togetherWith //Ghep hieu ung vao va ra
import androidx.compose.foundation.layout.BoxWithConstraints //Biet chieu rong toi da de chon co chu
import androidx.compose.material3.Text //Hien thi chu
import androidx.compose.runtime.Composable //Danh dau ham giao dien
import androidx.compose.runtime.remember //Giu co chu da tinh
import androidx.compose.ui.Alignment //Can chinh
import androidx.compose.ui.Modifier //Bo chinh sua giao dien
import androidx.compose.ui.graphics.Color //Kieu mau
import androidx.compose.ui.text.TextStyle //Kieu chu
import androidx.compose.ui.text.rememberTextMeasurer //Do kich thuoc chu
import androidx.compose.ui.unit.Constraints //Hang so chieu rong vo han
import androidx.compose.ui.unit.TextUnit //Kieu co chu
import androidx.compose.ui.unit.sp //Don vi co chu

private data class NumberFrame(val value: Double, val text: String) //Mot khung so: gia tri de so sanh huong cuon, chu de hien thi

private const val ROLL_DURATION_MILLIS = 300 //Thoi gian cuon so
private const val LINE_HEIGHT_RATIO = 1.1f //Chieu cao dong so voi co chu

fun performLightHaptic(view: View, success: Boolean){ //Rung nhe: CONFIRM khi thanh cong (API 30+), con lai rung go phim
    val constant = if ((success) && (Build.VERSION.SDK_INT>=Build.VERSION_CODES.R)){ //Android 11+ co kieu rung xac nhan
        HapticFeedbackConstants.CONFIRM //Rung xac nhan
    } else { //Bam nut thuong hoac may cu
        HapticFeedbackConstants.VIRTUAL_KEY //Rung ngan nhu bam phim
    } //Het if chon kieu rung
    view.performHapticFeedback(constant) //Thuc hien rung theo cai dat cua he thong
} //Het ham performLightHaptic

@Composable //Ham giao dien
fun AnimatedNumber( //So do doi gia tri bang hieu ung cuon len xuong, tu co chu de khong bi cat khi phong to chu he thong
    value: Double, //Gia tri so de biet tang hay giam
    text: String, //Chu da dinh dang de hien thi
    style: TextStyle, //Kieu chu, fontSize la co lon nhat
    color: Color, //Mau chu
    modifier: Modifier = Modifier, //Bo chinh sua tu ben ngoai
    minimumFontSize: TextUnit = 20.sp //Co chu nho nhat khi phai thu nho
){ //Bat dau than ham AnimatedNumber
    AnimatedContent( //Doi noi dung co hieu ung
        targetState = NumberFrame(value, text), //Trang thai dich
        modifier = modifier, //Bo chinh sua
        transitionSpec = { //Hieu ung chuyen doi
            val direction = if (targetState.value>=initialState.value){ 1 } else { -1 } //Tang thi cuon len, giam thi cuon xuong
            (slideInVertically(animationSpec = tween(ROLL_DURATION_MILLIS)){ fullHeight -> direction*fullHeight/2 } + fadeIn(animationSpec = tween(ROLL_DURATION_MILLIS))) togetherWith (slideOutVertically(animationSpec = tween(ROLL_DURATION_MILLIS)){ fullHeight -> -direction*fullHeight/2 } + fadeOut(animationSpec = tween(ROLL_DURATION_MILLIS/2))) using SizeTransform(clip = true) //So moi truot vao, so cu truot ra, cat phan tran khung
        }, //Het transitionSpec
        contentAlignment = Alignment.BottomStart, //Giu chan so thang hang voi don vi
        label = "animatedNumber" //Ten de debug
    ){ frame -> //Noi dung cua tung khung
        AutoSizeText(text = frame.text, style = style, color = color, minimumFontSize = minimumFontSize) //Chu tu co
    } //Het AnimatedContent
} //Het ham AnimatedNumber

@Composable //Ham giao dien
fun AutoSizeText(text: String, style: TextStyle, color: Color, minimumFontSize: TextUnit, modifier: Modifier = Modifier){ //Chu 1 dong tu thu nho tung 1 sp cho toi khi vua chieu rong
    val textMeasurer = rememberTextMeasurer() //Do kich thuoc chu theo mat do va co chu he thong
    BoxWithConstraints(modifier = modifier){ //Biet chieu rong toi da
        val maximumWidth = constraints.maxWidth //Chieu rong toi da (pixel)
        val fontSize = remember(text, style, maximumWidth){ //Chi tinh lai khi chu, kieu hoac chieu rong doi
            var size = style.fontSize.value //Bat dau tu co lon nhat
            if (maximumWidth!=Constraints.Infinity){ //Co gioi han chieu rong
                while (size>minimumFontSize.value){ //Chua cham co nho nhat
                    val width = textMeasurer.measure(text = text, style = style.copy(fontSize = size.sp), softWrap = false, maxLines = 1).size.width //Do chieu rong voi co hien tai
                    if (width<=maximumWidth){ //Da vua
                        break //Dung o co nay
                    } //Het if da vua
                    size -= 1f //Thu nho 1 sp
                } //Het vong while
            } //Het if co gioi han
            size //Co chu chon duoc
        } //Het remember
        Text(text = text, style = style.copy(fontSize = fontSize.sp, lineHeight = (fontSize*LINE_HEIGHT_RATIO).sp), color = color, maxLines = 1, softWrap = false) //Hien chu voi co da chon
    } //Het BoxWithConstraints
} //Het ham AutoSizeText
