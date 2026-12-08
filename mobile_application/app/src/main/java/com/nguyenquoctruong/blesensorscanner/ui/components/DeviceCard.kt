package com.nguyenquoctruong.blesensorscanner.ui.components //Goi chua cac thanh phan giao dien dung chung

import androidx.compose.animation.core.Animatable //Gia tri dong dieu khien bang coroutine
import androidx.compose.animation.core.animateFloatAsState //Gia tri dong toi gia tri moi
import androidx.compose.animation.core.tween //Hieu ung theo thoi gian
import androidx.compose.foundation.BorderStroke //Vien card
import androidx.compose.foundation.background //To nen
import androidx.compose.foundation.layout.Arrangement //Sap xep khoang cach
import androidx.compose.foundation.layout.Box //Vong tron chua icon
import androidx.compose.foundation.layout.Column //Xep doc
import androidx.compose.foundation.layout.ColumnScope //Pham vi noi dung rieng cua card
import androidx.compose.foundation.layout.Row //Xep ngang
import androidx.compose.foundation.layout.Spacer //Khoang trong
import androidx.compose.foundation.layout.fillMaxWidth //Chiem het chieu ngang
import androidx.compose.foundation.layout.height //Chieu cao
import androidx.compose.foundation.layout.padding //Khoang dem
import androidx.compose.foundation.layout.size //Kich thuoc co dinh
import androidx.compose.foundation.layout.width //Chieu rong
import androidx.compose.foundation.shape.CircleShape //Hinh tron
import androidx.compose.foundation.shape.RoundedCornerShape //Hinh bo goc
import androidx.compose.material.icons.Icons //Bo icon Material
import androidx.compose.material.icons.filled.Bluetooth //Icon Bluetooth
import androidx.compose.material.icons.filled.ErrorOutline //Icon goi la
import androidx.compose.material.icons.filled.Lock //Icon o khoa cua goi ma hoa
import androidx.compose.material.icons.filled.Sensors //Icon cam bien
import androidx.compose.material.icons.filled.SensorsOff //Icon cam bien khong hop le
import androidx.compose.material.icons.filled.Thermostat //Icon nhiet ke
import androidx.compose.material.icons.filled.WaterDrop //Icon giot nuoc
import androidx.compose.material3.Card //The Material 3
import androidx.compose.material3.CardDefaults //Mau va do noi mac dinh cua the
import androidx.compose.material3.Icon //Hien icon
import androidx.compose.material3.MaterialTheme //Mau va kieu chu cua theme
import androidx.compose.material3.Surface //Nen bo goc
import androidx.compose.material3.Text //Hien thi chu
import androidx.compose.runtime.Composable //Danh dau ham giao dien
import androidx.compose.runtime.LaunchedEffect //Chay coroutine khi bo dem doi
import androidx.compose.runtime.getValue //Cho phep dung "by" de doc State
import androidx.compose.runtime.remember //Giu gia tri qua cac lan ve lai
import androidx.compose.ui.Alignment //Can chinh
import androidx.compose.ui.Modifier //Bo chinh sua giao dien
import androidx.compose.ui.draw.clip //Cat theo hinh dang
import androidx.compose.ui.graphics.Color //Kieu mau
import androidx.compose.ui.graphics.graphicsLayer //Lam mo va phong to khong ve lai noi dung
import androidx.compose.ui.graphics.vector.ImageVector //Kieu icon
import androidx.compose.ui.res.stringResource //Doc chuoi tu strings.xml
import androidx.compose.ui.text.font.FontFamily //Font monospace cho dia chi MAC
import androidx.compose.ui.text.font.FontWeight //Do dam chu
import androidx.compose.ui.text.style.TextOverflow //Cat chu qua dai bang dau ba cham
import androidx.compose.ui.unit.dp //Don vi kich thuoc
import com.nguyenquoctruong.blesensorscanner.R //Tai nguyen cua app
import com.nguyenquoctruong.blesensorscanner.data.DeviceState //Trang thai thiet bi
import com.nguyenquoctruong.blesensorscanner.data.EncryptedSensorAdvertisement //Goi ma hoa
import com.nguyenquoctruong.blesensorscanner.data.PlainSensorAdvertisement //Goi thuong
import com.nguyenquoctruong.blesensorscanner.data.SensorReading //So do 1 cam bien
import com.nguyenquoctruong.blesensorscanner.data.UnknownSensorAdvertisement //Goi la
import com.nguyenquoctruong.blesensorscanner.ui.theme.BleSensorScannerTheme //Theme cho ban xem truoc
import com.nguyenquoctruong.blesensorscanner.ui.theme.EncryptedAccent //Mau cham cua goi ma hoa
import com.nguyenquoctruong.blesensorscanner.ui.theme.MeasurementMediumStyle //Kieu chu so do tren card
import com.nguyenquoctruong.blesensorscanner.ui.theme.SignalFair //Mau ho phach cua goi la
import com.nguyenquoctruong.blesensorscanner.ui.theme.SignalGood //Mau xanh la cua cham LIVE
import com.nguyenquoctruong.blesensorscanner.ui.theme.TABULAR_FIGURES //Chu so deu nhau
import com.nguyenquoctruong.blesensorscanner.ui.theme.humidityColor //Mau theo do am
import com.nguyenquoctruong.blesensorscanner.ui.theme.temperatureColor //Mau theo nhiet do

