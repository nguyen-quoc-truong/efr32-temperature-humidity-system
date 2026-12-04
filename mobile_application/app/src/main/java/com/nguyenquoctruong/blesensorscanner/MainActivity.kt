package com.nguyenquoctruong.blesensorscanner //Goi goc cua ung dung

import android.os.Bundle //Trang thai luu khi tao lai Activity
import androidx.activity.ComponentActivity //Activity co ho tro Compose
import androidx.activity.compose.BackHandler //Bat nut Back cua he thong
import androidx.activity.compose.rememberLauncherForActivityResult //Mo hop thoai xin quyen va nhan ket qua
import androidx.activity.compose.setContent //Gan giao dien Compose cho Activity
import androidx.activity.enableEdgeToEdge //Ve tran vien duoi thanh trang thai va thanh dieu huong trong suot
import androidx.activity.result.contract.ActivityResultContracts //Hop dong xin nhieu quyen
import androidx.activity.viewModels //Lay ViewModel song qua xoay man hinh
import androidx.compose.animation.AnimatedContent //Doi man hinh co hieu ung
import androidx.compose.animation.core.tween //Hieu ung theo thoi gian
import androidx.compose.animation.fadeIn //Hien dan
import androidx.compose.animation.fadeOut //Mo dan
import androidx.compose.animation.slideInHorizontally //Truot vao theo chieu ngang
import androidx.compose.animation.slideOutHorizontally //Truot ra theo chieu ngang
import androidx.compose.animation.togetherWith //Ghep hieu ung vao va ra
import androidx.compose.foundation.background //To nen man hinh trong luc chuyen
import androidx.compose.foundation.layout.fillMaxSize //Chiem toan man hinh
import androidx.compose.material3.MaterialTheme //Mau cua theme
import androidx.compose.material3.SnackbarHostState //Trang thai Snackbar dung chung
import androidx.compose.runtime.Composable //Danh dau ham giao dien
import androidx.compose.runtime.LaunchedEffect //Chay coroutine gan voi giao dien
import androidx.compose.runtime.collectAsState //Doi StateFlow thanh State
import androidx.compose.runtime.getValue //Cho phep dung "by" de doc State
import androidx.compose.runtime.mutableStateOf //Tao State
import androidx.compose.runtime.remember //Giu gia tri qua cac lan ve lai
import androidx.compose.runtime.saveable.rememberSaveable //Giu gia tri qua ca xoay man hinh
import androidx.compose.runtime.saveable.rememberSaveableStateHolder //Giu vi tri cuon cua man hinh da roi di
import androidx.compose.runtime.setValue //Cho phep dung "by" de ghi State
import androidx.compose.ui.Modifier //Bo chinh sua giao dien
import androidx.compose.ui.platform.LocalContext //Ngu canh de mo cai dat
import androidx.lifecycle.Lifecycle //Cac su kien vong doi
import androidx.lifecycle.LifecycleEventObserver //Lang nghe su kien vong doi
import com.nguyenquoctruong.blesensorscanner.ble.requiredScanPermissions //Danh sach quyen can xin
import com.nguyenquoctruong.blesensorscanner.ui.DeviceDetailScreen //Man hinh chi tiet
import com.nguyenquoctruong.blesensorscanner.ui.DeviceListScreen //Man hinh danh sach
import com.nguyenquoctruong.blesensorscanner.ui.PermissionScreen //Man hinh xin quyen
import com.nguyenquoctruong.blesensorscanner.ui.ScannerViewModel //ViewModel quet
import com.nguyenquoctruong.blesensorscanner.ui.openAppSettings //Mo trang cai dat app
import com.nguyenquoctruong.blesensorscanner.ui.theme.BleSensorScannerTheme //Theme cua app
import kotlinx.coroutines.launch //Chay coroutine moi

private const val SCREEN_TRANSITION_MILLIS = 350 //Thoi gian chuyen man hinh

