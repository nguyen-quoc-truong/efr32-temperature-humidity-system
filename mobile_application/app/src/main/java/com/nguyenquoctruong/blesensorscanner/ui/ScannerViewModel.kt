package com.nguyenquoctruong.blesensorscanner.ui //Goi chua giao dien Compose

import android.app.Application //Ngu canh ung dung, song lau hon Activity
import androidx.lifecycle.AndroidViewModel //ViewModel co san Application
import androidx.lifecycle.viewModelScope //Pham vi coroutine tu huy khi ViewModel bi huy
import com.nguyenquoctruong.blesensorscanner.R //Tai nguyen cua app
import com.nguyenquoctruong.blesensorscanner.ble.BleScanner //Lop boc BluetoothLeScanner
import com.nguyenquoctruong.blesensorscanner.ble.BluetoothStateMonitor //Theo doi Bluetooth va Location
import com.nguyenquoctruong.blesensorscanner.ble.ScanError //Cac loi quet
import com.nguyenquoctruong.blesensorscanner.ble.hasScanPermission //Kiem tra quyen quet
import com.nguyenquoctruong.blesensorscanner.ble.isLocationRequiredForScan //May can bat Location hay khong
import com.nguyenquoctruong.blesensorscanner.data.ComparisonStatistics //Thong ke do lech 2 cam bien
import com.nguyenquoctruong.blesensorscanner.data.DemoAdvertisementGenerator //Bo sinh goi gia
import com.nguyenquoctruong.blesensorscanner.data.DeviceState //Trang thai 1 thiet bi
import com.nguyenquoctruong.blesensorscanner.data.ReceivedAdvertisement //Mot lan nhan quang ba
import com.nguyenquoctruong.blesensorscanner.data.RssiHistoryPoint //Diem lich su RSSI
import com.nguyenquoctruong.blesensorscanner.data.SensorAdvertisementParser //Bo giai ma du lieu cam bien
import com.nguyenquoctruong.blesensorscanner.data.SensorHistoryPoint //Diem lich su cam bien
import com.nguyenquoctruong.blesensorscanner.data.SensorStatistics //Thong ke MIN MAX AVG
import com.nguyenquoctruong.blesensorscanner.data.manufacturerDataFromStructures //Lay du lieu nha san xuat tu goi tho
import com.nguyenquoctruong.blesensorscanner.data.parseAdvertisingStructures //Tach AD structure
import kotlinx.coroutines.Job //Tham chieu coroutine de huy
import kotlinx.coroutines.delay //Cho khong chan luong
import kotlinx.coroutines.flow.MutableSharedFlow //Luong su kien co the ghi
import kotlinx.coroutines.flow.MutableStateFlow //Luong trang thai co the ghi
import kotlinx.coroutines.flow.SharedFlow //Luong su kien chi doc
import kotlinx.coroutines.flow.SharingStarted //Cach chia se luong
import kotlinx.coroutines.flow.StateFlow //Luong trang thai chi doc
import kotlinx.coroutines.flow.asSharedFlow //Doi luong ghi thanh chi doc
import kotlinx.coroutines.flow.asStateFlow //Doi luong ghi thanh chi doc
import kotlinx.coroutines.flow.combine //Gop nhieu luong thanh mot
import kotlinx.coroutines.flow.stateIn //Doi Flow thanh StateFlow
import kotlinx.coroutines.isActive //Kiem tra coroutine con chay
import kotlinx.coroutines.launch //Chay coroutine moi

data class EnvironmentState( //Trang thai moi truong anh huong toi viec quet
    val bleSupported: Boolean, //May co BLE
    val permissionGranted: Boolean, //Da co quyen quet
    val bluetoothEnabled: Boolean, //Bluetooth dang bat
    val locationEnabled: Boolean, //Location dang bat
    val locationRequired: Boolean //Android 11 tro xuong can Location
){ //Bat dau than lop EnvironmentState
    val locationBlocksScan: Boolean //Location tat lam mat ket qua quet
        get() = (locationRequired) && (!locationEnabled) //Chi tinh tren Android cu
} //Het lop EnvironmentState

