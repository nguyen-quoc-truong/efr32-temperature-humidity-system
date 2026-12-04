package com.nguyenquoctruong.blesensorscanner.ui.components //Goi chua cac thanh phan giao dien dung chung

import androidx.compose.foundation.background //To nen vong tron
import androidx.compose.foundation.layout.Arrangement //Sap xep khoang cach
import androidx.compose.foundation.layout.Box //Xep chong radar va icon
import androidx.compose.foundation.layout.Column //Xep doc
import androidx.compose.foundation.layout.ColumnScope //Pham vi cho cac nut hanh dong
import androidx.compose.foundation.layout.fillMaxSize //Chiem toan bo
import androidx.compose.foundation.layout.fillMaxWidth //Chiem het chieu ngang
import androidx.compose.foundation.layout.size //Kich thuoc co dinh
import androidx.compose.foundation.shape.CircleShape //Hinh tron
import androidx.compose.material3.Icon //Hien icon
import androidx.compose.material3.MaterialTheme //Mau va kieu chu cua theme
import androidx.compose.material3.Text //Hien thi chu
import androidx.compose.runtime.Composable //Danh dau ham giao dien
import androidx.compose.ui.Alignment //Can chinh
import androidx.compose.ui.Modifier //Bo chinh sua giao dien
import androidx.compose.ui.draw.clip //Cat theo hinh tron
import androidx.compose.ui.graphics.Color //Kieu mau
import androidx.compose.ui.graphics.vector.ImageVector //Kieu icon
import androidx.compose.ui.text.font.FontWeight //Do dam chu
import androidx.compose.ui.text.style.TextAlign //Can giua chu
import androidx.compose.ui.unit.dp //Don vi kich thuoc

@Composable //Ham giao dien
fun IllustratedMessage( //Hinh minh hoa icon lon trong vong tron nhat, tieu de, mo ta va nut hanh dong
    icon: ImageVector, //Icon minh hoa
    iconDescription: String, //Mo ta icon
    title: String, //Tieu de dam
    message: String, //Mo ta ngan
    modifier: Modifier = Modifier, //Bo chinh sua tu ben ngoai
    accentColor: Color = MaterialTheme.colorScheme.primary, //Mau nhan
    pulsing: Boolean = false, //Them hieu ung radar sau icon
    actions: @Composable ColumnScope.() -> Unit = {} //Cac nut hanh dong ben duoi
){ //Bat dau than ham IllustratedMessage
    Column(modifier = modifier.fillMaxWidth(), horizontalAlignment = Alignment.CenterHorizontally, verticalArrangement = Arrangement.spacedBy(12.dp)){ //Noi dung can giua
        Box(modifier = Modifier.size(200.dp), contentAlignment = Alignment.Center){ //Vung minh hoa
            if (pulsing){ //Dang quet
                RadarPulse(modifier = Modifier.fillMaxSize(), color = accentColor, showCenterDot = false) //Vong radar lan toa sau icon
            } //Het if dang quet
            Box(modifier = Modifier.size(152.dp).clip(CircleShape).background(accentColor.copy(alpha = 0.12f)), contentAlignment = Alignment.Center){ //Vong tron mau nhat
                Icon(imageVector = icon, contentDescription = iconDescription, tint = accentColor, modifier = Modifier.size(96.dp)) //Icon lon 96 dp
            } //Het Box vong tron
        } //Het Box minh hoa
        Text(text = title, style = MaterialTheme.typography.headlineSmall, fontWeight = FontWeight.Bold, color = MaterialTheme.colorScheme.onSurface, textAlign = TextAlign.Center) //Tieu de
        Text(text = message, style = MaterialTheme.typography.bodyLarge, color = MaterialTheme.colorScheme.onSurfaceVariant, textAlign = TextAlign.Center) //Mo ta
        Column(modifier = Modifier.fillMaxWidth(), horizontalAlignment = Alignment.CenterHorizontally, verticalArrangement = Arrangement.spacedBy(8.dp), content = actions) //Cac nut hanh dong
    } //Het Column
} //Het ham IllustratedMessage
