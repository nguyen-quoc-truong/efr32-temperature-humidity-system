# BLE Sensor Scanner (Android)

Ứng dụng Android quét BLE, bắt và hiển thị dữ liệu quảng bá (nhiệt độ, độ ẩm, bộ đếm gói) từ board EFR32xG21 (BRD4180B + BRD4001A) chạy firmware `firmware/sensor_node`.
Đây là phần **Điểm cộng 2 – Câu 1**: "Có viết app để bắt data từ thiết bị phát và hiển thị các dữ liệu quảng bá."

App chỉ **quét** (board quảng bá non-connectable), không kết nối GATT.

App nhận được cả hai loại gói của board: **gói thường** (Câu 1) có số đo đọc được, và **gói mã hóa** (Câu 3, chế độ `SET BLE SECURE`). Với gói mã hóa, điện thoại không có khóa nên chỉ hiện bộ đếm và bản mã; việc giải mã do board mesh client làm.

## 1. Yêu cầu môi trường

| Thành phần | Phiên bản |
|---|---|
| Android Studio | Bản có Android Gradle Plugin 9.1 (JDK đi kèm: `jbr`, Java 21) |
| Gradle wrapper | 9.3.1 (tự tải) |
| Kotlin / Compose | Kotlin 2.2.10, Compose BOM 2024.09.00, Material 3 |
| compileSdk / targetSdk | 36 |
| minSdk | 26 (Android 8.0) |
| Điện thoại | Có Bluetooth Low Energy, Android 8.0 trở lên |

Package / applicationId: `com.nguyenquoctruong.blesensorscanner`.
App không dùng thư viện ngoài: chỉ AndroidX + Jetpack Compose; đồ thị tự vẽ bằng `Canvas`.

## 2. Mở bằng Android Studio

1. `File > Open…` rồi chọn thư mục `mobile_application/` (không chọn thư mục gốc của repo).
2. Chờ Gradle sync xong.
3. Nếu sync báo lỗi Java: `File > Settings > Build, Execution, Deployment > Build Tools > Gradle > Gradle JDK`, chọn **jbr-21** (JDK đi kèm Android Studio).

## 3. Build bằng dòng lệnh

Máy có nhiều bản Java (ví dụ Java 25) thì Gradle có thể không chạy, nên phải trỏ `JAVA_HOME` tới JDK của Android Studio.

PowerShell, đứng trong `mobile_application`:

```powershell
$env:JAVA_HOME = "C:\Program Files\Android\Android Studio\jbr"
.\gradlew.bat assembleDebug         # Tạo APK debug
.\gradlew.bat testDebugUnitTest     # Chạy unit test (bộ giải mã gói)
.\gradlew.bat installDebug          # Cài lên điện thoại đang cắm USB
```

APK nằm ở `app/build/outputs/apk/debug/app-debug.apk`.
Kết quả unit test nằm ở `app/build/reports/tests/testDebugUnitTest/index.html`.

## 4. Cài lên điện thoại

1. Bật **Developer options**: `Settings > About phone > Software information`, bấm 7 lần vào **Build number** (trên Samsung).
2. Bật **USB debugging** trong `Settings > Developer options`.
3. Cắm cáp USB, chấp nhận hộp thoại "Allow USB debugging" trên điện thoại.
4. Trong Android Studio chọn thiết bị rồi bấm **Run**, hoặc chạy `.\gradlew.bat installDebug`.

Lần đầu mở app sẽ hỏi quyền:
- Android 12 trở lên: **Nearby devices** (`BLUETOOTH_SCAN`, khai báo `neverForLocation`, nên app không dùng để suy ra vị trí).
- Android 11 trở xuống: **Location** (`ACCESS_FINE_LOCATION`). Đây là yêu cầu bắt buộc của Android cũ để quét BLE, và **Location phải bật** thì mới có kết quả quét.

## 5. Cách dùng

