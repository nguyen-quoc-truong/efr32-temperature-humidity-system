package com.nguyenquoctruong.blesensorscanner.ui //Goi chua giao dien Compose

import android.Manifest //Ten cac quyen Android
import android.annotation.SuppressLint //Tat canh bao lint khi da tu kiem tra quyen
import android.bluetooth.BluetoothAdapter //Hang so ACTION_REQUEST_ENABLE
import android.content.ActivityNotFoundException //Loi khi khong co app xu ly Intent
import android.content.Context //Ngu canh de mo Intent
import android.content.Intent //Doi tuong mo man hinh khac
import android.content.pm.PackageManager //Hang so ket qua kiem tra quyen
import android.net.Uri //Dia chi package cho trang cai dat app
import android.os.Build //Phien ban Android dang chay
import android.provider.Settings //Cac hang so mo trang cai dat he thong
import androidx.compose.foundation.BorderStroke //Vien the canh bao
import androidx.compose.foundation.layout.Arrangement //Sap xep khoang cach
import androidx.compose.foundation.layout.Column //Xep doc
import androidx.compose.foundation.layout.Row //Xep ngang
import androidx.compose.foundation.layout.Spacer //Khoang trong
import androidx.compose.foundation.layout.fillMaxSize //Chiem toan bo man hinh
import androidx.compose.foundation.layout.fillMaxWidth //Chiem toan bo chieu ngang
import androidx.compose.foundation.layout.height //Chieu cao
import androidx.compose.foundation.layout.heightIn //Chieu cao toi thieu cua nut
import androidx.compose.foundation.layout.padding //Khoang dem
import androidx.compose.foundation.layout.size //Kich thuoc co dinh
import androidx.compose.foundation.layout.width //Chieu rong co dinh
import androidx.compose.foundation.rememberScrollState //Trang thai cuon
import androidx.compose.foundation.verticalScroll //Cho phep cuon khi man hinh nho hoac chu to
import androidx.compose.material.icons.Icons //Bo icon Material
import androidx.compose.material.icons.automirrored.filled.BluetoothSearching //Icon dang tim Bluetooth
import androidx.compose.material.icons.filled.PlayArrow //Icon chay demo
import androidx.compose.material.icons.filled.Settings //Icon cai dat
import androidx.compose.material3.Button //Nut chinh
import androidx.compose.material3.Card //The Material 3
import androidx.compose.material3.CardDefaults //Mau mac dinh cua the
import androidx.compose.material3.FilledTonalButton //Nut tong mau nhat
import androidx.compose.material3.Icon //Hien icon
import androidx.compose.material3.MaterialTheme //Mau va kieu chu cua theme
import androidx.compose.material3.OutlinedButton //Nut vien
import androidx.compose.material3.Scaffold //Khung man hinh, tu xu ly insets
import androidx.compose.material3.Text //Hien thi chu
import androidx.compose.material3.TextButton //Nut chi co chu
import androidx.compose.runtime.Composable //Danh dau ham giao dien
import androidx.compose.ui.Alignment //Can chinh
import androidx.compose.ui.Modifier //Bo chinh sua giao dien
import androidx.compose.ui.graphics.Color //Kieu mau
import androidx.compose.ui.graphics.vector.ImageVector //Kieu icon
import androidx.compose.ui.res.stringResource //Doc chuoi tu strings.xml
import androidx.compose.ui.text.font.FontWeight //Do dam chu
import androidx.compose.ui.text.style.TextAlign //Can giua chu
import androidx.compose.ui.unit.dp //Don vi kich thuoc
import androidx.core.content.ContextCompat //Kiem tra quyen tuong thich
import com.nguyenquoctruong.blesensorscanner.R //Tai nguyen cua app
import com.nguyenquoctruong.blesensorscanner.ble.isLocationRequiredForScan //Kiem tra may can quyen vi tri hay khong
import com.nguyenquoctruong.blesensorscanner.ui.components.IconBadge //Icon trong vong tron
import com.nguyenquoctruong.blesensorscanner.ui.components.IllustratedMessage //Hinh minh hoa icon lon