private const val FADE_MILLIS = 400 //Thoi gian lam mo khi ngoai vung
private const val OUT_OF_RANGE_ALPHA = 0.45f //Do mo cua card ngoai vung
private const val SPARKLINE_POINTS = 30 //So diem nhiet do tren sparkline

@Composable //Ham giao dien
fun DeviceCard( //Chon kieu card theo loai thiet bi
    device: DeviceState, //Thiet bi can hien
    temperatureHistory: List<Double>, //Nhiet do gan nhat cho sparkline
    nowMillis: Long, //Thoi gian hien tai de tinh Last seen
    onClick: () -> Unit, //Mo man hinh chi tiet
    modifier: Modifier = Modifier //Bo chinh sua tu ben ngoai
){ //Bat dau than ham DeviceCard
    when (val packet = device.latestAdvertisement){ //Goi moi nhat quyet dinh kieu card, nen board doi che do thi card tu doi theo
        is PlainSensorAdvertisement -> SensorDeviceCard(device = device, advertisement = packet, temperatureHistory = temperatureHistory, nowMillis = nowMillis, onClick = onClick, modifier = modifier) //Goi thuong: card co nhiet do va do am
        is EncryptedSensorAdvertisement -> EncryptedDeviceCard(device = device, packet = packet, nowMillis = nowMillis, onClick = onClick, modifier = modifier) //Goi ma hoa: card o khoa
        is UnknownSensorAdvertisement -> UnknownPacketCard(device = device, packet = packet, nowMillis = nowMillis, onClick = onClick, modifier = modifier) //Goi la: khong doan so do
        null -> OtherDeviceCard(device = device, nowMillis = nowMillis, modifier = modifier) //Thiet bi khac: card gon 1 dong
    } //Het when loai goi
} //Het ham DeviceCard