Giao diện Material 3 phong cách dashboard IoT, bảng màu cố định (đã tắt dynamic color để màu không đổi theo hình nền khi chụp hình báo cáo), tự đổi theo chế độ sáng/tối của hệ thống.

### Màn hình danh sách
- **Start scan / Stop scan**: nút nổi ở góc dưới phải. Nút chuyển sang màu đỏ khi đang quét, và điện thoại rung nhẹ khi bấm. Hiệu ứng radar cạnh tiêu đề cho biết app đang quét. Mỗi lần bấm Start, danh sách và thống kê được xóa để bắt đầu một phiên mới.
- **Only Sensor Node** (chip lọc): bật thì chỉ quét gói có Manufacturer Data mã công ty `0xFFFF` (bộ lọc `ScanFilter` chạy ở phần cứng); tắt thì hiện mọi thiết bị BLE xung quanh để so sánh.
- **Demo mode** (chip): xem mục 8.
- **Devices: N**: số thiết bị đã thấy trong 10 s gần nhất.
- **Thẻ Sensor Node**:
  - Hai hàng cảm biến: **DHT22 (1-Wire)** và **AHT20 (I2C)**. Mỗi hàng có nhiệt độ và độ ẩm cỡ chữ lớn, nền tô màu theo giá trị (nhiệt độ: xanh lam < 20 °C, xanh lá 20–28 °C, cam 28–32 °C, đỏ > 32 °C).
  - Cảm biến có bit hợp lệ bằng 0 thì hàng đó hiện **Not available** màu nhạt.
  - Vạch sóng RSSI tô màu (xanh > −60 dBm, vàng −60 đến −75, đỏ < −75).
  - Dòng "Packet #… · Last seen … s ago", đồ thị nhỏ 30 điểm nhiệt độ gần nhất, và chấm **LIVE** nháy mỗi khi có gói dữ liệu mới.
- **Thẻ gói mã hóa** (board ở chế độ `SET BLE SECURE`): biểu tượng ổ khóa, nhãn **Encrypted packet**, bộ đếm hiện tại, RSSI và dòng "AES-CCM, decrypted by the mesh client". Không có ô nhiệt độ, độ ẩm. Bộ lọc **Only Sensor Node** vẫn hiện thiết bị này vì cùng mã công ty `0xFFFF`.
- **Unknown Sensor Node packet**: gói có mã công ty `0xFFFF` và bit 7 của header bằng 1, nhưng sai độ dài hoặc phiên bản lạ. App không đoán nội dung, chỉ hiện header và độ dài.
- **Thiết bị khác**: thẻ gọn một dòng.
- Quá 10 s không nhận gói nào thì thẻ mờ dần và có nhãn **Out of range**.
- Bấm vào thẻ Sensor Node để mở màn hình chi tiết.
- Thẻ cảnh báo tự hiện khi Bluetooth tắt (nút **Turn on Bluetooth**), khi Location tắt trên Android 11 trở xuống, hoặc khi máy không hỗ trợ BLE.

Giới hạn của Android: một app chỉ được bắt đầu quét tối đa **5 lần trong 30 giây**. Nếu vượt, Android âm thầm không trả kết quả. App chặn việc bấm Start/Stop liên tục (cách nhau ít nhất 2 s) và báo bằng Snackbar khi chạm giới hạn 5 lần/30 s. Khi app vào nền thì tự dừng quét để tiết kiệm pin, khi quay lại thì quét tiếp.

