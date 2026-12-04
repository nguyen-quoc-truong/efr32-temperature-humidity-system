package com.nguyenquoctruong.blesensorscanner.ui.components //Goi chua cac thanh phan giao dien dung chung

import androidx.compose.foundation.background //To nen vong tron icon
import androidx.compose.foundation.layout.Arrangement //Sap xep khoang cach
import androidx.compose.foundation.layout.Box //Vong tron chua icon
import androidx.compose.foundation.layout.Column //Xep doc
import androidx.compose.foundation.layout.IntrinsicSize //Cho cac o trong 1 hang cao bang nhau
import androidx.compose.foundation.layout.Row //Xep ngang
import androidx.compose.foundation.layout.Spacer //Khoang trong giu cho
import androidx.compose.foundation.layout.fillMaxHeight //Chiem het chieu cao hang
import androidx.compose.foundation.layout.fillMaxWidth //Chiem het chieu ngang
import androidx.compose.foundation.layout.height //Chieu cao
import androidx.compose.foundation.layout.padding //Khoang dem
import androidx.compose.foundation.layout.size //Kich thuoc co dinh
import androidx.compose.foundation.shape.CircleShape //Hinh tron
import androidx.compose.material3.Icon //Hien icon
import androidx.compose.material3.MaterialTheme //Mau va kieu chu cua theme
import androidx.compose.material3.Surface //Nen bo goc
import androidx.compose.material3.Text //Hien thi chu
import androidx.compose.runtime.Composable //Danh dau ham giao dien
import androidx.compose.ui.Alignment //Can chinh
import androidx.compose.ui.Modifier //Bo chinh sua giao dien
import androidx.compose.ui.draw.clip //Cat theo hinh tron
import androidx.compose.ui.graphics.Color //Kieu mau
import androidx.compose.ui.graphics.vector.ImageVector //Kieu icon
import androidx.compose.ui.text.font.FontWeight //Do dam chu
import androidx.compose.ui.unit.dp //Don vi kich thuoc
import com.nguyenquoctruong.blesensorscanner.ui.theme.TABULAR_FIGURES //Chu so deu nhau

data class StatisticItem( //Du lieu 1 o thong ke
    val icon: ImageVector, //Icon
    val label: String, //Nhan
    val value: String, //Gia tri da dinh dang
    val accentColor: Color, //Mau nhan cua o
    val fullWidth: Boolean = false //Chiem ca hang thay vi nua hang
) //Het lop StatisticItem

@Composable //Ham giao dien
fun StatisticTile(item: StatisticItem, modifier: Modifier = Modifier){ //O thong ke nho: icon, nhan, gia tri
    Surface(modifier = modifier, shape = MaterialTheme.shapes.medium, color = item.accentColor.copy(alpha = 0.08f)){ //Nen to nhat theo mau nhan
        Column(modifier = Modifier.padding(12.dp), verticalArrangement = Arrangement.spacedBy(6.dp)){ //Noi dung xep doc
            Box(modifier = Modifier.size(32.dp).clip(CircleShape).background(item.accentColor.copy(alpha = 0.18f)), contentAlignment = Alignment.Center){ //Vong tron chua icon
                Icon(imageVector = item.icon, contentDescription = item.label, tint = item.accentColor, modifier = Modifier.size(18.dp)) //Icon
            } //Het Box icon
            Text(text = item.label, style = MaterialTheme.typography.labelMedium, color = MaterialTheme.colorScheme.onSurfaceVariant) //Nhan mau nhat
            Spacer(modifier = Modifier.weight(1f, fill = false)) //Day gia tri xuong day khi o cao hon noi dung
            Text(text = item.value, style = MaterialTheme.typography.titleMedium.copy(fontFeatureSettings = TABULAR_FIGURES), fontWeight = FontWeight.Bold, color = MaterialTheme.colorScheme.onSurface) //Gia tri dam
        } //Het Column
    } //Het Surface
} //Het ham StatisticTile

@Composable //Ham giao dien
fun StatisticGrid(items: List<StatisticItem>, modifier: Modifier = Modifier){ //Luoi 2 cot cac o thong ke, o fullWidth chiem ca hang
    val rows = mutableListOf<List<StatisticItem>>() //Chia o thanh tung hang
    var pending: StatisticItem? = null //O le dang cho ghep cap
    for (item in items){ //Duyet tung o
        if (item.fullWidth){ //O chiem ca hang
            pending?.let{ waiting -> rows.add(listOf(waiting)) } //Day o le dang cho thanh 1 hang rieng
            pending = null //Xoa o cho
            rows.add(listOf(item)) //Hang chi co o nay
        } else if (pending==null){ //Chua co o cho
            pending = item //Giu lai de ghep
        } else { //Da co o cho
            rows.add(listOf(pending, item)) //Ghep thanh hang 2 o
            pending = null //Xoa o cho
        } //Het if loai o
    } //Het vong for
    pending?.let{ waiting -> rows.add(listOf(waiting)) } //O le cuoi cung
    Column(modifier = modifier, verticalArrangement = Arrangement.spacedBy(8.dp)){ //Xep cac hang
        for (row in rows){ //Ve tung hang
            Row(modifier = Modifier.fillMaxWidth().height(IntrinsicSize.Min), horizontalArrangement = Arrangement.spacedBy(8.dp)){ //Cac o trong hang cao bang nhau
                for (item in row){ //Ve tung o
                    StatisticTile(item = item, modifier = Modifier.weight(1f).fillMaxHeight()) //O chia deu chieu ngang
                } //Het vong for o
                if ((row.size==1) && (!row[0].fullWidth)){ //Hang le chi co 1 o nua hang
                    Spacer(modifier = Modifier.weight(1f)) //Giu cho o con lai
                } //Het if hang le
            } //Het Row
        } //Het vong for hang
    } //Het Column
} //Het ham StatisticGrid