class ScannerViewModel(application: Application) : AndroidViewModel(application){ //Giu toan bo trang thai quet, song qua xoay man hinh
    companion object{ //Hang so cua ViewModel
        const val MAX_HISTORY_POINTS = 300 //So diem lich su toi da moi loai
        const val OUT_OF_RANGE_MILLIS = 10_000L //Qua 10 s khong thay goi la ngoai vung
        private const val TOGGLE_DEBOUNCE_MILLIS = 2_000L //Chan bam Start/Stop lien tuc trong 2 s
        private const val SCAN_LIMIT_WINDOW_MILLIS = 30_000L //Cua so 30 s cua gioi han Android
        private const val MAX_SCAN_STARTS = 5 //Android chi cho bat quet 5 lan trong 30 s
        private const val COUNTER_RESTART_THRESHOLD = 32_768 //Buoc nhay lon hon nua vong coi la board khoi dong lai, khong tinh mat goi
        private const val DEMO_INTERVAL_MILLIS = 1_000L //Demo phat 1 goi moi 1 s giong chu ky quang ba mac dinh
        private const val PUBLISH_DELAY_MILLIS = 200L //Gom cap nhat giao dien toi da 5 lan moi giay
    } //Het companion object

    private val stateMonitor = BluetoothStateMonitor(application) //Theo doi Bluetooth va Location
    private val bleScanner = BleScanner(application, stateMonitor.bluetoothAdapter) //Bo quet BLE
    private val demoGenerator = DemoAdvertisementGenerator() //Bo sinh goi gia cho demo mode

    private val deviceMap = LinkedHashMap<String, DeviceState>() //Trang thai thiet bi theo dia chi MAC
    private val sensorHistories = HashMap<String, ArrayDeque<SensorHistoryPoint>>() //Lich su nhiet do do am tung thiet bi
    private val rssiHistories = HashMap<String, ArrayDeque<RssiHistoryPoint>>() //Lich su RSSI tung thiet bi

    private val mutableDevices = MutableStateFlow<List<DeviceState>>(emptyList()) //Danh sach thiet bi da sap xep
    val devices: StateFlow<List<DeviceState>> = mutableDevices.asStateFlow() //Cho giao dien doc
    private val mutableIsScanning = MutableStateFlow(false) //Dang quet (hoac dang chay demo)
    val isScanning: StateFlow<Boolean> = mutableIsScanning.asStateFlow() //Cho giao dien doc
    private val mutableOnlySensorNode = MutableStateFlow(true) //Cong tac loc Sensor Node, mac dinh bat
    val onlySensorNode: StateFlow<Boolean> = mutableOnlySensorNode.asStateFlow() //Cho giao dien doc
    private val mutableDemoMode = MutableStateFlow(false) //Cong tac demo mode
    val demoMode: StateFlow<Boolean> = mutableDemoMode.asStateFlow() //Cho giao dien doc
    private val mutablePermissionGranted = MutableStateFlow(hasScanPermission(application)) //Trang thai quyen quet
    private val mutableMessages = MutableSharedFlow<String>(extraBufferCapacity = 8) //Thong bao hien bang Snackbar
    val messages: SharedFlow<String> = mutableMessages.asSharedFlow() //Cho giao dien thu thap

