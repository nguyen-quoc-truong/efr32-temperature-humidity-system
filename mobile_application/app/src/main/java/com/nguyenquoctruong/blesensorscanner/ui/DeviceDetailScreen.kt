package com.nguyenquoctruong.blesensorscanner.ui //Goi chua giao dien Compose

import android.content.ClipData //Du lieu dua vao clipboard
import android.content.ClipboardManager //Dich vu clipboard cua he thong
import androidx.compose.animation.Crossfade //Chuyen do thi co hieu ung mo dan
import androidx.compose.foundation.BorderStroke //Vien o AD structure
import androidx.compose.foundation.background //To nen nhan
import androidx.compose.foundation.layout.Arrangement //Sap xep khoang cach
import androidx.compose.foundation.layout.Box //Xep chong noi dung va Snackbar trong bottom sheet
import androidx.compose.foundation.layout.Column //Xep doc
import androidx.compose.foundation.layout.Row //Xep ngang
import androidx.compose.foundation.layout.Spacer //Khoang trong
import androidx.compose.foundation.layout.fillMaxSize //Chiem toan bo
import androidx.compose.foundation.layout.fillMaxWidth //Chiem het chieu ngang
import androidx.compose.foundation.layout.heightIn //Chieu cao toi thieu
import androidx.compose.foundation.layout.padding //Khoang dem
import androidx.compose.foundation.layout.size //Kich thuoc co dinh
import androidx.compose.foundation.layout.width //Chieu rong co dinh
import androidx.compose.foundation.rememberScrollState //Trang thai cuon
import androidx.compose.foundation.shape.CircleShape //Hinh vien thuoc
import androidx.compose.foundation.text.selection.SelectionContainer //Cho phep chon va copy chu
import androidx.compose.foundation.verticalScroll //Cho phep cuon doc
import androidx.compose.material.icons.Icons //Bo icon Material
import androidx.compose.material.icons.automirrored.filled.ArrowBack //Mui ten quay lai
import androidx.compose.material.icons.automirrored.filled.BluetoothSearching //Icon lan cuoi thay
import androidx.compose.material.icons.automirrored.filled.CompareArrows //Icon so sanh 2 cam bien
import androidx.compose.material.icons.automirrored.filled.ShowChart //Icon do thi
import androidx.compose.material.icons.filled.CheckCircle //Icon goi moi
import androidx.compose.material.icons.filled.Code //Icon du lieu tho
import androidx.compose.material.icons.filled.ContentCopy //Icon copy
import androidx.compose.material.icons.filled.Download //Icon xuat CSV
import androidx.compose.material.icons.filled.ErrorOutline //Icon goi mat
import androidx.compose.material.icons.filled.Percent //Icon ti le mat goi
import androidx.compose.material.icons.filled.Refresh //Icon reset thong ke
import androidx.compose.material.icons.filled.Sensors //Icon so lan nhan quang ba
import androidx.compose.material.icons.filled.SensorsOff //Icon cam bien khong hop le
import androidx.compose.material.icons.filled.SignalCellularAlt //Icon RSSI
import androidx.compose.material.icons.filled.Tag //Icon bo dem goi
import androidx.compose.material.icons.filled.Thermostat //Icon nhiet do
import androidx.compose.material.icons.filled.Timer //Icon khoang thoi gian
import androidx.compose.material.icons.filled.WaterDrop //Icon do am
import androidx.compose.material3.Card //The Material 3
import androidx.compose.material3.CardDefaults //Mau mac dinh cua the
import androidx.compose.material3.ExperimentalMaterial3Api //TopAppBar, bottom sheet, tooltip con danh dau thu nghiem
import androidx.compose.material3.FilledTonalButton //Nut tong mau nhat
import androidx.compose.material3.Icon //Hien bieu tuong
import androidx.compose.material3.IconButton //Nut bieu tuong
import androidx.compose.material3.MaterialTheme //Mau va kieu chu cua theme
import androidx.compose.material3.ModalBottomSheet //Bang truot tu duoi len
import androidx.compose.material3.PlainTooltip //Tooltip don gian
import androidx.compose.material3.Scaffold //Khung man hinh
import androidx.compose.material3.SegmentedButton //Nut phan doan
import androidx.compose.material3.SegmentedButtonDefaults //Hinh dang nut phan doan
import androidx.compose.material3.SingleChoiceSegmentedButtonRow //Hang nut phan doan chon 1
import androidx.compose.material3.SnackbarHost //Noi hien Snackbar
import androidx.compose.material3.SnackbarHostState //Trang thai Snackbar
import androidx.compose.material3.Surface //Nen bo goc
import androidx.compose.material3.Text //Hien thi chu
import androidx.compose.material3.TooltipBox //Khung hien tooltip khi nhan giu
import androidx.compose.material3.TooltipDefaults //Vi tri tooltip mac dinh
import androidx.compose.material3.TopAppBar //Thanh tieu de
import androidx.compose.material3.TopAppBarDefaults //Cau hinh thanh tieu de
import androidx.compose.material3.rememberModalBottomSheetState //Trang thai bottom sheet
import androidx.compose.material3.rememberTooltipState //Trang thai tooltip
import androidx.compose.runtime.Composable //Danh dau ham giao dien
import androidx.compose.runtime.collectAsState //Doi StateFlow thanh State
import androidx.compose.runtime.getValue //Cho phep dung "by" de doc State
import androidx.compose.runtime.mutableIntStateOf //State kieu Int
import androidx.compose.runtime.mutableStateOf //Tao State
import androidx.compose.runtime.remember //Giu gia tri qua cac lan ve lai
import androidx.compose.runtime.rememberCoroutineScope //Pham vi coroutine de hien Snackbar
import androidx.compose.runtime.saveable.rememberSaveable //Giu gia tri qua xoay man hinh
import androidx.compose.runtime.setValue //Cho phep dung "by" de ghi State
import androidx.compose.ui.Alignment //Can chinh
import androidx.compose.ui.Modifier //Bo chinh sua giao dien
import androidx.compose.ui.graphics.Color //Kieu mau
import androidx.compose.ui.graphics.vector.ImageVector //Kieu icon
import androidx.compose.ui.platform.LocalView //View de goi rung cua he thong
import androidx.compose.ui.input.nestedscroll.nestedScroll //Noi thao tac cuon voi thanh tieu de
import androidx.compose.ui.platform.LocalContext //Ngu canh de copy va chia se
import androidx.compose.ui.res.pluralStringResource //Doc chuoi so it so nhieu
import androidx.compose.ui.res.stringResource //Doc chuoi tu strings.xml
import androidx.compose.ui.text.AnnotatedString //Chu nhieu mau
import androidx.compose.ui.text.SpanStyle //Kieu cho tung doan chu
import androidx.compose.ui.text.font.FontFamily //Font monospace cho hex
import androidx.compose.ui.text.font.FontWeight //Do dam chu
import androidx.compose.ui.text.style.TextOverflow //Cat chu qua dai bang dau ba cham
import androidx.compose.ui.unit.dp //Don vi kich thuoc
import androidx.compose.ui.unit.sp //Don vi co chu
import com.nguyenquoctruong.blesensorscanner.R //Tai nguyen cua app
import com.nguyenquoctruong.blesensorscanner.data.ADVERTISING_TYPE_COMPLETE_LOCAL_NAME //Loai AD ten day du
import com.nguyenquoctruong.blesensorscanner.data.ADVERTISING_TYPE_FLAGS //Loai AD Flags
import com.nguyenquoctruong.blesensorscanner.data.ADVERTISING_TYPE_MANUFACTURER_SPECIFIC_DATA //Loai AD nha san xuat
import com.nguyenquoctruong.blesensorscanner.data.ADVERTISING_TYPE_SHORTENED_LOCAL_NAME //Loai AD ten rut gon
import com.nguyenquoctruong.blesensorscanner.data.ADVERTISING_TYPE_TRANSMIT_POWER_LEVEL //Loai AD cong suat phat
import com.nguyenquoctruong.blesensorscanner.data.AdvertisingStructure //Mot AD structure
import com.nguyenquoctruong.blesensorscanner.data.CsvExporter //Xuat CSV
import com.nguyenquoctruong.blesensorscanner.data.DeviceState //Trang thai thiet bi
import com.nguyenquoctruong.blesensorscanner.data.EncryptedSensorAdvertisement //Goi ma hoa
import com.nguyenquoctruong.blesensorscanner.data.PlainSensorAdvertisement //Goi thuong
import com.nguyenquoctruong.blesensorscanner.data.SensorAdvertisement //Kieu chung cua goi Sensor Node
import com.nguyenquoctruong.blesensorscanner.data.SensorAdvertisementParser //Bo giai ma du lieu cam bien
import com.nguyenquoctruong.blesensorscanner.data.SensorHistoryPoint //Diem lich su cam bien
import com.nguyenquoctruong.blesensorscanner.data.SensorStatistics //Thong ke 1 cam bien
import com.nguyenquoctruong.blesensorscanner.data.UnknownSensorAdvertisement //Goi la
import com.nguyenquoctruong.blesensorscanner.data.manufacturerDataFromStructures //Lay du lieu nha san xuat tu structure
import com.nguyenquoctruong.blesensorscanner.data.parseAdvertisingStructures //Tach AD structure
import com.nguyenquoctruong.blesensorscanner.data.toHexString //Doi sang chuoi hex
import com.nguyenquoctruong.blesensorscanner.data.trimAdvertisingPadding //Cat byte 0 dem o cuoi
import com.nguyenquoctruong.blesensorscanner.ui.components.ArcGauge //Dong ho vong cung
import com.nguyenquoctruong.blesensorscanner.ui.components.HUMIDITY_GAUGE_MAXIMUM //Cuoi thang do am
import com.nguyenquoctruong.blesensorscanner.ui.components.HUMIDITY_GAUGE_MINIMUM //Dau thang do am
import com.nguyenquoctruong.blesensorscanner.ui.components.IllustratedMessage //Hinh minh hoa
import com.nguyenquoctruong.blesensorscanner.ui.components.StatisticGrid //Luoi o thong ke
import com.nguyenquoctruong.blesensorscanner.ui.components.StatisticItem //Du lieu o thong ke
import com.nguyenquoctruong.blesensorscanner.ui.components.WrapRow //Hang tu xuong dong
import com.nguyenquoctruong.blesensorscanner.ui.components.TEMPERATURE_GAUGE_MAXIMUM //Cuoi thang nhiet do
import com.nguyenquoctruong.blesensorscanner.ui.components.TEMPERATURE_GAUGE_MINIMUM //Dau thang nhiet do
import com.nguyenquoctruong.blesensorscanner.ui.components.humidityGradient //Gradient do am
import com.nguyenquoctruong.blesensorscanner.ui.components.performLightHaptic //Rung nhe
import com.nguyenquoctruong.blesensorscanner.ui.components.rememberNowMillis //Dong ho moi giay
import com.nguyenquoctruong.blesensorscanner.ui.components.secondsSince //So giay tu lan cuoi thay
import com.nguyenquoctruong.blesensorscanner.ui.components.temperatureGradient //Gradient nhiet do
import com.nguyenquoctruong.blesensorscanner.ui.theme.ChartHumidity //Mau duong do am
import com.nguyenquoctruong.blesensorscanner.ui.theme.ChartTemperature //Mau duong nhiet do
import com.nguyenquoctruong.blesensorscanner.ui.theme.SignalGood //Mau xanh cua cam bien OK
import com.nguyenquoctruong.blesensorscanner.ui.theme.StructureColors //Mau to tung AD structure
import com.nguyenquoctruong.blesensorscanner.ui.theme.humidityColor //Mau theo do am
import com.nguyenquoctruong.blesensorscanner.ui.theme.packetLossColor //Mau theo ti le mat goi
import com.nguyenquoctruong.blesensorscanner.ui.theme.rssiColor //Mau theo RSSI
import com.nguyenquoctruong.blesensorscanner.ui.theme.temperatureColor //Mau theo nhiet do
import kotlinx.coroutines.launch //Chay coroutine moi
import java.io.IOException //Loi ghi file
import java.time.Instant //Moc thoi gian
import java.time.ZoneId //Mui gio cua may
import java.time.format.DateTimeFormatter //Dinh dang gio phut giay

