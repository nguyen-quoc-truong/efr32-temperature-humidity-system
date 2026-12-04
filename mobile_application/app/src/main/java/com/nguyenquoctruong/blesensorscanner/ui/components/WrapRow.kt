package com.nguyenquoctruong.blesensorscanner.ui.components //Goi chua cac thanh phan giao dien dung chung

import androidx.compose.runtime.Composable //Danh dau ham giao dien
import androidx.compose.ui.Modifier //Bo chinh sua giao dien
import androidx.compose.ui.layout.Layout //Layout tu viet, API on dinh khong doi giua cac phien ban Compose
import androidx.compose.ui.unit.Constraints //Gioi han kich thuoc
import androidx.compose.ui.unit.Dp //Kieu kich thuoc dp
import androidx.compose.ui.unit.IntOffset //Toa do dat phan tu
import androidx.compose.ui.unit.constrainHeight //Gioi han chieu cao trong khoang cho phep
import androidx.compose.ui.unit.constrainWidth //Gioi han chieu rong trong khoang cho phep
import androidx.compose.ui.unit.dp //Don vi kich thuoc

@Composable //Ham giao dien
fun WrapRow( //Hang tu xuong dong khi het cho, thay cho FlowRow (API thu nghiem bi doi giua Compose 1.7 va 1.9 gay crash)
    modifier: Modifier = Modifier, //Bo chinh sua tu ben ngoai
    horizontalSpacing: Dp = 8.dp, //Khoang cach ngang giua cac phan tu
    verticalSpacing: Dp = 4.dp, //Khoang cach doc giua cac hang
    content: @Composable () -> Unit //Cac phan tu con
){ //Bat dau than ham WrapRow
    Layout(content = content, modifier = modifier){ measurables, constraints -> //Tu do va dat phan tu
        val horizontalGap = horizontalSpacing.roundToPx() //Khoang cach ngang theo pixel
        val verticalGap = verticalSpacing.roundToPx() //Khoang cach doc theo pixel
        val maximumWidth = if (constraints.hasBoundedWidth){ constraints.maxWidth } else { Int.MAX_VALUE } //Chieu rong toi da cua hang
        val placeables = measurables.map{ measurable -> measurable.measure(Constraints(maxWidth = maximumWidth)) } //Do tung phan tu, khong ep kich thuoc toi thieu
        val positions = mutableListOf<IntOffset>() //Vi tri tung phan tu
        var x = 0 //Hoanh do phan tu tiep theo
        var y = 0 //Tung do hang hien tai
        var rowHeight = 0 //Chieu cao hang hien tai
        var usedWidth = 0 //Chieu rong lon nhat da dung
        for (placeable in placeables){ //Dat tung phan tu
            if ((x>0) && (x + placeable.width>maximumWidth)){ //Khong du cho tren hang nay
                x = 0 //Ve dau hang moi
                y += rowHeight + verticalGap //Xuong hang
                rowHeight = 0 //Hang moi chua co chieu cao
            } //Het if xuong hang
            positions.add(IntOffset(x, y)) //Ghi vi tri
            usedWidth = maxOf(usedWidth, x + placeable.width) //Cap nhat chieu rong da dung
            x += placeable.width + horizontalGap //Nhay sang phai
            rowHeight = maxOf(rowHeight, placeable.height) //Hang cao bang phan tu cao nhat
        } //Het vong for
        layout(constraints.constrainWidth(usedWidth), constraints.constrainHeight(y + rowHeight)){ //Kich thuoc cua ca khoi
            placeables.forEachIndexed{ index, placeable -> //Dat tung phan tu
                placeable.placeRelative(positions[index]) //Dat theo vi tri da tinh, tu dao chieu khi viet phai sang trai
            } //Het forEachIndexed
        } //Het layout
    } //Het Layout
} //Het ham WrapRow