    val environment: StateFlow<EnvironmentState> = combine( //Gop quyen, Bluetooth, Location thanh 1 trang thai
        mutablePermissionGranted, //Luong quyen
        stateMonitor.bluetoothEnabled, //Luong Bluetooth
        stateMonitor.locationEnabled //Luong Location
    ){ permissionGranted, bluetoothEnabled, locationEnabled -> //Moi khi 1 luong doi
        EnvironmentState(stateMonitor.isBleSupported, permissionGranted, bluetoothEnabled, locationEnabled, isLocationRequiredForScan()) //Tao trang thai moi
    }.stateIn( //Doi thanh StateFlow
        viewModelScope, //Song cung ViewModel
        SharingStarted.Eagerly, //Chay ngay de luon co gia tri moi
        EnvironmentState(stateMonitor.isBleSupported, mutablePermissionGranted.value, stateMonitor.bluetoothEnabled.value, stateMonitor.locationEnabled.value, isLocationRequiredForScan()) //Gia tri ban dau
    ) //Het stateIn

    private var lastToggleMillis = 0L //Lan cuoi bam Start/Stop, dung de chong bam lien tuc
    private val scanStartTimes = ArrayDeque<Long>() //Cac lan bat quet trong 30 s gan nhat
    private var currentScanStartMillis = 0L //Moc bat dau phien quet hien tai, dung de khong tinh khoang nghi vao trung binh
    private var resumeScanOnForeground = false //Truoc khi vao nen co dang quet khong
    private var demoJob: Job? = null //Coroutine phat goi demo
    private var publishJob: Job? = null //Coroutine gom cap nhat giao dien

    init { //Khoi tao ViewModel
        stateMonitor.start() //Bat dau lang nghe Bluetooth va Location
        viewModelScope.launch{ //Thu thap ket qua quet that
            bleScanner.advertisements.collect{ advertisement -> handleAdvertisement(advertisement) } //Xu ly tung goi
        } //Het launch thu thap ket qua
        viewModelScope.launch{ //Thu thap loi quet
            bleScanner.errors.collect{ error -> handleScanError(error) } //Doi loi thanh thong bao
        } //Het launch thu thap loi
        viewModelScope.launch{ //Theo doi Bluetooth bi tat giua chung
            stateMonitor.bluetoothEnabled.collect{ enabled -> //Moi lan Bluetooth doi trang thai
                if ((!enabled) && (bleScanner.isScanning)){ //Dang quet ma Bluetooth tat
                    bleScanner.stopScan() //He thong da dung quet, don dep callback
                    mutableIsScanning.value = false //Cap nhat nut Start/Stop
                } //Het if Bluetooth tat
            } //Het collect Bluetooth
        } //Het launch theo doi Bluetooth
    } //Het khoi init

    fun refreshPermission(){ //Doc lai quyen, goi sau hop thoai xin quyen va khi quay lai tu cai dat
        mutablePermissionGranted.value = hasScanPermission(getApplication()) //Cap nhat trang thai quyen
        stateMonitor.refresh() //Doc lai Bluetooth va Location phong khi bo lo broadcast
    } //Het ham refreshPermission

    fun toggleScan(){ //Nguoi dung bam nut Start/Stop scan
        if (mutableIsScanning.value){ //Dang quet
            stopScanByUser() //Dung
        } else { //Dang dung
            startScanByUser() //Bat dau
        } //Het if dang quet
    } //Het ham toggleScan

    private fun startScanByUser(){ //Bat dau quet do nguoi dung bam
        if (mutableDemoMode.value){ //Demo mode khong dung Bluetooth nen khong bi gioi han
            clearDevices() //Moi phien bat dau tu danh sach trong
            startDemo() //Chay bo sinh goi gia
            return //Xong
        } //Het if demo mode
        if (isToggleTooFast()){ //Bam qua nhanh
            return //Da hien thong bao
        } //Het if bam qua nhanh
        clearDevices() //Thong ke tinh tu luc bat dau quet
        startRealScan() //Bat dau quet that
    } //Het ham startScanByUser

    private fun stopScanByUser(){ //Dung quet do nguoi dung bam
        if (mutableDemoMode.value){ //Dang chay demo
            stopDemo() //Dung bo sinh goi gia
            return //Xong
        } //Het if demo mode
        if (isToggleTooFast()){ //Bam qua nhanh
            return //Da hien thong bao
        } //Het if bam qua nhanh
        bleScanner.stopScan() //Dung quet that
        mutableIsScanning.value = false //Cap nhat giao dien
    } //Het ham stopScanByUser

