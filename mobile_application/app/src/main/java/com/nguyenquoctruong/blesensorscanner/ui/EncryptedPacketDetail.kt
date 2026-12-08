package com.nguyenquoctruong.blesensorscanner.ui //Goi chua giao dien Compose

import androidx.compose.foundation.layout.Arrangement //Sap xep khoang cach
import androidx.compose.foundation.layout.Column //Xep doc
import androidx.compose.foundation.layout.Row //Xep ngang
import androidx.compose.foundation.layout.fillMaxWidth //Chiem het chieu ngang
import androidx.compose.foundation.layout.padding //Khoang dem
import androidx.compose.foundation.text.selection.SelectionContainer //Cho phep chon va copy chu
import androidx.compose.material.icons.Icons //Bo icon Material
import androidx.compose.material.icons.automirrored.filled.BluetoothSearching //Icon lan cuoi nhan goi
import androidx.compose.material.icons.automirrored.filled.ShowChart //Icon do thi
import androidx.compose.material.icons.filled.ErrorOutline //Icon canh bao
import androidx.compose.material.icons.filled.Lock //Icon o khoa cua goi ma hoa
import androidx.compose.material.icons.filled.Sensors //Icon so lan nhan quang ba
import androidx.compose.material.icons.filled.SignalCellularAlt //Icon RSSI
import androidx.compose.material.icons.filled.Tag //Icon bo dem
import androidx.compose.material.icons.filled.Timer //Icon so goi moi phut
import androidx.compose.material3.Icon //Hien bieu tuong
import androidx.compose.material3.MaterialTheme //Mau va kieu chu cua theme
import androidx.compose.material3.Surface //Nen bo goc
import androidx.compose.material3.Text //Hien thi chu
import androidx.compose.runtime.Composable //Danh dau ham giao dien
import androidx.compose.ui.Alignment //Can chinh
import androidx.compose.ui.Modifier //Bo chinh sua giao dien
import androidx.compose.ui.res.stringResource //Doc chuoi tu strings.xml
import androidx.compose.ui.text.font.FontFamily //Font monospace cho hex
import androidx.compose.ui.text.font.FontWeight //Do dam chu
import androidx.compose.ui.unit.dp //Don vi kich thuoc
import com.nguyenquoctruong.blesensorscanner.R //Tai nguyen cua app
import com.nguyenquoctruong.blesensorscanner.data.DeviceState //Trang thai thiet bi
import com.nguyenquoctruong.blesensorscanner.data.EncryptedSensorAdvertisement //Goi ma hoa
import com.nguyenquoctruong.blesensorscanner.data.UnknownSensorAdvertisement //Goi la
import com.nguyenquoctruong.blesensorscanner.data.toHexString //Doi sang chuoi hex
import com.nguyenquoctruong.blesensorscanner.ui.components.AnimatedNumber //So cuon khi doi gia tri
import com.nguyenquoctruong.blesensorscanner.ui.components.IconBadge //Icon trong vong tron
import com.nguyenquoctruong.blesensorscanner.ui.components.LightDarkPreviews //Chu thich xem truoc sang toi
import com.nguyenquoctruong.blesensorscanner.ui.components.PREVIEW_NOW_MILLIS //Moc thoi gian cua ban xem truoc
import com.nguyenquoctruong.blesensorscanner.ui.components.StatisticGrid //Luoi o thong ke
import com.nguyenquoctruong.blesensorscanner.ui.components.StatisticItem //Du lieu o thong ke
import com.nguyenquoctruong.blesensorscanner.ui.components.sampleEncryptedDevice //Thiet bi ma hoa mau
import com.nguyenquoctruong.blesensorscanner.ui.components.sampleRssiHistory //Lich su RSSI mau
import com.nguyenquoctruong.blesensorscanner.ui.components.secondsSince //So giay tu lan cuoi thay
import com.nguyenquoctruong.blesensorscanner.ui.theme.BleSensorScannerTheme //Theme cho ban xem truoc
import com.nguyenquoctruong.blesensorscanner.ui.theme.EncryptedAccent //Mau cham cua goi ma hoa
import com.nguyenquoctruong.blesensorscanner.ui.theme.MeasurementLargeStyle //Kieu chu so lon
import com.nguyenquoctruong.blesensorscanner.ui.theme.SignalFair //Mau ho phach cho goi la
import com.nguyenquoctruong.blesensorscanner.ui.theme.rssiColor //Mau theo RSSI
import java.time.Instant //Moc thoi gian
import java.time.ZoneId //Mui gio cua may
import java.time.format.DateTimeFormatter //Dinh dang gio phut giay

private val PACKET_TIME_FORMATTER: DateTimeFormatter = DateTimeFormatter.ofPattern("HH:mm:ss") //Dinh dang thoi diem nhan goi

