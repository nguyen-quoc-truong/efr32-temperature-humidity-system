package com.nguyenquoctruong.blesensorscanner.ble //Goi chua cac lop lam viec voi Bluetooth

import android.annotation.SuppressLint //Tat canh bao lint khi da tu kiem tra quyen
import android.bluetooth.BluetoothAdapter //Bo dieu khien Bluetooth
import android.bluetooth.le.ScanCallback //Lop nhan ket qua quet
import android.bluetooth.le.ScanFilter //Bo loc quet
import android.bluetooth.le.ScanResult //Mot ket qua quet
import android.bluetooth.le.ScanSettings //Cau hinh quet
import android.content.Context //Ngu canh ung dung
import com.nguyenquoctruong.blesensorscanner.data.ReceivedAdvertisement //Mo hinh 1 lan nhan quang ba
import com.nguyenquoctruong.blesensorscanner.data.SensorAdvertisementParser //Lay ma cong ty 0xFFFF
import kotlinx.coroutines.channels.BufferOverflow //Chinh sach khi bo dem day
import kotlinx.coroutines.flow.MutableSharedFlow //Luong su kien co the ghi
import kotlinx.coroutines.flow.SharedFlow //Luong su kien chi doc
import kotlinx.coroutines.flow.asSharedFlow //Doi luong ghi thanh chi doc

sealed class ScanError{ //Cac loi co the xay ra khi quet
    data class Failed(val errorCode: Int, val errorName: String) : ScanError() //onScanFailed tra ve ma loi
    data object MissingPermission : ScanError() //Thieu quyen, bat duoc SecurityException
    data object BluetoothOff : ScanError() //Bluetooth dang tat
    data object ScannerUnavailable : ScanError() //Khong lay duoc BluetoothLeScanner
} //Het lop ScanError

private const val SCAN_FAILED_ALREADY_STARTED = 1 //Ma loi 1 cua ScanCallback
private const val SCAN_FAILED_APPLICATION_REGISTRATION_FAILED = 2 //Ma loi 2 cua ScanCallback
private const val SCAN_FAILED_INTERNAL_ERROR = 3 //Ma loi 3 cua ScanCallback
private const val SCAN_FAILED_FEATURE_UNSUPPORTED = 4 //Ma loi 4 cua ScanCallback
private const val SCAN_FAILED_OUT_OF_HARDWARE_RESOURCES = 5 //Ma loi 5, hang so chi co tu API 33 nen tu khai bao
private const val SCAN_FAILED_SCANNING_TOO_FREQUENTLY = 6 //Ma loi 6, hang so chi co tu API 33 nen tu khai bao

fun scanErrorName(errorCode: Int): String{ //Doi ma loi quet thanh ten hang so de de doc
    return when (errorCode){ //Xet tung ma loi
        SCAN_FAILED_ALREADY_STARTED -> "SCAN_FAILED_ALREADY_STARTED" //Da quet bang callback nay roi
        SCAN_FAILED_APPLICATION_REGISTRATION_FAILED -> "SCAN_FAILED_APPLICATION_REGISTRATION_FAILED" //He thong khong dang ky duoc app
        SCAN_FAILED_INTERNAL_ERROR -> "SCAN_FAILED_INTERNAL_ERROR" //Loi ben trong stack Bluetooth
        SCAN_FAILED_FEATURE_UNSUPPORTED -> "SCAN_FAILED_FEATURE_UNSUPPORTED" //May khong ho tro cau hinh quet nay
        SCAN_FAILED_OUT_OF_HARDWARE_RESOURCES -> "SCAN_FAILED_OUT_OF_HARDWARE_RESOURCES" //Het tai nguyen phan cung
        SCAN_FAILED_SCANNING_TOO_FREQUENTLY -> "SCAN_FAILED_SCANNING_TOO_FREQUENTLY" //Bat tat quet qua nhieu lan
        else -> "UNKNOWN_ERROR" //Ma loi chua biet
    } //Het when ma loi
} //Het ham scanErrorName

class BleScanner(private val context: Context, private val bluetoothAdapter: BluetoothAdapter?){ //Boc BluetoothLeScanner, phat ket qua qua SharedFlow
    private val mutableAdvertisements = MutableSharedFlow<ReceivedAdvertisement>(extraBufferCapacity = 256, onBufferOverflow = BufferOverflow.DROP_OLDEST) //Bo dem lon de khong chan callback quet
    val advertisements: SharedFlow<ReceivedAdvertisement> = mutableAdvertisements.asSharedFlow() //Cho ViewModel thu thap
    private val mutableErrors = MutableSharedFlow<ScanError>(extraBufferCapacity = 8, onBufferOverflow = BufferOverflow.DROP_OLDEST) //Luong loi
    val errors: SharedFlow<ScanError> = mutableErrors.asSharedFlow() //Cho ViewModel hien Snackbar
    private var activeCallback: ScanCallback? = null //Callback dang quet, null la dang dung

    val isScanning: Boolean //Dang quet hay khong
        get() = activeCallback!=null //Co callback la dang quet

    private fun createCallback(): ScanCallback{ //Tao callback moi cho moi lan quet
        return object : ScanCallback(){ //Lop an danh ke thua ScanCallback
            override fun onScanResult(callbackType: Int, result: ScanResult){ //Moi goi quang ba nhan duoc
                emitResult(result) //Chuyen thanh ReceivedAdvertisement va phat ra
            } //Het ham onScanResult

            override fun onBatchScanResults(results: MutableList<ScanResult>){ //Chi xay ra khi reportDelay lon hon 0, de phong may la
                for (result in results){ //Duyet tung ket qua
                    emitResult(result) //Phat tung ket qua
                } //Het vong for
            } //Het ham onBatchScanResults

            override fun onScanFailed(errorCode: Int){ //He thong bao loi quet
                activeCallback = null //Quet da dung
                mutableErrors.tryEmit(ScanError.Failed(errorCode, scanErrorName(errorCode))) //Bao loi kem ten de hien Snackbar
            } //Het ham onScanFailed
        } //Het object ScanCallback
    } //Het ham createCallback