@Composable //Ham giao dien
private fun SensorCardFrame( //Khung card noi bat dung chung cho goi thuong, goi ma hoa va goi la: icon, ten, MAC, nhan trang thai, tin hieu
    device: DeviceState, //Thiet bi can hien
    icon: ImageVector, //Icon theo loai goi
    iconDescription: String, //Mo ta icon
    accentColor: Color, //Mau cua icon
    counter: Long?, //Bo dem de nhay cham LIVE, null neu khong doc duoc
    nowMillis: Long, //Thoi gian hien tai
    onClick: () -> Unit, //Mo man hinh chi tiet
    modifier: Modifier = Modifier, //Bo chinh sua tu ben ngoai
    content: @Composable ColumnScope.() -> Unit //Noi dung rieng cua tung loai goi
){ //Bat dau than ham SensorCardFrame
    val outOfRange = isOutOfRange(device, nowMillis) //Qua 10 s khong thay goi
    val cardAlpha by animateFloatAsState(targetValue = if (outOfRange){ OUT_OF_RANGE_ALPHA } else { 1f }, animationSpec = tween(FADE_MILLIS), label = "cardAlpha") //Mo dan khi ngoai vung
    Card( //The co the bam
        onClick = onClick, //Mo chi tiet
        modifier = modifier.fillMaxWidth().graphicsLayer{ alpha = cardAlpha }, //Lam mo bang lop do hoa
        shape = MaterialTheme.shapes.large, //Bo goc 24 dp
        colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface), //Nen card trang hoac xam toi
        elevation = CardDefaults.cardElevation(defaultElevation = 2.dp) //Noi nhe de noi bat hon card khac
    ){ //Bat dau noi dung Card
        Column(modifier = Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(14.dp)){ //Noi dung xep doc
            Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(12.dp)){ //Hang tren: icon, ten, tin hieu
                IconBadge(icon = icon, description = iconDescription, color = accentColor, badgeSize = 44) //Icon trong vong tron
                Column(modifier = Modifier.weight(1f), verticalArrangement = Arrangement.spacedBy(4.dp)){ //Ten va MAC chiem phan con lai
                    Text(text = device.name ?: stringResource(R.string.unknown_device), style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.Bold, maxLines = 2, overflow = TextOverflow.Ellipsis) //Ten in dam chiem ca dong, toi da 2 dong
                    WrapRow(horizontalSpacing = 8.dp, verticalSpacing = 4.dp){ //MAC va nhan trang thai, tu xuong dong neu chat
                        Text(text = device.address, style = MaterialTheme.typography.bodySmall, fontFamily = FontFamily.Monospace, color = MaterialTheme.colorScheme.onSurfaceVariant, maxLines = 1) //Dia chi MAC
                        if (outOfRange){ //Ngoai vung
                            OutOfRangeLabel() //Nhan Out of range
                        } else if (counter!=null){ //Trong vung va co bo dem
                            LivePill(counter = counter) //Cham LIVE nhap nhay khi co goi moi
                        } //Het if ngoai vung
                    } //Het WrapRow MAC
                } //Het Column ten
                SignalSummary(rssi = device.rssi) //Vach song va dBm
            } //Het Row tren
            content() //Phan rieng cua tung loai goi
        } //Het Column noi dung
    } //Het Card
} //Het ham SensorCardFrame

@Composable //Ham giao dien
fun SensorDeviceCard( //Card noi bat cua Sensor Node phat goi thuong
    device: DeviceState, //Thiet bi can hien
    advertisement: PlainSensorAdvertisement, //Goi thuong moi nhat
    temperatureHistory: List<Double>, //Nhiet do gan nhat cho sparkline
    nowMillis: Long, //Thoi gian hien tai
    onClick: () -> Unit, //Mo man hinh chi tiet
    modifier: Modifier = Modifier //Bo chinh sua tu ben ngoai
){ //Bat dau than ham SensorDeviceCard
    val sparklineAccent = advertisement.primaryReading?.let{ reading -> temperatureColor(reading.temperatureCelsius) } ?: MaterialTheme.colorScheme.outline //Mau sparkline theo nhiet do cam bien uu tien, ca 2 loi thi mau xam
    SensorCardFrame(device = device, icon = Icons.Filled.Sensors, iconDescription = stringResource(R.string.sensor_icon_description), accentColor = MaterialTheme.colorScheme.primary, counter = advertisement.counter.toLong(), nowMillis = nowMillis, onClick = onClick, modifier = modifier){ //Khung card dung chung
        SensorReadingRow(sensorName = stringResource(R.string.sensor_dht22), busName = stringResource(R.string.bus_one_wire), reading = advertisement.dht22) //Hang DHT22 giao tiep 1-Wire
        SensorReadingRow(sensorName = stringResource(R.string.sensor_aht20), busName = stringResource(R.string.bus_i2c), reading = advertisement.aht20) //Hang AHT20 giao tiep I2C
        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(12.dp)){ //Hang duoi: bo dem, thoi gian, sparkline
            Text(text = stringResource(R.string.packet_last_seen, advertisement.counter, secondsSince(device.lastSeenMillis, nowMillis)), style = MaterialTheme.typography.bodySmall.copy(fontFeatureSettings = TABULAR_FIGURES), color = MaterialTheme.colorScheme.onSurfaceVariant, modifier = Modifier.weight(1f)) //Dong Packet so goi va Last seen so giay
            Sparkline(values = temperatureHistory.takeLast(SPARKLINE_POINTS), color = sparklineAccent, modifier = Modifier.width(88.dp).height(28.dp)) //Duong nhiet do 30 diem gan nhat cua cam bien uu tien
        } //Het Row duoi
    } //Het SensorCardFrame
} //Het ham SensorDeviceCard