    private fun isToggleTooFast(): Boolean{ //Chong bam Start/Stop lien tuc trong 2 s
        val now = System.currentTimeMillis() //Thoi diem bam
        if (now - lastToggleMillis<TOGGLE_DEBOUNCE_MILLIS){ //Chua du 2 s tu lan bam truoc
            showMessage(getApplication<Application>().getString(R.string.message_wait_before_toggle)) //Bao nguoi dung cho
            return true //Chan lan bam nay
        } //Het if bam qua nhanh
        lastToggleMillis = now //Ghi nhan lan bam hop le
        return false //Cho phep
    } //Het ham isToggleTooFast

    private fun startRealScan(): Boolean{ //Bat quet that, ton trong gioi han 5 lan trong 30 s cua Android
        val now = System.currentTimeMillis() //Thoi diem hien tai
        while ((scanStartTimes.isNotEmpty()) && (now - scanStartTimes.first()>=SCAN_LIMIT_WINDOW_MILLIS)){ //Bo cac lan bat qua 30 s
            scanStartTimes.removeFirst() //Xoa lan cu nhat
        } //Het vong while
        if (scanStartTimes.size>=MAX_SCAN_STARTS){ //Da bat 5 lan trong 30 s
            val waitSeconds = (scanStartTimes.first() + SCAN_LIMIT_WINDOW_MILLIS - now)/1000 + 1 //So giay can cho, lam tron len
            showMessage(getApplication<Application>().getString(R.string.message_scan_limit, waitSeconds.toInt())) //Bao nguoi dung
            mutableIsScanning.value = false //Khong quet
            return false //Bi chan
        } //Het if vuot gioi han
        val started = bleScanner.startScan(mutableOnlySensorNode.value) //Bat dau quet voi bo loc hien tai
        if (started){ //Thanh cong
            scanStartTimes.addLast(now) //Ghi nhan 1 lan bat quet
            currentScanStartMillis = now //Moc phien quet moi
        } //Het if thanh cong
        mutableIsScanning.value = started //Cap nhat giao dien
        return started //Tra ve ket qua
    } //Het ham startRealScan

    fun setOnlySensorNode(enabled: Boolean){ //Doi cong tac Only Sensor Node
        if (mutableOnlySensorNode.value==enabled){ //Khong doi gi
            return //Bo qua
        } //Het if khong doi
        mutableOnlySensorNode.value = enabled //Luu gia tri moi
        if (enabled){ //Vua bat loc
            removeNonSensorDevices() //Xoa cac thiet bi khong phai Sensor Node
        } //Het if bat loc
        if (bleScanner.isScanning){ //Dang quet that thi phai quet lai voi bo loc moi
            bleScanner.stopScan() //Dung quet cu
            startRealScan() //Quet lai, van tinh vao gioi han 5 lan
        } //Het if dang quet
    } //Het ham setOnlySensorNode

    fun setDemoMode(enabled: Boolean){ //Doi cong tac Demo mode
        if (mutableDemoMode.value==enabled){ //Khong doi gi
            return //Bo qua
        } //Het if khong doi
        if (bleScanner.isScanning){ //Dang quet that
            bleScanner.stopScan() //Demo thay the quet that
        } //Het if dang quet that
        stopDemo() //Dung demo cu neu co
        clearDevices() //Khong tron du lieu that va du lieu gia
        mutableDemoMode.value = enabled //Luu gia tri moi
        if (enabled){ //Vua bat demo
            startDemo() //Tu chay luon de thay du lieu ngay
        } //Het if bat demo
    } //Het ham setDemoMode