### Màn hình chi tiết
- **Hai đồng hồ vòng cung (gauge)**: nhiệt độ (thang −10 đến 50 °C) và độ ẩm (0–100 %), kim chạy mượt tới giá trị mới, có Min/Max nhỏ bên dưới. Gauge lấy số của DHT22; nếu DHT22 không hợp lệ thì lấy AHT20. Tên cảm biến nguồn ghi dưới gauge.
- Ô **RSSI** và **Packet counter** hiện tại.
- **History**: chọn "Temperature & Humidity" hoặc "RSSI".
  - "Temperature & Humidity" vẽ 4 đường: nhiệt độ (trục trái, màu cam) và độ ẩm (trục phải, màu xanh) của cả hai cảm biến. DHT22 nét liền, AHT20 nét đứt. Chỉ thêm điểm khi có **gói dữ liệu mới**. Khi một cảm biến không hợp lệ, đường của nó bị ngắt quãng tại đoạn đó.
  - "RSSI" thêm điểm mỗi lần **nhận quảng bá**.
  - Mỗi đồ thị lưu tối đa 300 điểm. Chạm hoặc kéo ngang trên đồ thị để xem thời gian và giá trị tại điểm gần nhất.
- **Sensor comparison**: trạng thái từng cảm biến (OK / not available) và độ lệch **DHT22 − AHT20** của nhiệt độ và độ ẩm: giá trị hiện tại, và trung bình trên các gói có cả hai cảm biến hợp lệ.
- **Statistics** (lưới 2 cột): số lần nhận quảng bá, số gói dữ liệu mới, số gói mất ước lượng, tỉ lệ mất gói, khoảng thời gian trung bình giữa 2 lần nhận quảng bá, thời điểm nhận cuối, MIN/MAX/AVG nhiệt độ và độ ẩm **riêng từng cảm biến**. Thống kê tính từ lúc bấm Start scan hoặc Reset statistics. Ô Packet loss đổi màu xanh (< 1 %), vàng (1–5 %), đỏ (> 5 %).
- Hai nút trên thanh tiêu đề (nhấn giữ để xem tên nút):
  - **Reset statistics** (biểu tượng làm mới): đếm lại từ bây giờ và xóa đồ thị.
  - **Export CSV** (biểu tượng tải xuống): ghi lịch sử ra `cacheDir/exports/sensor_node_<yyyyMMdd_HHmmss>.csv` rồi mở hộp chia sẻ (Gmail, Drive, Zalo…). Các cột: `time, status_flags, dht22_valid, dht22_temperature_celsius, dht22_humidity_percent, aht20_valid, aht20_temperature_celsius, aht20_humidity_percent, counter, rssi_dbm, packet_type, encrypted_counter`. Cảm biến không hợp lệ thì cột `_valid` = 0 và hai ô giá trị để trống. `packet_type` là `plain` hoặc `encrypted`. Dòng `encrypted` chỉ có `time`, `rssi_dbm` và `encrypted_counter`; các cột trạng thái, số đo và `counter` để trống vì nằm trong bản mã hoặc không có trong gói.
- **Khi board phát gói mã hóa**, phần gauge, đồ thị nhiệt độ và thống kê cảm biến được thay bằng:
  - Bộ đếm hiện tại và **Highest counter seen** (bộ đếm lớn nhất đã thấy).
  - **New packets in the last minute**: số gói có bộ đếm tăng trong 60 s gần nhất; gói trùng bộ đếm không tính.
  - **Last packet received**: giờ nhận gói gần nhất.
  - **Encrypted data**: 6 byte bản mã và 4 byte tag dạng hex.
  - Đồ thị RSSI.
  - Cảnh báo **Counter went backwards** nếu từng nhận bộ đếm nhỏ hơn bộ đếm lớn nhất đã thấy (xem mục 6). Cảnh báo giữ lại tới khi bấm Reset statistics.