@Composable //Ham giao dien
fun EncryptedDeviceCard( //Card cua board dang phat goi ma hoa: chi co bo dem va RSSI, khong co o nhiet do va do am
    device: DeviceState, //Thiet bi can hien
    packet: EncryptedSensorAdvertisement, //Goi ma hoa moi nhat
    nowMillis: Long, //Thoi gian hien tai
    onClick: () -> Unit, //Mo man hinh chi tiet
    modifier: Modifier = Modifier //Bo chinh sua tu ben ngoai
){ //Bat dau than ham EncryptedDeviceCard
    SensorCardFrame(device = device, icon = Icons.Filled.Lock, iconDescription = stringResource(R.string.encrypted_packet_title), accentColor = EncryptedAccent, counter = packet.counter, nowMillis = nowMillis, onClick = onClick, modifier = modifier){ //Khung card dung chung voi o khoa
        Surface(shape = RoundedCornerShape(20.dp), color = EncryptedAccent.copy(alpha = 0.12f), modifier = Modifier.fillMaxWidth()){ //Khoi bo dem, cung kieu o so do cua goi thuong
            Column(modifier = Modifier.padding(horizontal = 16.dp, vertical = 12.dp), verticalArrangement = Arrangement.spacedBy(2.dp)){ //Noi dung xep doc
                Text(text = stringResource(R.string.encrypted_packet_title), style = MaterialTheme.typography.titleSmall, fontWeight = FontWeight.Bold, color = MaterialTheme.colorScheme.onSurface) //Encrypted packet
                Text(text = stringResource(R.string.encrypted_packet_subtitle), style = MaterialTheme.typography.bodySmall, color = MaterialTheme.colorScheme.onSurfaceVariant) //AES-CCM, decrypted by the mesh client
                Text(text = stringResource(R.string.label_counter), style = MaterialTheme.typography.labelMedium, color = MaterialTheme.colorScheme.onSurfaceVariant, modifier = Modifier.padding(top = 8.dp)) //Nhan bo dem
                AnimatedNumber(value = packet.counter.toDouble(), text = packet.counter.toString(), style = MeasurementMediumStyle, color = MaterialTheme.colorScheme.onSurface, modifier = Modifier.fillMaxWidth()) //Bo dem lon, cuon khi co goi moi
            } //Het Column
        } //Het Surface
        LastSeenText(device = device, nowMillis = nowMillis) //Thoi gian lan cuoi thay
    } //Het SensorCardFrame
} //Het ham EncryptedDeviceCard

@Composable //Ham giao dien
fun UnknownPacketCard( //Card cua goi company 0xFFFF co dinh dang la
    device: DeviceState, //Thiet bi can hien
    packet: UnknownSensorAdvertisement, //Goi la moi nhat
    nowMillis: Long, //Thoi gian hien tai
    onClick: () -> Unit, //Mo man hinh chi tiet de xem du lieu tho
    modifier: Modifier = Modifier //Bo chinh sua tu ben ngoai
){ //Bat dau than ham UnknownPacketCard
    SensorCardFrame(device = device, icon = Icons.Filled.ErrorOutline, iconDescription = stringResource(R.string.unknown_packet_title), accentColor = SignalFair, counter = null, nowMillis = nowMillis, onClick = onClick, modifier = modifier){ //Khung card dung chung voi icon canh bao
        Column(verticalArrangement = Arrangement.spacedBy(2.dp)){ //Tieu de va giai thich
            Text(text = stringResource(R.string.unknown_packet_title), style = MaterialTheme.typography.titleSmall, fontWeight = FontWeight.Bold) //Unknown Sensor Node packet
            Text(text = stringResource(R.string.unknown_packet_message, packet.header, packet.length), style = MaterialTheme.typography.bodySmall, color = MaterialTheme.colorScheme.onSurfaceVariant) //Header va do dai
        } //Het Column
        LastSeenText(device = device, nowMillis = nowMillis) //Thoi gian lan cuoi thay
    } //Het SensorCardFrame
} //Het ham UnknownPacketCard

@Composable //Ham giao dien
private fun LastSeenText(device: DeviceState, nowMillis: Long){ //Dong Last seen cua card khong co sparkline
    Text(text = stringResource(R.string.last_seen, secondsSince(device.lastSeenMillis, nowMillis)), style = MaterialTheme.typography.bodySmall.copy(fontFeatureSettings = TABULAR_FIGURES), color = MaterialTheme.colorScheme.onSurfaceVariant) //So giay tu lan cuoi nhan goi
} //Het ham LastSeenText

