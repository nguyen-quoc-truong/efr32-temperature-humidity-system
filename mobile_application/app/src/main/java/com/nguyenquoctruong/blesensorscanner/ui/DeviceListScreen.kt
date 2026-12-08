package com.nguyenquoctruong.blesensorscanner.ui //Goi chua giao dien Compose

import androidx.compose.animation.animateColorAsState //Doi mau co hieu ung
import androidx.compose.animation.core.tween //Hieu ung theo thoi gian
import androidx.compose.foundation.layout.Arrangement //Sap xep khoang cach
import androidx.compose.foundation.layout.Column //Xep doc
import androidx.compose.foundation.layout.PaddingValues //Khoang dem noi dung LazyColumn
import androidx.compose.foundation.layout.Row //Xep ngang
import androidx.compose.foundation.layout.Spacer //Khoang trong
import androidx.compose.foundation.layout.calculateEndPadding //Le phai theo huong viet
import androidx.compose.foundation.layout.calculateStartPadding //Le trai theo huong viet
import androidx.compose.foundation.layout.fillMaxSize //Chiem toan bo
import androidx.compose.foundation.layout.fillMaxWidth //Chiem het chieu ngang
import androidx.compose.foundation.layout.padding //Khoang dem
import androidx.compose.foundation.layout.size //Kich thuoc co dinh
import androidx.compose.foundation.layout.width //Chieu rong co dinh
import androidx.compose.foundation.lazy.LazyColumn //Danh sach cuon hieu qua
import androidx.compose.foundation.lazy.items //Them nhieu phan tu vao LazyColumn
import androidx.compose.foundation.shape.CircleShape //Hinh vien thuoc
import androidx.compose.material.icons.Icons //Bo icon Material
import androidx.compose.material.icons.automirrored.filled.BluetoothSearching //Icon dang tim
import androidx.compose.material.icons.filled.Bluetooth //Icon Bluetooth
import androidx.compose.material.icons.filled.BluetoothDisabled //Icon Bluetooth tat
import androidx.compose.material.icons.filled.LocationOff //Icon Location tat
import androidx.compose.material.icons.filled.Lock //Icon o khoa cua chip goi ma hoa
import androidx.compose.material.icons.filled.PlayArrow //Icon bat dau
import androidx.compose.material.icons.filled.Science //Icon demo mode
import androidx.compose.material.icons.filled.Sensors //Icon cam bien
import androidx.compose.material.icons.filled.Stop //Icon dung
import androidx.compose.material3.ExperimentalMaterial3Api //LargeTopAppBar con danh dau thu nghiem
import androidx.compose.material3.ExtendedFloatingActionButton //Nut noi co chu
import androidx.compose.material3.FilterChip //Chip bat tat bo loc
import androidx.compose.material3.FilterChipDefaults //Kich thuoc icon cua chip
import androidx.compose.material3.Icon //Hien icon
import androidx.compose.material3.LargeTopAppBar //Thanh tieu de lon thu gon khi cuon
import androidx.compose.material3.MaterialTheme //Mau va kieu chu cua theme
import androidx.compose.material3.Scaffold //Khung man hinh
import androidx.compose.material3.SnackbarHost //Noi hien Snackbar
import androidx.compose.material3.SnackbarHostState //Trang thai Snackbar
import androidx.compose.material3.Surface //Nen vien thuoc cua chip so thiet bi
import androidx.compose.material3.Text //Hien thi chu
import androidx.compose.material3.TopAppBarDefaults //Cau hinh thanh tieu de
import androidx.compose.runtime.Composable //Danh dau ham giao dien
import androidx.compose.runtime.collectAsState //Doi StateFlow thanh State cua Compose
import androidx.compose.runtime.getValue //Cho phep dung "by" de doc State
import androidx.compose.runtime.remember //Giu gia tri qua cac lan ve lai
import androidx.compose.ui.Alignment //Can chinh
import androidx.compose.ui.Modifier //Bo chinh sua giao dien
import androidx.compose.ui.platform.LocalView //View de goi rung cua he thong
import androidx.compose.ui.input.nestedscroll.nestedScroll //Noi thao tac cuon voi thanh tieu de
import androidx.compose.ui.platform.LocalContext //Ngu canh de mo cai dat
import androidx.compose.ui.platform.LocalLayoutDirection //Huong viet de tinh le trai phai
import androidx.compose.ui.res.stringResource //Doc chuoi tu strings.xml
import androidx.compose.ui.text.style.TextOverflow //Cat chu qua dai
import androidx.compose.ui.unit.dp //Don vi kich thuoc
import com.nguyenquoctruong.blesensorscanner.R //Tai nguyen cua app
import com.nguyenquoctruong.blesensorscanner.data.DeviceState //Trang thai 1 thiet bi
import com.nguyenquoctruong.blesensorscanner.ui.components.DeviceCard //Card thiet bi
import com.nguyenquoctruong.blesensorscanner.ui.components.IllustratedMessage //Hinh minh hoa man hinh trong
import com.nguyenquoctruong.blesensorscanner.ui.components.LightDarkPreviews //Chu thich xem truoc sang toi
import com.nguyenquoctruong.blesensorscanner.ui.components.PREVIEW_NOW_MILLIS //Moc thoi gian cua ban xem truoc
import com.nguyenquoctruong.blesensorscanner.ui.components.RadarPulse //Hieu ung radar
import com.nguyenquoctruong.blesensorscanner.ui.components.WrapRow //Hang tu xuong dong
import com.nguyenquoctruong.blesensorscanner.ui.components.isOutOfRange //Kiem tra ngoai vung
import com.nguyenquoctruong.blesensorscanner.ui.components.performLightHaptic //Rung nhe
import com.nguyenquoctruong.blesensorscanner.ui.components.rememberNowMillis //Dong ho moi giay
import com.nguyenquoctruong.blesensorscanner.ui.components.sampleEncryptedDevice //Thiet bi ma hoa mau
import com.nguyenquoctruong.blesensorscanner.ui.components.sampleOtherDevice //Thiet bi mau
import com.nguyenquoctruong.blesensorscanner.ui.components.sampleSensorDevice //Sensor Node mau
import com.nguyenquoctruong.blesensorscanner.ui.components.sampleSensorHistory //Lich su mau
import com.nguyenquoctruong.blesensorscanner.ui.theme.BleSensorScannerTheme //Theme cho ban xem truoc
import com.nguyenquoctruong.blesensorscanner.ui.theme.SignalFair //Mau ho phach cho canh bao Location