- **Board đổi chế độ PLAIN ↔ SECURE** (cùng địa chỉ MAC): giao diện tự đổi theo gói mới nhất, lịch sử số đo cũ vẫn giữ. Đồ thị nhiệt độ bị ngắt ở đoạn board phát gói mã hóa, vì đoạn đó không có số đo đọc được.
- **Raw data** (bảng trượt từ dưới lên):
  - Gói quảng bá dạng hex (đã cắt phần byte 0 đệm ở cuối), chọn và copy được, hoặc bấm nút copy.
  - Mỗi AD structure được tô một màu nền riêng, và ô giải mã bên dưới (Length, Type, Meaning, Value) dùng đúng màu đó để dễ đối chiếu byte nào thuộc trường nào.
  - Structure Manufacturer có thêm bảng **Field | Bytes | Value** cho từng trường: Company ID, Status flags (kèm giải thích từng bit), nhiệt độ/độ ẩm DHT22, nhiệt độ/độ ẩm AHT20, Measurement counter. Trường của cảm biến không hợp lệ ghi "Ignored (sensor invalid)" màu nhạt. Với gói mã hóa, bảng gồm Company ID, Header, Counter, Ciphertext, Authentication tag.

## 6. Định dạng gói quảng bá

### 6.1. Gói thường (`SET BLE PLAIN`)

Legacy advertising, non-connectable, chu kỳ mặc định 1000 ms (đổi được 20–10240 ms từ PC bằng `SET ADV <ms>`). Board đo bằng hai cảm biến: **DHT22** (1-Wire) và **AHT20** (I2C). Gói dài **31 byte**, đúng bằng giới hạn của legacy advertising:

| Byte | Giá trị | Ý nghĩa |
|---|---|---|
| 0–2 | `02 01 06` | Flags: LE General Discoverable, BR/EDR not supported |
| 3–15 | `0C 09` + `"Sensor Node"` | Complete Local Name (11 ký tự) |
| 16–17 | `0E FF` | Manufacturer Specific Data, dài 14 byte |
| 18–19 | `FF FF` | Company ID `0xFFFF` (little-endian) |
| 20 | cờ trạng thái | bit 0 = DHT22 hợp lệ, bit 1 = AHT20 hợp lệ |
| 21–22 | nhiệt độ DHT22 × 10 | int16 little-endian, **có dấu** (`CB FF` = −53 = −5.3 °C) |
| 23–24 | độ ẩm DHT22 × 10 | uint16 little-endian (`5D 02` = 605 = 60.5 %) |
| 25–26 | nhiệt độ AHT20 × 10 | int16 little-endian, có dấu |
| 27–28 | độ ẩm AHT20 × 10 | uint16 little-endian |
| 29–30 | bộ đếm chu kỳ đo | uint16 little-endian, tăng 1 mỗi chu kỳ đo, quay vòng 65535 → 0 |

Ví dụ gói có cả hai cảm biến hợp lệ (cờ `03`): DHT22 25.3 °C / 60.5 %, AHT20 25.1 °C / 61.2 %, bộ đếm 7:

```
02 01 06 0C 09 53 65 6E 73 6F 72 20 4E 6F 64 65 0E FF FF FF 03 FD 00 5D 02 FB 00 64 02 07 00
```

Trên Android, `scanRecord.getManufacturerSpecificData(0xFFFF)` trả về **11 byte** đã bỏ Company ID: index 0 là cờ, 1–2 / 3–4 là DHT22, 5–6 / 7–8 là AHT20, 9–10 là bộ đếm. App kiểm tra mảng khác null và dài ít nhất 11 byte, sai thì bỏ qua gói. Phần giải mã nằm ở `data/SensorAdvertisementParser.kt` và `data/AdvertisingStructure.kt` (Kotlin thuần, có unit test).

Khi một cảm biến lỗi, firmware chỉ **tắt bit hợp lệ**, còn 4 byte của cảm biến đó vẫn giữ giá trị cũ. Vì vậy app dựa vào bit hợp lệ để bỏ qua các byte này: cảm biến đó được coi là không có số đo (`null`), không hiển thị và không đưa vào thống kê. Bộ đếm vẫn tăng mỗi chu kỳ đo kể cả khi cả hai cảm biến đều lỗi, nên phép tính mất gói không bị ảnh hưởng.

Lưu ý khi cắt phần đệm của `scanRecord.bytes`: không cắt mù quáng mọi byte 0 ở cuối, vì byte cuối của gói là byte cao của bộ đếm và thường **bằng 0** (ví dụ `07 00`). App chỉ cắt phần nằm sau AD structure hợp lệ cuối cùng.