    private fun startDemo(){ //Chay coroutine phat goi gia moi 1 s
        if (demoJob?.isActive==true){ //Dang chay roi
            return //Khong chay them
        } //Het if dang chay
        currentScanStartMillis = System.currentTimeMillis() //Moc phien demo moi
        mutableIsScanning.value = true //Giao dien hien dang quet
        demoJob = viewModelScope.launch{ //Coroutine tren luong chinh
            val demoName = getApplication<Application>().getString(R.string.demo_device_name) //Ten hien thi cua thiet bi gia
            while (isActive){ //Lap toi khi bi huy
                val packet = demoGenerator.nextPacket() //Goi 26 byte giong het firmware
                val structures = parseAdvertisingStructures(packet.bytes) //Tach goi bang cung ham cua man hinh chi tiet
                val advertisement = ReceivedAdvertisement( //Tao mo hinh giong ket qua quet that
                    address = DemoAdvertisementGenerator.DEMO_ADDRESS, //MAC gia
                    deviceName = demoName, //Ten co chu Demo de phan biet
                    rssi = packet.rssi, //RSSI gia
                    timeMillis = System.currentTimeMillis(), //Thoi diem phat
                    bytes = packet.bytes, //Goi tho
                    manufacturerData = manufacturerDataFromStructures(structures, SensorAdvertisementParser.COMPANY_IDENTIFIER) //Bo ma cong ty giong Android
                ) //Het khoi tao ReceivedAdvertisement
                handleAdvertisement(advertisement) //Di qua dung luong xu ly cua du lieu that
                delay(DEMO_INTERVAL_MILLIS) //Cho 1 s
            } //Het vong while
        } //Het launch demo
    } //Het ham startDemo

    private fun stopDemo(){ //Dung coroutine demo
        demoJob?.cancel() //Huy coroutine
        demoJob = null //Xoa tham chieu
        if (!bleScanner.isScanning){ //Khong con quet that
            mutableIsScanning.value = false //Cap nhat giao dien
        } //Het if khong quet that
    } //Het ham stopDemo

    fun onAppForeground(){ //Activity ON_START: app quay lai man hinh
        refreshPermission() //Nguoi dung co the vua doi quyen trong cai dat
        if (!resumeScanOnForeground){ //Truoc do khong quet
            return //Khong lam gi them
        } //Het if khong quet truoc do
        resumeScanOnForeground = false //Da xu ly
        if (mutableDemoMode.value){ //Truoc do chay demo
            startDemo() //Chay lai demo
        } else { //Truoc do quet that
            startRealScan() //Quet lai
        } //Het if demo mode
    } //Het ham onAppForeground

    fun onAppBackground(){ //Activity ON_STOP: app vao nen, dung quet de tiet kiem pin
        resumeScanOnForeground = mutableIsScanning.value //Nho trang thai de quet lai
        if (bleScanner.isScanning){ //Dang quet that
            bleScanner.stopScan() //Dung quet
        } //Het if quet that
        stopDemo() //Dung demo neu dang chay
        mutableIsScanning.value = false //Cap nhat trang thai
    } //Het ham onAppBackground

    private fun handleScanError(error: ScanError){ //Doi loi quet thanh thong bao tieng Anh
        val application = getApplication<Application>() //Ngu canh de doc chuoi
        val message = when (error){ //Xet tung loai loi
            is ScanError.Failed -> application.getString(R.string.message_scan_failed, error.errorName, error.errorCode) //onScanFailed
            ScanError.MissingPermission -> application.getString(R.string.message_missing_permission) //Thieu quyen
            ScanError.BluetoothOff -> application.getString(R.string.message_bluetooth_off) //Bluetooth tat
            ScanError.ScannerUnavailable -> application.getString(R.string.message_scanner_unavailable) //Khong co bo quet
        } //Het when loai loi
        mutableIsScanning.value = (bleScanner.isScanning) || (demoJob?.isActive==true) //Loi thuong lam dung quet
        if (error==ScanError.MissingPermission){ //Mat quyen
            refreshPermission() //Hien lai man hinh xin quyen
        } //Het if mat quyen
        showMessage(message) //Hien Snackbar
    } //Het ham handleScanError

