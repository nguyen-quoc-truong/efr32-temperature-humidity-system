# BLE Sensor Scanner

App Android quét gói quảng bá BLE của board EFR32xG21 chạy `firmware/sensor_node` và hiển thị nhiệt độ, độ ẩm, bộ đếm gói. App chỉ quét, không kết nối với board.

App nhận hai loại gói:
- **Gói thường** (`SET BLE PLAIN`): đọc và hiện số đo của DHT22 và AHT20.
- **Gói mã hóa** (`SET BLE SECURE`): app không có khóa nên chỉ hiện bộ đếm và chuỗi hex. Board mesh client làm việc giải mã.

## 1. Build và cài đặt

Cần Android Studio (kèm JDK 21) và điện thoại Android 8.0 trở lên có Bluetooth LE.

PowerShell, trong thư mục `mobile_application`:

```powershell
$env:JAVA_HOME = "C:\Program Files\Android\Android Studio\jbr"
.\gradlew.bat assembleDebug
.\gradlew.bat testDebugUnitTest
.\gradlew.bat installDebug
```

- File APK: `app/build/outputs/apk/debug/app-debug.apk`.
- `installDebug` cần điện thoại cắm USB và đã bật USB debugging.
- Mở bằng Android Studio: chọn thư mục `mobile_application`, không chọn thư mục gốc của repo.

Lần đầu mở, app xin quyền **Nearby devices** (Android 12 trở lên) hoặc **Location** (Android 11 trở xuống). Android 11 trở xuống còn phải bật Location thì mới có kết quả quét.

## 2. Cách dùng

### Danh sách thiết bị
- **Start scan / Stop scan**: bắt đầu hoặc dừng quét. Mỗi lần Start sẽ xóa dữ liệu của lần quét trước.
- **Only Sensor Node**: chỉ giữ thiết bị phát mã công ty `0xFFFF`, gồm cả tên `Sensor Node` và `SensorS`. Tắt đi thì hiện mọi thiết bị BLE xung quanh.
- Thẻ gói thường có nhiệt độ và độ ẩm của từng cảm biến. Cảm biến lỗi hiện **Not available**.
- Thẻ gói mã hóa có ổ khóa, nhãn **Encrypted packet** và bộ đếm, không có số đo.
- Gói có mã công ty `0xFFFF` nhưng sai định dạng hiện **Unknown Sensor Node packet**.
- Quá 10 s không nhận được gói thì thẻ mờ đi và ghi **Out of range**.

Android chỉ cho bắt đầu quét 5 lần trong 30 giây, nên app chặn khi bấm quá nhanh và hiện thông báo.

### Chi tiết thiết bị
Với gói thường:
- Đồng hồ nhiệt độ và độ ẩm, lấy DHT22 trước, DHT22 lỗi thì lấy AHT20.
- Đồ thị nhiệt độ và độ ẩm (DHT22 nét liền, AHT20 nét đứt) hoặc đồ thị RSSI, tối đa 300 điểm. Chạm vào đồ thị để xem giá trị.
- Độ lệch giữa hai cảm biến, thống kê min / max / avg và tỉ lệ mất gói.

Với gói mã hóa:
- Bộ đếm, số gói mới trong 1 phút, thời điểm nhận gói gần nhất, đồ thị RSSI, 6 byte bản mã và 4 byte tag.
- Cảnh báo **Counter went backwards** khi nhận bộ đếm nhỏ hơn bộ đếm lớn nhất đã thấy.

Board đổi chế độ thì màn hình đổi theo, lịch sử số đo vẫn giữ. Đồ thị bị ngắt ở đoạn board phát gói mã hóa.

Các nút khác:
- **Reset statistics**: xóa thống kê, đồ thị và cảnh báo.
- **Export CSV**: xuất lịch sử và mở hộp chia sẻ.
- **Raw data**: xem gói dạng hex và ý nghĩa từng trường.

### File CSV
Các cột: `time, status_flags, dht22_valid, dht22_temperature_celsius, dht22_humidity_percent, aht20_valid, aht20_temperature_celsius, aht20_humidity_percent, counter, rssi_dbm, packet_type, encrypted_counter`.

Cảm biến lỗi thì ô giá trị để trống. Dòng `encrypted` chỉ có `time`, `rssi_dbm`, `packet_type` và `encrypted_counter`.

### Demo mode
Tạo một thiết bị giả để thử app khi không có board, không cần Bluetooth. Gói giả có cùng định dạng với firmware và đi qua cùng phần xử lý với gói thật. Demo thỉnh thoảng bỏ một số đếm và cho AHT20 mất kết nối. Bật thêm **Encrypted demo** để thiết bị giả phát gói mã hóa.

## 3. Định dạng gói

Cả hai loại đều là gói quảng bá legacy 31 byte, số nhiều byte xếp theo little-endian.

### Gói thường

| Byte | Nội dung |
|---|---|
| 0–2 | `02 01 06`: Flags |
| 3–15 | `0C 09` + `"Sensor Node"`: tên |
| 16–17 | `0E FF`: dữ liệu nhà sản xuất, dài 14 |
| 18–19 | `FF FF`: mã công ty |
| 20 | cờ trạng thái: bit 0 là DHT22 hợp lệ, bit 1 là AHT20 hợp lệ |
| 21–22, 23–24 | nhiệt độ (int16) và độ ẩm (uint16) của DHT22, nhân 10 |
| 25–26, 27–28 | nhiệt độ (int16) và độ ẩm (uint16) của AHT20, nhân 10 |
| 29–30 | bộ đếm chu kỳ đo, uint16 |

Khi cảm biến lỗi, firmware tắt bit hợp lệ nhưng giữ nguyên số đo cũ trong gói, nên app chỉ đọc số đo khi bit đang bật.

### Gói mã hóa

| Byte | Nội dung |
|---|---|
| 0–2 | `02 01 06`: Flags |
| 3–11 | `08 09` + `"SensorS"`: tên |
| 12–13 | `12 FF`: dữ liệu nhà sản xuất, dài 18 |
| 14–15 | `FF FF`: mã công ty |
| 16 | `81`: bit 7 báo gói mã hóa, 7 bit còn lại là phiên bản |
| 17–20 | bộ đếm uint32, không mã hóa |
| 21–26 | 6 byte số đo mã hóa AES-128-CCM |
| 27–30 | 4 byte tag xác thực |

## 4. Tỉ lệ mất gói và bộ đếm

Board phát lặp lại một gói cho tới lần đo tiếp theo, nên app chỉ tính là gói mới khi bộ đếm đổi:

```
difference = (current - previous + 65536) % 65536
nếu difference > 1: lost += difference - 1
packet loss = lost / (new + lost) × 100 %
```

- Bộ đếm nhảy từ 32768 bước trở lên được coi là board khởi động lại, không tính mất gói.
- Đoạn board phát gói mã hóa không tính vào mất gói.
- App không kiểm tra được tag. Sau lệnh `TEST FORGED`, gói giả có bộ đếm cao hơn thật nên gói thật tiếp theo cũng bị cảnh báo. Bấm **Reset statistics** để theo dõi lại.

## 5. Mã nguồn

| Thư mục | Nội dung |
|---|---|
| `ble/` | Quét BLE, theo dõi trạng thái Bluetooth và Location |
| `data/` | Đọc gói, tính thống kê, tạo gói demo, xuất CSV |
| `ui/` | ViewModel, các màn hình, đồ thị |
| `ui/components/` | Thành phần giao diện dùng chung |
| `ui/theme/` | Màu, kiểu chữ |

Unit test nằm trong `app/src/test`.