private const val FAB_SPACE_DP = 96 //Khoang trong cuoi danh sach de nut noi khong che card cuoi

@Composable //Ham giao dien
fun DeviceListScreen( //Man hinh danh sach thiet bi, noi ViewModel voi phan hien thi
    viewModel: ScannerViewModel, //Nguon du lieu
    snackbarHostState: SnackbarHostState, //Noi hien thong bao loi
    onDeviceClick: (String) -> Unit, //Mo man hinh chi tiet theo dia chi MAC
    modifier: Modifier = Modifier //Bo chinh sua tu ben ngoai
){ //Bat dau than ham DeviceListScreen
    val context = LocalContext.current //Ngu canh de mo cai dat
    val devices by viewModel.devices.collectAsState() //Danh sach thiet bi
    val isScanning by viewModel.isScanning.collectAsState() //Dang quet hay khong
    val onlySensorNode by viewModel.onlySensorNode.collectAsState() //Chip loc
    val demoMode by viewModel.demoMode.collectAsState() //Chip demo
    val encryptedDemo by viewModel.encryptedDemo.collectAsState() //Chip goi ma hoa trong demo
    val environment by viewModel.environment.collectAsState() //Trang thai Bluetooth, quyen, Location
    DeviceListContent( //Phan hien thi khong phu thuoc ViewModel
        devices = devices, //Danh sach thiet bi
        isScanning = isScanning, //Dang quet
        onlySensorNode = onlySensorNode, //Chip loc
        demoMode = demoMode, //Chip demo
        encryptedDemo = encryptedDemo, //Chip goi ma hoa trong demo
        environment = environment, //Trang thai moi truong
        nowMillis = rememberNowMillis(), //Dong ho moi giay
        temperatureHistoryOf = { address -> viewModel.sensorHistory(address).mapNotNull{ point -> point.primaryTemperatureCelsius } }, //Lich su nhiet do cam bien uu tien cho sparkline, bo diem ca 2 cam bien loi
        snackbarHostState = snackbarHostState, //Snackbar dung chung
        onToggleScan = { viewModel.toggleScan() }, //Bat tat quet
        onOnlySensorNodeChange = { enabled -> viewModel.setOnlySensorNode(enabled) }, //Doi chip loc
        onDemoModeChange = { enabled -> viewModel.setDemoMode(enabled) }, //Doi chip demo
        onEncryptedDemoChange = { enabled -> viewModel.setEncryptedDemo(enabled) }, //Doi loai goi demo
        onDeviceClick = onDeviceClick, //Mo chi tiet
        onEnableBluetooth = { requestEnableBluetooth(context) }, //Bat Bluetooth
        onOpenLocationSettings = { openLocationSettings(context) }, //Mo cai dat Location
        modifier = modifier //Bo chinh sua
    ) //Het DeviceListContent
} //Het ham DeviceListScreen