private val SINCE_FORMATTER: DateTimeFormatter = DateTimeFormatter.ofPattern("HH:mm:ss") //Dinh dang moc bat dau thong ke
private const val FLAGS_GENERAL_DISCOVERABLE = 0x06 //Gia tri Flags firmware dat
private const val CHART_SENSOR = 0 //Chi so nut do thi nhiet do va do am
private const val CHART_RSSI = 1 //Chi so nut do thi RSSI

@OptIn(ExperimentalMaterial3Api::class) //Cho phep dung TopAppBar
@Composable //Ham giao dien
fun DeviceDetailScreen( //Man hinh chi tiet 1 Sensor Node
    viewModel: ScannerViewModel, //Nguon du lieu
    address: String, //Dia chi MAC cua thiet bi dang xem
    snackbarHostState: SnackbarHostState, //Noi hien thong bao
    onBack: () -> Unit, //Quay lai danh sach
    modifier: Modifier = Modifier //Bo chinh sua tu ben ngoai
){ //Bat dau than ham DeviceDetailScreen
    val context = LocalContext.current //Ngu canh de chia se file
    val view = LocalView.current //View de goi rung
    val coroutineScope = rememberCoroutineScope() //Pham vi coroutine de hien Snackbar
    val devices by viewModel.devices.collectAsState() //Danh sach thiet bi, doi moi lan co goi moi
    val device = devices.firstOrNull{ item -> item.address==address } //Thiet bi dang xem
    val sensorHistory = remember(device){ viewModel.sensorHistory(address) } //Lich su cam bien, lay lai khi thiet bi cap nhat
    val rssiHistory = remember(device){ viewModel.rssiHistory(address) } //Lich su RSSI, lay lai khi thiet bi cap nhat
    val rssiPoints = remember(rssiHistory){ rssiHistory.map{ point -> point.timeMillis to point.rssi } } //Thoi gian va RSSI cho do thi
    val nowMillis = rememberNowMillis() //Dong ho moi giay cho o Last seen
    var showRawData by rememberSaveable{ mutableStateOf(false) } //Dang mo bottom sheet du lieu tho
    var selectedChart by rememberSaveable{ mutableIntStateOf(CHART_SENSOR) } //Do thi dang chon
    val exportFailedFormat = stringResource(R.string.message_export_failed) //Doc truoc chuoi vi trong onClick khong goi duoc stringResource
    val exportEmptyMessage = stringResource(R.string.message_export_empty) //Thong bao chua co du lieu
    val exportReadyMessage = stringResource(R.string.message_export_ready) //Thong bao xuat thanh cong
    val chooserTitle = stringResource(R.string.export_chooser_title) //Tieu de hop chon app
    val scrollBehavior = TopAppBarDefaults.pinnedScrollBehavior() //Thanh tieu de doi mau khi cuon

    val exportCsv: () -> Unit = { //Xuat CSV va mo hop chia se
        val history = viewModel.sensorHistory(address) //Lich su so do moi nhat
        val encryptedHistory = viewModel.encryptedHistory(address) //Lich su goi ma hoa moi nhat
        if ((history.isEmpty()) && (encryptedHistory.isEmpty())){ //Chua co du lieu
            coroutineScope.launch{ snackbarHostState.showSnackbar(exportEmptyMessage) } //Bao chua co du lieu
        } else { //Co du lieu
            try { //Ghi file co the loi
                val file = CsvExporter.writeCsvFile(context, history, encryptedHistory) //Ghi file vao cacheDir/exports
                CsvExporter.shareFile(context, file, chooserTitle) //Mo hop chia se
                performLightHaptic(view, success = true) //Rung xac nhan khi xuat thanh cong
                coroutineScope.launch{ snackbarHostState.showSnackbar(exportReadyMessage) } //Bao thanh cong
            } catch (exception: IOException){ //Loi ghi file
                coroutineScope.launch{ snackbarHostState.showSnackbar(String.format(exportFailedFormat, exception.message ?: "")) } //Bao loi
            } //Het try ghi file
        } //Het if co du lieu
    } //Het lambda exportCsv

    Scaffold( //Khung man hinh
        modifier = modifier.fillMaxSize().nestedScroll(scrollBehavior.nestedScrollConnection), //Cuon noi dung se doi mau thanh tieu de
        containerColor = MaterialTheme.colorScheme.background, //Nen man hinh
        topBar = { //Thanh tieu de
            TopAppBar( //Thanh tieu de Material 3
                title = { //Tieu de 2 dong: ten va MAC
                    Column{ //Xep doc
                        Text(text = device?.name ?: stringResource(R.string.unknown_device), maxLines = 1, overflow = TextOverflow.Ellipsis) //Ten thiet bi
                        Text(text = address, style = MaterialTheme.typography.bodySmall, fontFamily = FontFamily.Monospace, color = MaterialTheme.colorScheme.onSurfaceVariant) //Dia chi MAC
                    } //Het Column tieu de
                }, //Het title
                navigationIcon = { //Nut ben trai
                    IconButton(onClick = onBack){ //Nut quay lai
                        Icon(imageVector = Icons.AutoMirrored.Filled.ArrowBack, contentDescription = stringResource(R.string.back_description)) //Mui ten
                    } //Het IconButton
                }, //Het navigationIcon
                actions = { //Nut ben phai
                    TooltipIconButton(icon = Icons.Filled.Refresh, description = stringResource(R.string.button_reset_statistics), onClick = { viewModel.resetStatistics(address) }) //Reset thong ke
                    TooltipIconButton(icon = Icons.Filled.Download, description = stringResource(R.string.button_export_csv), onClick = exportCsv) //Xuat CSV
                }, //Het actions
                colors = TopAppBarDefaults.topAppBarColors(containerColor = MaterialTheme.colorScheme.background, scrolledContainerColor = MaterialTheme.colorScheme.surface), //Trong suot theo nen, khi cuon doi mau
                scrollBehavior = scrollBehavior //Gan hanh vi cuon
            ) //Het TopAppBar
        }, //Het topBar
        snackbarHost = { SnackbarHost(hostState = snackbarHostState) } //Noi hien Snackbar
    ){ innerPadding -> //Khoang dem tranh thanh tieu de va thanh dieu huong
        Column( //Noi dung cuon doc
            modifier = Modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(innerPadding).padding(16.dp), //Dem insets roi them le 16 dp
            verticalArrangement = Arrangement.spacedBy(12.dp) //Cach deu cac the 12 dp
        ){ //Bat dau noi dung Column
            if (device==null){ //Thiet bi da bi xoa (vi du vua bam Start scan)
                IllustratedMessage(icon = Icons.Filled.ErrorOutline, iconDescription = stringResource(R.string.device_not_available), title = stringResource(R.string.device_not_available), message = stringResource(R.string.empty_list_hint), modifier = Modifier.padding(top = 48.dp)) //Thong bao
                return@Column //Khong ve gi them
            } //Het if khong co thiet bi
            when (val packet = device.latestAdvertisement){ //Noi dung theo loai goi moi nhat
                is EncryptedSensorAdvertisement -> EncryptedPacketDetail(device = device, packet = packet, rssiHistory = rssiPoints, nowMillis = nowMillis) //Goi ma hoa: bo dem, canh bao va hex, khong co do thi nhiet do
                is UnknownSensorAdvertisement -> UnknownPacketDetail(device = device, packet = packet, rssiHistory = rssiPoints, nowMillis = nowMillis) //Goi la: chi co RSSI va du lieu tho
                else -> { //Goi thuong
                    GaugeRow(device = device) //2 gauge nhiet do va do am
                    StatisticGrid( //RSSI va bo dem hien tai
                        items = listOf( //2 o
                            StatisticItem(Icons.Filled.SignalCellularAlt, stringResource(R.string.label_rssi), stringResource(R.string.rssi_value, device.rssi), rssiColor(device.rssi)), //RSSI to mau theo muc
                            StatisticItem(Icons.Filled.Tag, stringResource(R.string.label_counter), device.plainAdvertisement?.counter?.let{ counter -> "#$counter" } ?: stringResource(R.string.not_available), MaterialTheme.colorScheme.primary) //Bo dem goi
                        ) //Het listOf
                    ) //Het StatisticGrid
                    HistoryCard( //Do thi lich su
                        selectedChart = selectedChart, //Do thi dang chon
                        onSelectChart = { chart -> selectedChart = chart }, //Doi do thi
                        sensorHistory = sensorHistory, //Lich su 2 cam bien
                        rssiHistory = rssiPoints //Thoi gian, RSSI
                    ) //Het HistoryCard
                    ComparisonCard(device = device) //The so sanh DHT22 va AHT20
                    StatisticsCard(device = device, nowMillis = nowMillis) //The thong ke
                } //Het nhanh goi thuong
            } //Het when loai goi
            FilledTonalButton(onClick = { showRawData = true }, modifier = Modifier.fillMaxWidth().heightIn(min = 52.dp), shape = MaterialTheme.shapes.medium){ //Nut mo du lieu tho
                Icon(imageVector = Icons.Filled.Code, contentDescription = stringResource(R.string.button_raw_data), modifier = Modifier.size(20.dp)) //Icon ma
                Spacer(modifier = Modifier.width(8.dp)) //Cach icon va chu
                Text(text = stringResource(R.string.button_raw_data), style = MaterialTheme.typography.titleSmall) //Chu tren nut
            } //Het FilledTonalButton
        } //Het Column noi dung
    } //Het Scaffold

    if ((showRawData) && (device!=null)){ //Dang mo du lieu tho
        RawDataSheet(device = device, onDismiss = { showRawData = false }) //Bottom sheet du lieu tho
    } //Het if mo du lieu tho
} //Het ham DeviceDetailScreen