    private fun showMessage(message: String){ //Gui thong bao toi giao dien
        mutableMessages.tryEmit(message) //Khong chan, bo dem 8 thong bao
    } //Het ham showMessage

    private fun handleAdvertisement(advertisement: ReceivedAdvertisement){ //Cap nhat trang thai thiet bi tu 1 lan nhan quang ba
        val previous = deviceMap[advertisement.address] //Trang thai cu, null neu lan dau thay
        val sensorAdvertisement = SensorAdvertisementParser.parseManufacturerData(advertisement.manufacturerData) //Giai ma, null neu khong dung dinh dang
        if ((mutableOnlySensorNode.value) && (sensorAdvertisement==null) && (!mutableDemoMode.value)){ //Dang loc ma goi khong phai Sensor Node
            return //Bo qua, phong khi bo loc phan cung cho lot
        } //Het if loc
        val now = advertisement.timeMillis //Thoi diem nhan
        var newPacketCount = previous?.newPacketCount ?: 0 //So goi moi hien tai
        var lostPacketCount = previous?.lostPacketCount ?: 0 //So goi mat hien tai
        var lastCounter = previous?.lastCounter //Bo dem lan truoc
        var dht22Statistics = previous?.dht22Statistics ?: SensorStatistics() //Thong ke DHT22 hien tai
        var aht20Statistics = previous?.aht20Statistics ?: SensorStatistics() //Thong ke AHT20 hien tai
        var comparisonStatistics = previous?.comparisonStatistics ?: ComparisonStatistics() //Thong ke do lech hien tai
        var isNewPacket = false //Goi nay co phai goi du lieu moi khong
        if (sensorAdvertisement!=null){ //Goi co du lieu cam bien
            val counter = sensorAdvertisement.counter //Bo dem cua goi nay
            if (lastCounter==null){ //Lan dau nhan tu thiet bi nay
                isNewPacket = true //Chi ghi nhan, khong tinh mat goi
            } else if (counter!=lastCounter){ //Bo dem doi la co lan do moi
                val difference = SensorAdvertisementParser.counterDifference(lastCounter, counter) //Buoc nhay, xu ly quay vong
                if ((difference>1) && (difference<COUNTER_RESTART_THRESHOLD)){ //Nhay hon 1 buoc la co goi bi mat
                    lostPacketCount += difference - 1 //Cong so goi bi bo qua
                } //Het if mat goi
                isNewPacket = true //Danh dau goi moi
            } //Het if xet bo dem
            if (isNewPacket){ //Co goi du lieu moi
                newPacketCount += 1 //Dem goi moi
                lastCounter = counter //Nho bo dem
                val dht22 = sensorAdvertisement.dht22 //So do DHT22 hoac null
                val aht20 = sensorAdvertisement.aht20 //So do AHT20 hoac null
                if (dht22!=null){ //DHT22 hop le
                    dht22Statistics = dht22Statistics.add(dht22) //Cap nhat MIN MAX AVG cua DHT22
                } //Het if DHT22
                if (aht20!=null){ //AHT20 hop le
                    aht20Statistics = aht20Statistics.add(aht20) //Cap nhat MIN MAX AVG cua AHT20
                } //Het if AHT20
                if ((dht22!=null) && (aht20!=null)){ //Ca 2 hop le moi so sanh duoc
                    comparisonStatistics = comparisonStatistics.add(dht22, aht20) //Cong do lech DHT22 tru AHT20
                } //Het if ca 2 hop le
            } //Het if goi moi
        } //Het if co du lieu cam bien
        var intervalSumMillis = previous?.intervalSumMillis ?: 0L //Tong khoang thoi gian
        var intervalCount = previous?.intervalCount ?: 0 //So khoang thoi gian
        if ((previous!=null) && (previous.lastSeenMillis>=currentScanStartMillis) && (previous.lastSeenMillis>=previous.statisticsStartMillis)){ //Lan nhan truoc cung phien quet, khong tinh khoang nghi
            intervalSumMillis += now - previous.lastSeenMillis //Cong khoang thoi gian tu lan truoc
            intervalCount += 1 //Dem them 1 khoang
        } //Het if tinh khoang thoi gian
        val device = DeviceState( //Trang thai moi cua thiet bi
            address = advertisement.address, //Dia chi MAC
            name = advertisement.deviceName ?: previous?.name, //Goi scan response co the khong co ten, giu ten cu
            rssi = advertisement.rssi, //RSSI moi
            lastSeenMillis = now, //Lan cuoi thay
            latestAdvertisement = sensorAdvertisement ?: previous?.latestAdvertisement, //Giu du lieu cam bien cu neu goi nay khong co
            rawBytes = advertisement.bytes.toList(), //Goi tho moi nhat
            advertisementCount = (previous?.advertisementCount ?: 0) + 1, //Dem lan nhan quang ba
            newPacketCount = newPacketCount, //So goi moi
            lostPacketCount = lostPacketCount, //So goi mat
            lastCounter = lastCounter, //Bo dem lan truoc
            intervalSumMillis = intervalSumMillis, //Tong khoang thoi gian
            intervalCount = intervalCount, //So khoang thoi gian
            dht22Statistics = dht22Statistics, //Thong ke DHT22
            aht20Statistics = aht20Statistics, //Thong ke AHT20
            comparisonStatistics = comparisonStatistics, //Thong ke do lech
            statisticsStartMillis = previous?.statisticsStartMillis ?: now //Moc thong ke giu nguyen
        ) //Het khoi tao DeviceState
        deviceMap[advertisement.address] = device //Luu trang thai moi
        val rssiHistory = rssiHistories.getOrPut(advertisement.address){ ArrayDeque() } //Lich su RSSI cua thiet bi
        addLimited(rssiHistory, RssiHistoryPoint(now, advertisement.rssi)) //RSSI them diem moi lan nhan quang ba
        if ((isNewPacket) && (sensorAdvertisement!=null)){ //Chi them diem cam bien khi co goi moi
            val sensorHistory = sensorHistories.getOrPut(advertisement.address){ ArrayDeque() } //Lich su cam bien
            val point = SensorHistoryPoint( //Diem lich su, cam bien khong hop le de null
                timeMillis = now, //Thoi diem nhan
                statusFlags = sensorAdvertisement.statusFlags, //Byte co trang thai
                dht22TemperatureCelsius = sensorAdvertisement.dht22?.temperatureCelsius, //Nhiet do DHT22
                dht22HumidityPercent = sensorAdvertisement.dht22?.humidityPercent, //Do am DHT22
                aht20TemperatureCelsius = sensorAdvertisement.aht20?.temperatureCelsius, //Nhiet do AHT20
                aht20HumidityPercent = sensorAdvertisement.aht20?.humidityPercent, //Do am AHT20
                counter = sensorAdvertisement.counter, //Bo dem
                rssi = advertisement.rssi //RSSI luc nhan
            ) //Het SensorHistoryPoint
            addLimited(sensorHistory, point) //Them diem
        } //Het if them diem cam bien
        schedulePublish() //Cap nhat giao dien
    } //Het ham handleAdvertisement