private sealed interface AppScreen{ //Cac man hinh cua app
    val depth: Int //Do sau de biet chuyen toi hay lui
    val key: String //Khoa luu trang thai cuon
    data object Permission : AppScreen{ //Man hinh xin quyen
        override val depth = 0 //Muc goc
        override val key = "permission" //Khoa luu trang thai
    } //Het object Permission
    data object DeviceList : AppScreen{ //Man hinh danh sach
        override val depth = 1 //Sau man hinh xin quyen
        override val key = "list" //Khoa luu trang thai
    } //Het object DeviceList
    data class DeviceDetail(val address: String) : AppScreen{ //Man hinh chi tiet 1 thiet bi
        override val depth = 2 //Sau man hinh danh sach
        override val key = "detail:$address" //Moi thiet bi 1 khoa rieng
    } //Het lop DeviceDetail
} //Het interface AppScreen

class MainActivity : ComponentActivity(){ //Activity duy nhat cua app
    private val scannerViewModel: ScannerViewModel by viewModels() //ViewModel giu trang thai quet

    override fun onCreate(savedInstanceState: Bundle?){ //Tao Activity
        super.onCreate(savedInstanceState) //Goi ham lop cha
        enableEdgeToEdge() //Thanh trang thai va thanh dieu huong trong suot, Scaffold tu xu ly insets
        lifecycle.addObserver(LifecycleEventObserver{ _, event -> //Lang nghe vong doi Activity
            if (event==Lifecycle.Event.ON_START){ //App hien len man hinh
                scannerViewModel.onAppForeground() //Quet lai neu truoc do dang quet
            } else if (event==Lifecycle.Event.ON_STOP){ //App vao nen
                scannerViewModel.onAppBackground() //Dung quet de tiet kiem pin
            } //Het if su kien
        }) //Het addObserver
        setContent { //Gan giao dien Compose
            BleSensorScannerTheme { //Theme Material 3 tu dinh nghia, ho tro sang toi
                BleSensorScannerApp(viewModel = scannerViewModel) //Giao dien goc
            } //Het BleSensorScannerTheme
        } //Het setContent
    } //Het ham onCreate
} //Het lop MainActivity