@Composable //Ham giao dien
private fun SensorReadingRow(sensorName: String, busName: String, reading: SensorReading?){ //1 hang cam bien: ten va giao tiep, ben duoi la 2 o so do hoac Not available
    Column(verticalArrangement = Arrangement.spacedBy(6.dp)){ //Nhan va o so do xep doc
        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(6.dp)){ //Ten cam bien va giao tiep
            Text(text = sensorName, style = MaterialTheme.typography.labelLarge, fontWeight = FontWeight.Bold, color = MaterialTheme.colorScheme.onSurface) //Ten cam bien in dam
            Text(text = busName, style = MaterialTheme.typography.labelMedium, color = MaterialTheme.colorScheme.onSurfaceVariant, modifier = Modifier.clip(CircleShape).background(MaterialTheme.colorScheme.surfaceVariant).padding(horizontal = 8.dp, vertical = 1.dp)) //Giao tiep dang vien thuoc nho
        } //Het Row nhan
        if (reading!=null){ //Cam bien hop le
            Row(horizontalArrangement = Arrangement.spacedBy(10.dp)){ //2 o so do canh nhau
                MeasurementTile(icon = Icons.Filled.Thermostat, label = stringResource(R.string.label_temperature), value = reading.temperatureCelsius, valueText = "%.1f".format(reading.temperatureCelsius), unit = stringResource(R.string.unit_celsius), accentColor = temperatureColor(reading.temperatureCelsius), modifier = Modifier.weight(1f)) //O nhiet do
                MeasurementTile(icon = Icons.Filled.WaterDrop, label = stringResource(R.string.label_humidity), value = reading.humidityPercent, valueText = "%.1f".format(reading.humidityPercent), unit = stringResource(R.string.unit_percent), accentColor = humidityColor(reading.humidityPercent), modifier = Modifier.weight(1f)) //O do am
            } //Het Row so do
        } else { //Bit hop le tat
            Surface(shape = RoundedCornerShape(16.dp), color = MaterialTheme.colorScheme.surfaceVariant.copy(alpha = 0.5f), modifier = Modifier.fillMaxWidth()){ //Nen xam nhat thay cho 2 o so do
                Row(modifier = Modifier.padding(horizontal = 12.dp, vertical = 14.dp), verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)){ //Icon va chu
                    Icon(imageVector = Icons.Filled.SensorsOff, contentDescription = stringResource(R.string.sensor_status_missing, sensorName), tint = MaterialTheme.colorScheme.onSurfaceVariant.copy(alpha = 0.7f), modifier = Modifier.size(18.dp)) //Icon mat cam bien
                    Text(text = stringResource(R.string.sensor_not_available), style = MaterialTheme.typography.bodyMedium, color = MaterialTheme.colorScheme.onSurfaceVariant.copy(alpha = 0.7f)) //Not available mau nhat
                } //Het Row
            } //Het Surface
        } //Het if hop le
    } //Het Column
} //Het ham SensorReadingRow

