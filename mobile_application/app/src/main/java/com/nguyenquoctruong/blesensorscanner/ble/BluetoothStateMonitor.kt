package com.nguyenquoctruong.blesensorscanner.ble //Goi chua cac lop lam viec voi Bluetooth

import android.Manifest //Ten cac quyen Android
import android.bluetooth.BluetoothAdapter //Bo dieu khien Bluetooth
import android.bluetooth.BluetoothManager //Dich vu he thong quan ly Bluetooth
import android.content.BroadcastReceiver //Lop nhan broadcast tu he thong
import android.content.Context //Ngu canh ung dung
import android.content.Intent //Noi dung broadcast
import android.content.IntentFilter //Bo loc broadcast
import android.content.pm.PackageManager //Kiem tra tinh nang phan cung va quyen
import android.location.LocationManager //Dich vu vi tri, dung de kiem tra Location bat hay tat
import android.os.Build //Phien ban Android dang chay
import androidx.core.content.ContextCompat //Ham tuong thich cho registerReceiver va checkSelfPermission
import androidx.core.location.LocationManagerCompat //isLocationEnabled chay duoc tu API 26
import kotlinx.coroutines.flow.MutableStateFlow //Luong trang thai co the ghi
import kotlinx.coroutines.flow.StateFlow //Luong trang thai chi doc
import kotlinx.coroutines.flow.asStateFlow //Doi luong ghi thanh chi doc

fun isLocationRequiredForScan(): Boolean{ //Android 11 (API 30) tro xuong can bat Location va quyen vi tri moi quet duoc
    return Build.VERSION.SDK_INT<=Build.VERSION_CODES.R //So sanh voi API 30
} //Het ham isLocationRequiredForScan

fun requiredScanPermissions(): Array<String>{ //Danh sach quyen can xin luc chay tuy phien ban Android
    return if (Build.VERSION.SDK_INT>=Build.VERSION_CODES.S){ //Android 12+ (API 31)
        arrayOf(Manifest.permission.BLUETOOTH_SCAN) //Chi can quyen quet thiet bi gan
    } else { //Android 11 tro xuong
        arrayOf(Manifest.permission.ACCESS_FINE_LOCATION) //Bat buoc quyen vi tri chinh xac
    } //Het if chon quyen
} //Het ham requiredScanPermissions

fun hasScanPermission(context: Context): Boolean{ //Kiem tra da duoc cap du quyen quet chua
    return requiredScanPermissions().all{ permission -> //Moi quyen trong danh sach
        ContextCompat.checkSelfPermission(context, permission)==PackageManager.PERMISSION_GRANTED //Phai da duoc cap
    } //Het lambda kiem tra tung quyen
} //Het ham hasScanPermission

class BluetoothStateMonitor(private val context: Context){ //Theo doi Bluetooth va Location bat tat de giao dien tu cap nhat
    private val bluetoothManager: BluetoothManager? = context.getSystemService(BluetoothManager::class.java) //Dich vu Bluetooth, co the null tren may la
    val bluetoothAdapter: BluetoothAdapter? = bluetoothManager?.adapter //Bo dieu khien Bluetooth, null neu may khong co Bluetooth
    val isBleSupported: Boolean = (bluetoothAdapter!=null) && (context.packageManager.hasSystemFeature(PackageManager.FEATURE_BLUETOOTH_LE)) //Phai co ca adapter va tinh nang BLE
    private val locationManager: LocationManager? = context.getSystemService(LocationManager::class.java) //Dich vu vi tri

    private val mutableBluetoothEnabled = MutableStateFlow(readBluetoothEnabled()) //Trang thai Bluetooth hien tai
    val bluetoothEnabled: StateFlow<Boolean> = mutableBluetoothEnabled.asStateFlow() //Cho ben ngoai doc
    private val mutableLocationEnabled = MutableStateFlow(readLocationEnabled()) //Trang thai Location hien tai
    val locationEnabled: StateFlow<Boolean> = mutableLocationEnabled.asStateFlow() //Cho ben ngoai doc
    private var registered = false //Da dang ky receiver chua, tranh dang ky 2 lan

    private val receiver = object : BroadcastReceiver(){ //Nhan broadcast thay doi trang thai tu he thong
        override fun onReceive(context: Context, intent: Intent){ //Duoc goi khi Bluetooth hoac Location doi trang thai
            refresh() //Doc lai ca 2 trang thai
        } //Het ham onReceive
    } //Het object receiver

    fun start(){ //Bat dau lang nghe
        if (registered){ //Da dang ky roi
            return //Khong dang ky lai
        } //Het if da dang ky
        val filter = IntentFilter(BluetoothAdapter.ACTION_STATE_CHANGED) //Broadcast khi Bluetooth bat tat
        filter.addAction(LocationManager.PROVIDERS_CHANGED_ACTION) //Broadcast khi Location bat tat
        ContextCompat.registerReceiver(context, receiver, filter, ContextCompat.RECEIVER_NOT_EXPORTED) //Broadcast he thong van toi duoc du khong export
        registered = true //Danh dau da dang ky
        refresh() //Doc trang thai ngay luc bat dau
    } //Het ham start

    fun stop(){ //Ngung lang nghe khi ViewModel bi huy
        if (!registered){ //Chua dang ky
            return //Khong co gi de huy
        } //Het if chua dang ky
        context.unregisterReceiver(receiver) //Huy dang ky de khong ro ri bo nho
        registered = false //Danh dau da huy
    } //Het ham stop

    fun refresh(){ //Doc lai trang thai, goi them khi app quay lai tu nen
        mutableBluetoothEnabled.value = readBluetoothEnabled() //Cap nhat Bluetooth
        mutableLocationEnabled.value = readLocationEnabled() //Cap nhat Location
    } //Het ham refresh

    private fun readBluetoothEnabled(): Boolean{ //Doc Bluetooth dang bat hay tat
        return try { //Mot so may cu nem SecurityException khi thieu quyen BLUETOOTH
            bluetoothAdapter?.isEnabled==true //Null hoac tat deu tinh la tat
        } catch (exception: SecurityException){ //Thieu quyen
            false //Coi nhu Bluetooth tat
        } //Het try doc trang thai
    } //Het ham readBluetoothEnabled

    private fun readLocationEnabled(): Boolean{ //Doc Location dang bat hay tat
        val manager = locationManager ?: return true //Khong co dich vu vi tri thi khong chan quet
        return LocationManagerCompat.isLocationEnabled(manager) //Ham tuong thich tu API 26
    } //Het ham readLocationEnabled
} //Het lop BluetoothStateMonitor