### 6.2. Gói mã hóa (`SET BLE SECURE`)

Cũng là gói legacy 31 byte, cùng mã công ty `0xFFFF`:

| Byte | Giá trị | Ý nghĩa |
|---|---|---|
| 0–2 | `02 01 06` | Flags |
| 3–11 | `08 09` + `"SensorS"` | Complete Local Name (7 ký tự) |
| 12–13 | `12 FF` | Manufacturer Specific Data, dài 18 byte |
| 14–15 | `FF FF` | Company ID `0xFFFF` (little-endian) |
| 16 | `81` | Header: bit 7 = 1 là gói mã hóa, bit 0–6 = phiên bản 1 |
| 17–20 | bộ đếm | uint32 little-endian, **không mã hóa**, tăng 1 mỗi chu kỳ đo, không bao giờ lặp lại |
| 21–26 | bản mã | 6 byte số đo mã hóa AES-128-CCM |
| 27–30 | tag | 4 byte tag xác thực |

Ví dụ gói có bộ đếm 16:

```
02 01 06 08 09 53 65 6E 73 6F 72 53 12 FF FF FF 81 10 00 00 00 3A 91 5C 07 E2 4B 19 C8 6D 2F
```

Cách nhận diện (`SensorAdvertisementParser.parsePacket`), dựa vào byte đầu tiên sau mã công ty:

| Byte đầu | Độ dài sau mã công ty | Kết quả |
|---|---|---|
| bit 7 = 0 | ≥ 11 | `PlainSensorAdvertisement` (gói thường) |
| `0x81` | đúng 15 | `EncryptedSensorAdvertisement` |
| bit 7 = 1, trường hợp khác | bất kỳ | `UnknownSensorAdvertisement`, không đọc như gói thường |

Bộ đếm được giữ ở kiểu `Long` để `0xFFFFFFFF` ra 4294967295 chứ không thành số âm.

**Cảnh báo Counter went backwards.** Bộ đếm của board không bao giờ giảm, kể cả sau khi reset, nên bộ đếm nhỏ hơn giá trị lớn nhất đã thấy là dấu hiệu gói bị phát lại. Giới hạn cần biết: điện thoại không có khóa nên không kiểm tra được tag. Nếu nhận một **gói giả có bộ đếm cao hơn thật** (lệnh `TEST FORGED` của firmware tăng bộ đếm thêm 500), app sẽ coi đó là bộ đếm lớn nhất. Các gói thật sau đó bị xem là đi lùi và không được đếm là gói mới. Bấm **Reset statistics** để theo dõi lại từ đầu. Chỉ board mesh client mới phân biệt chắc chắn được gói thật, gói giả và gói phát lại.

## 7. Cách tính tỉ lệ mất gói

Chu kỳ quảng bá (mặc định 1 s) thường ngắn hơn chu kỳ đo (mặc định 2 s, đổi được 2–60 s bằng `SET PERIOD <ms>`), nên cùng một giá trị bộ đếm được nhận nhiều lần. Đó không phải lỗi:

- **Advertisement received**: mỗi lần callback quét trả về gói của thiết bị.
- **New data packet**: chỉ khi bộ đếm **khác** giá trị trước đó.

Khi bộ đếm đổi:

```
difference = (current - previous + 65536) % 65536     // xử lý quay vòng 65535 → 0
nếu difference > 1: lost += difference - 1
packet loss % = lost / (new + lost) × 100
```

