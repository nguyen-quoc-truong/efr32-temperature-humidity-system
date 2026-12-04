package com.nguyenquoctruong.blesensorscanner.ui.components //Goi chua cac thanh phan giao dien dung chung

import androidx.compose.runtime.Composable //Danh dau ham giao dien
import androidx.compose.runtime.LaunchedEffect //Chay coroutine gan voi giao dien
import androidx.compose.runtime.getValue //Cho phep dung "by" de doc State
import androidx.compose.runtime.mutableLongStateOf //State kieu Long
import androidx.compose.runtime.remember //Giu gia tri qua cac lan ve lai
import androidx.compose.runtime.setValue //Cho phep dung "by" de ghi State
import com.nguyenquoctruong.blesensorscanner.data.DeviceState //Trang thai thiet bi
import com.nguyenquoctruong.blesensorscanner.ui.ScannerViewModel //Lay nguong ngoai vung 10 s
import kotlinx.coroutines.delay //Cho khong chan luong

@Composable //Ham giao dien
fun rememberNowMillis(): Long{ //Dong ho tu cap nhat moi giay de "Last seen" va "Out of range" thay doi
    var nowMillis by remember{ mutableLongStateOf(System.currentTimeMillis()) } //Thoi gian hien tai
    LaunchedEffect(Unit){ //Coroutine song cung man hinh
        while (true){ //Lap toi khi man hinh bi huy
            delay(1_000L) //Cho 1 s
            nowMillis = System.currentTimeMillis() //Cap nhat, Compose tu ve lai
        } //Het vong while
    } //Het LaunchedEffect
    return nowMillis //Tra ve thoi gian hien tai
} //Het ham rememberNowMillis

fun isOutOfRange(device: DeviceState, nowMillis: Long): Boolean{ //Qua 10 s khong thay goi nao
    return nowMillis - device.lastSeenMillis>ScannerViewModel.OUT_OF_RANGE_MILLIS //So sanh voi nguong 10 s
} //Het ham isOutOfRange

fun secondsSince(timeMillis: Long, nowMillis: Long): Int{ //So giay tu mot moc thoi gian toi hien tai
    return ((nowMillis - timeMillis)/1000).coerceAtLeast(0).toInt() //Khong de so am khi dong ho lech
} //Het ham secondsSince