    private fun <T> addLimited(history: ArrayDeque<T>, point: T){ //Them diem va giu toi da 300 diem
        history.addLast(point) //Them vao cuoi
        while (history.size>MAX_HISTORY_POINTS){ //Vuot gioi han
            history.removeFirst() //Bo diem cu nhat
        } //Het vong while
    } //Het ham addLimited

    private fun schedulePublish(){ //Gom nhieu goi trong 200 ms thanh 1 lan cap nhat giao dien
        if (publishJob?.isActive==true){ //Da hen cap nhat roi
            return //Lan cap nhat do se lay du lieu moi nhat
        } //Het if da hen
        publishJob = viewModelScope.launch{ //Hen cap nhat
            delay(PUBLISH_DELAY_MILLIS) //Cho gom them goi
            publishDevices() //Phat danh sach moi
        } //Het launch cap nhat
    } //Het ham schedulePublish

    private fun publishDevices(){ //Phat danh sach thiet bi sap xep theo RSSI giam dan
        mutableDevices.value = deviceMap.values.sortedByDescending{ device -> device.rssi } //RSSI manh nhat len dau
    } //Het ham publishDevices

    private fun clearDevices(){ //Xoa toan bo thiet bi va lich su
        publishJob?.cancel() //Huy lan cap nhat dang cho
        deviceMap.clear() //Xoa trang thai
        sensorHistories.clear() //Xoa lich su cam bien
        rssiHistories.clear() //Xoa lich su RSSI
        publishDevices() //Giao dien hien danh sach rong
    } //Het ham clearDevices