- Lần đầu nhận từ một thiết bị: chỉ ghi nhận, không tính mất.
- Tỉ lệ này chỉ tính trên gói thường. Bộ đếm gói thường vẫn tăng khi board đang phát gói mã hóa, nên gói thường đầu tiên sau khi quay về PLAIN không bị tính là mất gói.
- Ví dụ: bộ đếm nhảy từ 5 lên 8 thì mất 2 gói (6 và 7). Từ 65535 về 0 là bước bình thường, không mất.
- Nếu bước nhảy ≥ 32768 (bộ đếm "lùi", thường do bấm reset board nên bộ đếm bắt đầu lại từ 1), app coi là board khởi động lại và **không** cộng vào số gói mất, để tỉ lệ không bị đẩy lên gần 100 %.
- Khoảng thời gian trung bình chỉ tính giữa 2 lần nhận trong cùng một phiên quét, nên khoảng nghỉ khi app ở nền không bị tính vào.

## 8. Demo mode (thử khi chưa có board)

Bật công tắc **Demo mode** trên màn hình danh sách, hoặc bấm **Try demo mode** ở màn hình xin quyền. Demo mode không cần Bluetooth hay quyền.

- Tạo thiết bị giả **Sensor Node (Demo)**, MAC `00:00:00:00:00:01`.
- Mỗi 1 s phát một gói 31 byte **giống hệt từng byte** gói của firmware (`buildAdvertisingPacket` trong `data/DemoAdvertisementGenerator.kt`, có unit test so sánh với gói mẫu). Gói này đi qua **cùng** `parseAdvertisingStructures`, `SensorAdvertisementParser` và luồng ViewModel như dữ liệu thật.
- Nhiệt độ DHT22 dao động trong 25–30 °C, độ ẩm 55–70 %. AHT20 bám theo DHT22 với độ lệch cố định khoảng −0.3 °C và +1.2 %, cộng một chút nhiễu, để thẻ Sensor comparison có số liệu dễ kiểm tra. RSSI ngẫu nhiên −80 đến −50 dBm.
- Khoảng 8 % số lần đo, **AHT20 "mất kết nối"** trong 2–5 chu kỳ đo: bit hợp lệ của AHT20 tắt, còn 4 byte cũ vẫn giữ nguyên giống firmware. Dùng để thử hàng "Not available", đường AHT20 bị ngắt trên đồ thị và ô trống trong CSV.
- Bộ đếm tăng mỗi 2 s, nên số lần nhận quảng bá ≈ 2 × số gói mới. Khoảng 10 % số lần đo, bộ đếm cố ý nhảy 2 bước để mô phỏng mất gói, nên tỉ lệ mất gói hiển thị khoảng 10 %.
- **Encrypted demo** (chip ổ khóa, chỉ hiện khi Demo mode đang bật): thiết bị giả chuyển sang phát gói mã hóa đúng định dạng mục 6.2, tên **SensorS (Demo)**, bộ đếm tăng mỗi giây, 10 byte cuối (bản mã và tag) ngẫu nhiên. MAC giữ nguyên nên bật tắt chip này chính là thử việc board đổi chế độ PLAIN ↔ SECURE. Gói cũng đi qua cùng bộ nhận diện và ViewModel như dữ liệu thật.
- Start/Stop scan khi đang ở Demo mode sẽ tạm dừng hoặc chạy tiếp bộ phát giả. Tắt Demo mode thì xóa thiết bị giả.

## 9. Cấu trúc mã nguồn