@OptIn(ExperimentalMaterial3Api::class) //Cho phep dung LargeTopAppBar
@Composable //Ham giao dien
fun DeviceListContent( //Phan hien thi man hinh danh sach, nhan du lieu qua tham so de xem truoc duoc
    devices: List<DeviceState>, //Danh sach thiet bi
    isScanning: Boolean, //Dang quet
    onlySensorNode: Boolean, //Chip loc dang bat
    demoMode: Boolean, //Chip demo dang bat
    encryptedDemo: Boolean, //Demo dang phat goi ma hoa
    environment: EnvironmentState, //Trang thai Bluetooth, quyen, Location
    nowMillis: Long, //Thoi gian hien tai
    temperatureHistoryOf: (String) -> List<Double>, //Lay lich su nhiet do theo MAC
    snackbarHostState: SnackbarHostState, //Snackbar
    onToggleScan: () -> Unit, //Bat tat quet
    onOnlySensorNodeChange: (Boolean) -> Unit, //Doi chip loc
    onDemoModeChange: (Boolean) -> Unit, //Doi chip demo
    onEncryptedDemoChange: (Boolean) -> Unit, //Doi loai goi demo
    onDeviceClick: (String) -> Unit, //Mo chi tiet
    onEnableBluetooth: () -> Unit, //Bat Bluetooth
    onOpenLocationSettings: () -> Unit, //Mo cai dat Location
    modifier: Modifier = Modifier //Bo chinh sua tu ben ngoai
){ //Bat dau than ham DeviceListContent
    val scrollBehavior = TopAppBarDefaults.exitUntilCollapsedScrollBehavior() //Thanh tieu de lon thu gon khi cuon
    val view = LocalView.current //View de goi rung
    val layoutDirection = LocalLayoutDirection.current //Huong viet
    val visibleCount = devices.count{ device -> !isOutOfRange(device, nowMillis) } //So thiet bi dang thay trong 10 s gan nhat
    val fabContainerColor by animateColorAsState(targetValue = if (isScanning){ MaterialTheme.colorScheme.error } else { MaterialTheme.colorScheme.primary }, animationSpec = tween(300), label = "fabContainer") //Nut doi sang do khi dang quet
    val fabContentColor by animateColorAsState(targetValue = if (isScanning){ MaterialTheme.colorScheme.onError } else { MaterialTheme.colorScheme.onPrimary }, animationSpec = tween(300), label = "fabContent") //Mau chu tren nut
    val scanText = stringResource(if (isScanning){ R.string.button_stop_scan } else { R.string.button_start_scan }) //Chu tren nut quet

    Scaffold( //Khung man hinh
        modifier = modifier.fillMaxSize().nestedScroll(scrollBehavior.nestedScrollConnection), //Cuon danh sach se thu gon thanh tieu de
        containerColor = MaterialTheme.colorScheme.background, //Nen xam nhat hoac xanh toi
        topBar = { //Thanh tieu de
            LargeTopAppBar( //Thanh tieu de lon
                title = { //Tieu de va phu de
                    Row(verticalAlignment = Alignment.CenterVertically){ //Chu va radar
                        Column(modifier = Modifier.weight(1f, fill = false)){ //Tieu de 2 dong
                            Text(text = stringResource(R.string.app_name), maxLines = 1, overflow = TextOverflow.Ellipsis) //BLE Sensor Scanner
                            Text(text = stringResource(R.string.app_subtitle), style = MaterialTheme.typography.bodyMedium, color = MaterialTheme.colorScheme.onSurfaceVariant, maxLines = 1, overflow = TextOverflow.Ellipsis) //Phu de nho
                        } //Het Column tieu de
                        if (isScanning){ //Dang quet
                            Spacer(modifier = Modifier.width(12.dp)) //Cach chu
                            RadarPulse(modifier = Modifier.size(28.dp)) //Radar nho canh tieu de
                        } //Het if dang quet
                    } //Het Row tieu de
                }, //Het title
                colors = TopAppBarDefaults.largeTopAppBarColors(containerColor = MaterialTheme.colorScheme.background, scrolledContainerColor = MaterialTheme.colorScheme.surface), //Trong suot theo nen, khi cuon thi doi sang mau card
                scrollBehavior = scrollBehavior //Gan hanh vi thu gon
            ) //Het LargeTopAppBar
        }, //Het topBar
        floatingActionButton = { //Nut noi goc duoi phai
            ExtendedFloatingActionButton( //Nut noi co icon va chu
                onClick = { //Khi bam
                    performLightHaptic(view, success = false) //Rung nhe khi bam Start hoac Stop
                    onToggleScan() //Bat tat quet
                }, //Het onClick
                icon = { Icon(imageVector = if (isScanning){ Icons.Filled.Stop } else { Icons.Filled.PlayArrow }, contentDescription = scanText) }, //Icon dung hoac chay
                text = { Text(text = scanText) }, //Start scan hoac Stop scan
                containerColor = fabContainerColor, //Mau nen doi theo trang thai
                contentColor = fabContentColor //Mau chu doi theo trang thai
            ) //Het ExtendedFloatingActionButton
        }, //Het floatingActionButton
        snackbarHost = { SnackbarHost(hostState = snackbarHostState) } //Noi hien Snackbar
    ){ innerPadding -> //Khoang dem tranh thanh tieu de va thanh dieu huong
        LazyColumn( //Danh sach cuon
            modifier = Modifier.fillMaxSize(), //Chiem toan bo de noi dung cuon duoi thanh dieu huong trong suot
            contentPadding = PaddingValues( //Le noi dung tinh ca insets
                start = innerPadding.calculateStartPadding(layoutDirection) + 16.dp, //Le trai 16 dp
                end = innerPadding.calculateEndPadding(layoutDirection) + 16.dp, //Le phai 16 dp
                top = innerPadding.calculateTopPadding() + 4.dp, //Duoi thanh tieu de
                bottom = innerPadding.calculateBottomPadding() + FAB_SPACE_DP.dp //Chua cho nut noi
            ), //Het PaddingValues
            verticalArrangement = Arrangement.spacedBy(12.dp) //Cach deu cac card 12 dp
        ){ //Bat dau noi dung LazyColumn
            item(key = "filters"){ //Hang bo loc
                WrapRow(modifier = Modifier.fillMaxWidth()){ //Tu xuong dong khi chu to hoac man hinh hep
                    FilterChip( //Chip loc Sensor Node
                        selected = onlySensorNode, //Dang bat
                        onClick = { onOnlySensorNodeChange(!onlySensorNode) }, //Dao trang thai
                        enabled = !demoMode, //Demo chi co Sensor Node nen khoa chip loc
                        label = { Text(text = stringResource(R.string.switch_only_sensor_node)) }, //Chu tren chip
                        leadingIcon = { Icon(imageVector = Icons.Filled.Sensors, contentDescription = stringResource(R.string.switch_only_sensor_node), modifier = Modifier.size(FilterChipDefaults.IconSize)) }, //Icon cam bien
                        shape = CircleShape //Dang vien thuoc
                    ) //Het FilterChip loc
                    FilterChip( //Chip demo mode
                        selected = demoMode, //Dang bat
                        onClick = { onDemoModeChange(!demoMode) }, //Dao trang thai
                        label = { Text(text = stringResource(R.string.switch_demo_mode)) }, //Chu tren chip
                        leadingIcon = { Icon(imageVector = Icons.Filled.Science, contentDescription = stringResource(R.string.switch_demo_mode), modifier = Modifier.size(FilterChipDefaults.IconSize)) }, //Icon thi nghiem
                        shape = CircleShape //Dang vien thuoc
                    ) //Het FilterChip demo
                    if (demoMode){ //Chi co y nghia khi dang o demo mode
                        FilterChip( //Chip phat goi ma hoa
                            selected = encryptedDemo, //Dang bat
                            onClick = { onEncryptedDemoChange(!encryptedDemo) }, //Dao trang thai
                            label = { Text(text = stringResource(R.string.switch_encrypted_demo)) }, //Chu tren chip
                            leadingIcon = { Icon(imageVector = Icons.Filled.Lock, contentDescription = stringResource(R.string.switch_encrypted_demo), modifier = Modifier.size(FilterChipDefaults.IconSize)) }, //Icon o khoa
                            shape = CircleShape //Dang vien thuoc
                        ) //Het FilterChip goi ma hoa
                    } //Het if demo mode
                    DeviceCountChip(count = visibleCount) //So thiet bi dang thay
                } //Het WrapRow chip
            } //Het item bo loc
            if (!demoMode){ //Demo mode khong can Bluetooth nen khong hien canh bao
                if (!environment.bleSupported){ //May khong co BLE
                    item(key = "bleUnsupported"){ //Mot phan tu
                        StatusCard(icon = Icons.Filled.BluetoothDisabled, title = stringResource(R.string.ble_not_supported_title), message = stringResource(R.string.ble_not_supported_message), buttonText = null, onButtonClick = {}, accentColor = MaterialTheme.colorScheme.error) //Thong bao, khong co nut
                    } //Het item
                } else if (!environment.bluetoothEnabled){ //Bluetooth tat
                    item(key = "bluetoothOff"){ //Mot phan tu
                        StatusCard(icon = Icons.Filled.BluetoothDisabled, title = stringResource(R.string.bluetooth_off_title), message = stringResource(R.string.bluetooth_off_message), buttonText = stringResource(R.string.button_turn_on_bluetooth), onButtonClick = onEnableBluetooth, accentColor = MaterialTheme.colorScheme.error) //The bat Bluetooth
                    } //Het item
                } //Het if Bluetooth
                if ((environment.bleSupported) && (environment.locationBlocksScan)){ //Android cu ma Location tat
                    item(key = "locationOff"){ //Mot phan tu
                        StatusCard(icon = Icons.Filled.LocationOff, title = stringResource(R.string.location_off_title), message = stringResource(R.string.location_off_message), buttonText = stringResource(R.string.button_turn_on_location), onButtonClick = onOpenLocationSettings, accentColor = SignalFair) //The bat Location
                    } //Het item
                } //Het if Location
            } //Het if khong phai demo
            if (devices.isEmpty()){ //Chua co thiet bi nao
                item(key = "empty"){ //Man hinh trong
                    IllustratedMessage( //Minh hoa
                        icon = if (isScanning){ Icons.AutoMirrored.Filled.BluetoothSearching } else { Icons.Filled.Bluetooth }, //Icon theo trang thai
                        iconDescription = stringResource(if (isScanning){ R.string.scanning_description } else { R.string.empty_title_idle }), //Mo ta icon
                        title = stringResource(if (isScanning){ R.string.empty_title_scanning } else { R.string.empty_title_idle }), //Tieu de
                        message = stringResource(if (isScanning){ R.string.empty_list_scanning } else { R.string.empty_list_hint }), //Huong dan
                        pulsing = isScanning, //Radar khi dang quet
                        modifier = Modifier.padding(top = 24.dp) //Cach hang bo loc
                    ) //Het IllustratedMessage, nut hanh dong chinh la nut noi Start scan va chip Demo mode o tren nen khong lap lai
                } //Het item man hinh trong
            } else { //Co thiet bi
                items(items = devices, key = { device -> device.address }){ device -> //Moi thiet bi 1 card, khoa la MAC de card truot dung khi sap xep lai
                    val history = remember(device){ temperatureHistoryOf(device.address) } //Lay lich su khi thiet bi cap nhat
                    DeviceCard(device = device, temperatureHistory = history, nowMillis = nowMillis, onClick = { onDeviceClick(device.address) }, modifier = Modifier.animateItem()) //Card truot muot khi doi thu tu
                } //Het items
            } //Het if danh sach rong
        } //Het LazyColumn
    } //Het Scaffold
} //Het ham DeviceListContent