@Composable //Ham giao dien
fun BleSensorScannerApp(viewModel: ScannerViewModel){ //Chon man hinh can hien, thay cho thu vien Navigation
    val context = LocalContext.current //Ngu canh de mo cai dat
    val environment by viewModel.environment.collectAsState() //Trang thai quyen va Bluetooth
    val demoMode by viewModel.demoMode.collectAsState() //Dang o demo mode khong
    val snackbarHostState = remember{ SnackbarHostState() } //Snackbar dung chung cho moi man hinh
    val saveableStateHolder = rememberSaveableStateHolder() //Giu trang thai cuon cua tung man hinh
    var permissionRequested by rememberSaveable{ mutableStateOf(false) } //Da tu dong xin quyen lan dau chua
    var selectedDeviceAddress by rememberSaveable{ mutableStateOf<String?>(null) } //Thiet bi dang xem chi tiet, null la dang o danh sach
    val permissionLauncher = rememberLauncherForActivityResult(ActivityResultContracts.RequestMultiplePermissions()){ _ -> //Hop thoai xin quyen
        viewModel.refreshPermission() //Doc lai quyen sau khi nguoi dung chon
    } //Het rememberLauncherForActivityResult

    LaunchedEffect(Unit){ //Thu thap thong bao tu ViewModel
        viewModel.messages.collect{ message -> //Moi thong bao
            snackbarHostState.currentSnackbarData?.dismiss() //An thong bao cu de thong bao moi hien ngay
            launch{ snackbarHostState.showSnackbar(message) } //showSnackbar treo toi khi an nen chay coroutine rieng
        } //Het collect
    } //Het LaunchedEffect thong bao

    LaunchedEffect(environment.bleSupported, environment.permissionGranted){ //Tu dong xin quyen 1 lan khi mo app
        if ((environment.bleSupported) && (!environment.permissionGranted) && (!permissionRequested)){ //Co BLE, chua co quyen, chua hoi
            permissionRequested = true //Danh dau da hoi
            permissionLauncher.launch(requiredScanPermissions()) //Hien hop thoai xin quyen
        } //Het if can xin quyen
    } //Het LaunchedEffect xin quyen

    val address = selectedDeviceAddress //Chep ra bien cuc bo de Kotlin smart cast
    val screen: AppScreen = if ((environment.bleSupported) && (!environment.permissionGranted) && (!demoMode)){ //Chua co quyen va khong o demo mode
        AppScreen.Permission //Man hinh xin quyen
    } else if (address!=null){ //Dang chon 1 thiet bi
        AppScreen.DeviceDetail(address) //Man hinh chi tiet
    } else { //Mac dinh
        AppScreen.DeviceList //Man hinh danh sach
    } //Het if chon man hinh

    BackHandler(enabled = screen is AppScreen.DeviceDetail){ //Nut Back he thong khi dang xem chi tiet
        selectedDeviceAddress = null //Quay ve danh sach thay vi thoat app
    } //Het BackHandler

    AnimatedContent( //Chuyen man hinh co hieu ung
        targetState = screen, //Man hinh dich
        modifier = Modifier.fillMaxSize().background(MaterialTheme.colorScheme.background), //Nen dung mau theme trong luc chuyen
        transitionSpec = { //Hieu ung chuyen
            val direction = if (targetState.depth>=initialState.depth){ 1 } else { -1 } //Di sau vao thi truot tu phai, quay lai thi truot tu trai
            (slideInHorizontally(animationSpec = tween(SCREEN_TRANSITION_MILLIS)){ fullWidth -> direction*fullWidth/4 } + fadeIn(animationSpec = tween(SCREEN_TRANSITION_MILLIS))) togetherWith (slideOutHorizontally(animationSpec = tween(SCREEN_TRANSITION_MILLIS)){ fullWidth -> -direction*fullWidth/4 } + fadeOut(animationSpec = tween(SCREEN_TRANSITION_MILLIS/2))) //Truot ngang 1/4 man hinh va mo dan
        }, //Het transitionSpec
        label = "screenTransition" //Ten de debug
    ){ target -> //Man hinh dang ve
        saveableStateHolder.SaveableStateProvider(key = target.key){ //Giu vi tri cuon khi quay lai
            when (target){ //Ve man hinh tuong ung
                AppScreen.Permission -> PermissionScreen( //Man hinh giai thich ly do can quyen
                    onGrantPermission = { permissionLauncher.launch(requiredScanPermissions()) }, //Xin lai quyen
                    onOpenSettings = { openAppSettings(context) }, //Mo cai dat app
                    onTryDemoMode = { viewModel.setDemoMode(true) } //Vao demo mode khong can quyen
                ) //Het PermissionScreen
                AppScreen.DeviceList -> DeviceListScreen( //Man hinh danh sach thiet bi
                    viewModel = viewModel, //Nguon du lieu
                    snackbarHostState = snackbarHostState, //Snackbar dung chung
                    onDeviceClick = { deviceAddress -> selectedDeviceAddress = deviceAddress } //Mo chi tiet Sensor Node
                ) //Het DeviceListScreen
                is AppScreen.DeviceDetail -> DeviceDetailScreen( //Man hinh chi tiet
                    viewModel = viewModel, //Nguon du lieu
                    address = target.address, //Dia chi dang xem
                    snackbarHostState = snackbarHostState, //Snackbar dung chung
                    onBack = { selectedDeviceAddress = null } //Nut Back tren thanh tieu de
                ) //Het DeviceDetailScreen
            } //Het when man hinh
        } //Het SaveableStateProvider
    } //Het AnimatedContent
} //Het ham BleSensorScannerApp