@OptIn(ExperimentalMaterial3Api::class) //Cho phep dung TooltipBox
@Composable //Ham giao dien
private fun TooltipIconButton(icon: ImageVector, description: String, onClick: () -> Unit){ //Nut icon co tooltip khi nhan giu
    TooltipBox( //Khung tooltip
        positionProvider = TooltipDefaults.rememberPlainTooltipPositionProvider(), //Vi tri tooltip tren nut
        tooltip = { PlainTooltip{ Text(text = description) } }, //Noi dung tooltip
        state = rememberTooltipState() //Trang thai hien an
    ){ //Noi dung duoc gan tooltip
        IconButton(onClick = onClick){ //Nut 48 dp
            Icon(imageVector = icon, contentDescription = description) //Icon kem mo ta
        } //Het IconButton
    } //Het TooltipBox
} //Het ham TooltipIconButton

@Composable //Ham giao dien
fun DashboardCard(modifier: Modifier = Modifier, content: @Composable () -> Unit){ //Card bo goc lon dung chung tren man hinh chi tiet
    Card(modifier = modifier.fillMaxWidth(), shape = MaterialTheme.shapes.large, colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface), elevation = CardDefaults.cardElevation(defaultElevation = 1.dp)){ //Nen card, noi nhe
        content() //Noi dung
    } //Het Card
} //Het ham DashboardCard