fun openAppSettings(context: Context){ //Mo trang thong tin app de nguoi dung tu cap quyen
    val intent = Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, Uri.fromParts("package", context.packageName, null)) //Trang cai dat cua chinh app nay
    startActivitySafely(context, intent) //Mo an toan, khong crash
} //Het ham openAppSettings

fun openLocationSettings(context: Context){ //Mo trang cai dat Location
    startActivitySafely(context, Intent(Settings.ACTION_LOCATION_SOURCE_SETTINGS)) //Nguoi dung tu bat Location
} //Het ham openLocationSettings

@SuppressLint("MissingPermission") //Quyen BLUETOOTH_CONNECT da duoc kiem tra luc chay ngay ben duoi, thieu thi mo trang cai dat
fun requestEnableBluetooth(context: Context){ //Yeu cau bat Bluetooth
    val canRequestDirectly = (Build.VERSION.SDK_INT<Build.VERSION_CODES.S) || (ContextCompat.checkSelfPermission(context, Manifest.permission.BLUETOOTH_CONNECT)==PackageManager.PERMISSION_GRANTED) //Android 12+ can BLUETOOTH_CONNECT cho ACTION_REQUEST_ENABLE
    if (canRequestDirectly){ //Duoc phep hien hop thoai bat Bluetooth
        try { //Mot so may van nem SecurityException
            context.startActivity(Intent(BluetoothAdapter.ACTION_REQUEST_ENABLE)) //Hop thoai he thong hoi bat Bluetooth
            return //Thanh cong thi dung
        } catch (exception: SecurityException){ //Thieu quyen
            startActivitySafely(context, Intent(Settings.ACTION_BLUETOOTH_SETTINGS)) //Chuyen sang trang cai dat
            return //Da xu ly xong
        } catch (exception: ActivityNotFoundException){ //May khong co hop thoai nay
            startActivitySafely(context, Intent(Settings.ACTION_BLUETOOTH_SETTINGS)) //Chuyen sang trang cai dat
            return //Da xu ly xong
        } //Het try mo hop thoai
    } //Het if duoc phep
    startActivitySafely(context, Intent(Settings.ACTION_BLUETOOTH_SETTINGS)) //Khong co quyen thi mo trang cai dat Bluetooth
} //Het ham requestEnableBluetooth

private fun startActivitySafely(context: Context, intent: Intent){ //Mo man hinh khac, bo qua neu may khong ho tro
    try { //startActivity co the nem loi tren may tuy bien
        context.startActivity(intent) //Mo man hinh
    } catch (exception: ActivityNotFoundException){ //Khong co app xu ly
        return //Bo qua, khong crash
    } //Het try mo man hinh
} //Het ham startActivitySafely