@Composable //Ham giao dien
private fun DeviceCountChip(count: Int){ //Vien thuoc hien so thiet bi dang thay, khong bam duoc
    Surface(shape = CircleShape, color = MaterialTheme.colorScheme.secondaryContainer, contentColor = MaterialTheme.colorScheme.onSecondaryContainer, modifier = Modifier.padding(vertical = 8.dp)){ //Nen vien thuoc, cao bang chip
        Row(modifier = Modifier.padding(horizontal = 12.dp, vertical = 6.dp), verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(6.dp)){ //Icon va chu
            Icon(imageVector = Icons.Filled.Bluetooth, contentDescription = stringResource(R.string.bluetooth_icon_description), modifier = Modifier.size(16.dp)) //Icon Bluetooth
            Text(text = stringResource(R.string.device_count, count), style = MaterialTheme.typography.labelLarge) //So thiet bi
        } //Het Row
    } //Het Surface
} //Het ham DeviceCountChip

@LightDarkPreviews //Xem truoc sang va toi
@Composable //Ham giao dien
private fun DeviceListPreview(){ //Ban xem truoc man hinh danh sach voi du lieu mau
    val history = sampleSensorHistory().mapNotNull{ point -> point.primaryTemperatureCelsius } //Nhiet do mau cho sparkline
    BleSensorScannerTheme{ //Theme cua app
        DeviceListContent( //Phan hien thi
            devices = listOf(sampleSensorDevice(), sampleEncryptedDevice().copy(address = "C4:4F:33:12:AB:9F"), sampleOtherDevice("5A:21:9C:44:10:7F", null, -71), sampleOtherDevice("F0:99:B6:2E:01:C3", "Mi Band 7", -86, PREVIEW_NOW_MILLIS - 15_000L)), //1 Sensor Node goi thuong, 1 goi ma hoa va 2 thiet bi khac
            isScanning = true, //Dang quet de thay radar va nut Stop
            onlySensorNode = false, //Hien ca thiet bi khac
            demoMode = false, //Khong demo
            encryptedDemo = false, //Khong demo goi ma hoa
            environment = EnvironmentState(bleSupported = true, permissionGranted = true, bluetoothEnabled = true, locationEnabled = true, locationRequired = false), //Moi truong binh thuong
            nowMillis = PREVIEW_NOW_MILLIS, //Moc thoi gian co dinh
            temperatureHistoryOf = { history }, //Lich su mau
            snackbarHostState = remember{ SnackbarHostState() }, //Snackbar rong
            onToggleScan = {}, //Khong lam gi
            onOnlySensorNodeChange = {}, //Khong lam gi
            onDemoModeChange = {}, //Khong lam gi
            onEncryptedDemoChange = {}, //Khong lam gi
            onDeviceClick = {}, //Khong lam gi
            onEnableBluetooth = {}, //Khong lam gi
            onOpenLocationSettings = {} //Khong lam gi
        ) //Het DeviceListContent
    } //Het theme
} //Het ham DeviceListPreview