@Composable //Ham giao dien
fun OtherDeviceCard(device: DeviceState, nowMillis: Long, modifier: Modifier = Modifier){ //Card gon 1 dong cho thiet bi BLE khac
    val outOfRange = isOutOfRange(device, nowMillis) //Qua 10 s khong thay goi
    val cardAlpha by animateFloatAsState(targetValue = if (outOfRange){ OUT_OF_RANGE_ALPHA } else { 1f }, animationSpec = tween(FADE_MILLIS), label = "cardAlpha") //Mo dan khi ngoai vung
    Card( //The khong bam duoc
        modifier = modifier.fillMaxWidth().graphicsLayer{ alpha = cardAlpha }, //Lam mo bang lop do hoa
        shape = MaterialTheme.shapes.large, //Bo goc 24 dp
        colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface), //Nen card
        border = BorderStroke(1.dp, MaterialTheme.colorScheme.outlineVariant) //Vien mong thay cho do noi
    ){ //Bat dau noi dung Card
        Row(modifier = Modifier.padding(horizontal = 16.dp, vertical = 12.dp), verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(12.dp)){ //1 dong
            IconBadge(icon = Icons.Filled.Bluetooth, description = stringResource(R.string.bluetooth_icon_description), color = MaterialTheme.colorScheme.onSurfaceVariant, badgeSize = 36) //Icon Bluetooth
            Column(modifier = Modifier.weight(1f), verticalArrangement = Arrangement.spacedBy(2.dp)){ //Ten, MAC va nhan ngoai vung xep doc de khong chen nhau
                Text(text = device.name ?: stringResource(R.string.unknown_device_long), style = MaterialTheme.typography.titleSmall, maxLines = 1, overflow = TextOverflow.Ellipsis) //Ten hoac Unknown device
                Text(text = device.address, style = MaterialTheme.typography.bodySmall, fontFamily = FontFamily.Monospace, color = MaterialTheme.colorScheme.onSurfaceVariant, maxLines = 1) //Dia chi MAC 1 dong
                if (outOfRange){ //Ngoai vung
                    OutOfRangeLabel() //Nhan Out of range nam duoi MAC
                } //Het if ngoai vung
            } //Het Column ten
            SignalSummary(rssi = device.rssi) //Vach song va dBm
        } //Het Row
    } //Het Card
} //Het ham OtherDeviceCard

@Composable //Ham giao dien
fun IconBadge(icon: ImageVector, description: String, color: Color, badgeSize: Int){ //Icon trong vong tron mau nhat
    Box(modifier = Modifier.size(badgeSize.dp).clip(CircleShape).background(color.copy(alpha = 0.12f)), contentAlignment = Alignment.Center){ //Vong tron
        Icon(imageVector = icon, contentDescription = description, tint = color, modifier = Modifier.size((badgeSize*0.55f).dp)) //Icon chiem hon nua vong tron
    } //Het Box
} //Het ham IconBadge

@Composable //Ham giao dien
private fun SignalSummary(rssi: Int){ //Vach song kem so dBm
    Column(horizontalAlignment = Alignment.End, verticalArrangement = Arrangement.spacedBy(2.dp)){ //Xep doc can phai
        SignalBars(rssi = rssi) //4 vach song to mau
        Text(text = stringResource(R.string.rssi_value, rssi), style = MaterialTheme.typography.labelMedium.copy(fontFeatureSettings = TABULAR_FIGURES), color = MaterialTheme.colorScheme.onSurfaceVariant) //So dBm
    } //Het Column
} //Het ham SignalSummary

@Composable //Ham giao dien
private fun MeasurementTile( //O so do: icon, nhan, gia tri lon, don vi nho
    icon: ImageVector, //Icon dai luong
    label: String, //Ten dai luong
    value: Double, //Gia tri de chon huong cuon so
    valueText: String, //So da dinh dang
    unit: String, //Don vi
    accentColor: Color, //Mau theo gia tri
    modifier: Modifier = Modifier //Bo chinh sua tu ben ngoai
){ //Bat dau than ham MeasurementTile
    Surface(modifier = modifier, shape = RoundedCornerShape(20.dp), color = accentColor.copy(alpha = 0.12f)){ //Nen to nhat theo mau gia tri
        Column(modifier = Modifier.padding(horizontal = 12.dp, vertical = 10.dp)){ //Noi dung xep doc
            Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(6.dp)){ //Icon va nhan
                Icon(imageVector = icon, contentDescription = label, tint = accentColor, modifier = Modifier.size(18.dp)) //Icon to mau
                Text(text = label, style = MaterialTheme.typography.labelMedium, color = MaterialTheme.colorScheme.onSurfaceVariant, maxLines = 1, overflow = TextOverflow.Ellipsis) //Nhan nho
            } //Het Row nhan
            Row(verticalAlignment = Alignment.Bottom){ //So va don vi
                AnimatedNumber(value = value, text = valueText, style = MeasurementMediumStyle, color = MaterialTheme.colorScheme.onSurface, modifier = Modifier.weight(1f, fill = false)) //So lon cuon khi doi
                Text(text = unit, style = MaterialTheme.typography.titleMedium, color = MaterialTheme.colorScheme.onSurfaceVariant, modifier = Modifier.padding(start = 2.dp, bottom = 6.dp)) //Don vi nho sat ben
            } //Het Row so
        } //Het Column
    } //Het Surface
} //Het ham MeasurementTile