@Composable //Ham giao dien
fun PermissionScreen( //Man hinh giai thich va xin quyen quet Bluetooth
    onGrantPermission: () -> Unit, //Xin lai quyen
    onOpenSettings: () -> Unit, //Mo trang cai dat app
    onTryDemoMode: () -> Unit, //Vao demo mode khong can quyen
    modifier: Modifier = Modifier //Bo chinh sua tu ben ngoai
){ //Bat dau than ham PermissionScreen
    val explanation = if (isLocationRequiredForScan()){ //Android 11 tro xuong
        stringResource(R.string.permission_explanation_location) //Giai thich quyen vi tri
    } else { //Android 12+
        stringResource(R.string.permission_explanation_nearby) //Giai thich quyen thiet bi gan
    } //Het if chon loi giai thich
    Scaffold(modifier = modifier.fillMaxSize(), containerColor = MaterialTheme.colorScheme.background){ innerPadding -> //Khung man hinh, innerPadding tranh thanh trang thai va thanh dieu huong
        Column( //Noi dung cuon doc
            modifier = Modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(innerPadding).padding(horizontal = 24.dp, vertical = 32.dp), //Dem dung insets roi them le
            horizontalAlignment = Alignment.CenterHorizontally, //Can giua
            verticalArrangement = Arrangement.spacedBy(16.dp) //Cach deu
        ){ //Bat dau noi dung Column
            IllustratedMessage( //Minh hoa icon lon, tieu de, giai thich
                icon = Icons.AutoMirrored.Filled.BluetoothSearching, //Icon tim Bluetooth
                iconDescription = stringResource(R.string.permission_title), //Mo ta icon
                title = stringResource(R.string.permission_title), //Tieu de
                message = explanation //Ly do can quyen
            ){ //Cac nut hanh dong
                Spacer(modifier = Modifier.height(8.dp)) //Cach phan chu
                Button(onClick = onGrantPermission, modifier = Modifier.fillMaxWidth().heightIn(min = 52.dp), shape = MaterialTheme.shapes.medium){ //Nut chinh to ro
                    Text(text = stringResource(R.string.button_grant_permission), style = MaterialTheme.typography.titleSmall) //Chu tren nut
                } //Het Button xin quyen
                OutlinedButton(onClick = onOpenSettings, modifier = Modifier.fillMaxWidth().heightIn(min = 52.dp), shape = MaterialTheme.shapes.medium){ //Nut mo cai dat
                    Icon(imageVector = Icons.Filled.Settings, contentDescription = stringResource(R.string.button_open_settings), modifier = Modifier.size(18.dp)) //Icon cai dat
                    Spacer(modifier = Modifier.width(8.dp)) //Cach icon va chu
                    Text(text = stringResource(R.string.button_open_settings), style = MaterialTheme.typography.titleSmall) //Chu tren nut
                } //Het OutlinedButton mo cai dat
                TextButton(onClick = onTryDemoMode, modifier = Modifier.heightIn(min = 48.dp)){ //Nut vao demo mode
                    Icon(imageVector = Icons.Filled.PlayArrow, contentDescription = stringResource(R.string.button_try_demo_mode), modifier = Modifier.size(18.dp)) //Icon chay
                    Spacer(modifier = Modifier.width(6.dp)) //Cach icon va chu
                    Text(text = stringResource(R.string.button_try_demo_mode)) //Chu tren nut
                } //Het TextButton demo mode
            } //Het IllustratedMessage
            Text(text = stringResource(R.string.permission_settings_hint), style = MaterialTheme.typography.bodySmall, color = MaterialTheme.colorScheme.onSurfaceVariant, textAlign = TextAlign.Center) //Huong dan khi hop thoai khong hien nua
        } //Het Column noi dung
    } //Het Scaffold
} //Het ham PermissionScreen

@Composable //Ham giao dien
fun StatusCard( //The canh bao trang thai: Bluetooth tat, Location tat, khong ho tro BLE
    icon: ImageVector, //Icon trang thai
    title: String, //Tieu de the
    message: String, //Noi dung giai thich
    buttonText: String?, //Chu tren nut, null thi khong hien nut
    onButtonClick: () -> Unit, //Hanh dong khi bam nut
    accentColor: Color, //Mau nhan cua canh bao
    modifier: Modifier = Modifier //Bo chinh sua tu ben ngoai
){ //Bat dau than ham StatusCard
    Card( //The Material 3
        modifier = modifier.fillMaxWidth(), //Chiem het chieu ngang
        shape = MaterialTheme.shapes.large, //Bo goc 24 dp
        colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface), //Nen card
        border = BorderStroke(1.dp, accentColor.copy(alpha = 0.4f)) //Vien theo mau canh bao
    ){ //Bat dau noi dung Card
        Row(modifier = Modifier.padding(16.dp), horizontalArrangement = Arrangement.spacedBy(14.dp)){ //Icon ben trai, noi dung ben phai
            IconBadge(icon = icon, description = title, color = accentColor, badgeSize = 44) //Icon trong vong tron
            Column(modifier = Modifier.weight(1f), verticalArrangement = Arrangement.spacedBy(4.dp)){ //Noi dung xep doc
                Text(text = title, style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.Bold) //Tieu de
                Text(text = message, style = MaterialTheme.typography.bodyMedium, color = MaterialTheme.colorScheme.onSurfaceVariant) //Noi dung
                if (buttonText!=null){ //Co nut hanh dong
                    FilledTonalButton(onClick = onButtonClick, modifier = Modifier.padding(top = 6.dp).heightIn(min = 48.dp), shape = MaterialTheme.shapes.small){ //Nut hanh dong
                        Text(text = buttonText) //Chu tren nut
                    } //Het FilledTonalButton
                } //Het if co nut
            } //Het Column noi dung
        } //Het Row
    } //Het Card
} //Het ham StatusCard