@Composable //Ham giao dien
private fun GaugeRow(device: DeviceState){ //2 gauge, uu tien DHT22, loi thi lay AHT20
    val advertisement = device.plainAdvertisement //Du lieu cam bien moi nhat
    val useDht22 = advertisement?.dht22!=null //DHT22 hop le thi uu tien DHT22
    val reading = advertisement?.primaryReading //So do cua cam bien nguon
    val statistics = if (useDht22){ device.dht22Statistics } else { device.aht20Statistics } //Thong ke min max cua cam bien nguon
    val sourceName = stringResource(if (useDht22){ R.string.sensor_dht22 } else { R.string.sensor_aht20 }) //Ten cam bien nguon hien duoi gauge
    val notAvailable = "--" //Chu khi chua co du lieu
    Row(horizontalArrangement = Arrangement.spacedBy(12.dp)){ //Xep ngang
        DashboardCard(modifier = Modifier.weight(1f)){ //Card nhiet do
            ArcGauge( //Gauge nhiet do
                value = reading?.temperatureCelsius, //Gia tri, null khi ca 2 cam bien loi
                minimum = TEMPERATURE_GAUGE_MINIMUM, //-10 do C
                maximum = TEMPERATURE_GAUGE_MAXIMUM, //50 do C
                valueText = reading?.let{ data -> "%.1f".format(data.temperatureCelsius) } ?: notAvailable, //So da dinh dang
                unit = stringResource(R.string.unit_celsius), //Don vi
                label = stringResource(R.string.label_temperature_source, sourceName), //Ten kem cam bien nguon
                icon = Icons.Filled.Thermostat, //Icon nhiet ke
                gradientColors = temperatureGradient(), //Gradient xanh lam toi do
                accentColor = temperatureColor(reading?.temperatureCelsius ?: 25.0), //Mau theo nhiet do hien tai
                footer = if (statistics.count>0){ stringResource(R.string.gauge_min_max, statistics.temperatureMinimumTenths/10.0, statistics.temperatureMaximumTenths/10.0) } else { null }, //Min Max
                modifier = Modifier.padding(12.dp) //Le trong card
            ) //Het ArcGauge nhiet do
        } //Het card nhiet do
        DashboardCard(modifier = Modifier.weight(1f)){ //Card do am
            ArcGauge( //Gauge do am
                value = reading?.humidityPercent, //Gia tri, null khi ca 2 cam bien loi
                minimum = HUMIDITY_GAUGE_MINIMUM, //0 %
                maximum = HUMIDITY_GAUGE_MAXIMUM, //100 %
                valueText = reading?.let{ data -> "%.1f".format(data.humidityPercent) } ?: notAvailable, //So da dinh dang
                unit = stringResource(R.string.unit_percent), //Don vi
                label = stringResource(R.string.label_humidity_source, sourceName), //Ten kem cam bien nguon
                icon = Icons.Filled.WaterDrop, //Icon giot nuoc
                gradientColors = humidityGradient(), //Gradient xanh nuoc bien
                accentColor = humidityColor(reading?.humidityPercent ?: 50.0), //Mau theo do am hien tai
                footer = if (statistics.count>0){ stringResource(R.string.gauge_min_max, statistics.humidityMinimumTenths/10.0, statistics.humidityMaximumTenths/10.0) } else { null }, //Min Max
                modifier = Modifier.padding(12.dp) //Le trong card
            ) //Het ArcGauge do am
        } //Het card do am
    } //Het Row
} //Het ham GaugeRow

@OptIn(ExperimentalMaterial3Api::class) //Cho phep dung SegmentedButton
@Composable //Ham giao dien
private fun HistoryCard( //Card do thi co nut chon loai do thi
    selectedChart: Int, //Do thi dang chon
    onSelectChart: (Int) -> Unit, //Doi do thi
    sensorHistory: List<SensorHistoryPoint>, //Lich su 2 cam bien
    rssiHistory: List<Pair<Long, Int>> //Thoi gian, RSSI
){ //Bat dau than ham HistoryCard
    val sensorSeries = sensorHistorySeries(sensorHistory) //4 duong nhiet do va do am cua 2 cam bien
    DashboardCard{ //Card bo goc
        Column(modifier = Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(12.dp)){ //Noi dung xep doc
            Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)){ //Tieu de
                Icon(imageVector = Icons.AutoMirrored.Filled.ShowChart, contentDescription = stringResource(R.string.history_title), tint = MaterialTheme.colorScheme.primary) //Icon do thi
                Text(text = stringResource(R.string.history_title), style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.Bold) //Chu tieu de
            } //Het Row tieu de
            SingleChoiceSegmentedButtonRow(modifier = Modifier.fillMaxWidth()){ //Hang nut chon 1
                SegmentedButton(selected = selectedChart==CHART_SENSOR, onClick = { onSelectChart(CHART_SENSOR) }, shape = SegmentedButtonDefaults.itemShape(index = 0, count = 2)){ //Nut nhiet do va do am
                    Text(text = stringResource(R.string.tab_temperature_humidity), maxLines = 1, overflow = TextOverflow.Ellipsis) //Chu tren nut
                } //Het SegmentedButton 1
                SegmentedButton(selected = selectedChart==CHART_RSSI, onClick = { onSelectChart(CHART_RSSI) }, shape = SegmentedButtonDefaults.itemShape(index = 1, count = 2)){ //Nut RSSI
                    Text(text = stringResource(R.string.label_rssi), maxLines = 1) //Chu tren nut
                } //Het SegmentedButton 2
            } //Het SingleChoiceSegmentedButtonRow
            Crossfade(targetState = selectedChart, label = "chartSwitch"){ chart -> //Doi do thi bang hieu ung mo dan
                if (chart==CHART_SENSOR){ //Do thi nhiet do va do am
                    LineChart(series = sensorSeries) //Do thi 2 truc, DHT22 net lien, AHT20 net dut
                } else { //Do thi RSSI
                    RssiChart(rssiHistory = rssiHistory) //Do thi 1 truc
                } //Het if loai do thi
            } //Het Crossfade
        } //Het Column
    } //Het DashboardCard
} //Het ham HistoryCard

@Composable //Ham giao dien
fun RssiChart(rssiHistory: List<Pair<Long, Int>>){ //Do thi RSSI dung chung cho goi thuong va goi ma hoa
    val rssiFormat = stringResource(R.string.rssi_value) //Dinh dang RSSI cho tooltip
    val points = rssiHistory.map{ point -> ChartPoint(point.first, point.second.toDouble()) } //Doi sang diem do thi
    LineChart( //Do thi 1 truc
        series = listOf(ChartSeries(stringResource(R.string.legend_rssi), MaterialTheme.colorScheme.secondary, points){ value -> String.format(rssiFormat, value.toInt()) }), //Duong RSSI
        leftDecimals = 0 //RSSI la so nguyen
    ) //Het LineChart
} //Het ham RssiChart