@Composable //Ham giao dien
fun EncryptedPacketDetail(device: DeviceState, packet: EncryptedSensorAdvertisement, rssiHistory: List<Pair<Long, Int>>, nowMillis: Long){ //Noi dung man hinh chi tiet khi board phat goi ma hoa, khong co do thi nhiet do
    val statistics = device.encryptedStatistics //Thong ke bo dem goi ma hoa
    val backwardsCounter = statistics.lastBackwardsCounter //Bo dem cua lan di lui gan nhat, null neu chua co
    val lastPacketTime = Instant.ofEpochMilli(device.lastSeenMillis).atZone(ZoneId.systemDefault()).format(PACKET_TIME_FORMATTER) //Gio nhan goi gan nhat
    Column(verticalArrangement = Arrangement.spacedBy(12.dp)){ //Cach deu cac the giong goi thuong
        if (backwardsCounter!=null){ //Da tung nhan bo dem nho hon bo dem lon nhat
            StatusCard(icon = Icons.Filled.ErrorOutline, title = stringResource(R.string.counter_backwards_title), message = stringResource(R.string.counter_backwards_message, backwardsCounter, statistics.backwardsCount), buttonText = null, onButtonClick = {}, accentColor = MaterialTheme.colorScheme.error) //Canh bao giu toi khi bam Reset statistics
        } //Het if canh bao
        DashboardCard{ //Card bo dem
            Column(modifier = Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(10.dp)){ //Noi dung xep doc
                Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(12.dp)){ //O khoa va nhan
                    IconBadge(icon = Icons.Filled.Lock, description = stringResource(R.string.encrypted_packet_title), color = EncryptedAccent, badgeSize = 44) //O khoa trong vong tron
                    Column(modifier = Modifier.weight(1f)){ //Tieu de va dong phu
                        Text(text = stringResource(R.string.encrypted_packet_title), style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.Bold) //Encrypted packet
                        Text(text = stringResource(R.string.encrypted_packet_subtitle), style = MaterialTheme.typography.bodySmall, color = MaterialTheme.colorScheme.onSurfaceVariant) //Noi giai ma
                    } //Het Column tieu de
                } //Het Row tieu de
                Text(text = stringResource(R.string.label_counter), style = MaterialTheme.typography.labelMedium, color = MaterialTheme.colorScheme.onSurfaceVariant) //Nhan bo dem
                AnimatedNumber(value = packet.counter.toDouble(), text = packet.counter.toString(), style = MeasurementLargeStyle, color = MaterialTheme.colorScheme.onSurface, modifier = Modifier.fillMaxWidth()) //Bo dem lon, cuon khi co goi moi
            } //Het Column
        } //Het card bo dem
        StatisticGrid( //Luoi thong ke
            items = listOf( //Cac o
                StatisticItem(Icons.Filled.SignalCellularAlt, stringResource(R.string.label_rssi), stringResource(R.string.rssi_value, device.rssi), rssiColor(device.rssi)), //RSSI
                StatisticItem(Icons.Filled.Timer, stringResource(R.string.encrypted_new_packets_per_minute), statistics.newPacketsPerMinute(nowMillis).toString(), EncryptedAccent), //So goi moi trong 1 phut gan nhat
                StatisticItem(Icons.Filled.Tag, stringResource(R.string.encrypted_highest_counter), (statistics.highestCounter ?: packet.counter).toString(), MaterialTheme.colorScheme.primary), //Bo dem lon nhat da thay
                StatisticItem(Icons.Filled.Sensors, stringResource(R.string.statistics_advertisements), device.advertisementCount.toString(), MaterialTheme.colorScheme.secondary), //So lan nhan quang ba, tinh ca goi trung
                StatisticItem(Icons.AutoMirrored.Filled.BluetoothSearching, stringResource(R.string.encrypted_last_packet_time), stringResource(R.string.encrypted_last_packet_value, lastPacketTime, secondsSince(device.lastSeenMillis, nowMillis)), MaterialTheme.colorScheme.primary, fullWidth = true) //Thoi diem nhan goi gan nhat
            ) //Het listOf
        ) //Het StatisticGrid
        CiphertextCard(packet = packet) //Hex ban ma va tag
        RssiCard(rssiHistory = rssiHistory) //Do thi RSSI van co y nghia voi goi ma hoa
    } //Het Column
} //Het ham EncryptedPacketDetail