@Composable //Ham giao dien
private fun LivePill(counter: Long){ //Nhan LIVE co cham nhap nhay moi khi bo dem doi
    val pulse = remember{ Animatable(0f) } //Do sang cua lan nhap nhay, 1 la sang nhat
    LaunchedEffect(counter){ //Chay lai moi khi co goi du lieu moi
        pulse.snapTo(1f) //Sang ngay
        pulse.animateTo(0f, animationSpec = tween(durationMillis = 900)) //Mo dan trong 0.9 s
    } //Het LaunchedEffect
    Row( //Vien thuoc chua cham va chu
        modifier = Modifier.clip(CircleShape).background(SignalGood.copy(alpha = 0.12f)).padding(horizontal = 8.dp, vertical = 2.dp), //Nen xanh la nhat dang vien thuoc
        verticalAlignment = Alignment.CenterVertically, //Can giua theo chieu doc
        horizontalArrangement = Arrangement.spacedBy(4.dp) //Khoang cach cham va chu
    ){ //Bat dau noi dung Row
        Box(modifier = Modifier.size(8.dp).graphicsLayer{ val scale = 1f + 0.5f*pulse.value; scaleX = scale; scaleY = scale; alpha = 0.45f + 0.55f*pulse.value }.clip(CircleShape).background(SignalGood)) //Cham phong to va sang len khi co goi moi
        Text(text = stringResource(R.string.live_label), style = MaterialTheme.typography.labelSmall, fontWeight = FontWeight.Bold, color = SignalGood) //Chu LIVE
    } //Het Row
} //Het ham LivePill

@Composable //Ham giao dien
fun OutOfRangeLabel(){ //Nhan Out of range mau loi
    Text( //Chu nhan
        text = stringResource(R.string.out_of_range), //Out of range
        style = MaterialTheme.typography.labelSmall, //Chu nho
        fontWeight = FontWeight.Bold, //Dam
        color = MaterialTheme.colorScheme.onErrorContainer, //Mau chu tren nen loi
        maxLines = 1, //1 dong
        modifier = Modifier.clip(CircleShape).background(MaterialTheme.colorScheme.errorContainer).padding(horizontal = 8.dp, vertical = 2.dp) //Nen vien thuoc
    ) //Het Text
} //Het ham OutOfRangeLabel

@LightDarkPreviews //Xem truoc sang va toi
@Composable //Ham giao dien
private fun DeviceCardPreview(){ //Ban xem truoc card Sensor Node, card thiet bi khac va card ngoai vung
    BleSensorScannerTheme{ //Theme cua app
        Surface(color = MaterialTheme.colorScheme.background){ //Nen man hinh
            Column(modifier = Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(12.dp)){ //Xep doc
                val history = sampleSensorHistory().mapNotNull{ point -> point.primaryTemperatureCelsius } //Nhiet do mau cho sparkline
                DeviceCard(device = sampleSensorDevice(), temperatureHistory = history, nowMillis = PREVIEW_NOW_MILLIS, onClick = {}) //Card Sensor Node ca 2 cam bien hop le
                DeviceCard(device = sampleSensorDevice(aht20Valid = false), temperatureHistory = history, nowMillis = PREVIEW_NOW_MILLIS, onClick = {}) //Card Sensor Node AHT20 mat ket noi
                DeviceCard(device = sampleEncryptedDevice(), temperatureHistory = history, nowMillis = PREVIEW_NOW_MILLIS, onClick = {}) //Card goi ma hoa
                DeviceCard(device = sampleUnknownPacketDevice(), temperatureHistory = history, nowMillis = PREVIEW_NOW_MILLIS, onClick = {}) //Card goi la
                OtherDeviceCard(device = sampleOtherDevice("5A:21:9C:44:10:7F", null, -71), nowMillis = PREVIEW_NOW_MILLIS) //Card thiet bi khac
                OtherDeviceCard(device = sampleOtherDevice("F0:99:B6:2E:01:C3", "Mi Band 7", -86, PREVIEW_NOW_MILLIS - 15_000L), nowMillis = PREVIEW_NOW_MILLIS) //Card ngoai vung
                Spacer(modifier = Modifier.height(4.dp)) //Le duoi
            } //Het Column
        } //Het Surface
    } //Het theme
} //Het ham DeviceCardPreview