@Composable //Ham giao dien
private fun StatisticsCard(device: DeviceState, nowMillis: Long){ //Card thong ke dang luoi 2 cot
    val notAvailable = stringResource(R.string.not_available) //Chu N/A
    val dht22Name = stringResource(R.string.sensor_dht22) //Ten DHT22
    val aht20Name = stringResource(R.string.sensor_aht20) //Ten AHT20
    val since = Instant.ofEpochMilli(device.statisticsStartMillis).atZone(ZoneId.systemDefault()).format(SINCE_FORMATTER) //Moc bat dau thong ke
    val lossRate = device.packetLossPercent //Ti le mat goi
    val lossColor = packetLossColor(lossRate ?: 0.0) //Xanh, vang, do theo ti le
    val averageInterval = device.averageIntervalMillis //Khoang thoi gian trung binh
    val items = listOf( //Cac o thong ke
        StatisticItem(Icons.Filled.Sensors, stringResource(R.string.statistics_advertisements), device.advertisementCount.toString(), MaterialTheme.colorScheme.primary), //So lan nhan quang ba
        StatisticItem(Icons.Filled.CheckCircle, stringResource(R.string.statistics_new_packets), device.newPacketCount.toString(), MaterialTheme.colorScheme.secondary), //So goi moi
        StatisticItem(Icons.Filled.ErrorOutline, stringResource(R.string.statistics_lost_packets), device.lostPacketCount.toString(), lossColor), //So goi mat
        StatisticItem(Icons.Filled.Percent, stringResource(R.string.statistics_loss_rate), if (lossRate!=null){ stringResource(R.string.loss_rate_value, lossRate) } else { notAvailable }, lossColor), //Ti le mat goi doi mau
        StatisticItem(Icons.Filled.Timer, stringResource(R.string.statistics_average_interval), if (averageInterval!=null){ stringResource(R.string.interval_value, averageInterval.toInt()) } else { notAvailable }, MaterialTheme.colorScheme.tertiary), //Khoang trung binh
        StatisticItem(Icons.AutoMirrored.Filled.BluetoothSearching, stringResource(R.string.statistics_last_seen), stringResource(R.string.seconds_ago, secondsSince(device.lastSeenMillis, nowMillis)), MaterialTheme.colorScheme.primary), //Lan cuoi thay
        temperatureRangeItem(dht22Name, device.dht22Statistics, notAvailable), //Min max avg nhiet do DHT22
        temperatureRangeItem(aht20Name, device.aht20Statistics, notAvailable), //Min max avg nhiet do AHT20
        humidityRangeItem(dht22Name, device.dht22Statistics, notAvailable), //Min max avg do am DHT22
        humidityRangeItem(aht20Name, device.aht20Statistics, notAvailable) //Min max avg do am AHT20
    ) //Het listOf
    DashboardCard{ //Card bo goc
        Column(modifier = Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(12.dp)){ //Noi dung xep doc
            Row(verticalAlignment = Alignment.CenterVertically){ //Tieu de va moc thoi gian
                Text(text = stringResource(R.string.statistics_title), style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.Bold, modifier = Modifier.weight(1f)) //Tieu de
                Text(text = stringResource(R.string.statistics_since, since), style = MaterialTheme.typography.labelMedium, color = MaterialTheme.colorScheme.onSurfaceVariant) //Moc thong ke
            } //Het Row tieu de
            StatisticGrid(items = items) //Luoi 2 cot
        } //Het Column
    } //Het DashboardCard
} //Het ham StatisticsCard

@Composable //Ham giao dien
private fun temperatureRangeItem(sensorName: String, statistics: SensorStatistics, notAvailable: String): StatisticItem{ //O min max avg nhiet do cua 1 cam bien
    val value = if (statistics.count>0){ stringResource(R.string.temperature_range_value, statistics.temperatureMinimumTenths/10.0, statistics.temperatureMaximumTenths/10.0, statistics.temperatureAverageCelsius) } else { notAvailable } //Gia tri hoac N/A
    return StatisticItem(Icons.Filled.Thermostat, stringResource(R.string.statistics_sensor_temperature_range, sensorName), value, temperatureColor(statistics.temperatureAverageCelsius), fullWidth = true) //O chiem ca hang
} //Het ham temperatureRangeItem

@Composable //Ham giao dien
private fun humidityRangeItem(sensorName: String, statistics: SensorStatistics, notAvailable: String): StatisticItem{ //O min max avg do am cua 1 cam bien
    val value = if (statistics.count>0){ stringResource(R.string.humidity_range_value, statistics.humidityMinimumTenths/10.0, statistics.humidityMaximumTenths/10.0, statistics.humidityAveragePercent) } else { notAvailable } //Gia tri hoac N/A
    return StatisticItem(Icons.Filled.WaterDrop, stringResource(R.string.statistics_sensor_humidity_range, sensorName), value, humidityColor(statistics.humidityAveragePercent), fullWidth = true) //O chiem ca hang
} //Het ham humidityRangeItem

@Composable //Ham giao dien
private fun ComparisonCard(device: DeviceState){ //The so sanh, do lech la DHT22 tru AHT20
    val advertisement = device.plainAdvertisement //Du lieu moi nhat
    val dht22 = advertisement?.dht22 //So do DHT22 hien tai
    val aht20 = advertisement?.aht20 //So do AHT20 hien tai
    val comparison = device.comparisonStatistics //Thong ke do lech
    val notAvailable = stringResource(R.string.sensor_not_available) //Chu khi khong tinh duoc
    val currentTemperature = if ((dht22!=null) && (aht20!=null)){ stringResource(R.string.temperature_difference_value, (dht22.temperatureTenths - aht20.temperatureTenths)/10.0) } else { notAvailable } //Do lech nhiet do hien tai
    val currentHumidity = if ((dht22!=null) && (aht20!=null)){ stringResource(R.string.humidity_difference_value, (dht22.humidityTenths - aht20.humidityTenths)/10.0) } else { notAvailable } //Do lech do am hien tai
    val averageTemperature = comparison.averageTemperatureDifferenceCelsius?.let{ difference -> stringResource(R.string.temperature_difference_value, difference) } ?: notAvailable //Do lech nhiet do trung binh
    val averageHumidity = comparison.averageHumidityDifferencePercent?.let{ difference -> stringResource(R.string.humidity_difference_value, difference) } ?: notAvailable //Do lech do am trung binh
    val items = listOf( //4 o do lech
        StatisticItem(Icons.Filled.Thermostat, stringResource(R.string.comparison_temperature_now), currentTemperature, ChartTemperature), //Nhiet do hien tai
        StatisticItem(Icons.Filled.Thermostat, stringResource(R.string.comparison_temperature_average), averageTemperature, ChartTemperature), //Nhiet do trung binh
        StatisticItem(Icons.Filled.WaterDrop, stringResource(R.string.comparison_humidity_now), currentHumidity, ChartHumidity), //Do am hien tai
        StatisticItem(Icons.Filled.WaterDrop, stringResource(R.string.comparison_humidity_average), averageHumidity, ChartHumidity) //Do am trung binh
    ) //Het listOf
    DashboardCard{ //Card bo goc
        Column(modifier = Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(12.dp)){ //Noi dung xep doc
            Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)){ //Tieu de
                Icon(imageVector = Icons.AutoMirrored.Filled.CompareArrows, contentDescription = stringResource(R.string.comparison_title), tint = MaterialTheme.colorScheme.primary) //Icon so sanh
                Text(text = stringResource(R.string.comparison_title), style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.Bold) //Chu tieu de
            } //Het Row tieu de
            WrapRow{ //Trang thai tung cam bien, tu xuong dong khi chat
                SensorStatusChip(sensorName = stringResource(R.string.sensor_dht22), valid = dht22!=null) //Trang thai DHT22
                SensorStatusChip(sensorName = stringResource(R.string.sensor_aht20), valid = aht20!=null) //Trang thai AHT20
            } //Het WrapRow
            Text(text = pluralStringResource(R.plurals.comparison_subtitle, comparison.count, comparison.count), style = MaterialTheme.typography.bodySmall, color = MaterialTheme.colorScheme.onSurfaceVariant) //Cach tinh do lech
            StatisticGrid(items = items) //Luoi 2 cot
        } //Het Column
    } //Het DashboardCard
} //Het ham ComparisonCard