@Composable //Ham giao dien
private fun CiphertextCard(packet: EncryptedSensorAdvertisement){ //The hien 10 byte ban ma va tag
    DashboardCard{ //Card bo goc
        Column(modifier = Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(10.dp)){ //Noi dung xep doc
            Text(text = stringResource(R.string.ciphertext_title), style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.Bold) //Tieu de
            HexBlock(label = stringResource(R.string.field_ciphertext), bytes = packet.ciphertext) //6 byte ban ma
            HexBlock(label = stringResource(R.string.field_tag), bytes = packet.tag) //4 byte tag
        } //Het Column
    } //Het DashboardCard
} //Het ham CiphertextCard

@Composable //Ham giao dien
private fun HexBlock(label: String, bytes: ByteArray){ //Nhan va khoi hex font monospace
    Surface(shape = MaterialTheme.shapes.medium, color = EncryptedAccent.copy(alpha = 0.10f), modifier = Modifier.fillMaxWidth()){ //Nen nhat theo mau goi ma hoa
        Column(modifier = Modifier.padding(12.dp), verticalArrangement = Arrangement.spacedBy(4.dp)){ //Nhan tren, hex duoi
            Text(text = label, style = MaterialTheme.typography.labelMedium, color = MaterialTheme.colorScheme.onSurfaceVariant) //Nhan
            SelectionContainer{ //Cho phep chon va copy
                Text(text = toHexString(bytes), style = MaterialTheme.typography.bodyLarge, fontFamily = FontFamily.Monospace, color = MaterialTheme.colorScheme.onSurface) //Hex chia nhom 2 ky tu
            } //Het SelectionContainer
        } //Het Column
    } //Het Surface
} //Het ham HexBlock

@Composable //Ham giao dien
private fun RssiCard(rssiHistory: List<Pair<Long, Int>>){ //Card chi co do thi RSSI, dung cho goi khong doc duoc so do
    DashboardCard{ //Card bo goc
        Column(modifier = Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(12.dp)){ //Noi dung xep doc
            Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)){ //Tieu de
                Icon(imageVector = Icons.AutoMirrored.Filled.ShowChart, contentDescription = stringResource(R.string.label_rssi), tint = MaterialTheme.colorScheme.primary) //Icon do thi
                Text(text = stringResource(R.string.label_rssi), style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.Bold) //RSSI
            } //Het Row tieu de
            RssiChart(rssiHistory = rssiHistory) //Do thi dung chung voi goi thuong
        } //Het Column
    } //Het DashboardCard
} //Het ham RssiCard

@Composable //Ham giao dien
fun UnknownPacketDetail(device: DeviceState, packet: UnknownSensorAdvertisement, rssiHistory: List<Pair<Long, Int>>, nowMillis: Long){ //Noi dung man hinh chi tiet khi khong hieu dinh dang goi
    Column(verticalArrangement = Arrangement.spacedBy(12.dp)){ //Cach deu cac the
        StatusCard(icon = Icons.Filled.ErrorOutline, title = stringResource(R.string.unknown_packet_title), message = stringResource(R.string.unknown_packet_message, packet.header, packet.length), buttonText = null, onButtonClick = {}, accentColor = SignalFair) //Giai thich vi sao khong co so do
        StatisticGrid( //RSSI va lan cuoi nhan
            items = listOf( //2 o
                StatisticItem(Icons.Filled.SignalCellularAlt, stringResource(R.string.label_rssi), stringResource(R.string.rssi_value, device.rssi), rssiColor(device.rssi)), //RSSI
                StatisticItem(Icons.AutoMirrored.Filled.BluetoothSearching, stringResource(R.string.statistics_last_seen), stringResource(R.string.seconds_ago, secondsSince(device.lastSeenMillis, nowMillis)), MaterialTheme.colorScheme.primary) //Lan cuoi thay
            ) //Het listOf
        ) //Het StatisticGrid
        RssiCard(rssiHistory = rssiHistory) //Do thi RSSI
    } //Het Column
} //Het ham UnknownPacketDetail

@LightDarkPreviews //Xem truoc sang va toi
@Composable //Ham giao dien
private fun EncryptedPacketDetailPreview(){ //Ban xem truoc chi tiet goi ma hoa, co canh bao bo dem di lui
    val device = sampleEncryptedDevice(counterWentBackwards = true) //Thiet bi mau
    val packet = device.latestAdvertisement as? EncryptedSensorAdvertisement ?: return //Goi ma hoa mau
    BleSensorScannerTheme{ //Theme cua app
        Surface(color = MaterialTheme.colorScheme.background){ //Nen man hinh
            Column(modifier = Modifier.padding(16.dp)){ //Le man hinh
                EncryptedPacketDetail(device = device, packet = packet, rssiHistory = sampleRssiHistory().map{ point -> point.timeMillis to point.rssi }, nowMillis = PREVIEW_NOW_MILLIS) //Noi dung chi tiet
            } //Het Column
        } //Het Surface
    } //Het theme
} //Het ham EncryptedPacketDetailPreview