    private fun emitResult(result: ScanResult){ //Doi ScanResult thanh mo hinh dung chung
        val record = result.scanRecord //Noi dung goi quang ba da tach san
        val advertisement = ReceivedAdvertisement( //Tao mo hinh
            address = result.device.address, //Dia chi MAC, khong can quyen CONNECT
            deviceName = record?.deviceName, //Ten trong goi, khong goi device.name vi can quyen CONNECT
            rssi = result.rssi, //Cuong do tin hieu
            timeMillis = System.currentTimeMillis(), //Thoi diem nhan theo dong ho thuc de ve do thi
            bytes = record?.bytes ?: ByteArray(0), //Goi tho, co the dem 0 o cuoi
            manufacturerData = record?.getManufacturerSpecificData(SensorAdvertisementParser.COMPANY_IDENTIFIER) //6 byte du lieu da bo ma cong ty
        ) //Het khoi tao ReceivedAdvertisement
        mutableAdvertisements.tryEmit(advertisement) //Phat ra, khong chan luong callback
    } //Het ham emitResult

    @SuppressLint("MissingPermission") //Quyen da duoc kiem tra bang hasScanPermission ngay ben duoi
    fun startScan(onlySensorNode: Boolean): Boolean{ //Bat dau quet, tra ve true neu thanh cong
        if (activeCallback!=null){ //Dang quet roi
            return true //Khong bat lai de tranh SCAN_FAILED_ALREADY_STARTED
        } //Het if dang quet
        if (!hasScanPermission(context)){ //Chua co quyen
            mutableErrors.tryEmit(ScanError.MissingPermission) //Bao thieu quyen
            return false //Khong quet duoc
        } //Het if thieu quyen
        val adapter = bluetoothAdapter //Chep ra bien cuc bo de Kotlin smart cast
        if ((adapter==null) || (!adapter.isEnabled)){ //Khong co Bluetooth hoac dang tat
            mutableErrors.tryEmit(ScanError.BluetoothOff) //Bao Bluetooth tat
            return false //Khong quet duoc
        } //Het if Bluetooth tat
        val scanner = adapter.bluetoothLeScanner //Bo quet BLE, null khi Bluetooth vua tat
        if (scanner==null){ //Khong lay duoc bo quet
            mutableErrors.tryEmit(ScanError.ScannerUnavailable) //Bao loi
            return false //Khong quet duoc
        } //Het if khong co bo quet
        val filters = if (onlySensorNode){ //Chi lay Sensor Node
            listOf(ScanFilter.Builder().setManufacturerData(SensorAdvertisementParser.COMPANY_IDENTIFIER, byteArrayOf()).build()) //Loc theo ma cong ty 0xFFFF, mang rong la khop moi du lieu
        } else { //Khong loc
            emptyList() //Hien moi thiet bi BLE de so sanh
        } //Het if chon bo loc
        val settings = ScanSettings.Builder() //Cau hinh quet, minSdk 26 nen moi ham API 23 deu dung duoc
            .setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY) //Quet lien tuc de khong bo lo goi nao
            .setCallbackType(ScanSettings.CALLBACK_TYPE_ALL_MATCHES) //Bao moi goi, khong chi lan dau
            .setMatchMode(ScanSettings.MATCH_MODE_AGGRESSIVE) //Bao ca goi tin hieu yeu
            .setNumOfMatches(ScanSettings.MATCH_NUM_MAX_ADVERTISEMENT) //So goi khop toi da phan cung cho phep
            .setReportDelay(0) //Bao ngay, khong gom lo
            .build() //Tao doi tuong ScanSettings
        val callback = createCallback() //Callback moi cho lan quet nay
        return try { //startScan co the nem loi
            scanner.startScan(filters, settings, callback) //Bat dau quet
            activeCallback = callback //Luu de dung sau nay
            true //Thanh cong
        } catch (exception: SecurityException){ //Bi thu hoi quyen giua chung
            mutableErrors.tryEmit(ScanError.MissingPermission) //Bao thieu quyen
            false //That bai
        } catch (exception: IllegalStateException){ //Bluetooth vua tat
            mutableErrors.tryEmit(ScanError.BluetoothOff) //Bao Bluetooth tat
            false //That bai
        } //Het try startScan
    } //Het ham startScan

    @SuppressLint("MissingPermission") //stopScan duoc boc try de bat SecurityException
    fun stopScan(){ //Dung quet
        val callback = activeCallback ?: return //Khong quet thi khong can dung
        activeCallback = null //Danh dau da dung truoc de trang thai luon dung
        try { //stopScan co the nem loi khi Bluetooth tat hoac mat quyen
            bluetoothAdapter?.bluetoothLeScanner?.stopScan(callback) //Dung quet, scanner null nghia la he thong da tu dung
        } catch (exception: SecurityException){ //Mat quyen
            return //He thong khong cho goi, bo qua
        } catch (exception: IllegalStateException){ //Bluetooth da tat
            return //Quet da tu dung, bo qua
        } //Het try stopScan
    } //Het ham stopScan
} //Het lop BleScanner