@Composable //Ham giao dien
private fun SensorStatusChip(sensorName: String, valid: Boolean){ //Nhan trang thai cam bien: xanh khi OK, xam khi khong hop le
    val color = if (valid){ SignalGood } else { MaterialTheme.colorScheme.onSurfaceVariant } //Mau theo trang thai
    Row( //Vien thuoc chua icon va chu
        modifier = Modifier.background(color.copy(alpha = 0.12f), CircleShape).padding(horizontal = 10.dp, vertical = 4.dp), //Nen nhat dang vien thuoc
        verticalAlignment = Alignment.CenterVertically, //Can giua theo chieu doc
        horizontalArrangement = Arrangement.spacedBy(6.dp) //Khoang cach icon va chu
    ){ //Bat dau noi dung Row
        val label = stringResource(if (valid){ R.string.sensor_status_ok } else { R.string.sensor_status_missing }, sensorName) //Chu trang thai
        Icon(imageVector = if (valid){ Icons.Filled.CheckCircle } else { Icons.Filled.SensorsOff }, contentDescription = label, tint = color, modifier = Modifier.size(16.dp)) //Icon trang thai
        Text(text = label, style = MaterialTheme.typography.labelMedium, color = color) //Chu trang thai
    } //Het Row
} //Het ham SensorStatusChip

@OptIn(ExperimentalMaterial3Api::class) //Cho phep dung ModalBottomSheet
@Composable //Ham giao dien
private fun RawDataSheet(device: DeviceState, onDismiss: () -> Unit){ //Bottom sheet du lieu tho va bang giai ma, cung mau de doi chieu
    val context = LocalContext.current //Ngu canh de copy
    val coroutineScope = rememberCoroutineScope() //Pham vi coroutine de hien Snackbar
    val sheetState = rememberModalBottomSheetState(skipPartiallyExpanded = true) //Mo het chieu cao luon
    val sheetSnackbarHostState = remember{ SnackbarHostState() } //Snackbar rieng vi Snackbar cua man hinh bi bottom sheet che
    val copiedMessage = stringResource(R.string.message_copied) //Thong bao da copy
    val clipboardLabel = stringResource(R.string.clipboard_label) //Nhan clipboard
    val rawBytes = trimAdvertisingPadding(device.rawBytes.toByteArray()) //Goi tho da cat phan dem
    val structures = parseAdvertisingStructures(rawBytes) //Tach AD structure
    val hex = toHexString(rawBytes) //Chuoi hex chia nhom 2 ky tu
    val coloredHex = buildColoredHex(hex, structures) //Chuoi hex to mau theo structure
    ModalBottomSheet(onDismissRequest = onDismiss, sheetState = sheetState, containerColor = MaterialTheme.colorScheme.surface){ //Bang truot tu duoi len
        Box{ //Xep chong noi dung va Snackbar
            Column( //Noi dung cuon
                modifier = Modifier.fillMaxWidth().verticalScroll(rememberScrollState()).padding(start = 20.dp, end = 20.dp, bottom = 32.dp), //Le 2 ben va duoi
                verticalArrangement = Arrangement.spacedBy(12.dp) //Cach deu
            ){ //Bat dau noi dung Column
                Row(verticalAlignment = Alignment.CenterVertically){ //Tieu de va nut copy
                    Column(modifier = Modifier.weight(1f)){ //Tieu de 2 dong
                        Text(text = stringResource(R.string.raw_data_title), style = MaterialTheme.typography.titleLarge, fontWeight = FontWeight.Bold) //Tieu de
                        Text(text = pluralStringResource(R.plurals.raw_data_length, rawBytes.size, rawBytes.size), style = MaterialTheme.typography.bodySmall, color = MaterialTheme.colorScheme.onSurfaceVariant) //So byte
                    } //Het Column tieu de
                    IconButton(onClick = { //Nut copy
                        val clipboard = context.getSystemService(ClipboardManager::class.java) //Dich vu clipboard
                        clipboard?.setPrimaryClip(ClipData.newPlainText(clipboardLabel, hex)) //Dua chuoi hex vao clipboard
                        coroutineScope.launch{ sheetSnackbarHostState.showSnackbar(copiedMessage) } //Hien Snackbar Copied
                    }){ //Noi dung nut
                        Icon(imageVector = Icons.Filled.ContentCopy, contentDescription = stringResource(R.string.copy_description)) //Icon copy
                    } //Het IconButton copy
                } //Het Row tieu de
                Surface(shape = MaterialTheme.shapes.medium, color = MaterialTheme.colorScheme.surfaceVariant.copy(alpha = 0.5f), modifier = Modifier.fillMaxWidth()){ //Khung chua hex
                    SelectionContainer{ //Cho phep chon va copy
                        Text(text = coloredHex, fontFamily = FontFamily.Monospace, style = MaterialTheme.typography.bodyMedium.copy(lineHeight = 26.sp), color = MaterialTheme.colorScheme.onSurface, modifier = Modifier.padding(12.dp)) //Hex font monospace, moi structure 1 mau nen
                    } //Het SelectionContainer
                } //Het Surface hex
                Text(text = stringResource(R.string.structure_table_title), style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.Bold) //Tieu de bang giai ma
                if (structures.isEmpty()){ //Chua co goi nao
                    Text(text = stringResource(R.string.structure_no_data), style = MaterialTheme.typography.bodyMedium) //Thong bao
                } //Het if rong
                structures.forEachIndexed{ index, structure -> //Moi structure 1 o
                    StructureRow(structure = structure, color = StructureColors[index%StructureColors.size]) //Dung dung mau cua doan hex tuong ung
                } //Het forEachIndexed
            } //Het Column noi dung
            SnackbarHost(hostState = sheetSnackbarHostState, modifier = Modifier.align(Alignment.BottomCenter)) //Snackbar trong bottom sheet
        } //Het Box
    } //Het ModalBottomSheet
} //Het ham RawDataSheet