```
app/src/main/java/com/nguyenquoctruong/blesensorscanner/
├── MainActivity.kt                 Chọn màn hình, xin quyền, vòng đời ON_START/ON_STOP
├── ble/
│   ├── BleScanner.kt               Bọc BluetoothLeScanner, ScanFilter, ScanSettings, mã lỗi
│   └── BluetoothStateMonitor.kt    Theo dõi Bluetooth/Location bật tắt, kiểm tra quyền
├── data/
│   ├── SensorAdvertisement.kt      Các loại gói: thường, mã hóa, không rõ định dạng
│   ├── SensorAdvertisementParser.kt Nhận diện loại gói, giải mã gói thường, đọc bộ đếm gói mã hóa
│   ├── AdvertisingStructure.kt     Tách AD structure, hex, cắt phần đệm
│   ├── DeviceState.kt              Trạng thái thiết bị, thống kê, điểm lịch sử
│   ├── DeviceStateUpdater.kt       Tính trạng thái mới từ mỗi gói, xử lý đổi chế độ PLAIN ↔ SECURE
│   ├── EncryptedPacketStatistics.kt Đếm gói mã hóa mới mỗi phút, phát hiện bộ đếm đi lùi
│   ├── DemoAdvertisementGenerator.kt Tạo gói giả cho Demo mode
│   └── CsvExporter.kt              Ghi CSV và chia sẻ qua FileProvider
└── ui/
    ├── ScannerViewModel.kt         Trạng thái quét, mất gói, lịch sử, debounce
    ├── DeviceListScreen.kt         Màn hình danh sách
    ├── DeviceDetailScreen.kt       Màn hình chi tiết
    ├── EncryptedPacketDetail.kt    Nội dung chi tiết của gói mã hóa và gói không rõ định dạng
    ├── LineChart.kt                Đồ thị Canvas dùng chung
    ├── PermissionScreen.kt         Màn hình xin quyền, thẻ cảnh báo
    ├── components/                 Gauge, DeviceCard, SignalBars, Sparkline, RadarPulse,
    │                               StatisticTile, AnimatedNumber, IllustratedMessage, dữ liệu mẫu cho @Preview
    └── theme/                      Bảng màu riêng (tắt dynamic color), typography, bo góc
app/src/test/java/com/nguyenquoctruong/blesensorscanner/
├── SensorAdvertisementParserTest.kt
├── EncryptedAdvertisementTest.kt
├── DeviceStateUpdaterTest.kt
├── AdvertisingStructureTest.kt
└── CsvExporterTest.kt
```

## 10. Kiểm tra với board thật

1. Cấp nguồn board và kiểm tra LCD đang hiện nhiệt độ/độ ẩm.
2. Mở app, bấm **Start scan**. Thẻ **Sensor Node** phải hiện trong vài giây.
3. So sánh nhiệt độ, độ ẩm và bộ đếm với LCD và ứng dụng PC: giá trị phải khớp (lệch tối đa một chu kỳ đo).
4. Mở chi tiết, kiểm tra bảng AD structure: Flags `0x06`, tên `"Sensor Node"`, Manufacturer `0xFFFF`.
5. Từ ứng dụng PC:
   - `SET ADV 100`: số lần nhận quảng bá tăng nhanh (khoảng 10 lần/s), khoảng thời gian trung bình giảm còn khoảng 100 ms, nhưng số gói mới không đổi.
   - `SET ADV 5000`: quảng bá thưa hơn chu kỳ đo, nên sẽ thấy gói bị "mất" (bộ đếm nhảy nhiều bước). Đây là mất do quảng bá chậm hơn đo, không phải lỗi sóng.
   - `SET PERIOD 10000` (đơn vị ms): số gói mới tăng chậm (1 gói/10 s), đồ thị nhiệt độ/độ ẩm thưa điểm hơn, đồ thị RSSI vẫn dày.
6. Mang điện thoại ra xa để quan sát RSSI giảm, tỉ lệ mất gói tăng và thẻ chuyển sang **Out of range** sau 10 s.
7. Gửi `SET BLE SECURE` từ ứng dụng PC:
   - Trong tối đa một chu kỳ đo, thẻ phải đổi sang ổ khóa, tên **SensorS**, địa chỉ MAC không đổi.
   - Bộ đếm và tốc độ gói mới phải khớp chu kỳ đo (ví dụ chu kỳ 2 s thì khoảng 30 gói mới mỗi phút).
   - Gửi `TEST REPLAY` (cần board đã phát ít nhất 5 gói mã hóa): màn hình chi tiết phải hiện **Counter went backwards**.
8. Gửi `SET BLE PLAIN`: số đo hiện lại, đồ thị cũ còn nguyên và bị ngắt ở đoạn SECURE.