    private fun removeNonSensorDevices(){ //Xoa thiet bi khong phai Sensor Node khi bat loc
        val removed = deviceMap.values.filter{ device -> !device.isSensorNode }.map{ device -> device.address } //Dia chi can xoa
        for (address in removed){ //Duyet tung dia chi
            deviceMap.remove(address) //Xoa trang thai
            sensorHistories.remove(address) //Xoa lich su cam bien
            rssiHistories.remove(address) //Xoa lich su RSSI
        } //Het vong for
        publishDevices() //Cap nhat giao dien
    } //Het ham removeNonSensorDevices

    fun resetStatistics(address: String){ //Nut Reset statistics: dem lai tu bay gio, giu bo dem cuoi de goi tiep theo van tinh dung
        val device = deviceMap[address] ?: return //Thiet bi khong con thi bo qua
        deviceMap[address] = device.copy( //Tao trang thai moi voi thong ke bang 0
            advertisementCount = 0, //Dem lai lan nhan quang ba
            newPacketCount = 0, //Dem lai goi moi
            lostPacketCount = 0, //Dem lai goi mat
            intervalSumMillis = 0L, //Xoa tong khoang thoi gian
            intervalCount = 0, //Xoa so khoang
            dht22Statistics = SensorStatistics(), //Xoa MIN MAX AVG cua DHT22
            aht20Statistics = SensorStatistics(), //Xoa MIN MAX AVG cua AHT20
            comparisonStatistics = ComparisonStatistics(), //Xoa thong ke do lech
            statisticsStartMillis = System.currentTimeMillis() //Moc thong ke moi
        ) //Het copy
        sensorHistories[address]?.clear() //Xoa do thi cam bien
        rssiHistories[address]?.clear() //Xoa do thi RSSI
        publishDevices() //Cap nhat ngay
    } //Het ham resetStatistics

    fun sensorHistory(address: String): List<SensorHistoryPoint>{ //Ban sao lich su cam bien de ve do thi va xuat CSV
        return sensorHistories[address]?.toList() ?: emptyList() //Sao chep de giao dien khong doc luc dang sua
    } //Het ham sensorHistory

    fun rssiHistory(address: String): List<RssiHistoryPoint>{ //Ban sao lich su RSSI
        return rssiHistories[address]?.toList() ?: emptyList() //Sao chep de giao dien khong doc luc dang sua
    } //Het ham rssiHistory

    override fun onCleared(){ //ViewModel bi huy khi thoat han app
        bleScanner.stopScan() //Dung quet
        stateMonitor.stop() //Huy dang ky broadcast
        super.onCleared() //Goi ham lop cha
    } //Het ham onCleared
} //Het lop ScannerViewModel