private fun buildColoredHex(hex: String, structures: List<AdvertisingStructure>): AnnotatedString{ //To nen moi doan hex theo mau cua AD structure
    val builder = AnnotatedString.Builder(hex) //Bat dau tu chuoi hex
    var byteIndex = 0 //Vi tri byte length cua structure dang xet
    structures.forEachIndexed{ index, structure -> //Duyet tung structure theo dung thu tu trong goi
        val lastByte = byteIndex + structure.length //Byte cuoi cua structure
        val startCharacter = byteIndex*3 //Moi byte chiem 3 ky tu: 2 chu so va 1 dau cach
        val endCharacter = (lastByte*3 + 2).coerceAtMost(hex.length) //Het chu so cua byte cuoi, khong to dau cach sau
        if (startCharacter<endCharacter){ //Khoang hop le
            builder.addStyle(SpanStyle(background = StructureColors[index%StructureColors.size].copy(alpha = 0.28f)), startCharacter, endCharacter) //To nen nhat
        } //Het if khoang hop le
        byteIndex = lastByte + 1 //Sang structure tiep theo
    } //Het forEachIndexed
    return builder.toAnnotatedString() //Tra ve chuoi da to mau
} //Het ham buildColoredHex

@Composable //Ham giao dien
private fun StructureRow(structure: AdvertisingStructure, color: Color){ //O giai ma 1 AD structure, cung mau voi doan hex
    Surface(shape = MaterialTheme.shapes.medium, color = color.copy(alpha = 0.10f), border = BorderStroke(1.dp, color.copy(alpha = 0.45f)), modifier = Modifier.fillMaxWidth()){ //Nen va vien theo mau structure
        Column(modifier = Modifier.padding(12.dp), verticalArrangement = Arrangement.spacedBy(6.dp)){ //Noi dung xep doc
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)){ //Nhan Length va Type
                StructureTag(text = stringResource(R.string.structure_length, structure.length), color = color) //Length
                StructureTag(text = stringResource(R.string.structure_type, structure.type), color = color) //Type
            } //Het Row nhan
            Text(text = advertisingStructureMeaning(structure), style = MaterialTheme.typography.bodyMedium, fontWeight = FontWeight.Medium, color = MaterialTheme.colorScheme.onSurface) //Meaning
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)){ //Value
                Text(text = stringResource(R.string.column_value), style = MaterialTheme.typography.labelMedium, color = MaterialTheme.colorScheme.onSurfaceVariant) //Nhan Value
                Text(text = toHexString(structure.data), style = MaterialTheme.typography.bodySmall, fontFamily = FontFamily.Monospace, color = MaterialTheme.colorScheme.onSurfaceVariant) //Gia tri hex
            } //Het Row value
            when (val packet = sensorPacketOf(structure)){ //Giai ma tung truong theo dung loai goi
                is PlainSensorAdvertisement -> PlainFieldTable(data = structure.data, color = color) //Bang truong cua goi thuong
                is EncryptedSensorAdvertisement -> EncryptedFieldTable(packet = packet, data = structure.data, color = color) //Bang truong cua goi ma hoa
                else -> {} //Goi la hoac structure khac: chi co hex o tren
            } //Het when loai goi
        } //Het Column
    } //Het Surface
} //Het ham StructureRow

private fun sensorPacketOf(structure: AdvertisingStructure): SensorAdvertisement?{ //Goi Sensor Node nam trong 1 AD structure, null neu khong phai
    return SensorAdvertisementParser.parsePacket(manufacturerDataFromStructures(listOf(structure), SensorAdvertisementParser.COMPANY_IDENTIFIER)) //Dung cung bo nhan dien voi ViewModel
} //Het ham sensorPacketOf

@Composable //Ham giao dien
private fun EncryptedFieldTable(packet: EncryptedSensorAdvertisement, data: ByteArray, color: Color){ //Bang tung truong cua goi ma hoa
    val sensorData = data.copyOfRange(2, data.size) //Bo 2 byte cong ty
    val header = sensorData[SensorAdvertisementParser.HEADER_INDEX].toInt() and 0xFF //Header 0x81
    val counterBytes = sensorData.copyOfRange(SensorAdvertisementParser.ENCRYPTED_COUNTER_INDEX, SensorAdvertisementParser.CIPHERTEXT_INDEX) //4 byte bo dem
    val rows = listOf( //Cac hang: ten truong, byte hex, gia tri
        Triple(stringResource(R.string.field_company), toHexString(data.copyOfRange(0, 2)), "0x%04X".format(SensorAdvertisementParser.COMPANY_IDENTIFIER)), //Ma cong ty
        Triple(stringResource(R.string.field_header), "%02X".format(header), stringResource(R.string.header_value, header, packet.formatVersion)), //Header va phien ban
        Triple(stringResource(R.string.field_encrypted_counter), toHexString(counterBytes), packet.counter.toString()), //Bo dem 32 bit khong ma hoa
        Triple(stringResource(R.string.field_ciphertext), toHexString(packet.ciphertext), stringResource(R.string.value_encrypted)), //Ban ma
        Triple(stringResource(R.string.field_tag), toHexString(packet.tag), stringResource(R.string.value_tag)) //Tag xac thuc
    ) //Het listOf
    FieldTable(rows = rows, color = color) //Ve bang
} //Het ham EncryptedFieldTable

@Composable //Ham giao dien
private fun PlainFieldTable(data: ByteArray, color: Color){ //Bang tung truong cua goi thuong
    val sensorData = data.copyOfRange(2, data.size) //Bo 2 byte cong ty, con lai giong getManufacturerSpecificData
    val flags = sensorData[SensorAdvertisementParser.FLAGS_INDEX].toInt() and 0xFF //Byte co trang thai
    val dht22Valid = (flags and SensorAdvertisementParser.FLAG_DHT22_VALID)!=0 //Bit 0
    val aht20Valid = (flags and SensorAdvertisementParser.FLAG_AHT20_VALID)!=0 //Bit 1
    val validText = stringResource(R.string.flag_valid) //Chu valid
    val invalidText = stringResource(R.string.flag_invalid) //Chu invalid
    val ignored = stringResource(R.string.value_ignored) //Chu bo qua khi cam bien loi
    val temperatureFormat = stringResource(R.string.temperature_value) //Dinh dang nhiet do
    val humidityFormat = stringResource(R.string.humidity_value) //Dinh dang do am

    fun bytesAt(index: Int, count: Int): String{ //Hex cua cac byte cua 1 truong
        return toHexString(sensorData.copyOfRange(index, index + count)) //Cat dung cac byte
    } //Het ham bytesAt

    fun temperatureAt(index: Int, valid: Boolean): String{ //Nhiet do tai vi tri, hoac Ignored
        return if (valid){ String.format(temperatureFormat, SensorAdvertisementParser.readInt16LittleEndian(sensorData, index)/10.0) } else { ignored } //So co dau chia 10
    } //Het ham temperatureAt

    fun humidityAt(index: Int, valid: Boolean): String{ //Do am tai vi tri, hoac Ignored
        return if (valid){ String.format(humidityFormat, SensorAdvertisementParser.readUInt16LittleEndian(sensorData, index)/10.0) } else { ignored } //So khong dau chia 10
    } //Het ham humidityAt

    val rows = listOf( //Cac hang: ten truong, byte hex, gia tri
        Triple(stringResource(R.string.field_company), toHexString(data.copyOfRange(0, 2)), "0x%04X".format(SensorAdvertisementParser.readUInt16LittleEndian(data, 0))), //Ma cong ty
        Triple(stringResource(R.string.field_status_flags), bytesAt(SensorAdvertisementParser.FLAGS_INDEX, 1), stringResource(R.string.status_flags_value, flags, if (dht22Valid){ validText } else { invalidText }, if (aht20Valid){ validText } else { invalidText })), //Co trang thai
        Triple(stringResource(R.string.field_dht22_temperature), bytesAt(SensorAdvertisementParser.DHT22_TEMPERATURE_INDEX, 2), temperatureAt(SensorAdvertisementParser.DHT22_TEMPERATURE_INDEX, dht22Valid)), //Nhiet do DHT22
        Triple(stringResource(R.string.field_dht22_humidity), bytesAt(SensorAdvertisementParser.DHT22_HUMIDITY_INDEX, 2), humidityAt(SensorAdvertisementParser.DHT22_HUMIDITY_INDEX, dht22Valid)), //Do am DHT22
        Triple(stringResource(R.string.field_aht20_temperature), bytesAt(SensorAdvertisementParser.AHT20_TEMPERATURE_INDEX, 2), temperatureAt(SensorAdvertisementParser.AHT20_TEMPERATURE_INDEX, aht20Valid)), //Nhiet do AHT20
        Triple(stringResource(R.string.field_aht20_humidity), bytesAt(SensorAdvertisementParser.AHT20_HUMIDITY_INDEX, 2), humidityAt(SensorAdvertisementParser.AHT20_HUMIDITY_INDEX, aht20Valid)), //Do am AHT20
        Triple(stringResource(R.string.field_counter), bytesAt(SensorAdvertisementParser.COUNTER_INDEX, 2), SensorAdvertisementParser.readUInt16LittleEndian(sensorData, SensorAdvertisementParser.COUNTER_INDEX).toString()) //Bo dem chu ky do
    ) //Het listOf
    FieldTable(rows = rows, color = color) //Ve bang
} //Het ham PlainFieldTable

@Composable //Ham giao dien
private fun FieldTable(rows: List<Triple<String, String, String>>, color: Color){ //Bang Field, Bytes, Value dung chung cho 2 loai goi
    Column(modifier = Modifier.fillMaxWidth().padding(top = 4.dp)){ //Bang xep doc
        FieldRow(field = stringResource(R.string.column_field), bytes = stringResource(R.string.column_bytes), value = stringResource(R.string.column_value), isHeader = true, color = color) //Hang tieu de
        for (row in rows){ //Tung truong
            FieldRow(field = row.first, bytes = row.second, value = row.third, isHeader = false, color = color) //Hang du lieu
        } //Het vong for
    } //Het Column
} //Het ham FieldTable

@Composable //Ham giao dien
private fun FieldRow(field: String, bytes: String, value: String, isHeader: Boolean, color: Color){ //1 hang cua bang truong
    val weight = if (isHeader){ FontWeight.Bold } else { FontWeight.Normal } //Hang tieu de in dam
    val ignoredText = stringResource(R.string.value_ignored) //Chu bo qua de lam mo
    val valueColor = if (value==ignoredText){ MaterialTheme.colorScheme.onSurfaceVariant.copy(alpha = 0.6f) } else { MaterialTheme.colorScheme.onSurface } //Gia tri bi bo qua thi mau nhat
    Row(modifier = Modifier.fillMaxWidth().background(if (isHeader){ color.copy(alpha = 0.18f) } else { Color.Transparent }).padding(horizontal = 6.dp, vertical = 4.dp), horizontalArrangement = Arrangement.spacedBy(6.dp)){ //Hang 3 cot, tieu de co nen
        Text(text = field, style = MaterialTheme.typography.bodySmall, fontWeight = weight, modifier = Modifier.weight(1.3f)) //Cot ten truong
        Text(text = bytes, style = MaterialTheme.typography.bodySmall, fontWeight = weight, fontFamily = FontFamily.Monospace, modifier = Modifier.weight(0.8f)) //Cot byte hex
        Text(text = value, style = MaterialTheme.typography.bodySmall, fontWeight = weight, color = if (isHeader){ MaterialTheme.colorScheme.onSurface } else { valueColor }, modifier = Modifier.weight(1.5f)) //Cot gia tri
    } //Het Row
} //Het ham FieldRow

@Composable //Ham giao dien
private fun StructureTag(text: String, color: Color){ //Nhan nho dang vien thuoc
    Text(text = text, style = MaterialTheme.typography.labelMedium, fontFamily = FontFamily.Monospace, color = MaterialTheme.colorScheme.onSurface, modifier = Modifier.background(color.copy(alpha = 0.25f), CircleShape).padding(horizontal = 10.dp, vertical = 3.dp)) //Nen mau structure
} //Het ham StructureTag

@Composable //Ham giao dien
private fun advertisingStructureMeaning(structure: AdvertisingStructure): String{ //Giai thich y nghia 1 AD structure
    val data = structure.data //Cac byte gia tri
    return when (structure.type){ //Xet loai AD
        ADVERTISING_TYPE_FLAGS -> { //Flags
            if (data.isEmpty()){ //Thieu byte gia tri
                stringResource(R.string.structure_other, structure.type) //Chi ghi loai
            } else { //Du byte
                val flags = data[0].toInt() and 0xFF //Gia tri Flags
                if (flags==FLAGS_GENERAL_DISCOVERABLE){ //Dung gia tri firmware dat
                    stringResource(R.string.structure_flags_general_discoverable, flags) //Kem giai thich
                } else { //Gia tri khac
                    stringResource(R.string.structure_flags, flags) //Chi ghi gia tri
                } //Het if 0x06
            } //Het if thieu byte
        } //Het nhanh Flags
        ADVERTISING_TYPE_COMPLETE_LOCAL_NAME -> stringResource(R.string.structure_complete_local_name, String(data, Charsets.UTF_8)) //Ten day du
        ADVERTISING_TYPE_SHORTENED_LOCAL_NAME -> stringResource(R.string.structure_shortened_local_name, String(data, Charsets.UTF_8)) //Ten rut gon
        ADVERTISING_TYPE_TRANSMIT_POWER_LEVEL -> { //Cong suat phat
            if (data.isEmpty()){ //Thieu byte gia tri
                stringResource(R.string.structure_other, structure.type) //Chi ghi loai
            } else { //Du byte
                stringResource(R.string.structure_transmit_power_level, data[0].toInt()) //Byte co dau, don vi dBm
            } //Het if thieu byte
        } //Het nhanh TX Power
        ADVERTISING_TYPE_MANUFACTURER_SPECIFIC_DATA -> { //Du lieu nha san xuat
            if (data.size<2){ //Thieu ma cong ty
                stringResource(R.string.structure_other, structure.type) //Chi ghi loai
            } else { //Du ma cong ty
                val company = SensorAdvertisementParser.readUInt16LittleEndian(data, 0) //Ma cong ty little-endian
                when (val packet = sensorPacketOf(structure)){ //Loai goi Sensor Node
                    is PlainSensorAdvertisement -> stringResource(R.string.structure_manufacturer_sensor, company, packet.statusFlags, packet.counter) //Goi thuong: co va bo dem, tung truong nam trong bang ben duoi
                    is EncryptedSensorAdvertisement -> stringResource(R.string.structure_manufacturer_encrypted, company, packet.counter) //Goi ma hoa: chi doc duoc bo dem
                    is UnknownSensorAdvertisement -> stringResource(R.string.structure_manufacturer_unknown, company, packet.header) //Goi la: ghi header
                    null -> stringResource(R.string.structure_manufacturer_other, company) //Cong ty khac hoac khong giai ma duoc
                } //Het when loai goi
            } //Het if thieu ma cong ty
        } //Het nhanh Manufacturer
        else -> stringResource(R.string.structure_other, structure.type) //Loai khac
    } //Het when loai AD
} //Het ham advertisingStructureMeaning
