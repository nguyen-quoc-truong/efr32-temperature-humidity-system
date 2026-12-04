# Temperature and Humidity Monitor (ứng dụng PC)

Ứng dụng Windows viết bằng **C thuần + Win32 API + SQLite**, giao tiếp UART với board EFR32xG21
(BRD4180B + BRD4001A) chạy firmware `firmware/sensor_node`.

Chức năng:

- Kết nối cổng COM (J-Link VCOM của WSTK, 115200 8N1, không flow control), tự gửi `GET CONFIG` sau khi kết nối.
- Hiển thị lần đo mới nhất, cấu hình hiện tại của board, log thô RX/TX có giờ.
- Cấu hình board: `SET PERIOD`, `SET ADV`, `SET FILTER`, `GET CONFIG`, kiểm tra phạm vi trước khi gửi.
- Lưu mọi dòng `DATA` vào SQLite (`measurements.db` cạnh file `.exe`), lưu lệnh đã gửi và các dòng `CONFIG/OK/ERROR` vào bảng `events`.
- Phân tích dữ liệu: thống kê MIN/MAX/AVG bằng SQL theo khoảng thời gian và cảm biến, bảng lịch sử, đồ thị 2 trục tự vẽ bằng GDI (chế độ Live và History), xuất CSV.
- Chế độ mô phỏng (Simulation mode) để thử khi chưa có board.

## Cấu trúc thư mục

```
pc_application/
├── .vscode/tasks.json        Task build (Ctrl+Shift+B) và task chạy test
├── src/
│   ├── main.c                WinMain, vòng lặp thông điệp
│   ├── main_window.c/.h      Tạo control, bố trí, xử lý sự kiện, nối các module
│   ├── serial_port.c/.h      Liệt kê/mở/đóng cổng COM, thread đọc, hàm ghi
│   ├── protocol.c/.h         Phân tích dòng, tạo lệnh, kiểm tra phạm vi (không phụ thuộc Win32)
│   ├── database.c/.h         SQLite: tạo bảng, insert, thống kê, lịch sử, xuất CSV
│   ├── chart.c/.h            Control đồ thị "MeasurementChart" (GDI, double buffering)
│   ├── simulation.c/.h       Chế độ mô phỏng
│   ├── application_messages.h  WM_APP_SERIAL_LINE, WM_APP_SERIAL_DISCONNECTED, ID control
│   ├── application.rc        Nhúng manifest
│   └── application.manifest  Bật giao diện control hiện đại (Common Controls v6) và DPI aware
├── tests/protocol_test.c     Chương trình console kiểm thử protocol.c
└── build/                    Kết quả build (đã nằm trong .gitignore)
```

## 1. Cài đặt công cụ

1. Cài MSYS2 từ <https://www.msys2.org> (mặc định vào `C:\msys64`).
2. Mở **MSYS2 UCRT64** và cài trình biên dịch cùng SQLite:

   ```bash
   pacman -Syu
   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-sqlite3
   ```

   Gói gcc kéo theo binutils (`windres`, `objdump`) và `cpp`.
3. Kiểm tra: `C:/msys64/ucrt64/bin/gcc.exe --version` phải in ra phiên bản (16.2.0).

> Nếu `gcc.exe` không chạy (báo "not a valid application" hoặc file có kích thước 0 byte), cài lại gói:
> `pacman -S mingw-w64-ucrt-x86_64-gcc` trong MSYS2 UCRT64.

## 2. Build

### Bằng VS Code

Mở **thư mục `pc_application`** (File → Open Folder), nhấn **Ctrl+Shift+B**. Task mặc định chạy lần lượt:

1. `Create build folder`: tạo `build/` nếu chưa có.
2. `Compile resources`: `windres` biên dịch `src/application.rc` (manifest) thành `build/application_resource.o`.
3. `Build temperature humidity monitor`: biên dịch toàn bộ file `.c`, link tĩnh, ra `build/temperature_humidity_monitor.exe`.

Kiểm thử bộ phân tích giao thức: **Terminal → Run Task… → Run protocol test** (in `63 tests, 0 failed`).

### Bằng dòng lệnh (PowerShell, đứng trong `pc_application`)

```powershell
$env:PATH = "C:\msys64\ucrt64\bin;" + $env:PATH
if (-not (Test-Path build)) { New-Item -ItemType Directory build | Out-Null }
windres -I src -i src/application.rc -o build/application_resource.o
gcc -std=c11 -Wall -Wextra -O2 -o build/temperature_humidity_monitor.exe src/main.c src/main_window.c src/serial_port.c src/protocol.c src/database.c src/chart.c src/simulation.c build/application_resource.o -mwindows -static -lsqlite3 -lcomctl32 -lcomdlg32 -lgdi32 -ladvapi32
```

Build tối giản không có manifest (vẫn chạy, nhưng control có giao diện kiểu cũ và không tự co giãn theo DPI):

```powershell
gcc -std=c11 -Wall -Wextra -O2 -o build/temperature_humidity_monitor.exe src/*.c -mwindows -lsqlite3 -lcomctl32 -lcomdlg32 -lgdi32 -ladvapi32
```

Test protocol:

```powershell
gcc -std=c11 -Wall -Wextra -O2 -Isrc -o build/protocol_test.exe tests/protocol_test.c src/protocol.c
./build/protocol_test.exe
```

### Chạy trên máy không cài MSYS2

Nhờ `-static`, file `.exe` không cần `libsqlite3-0.dll`, `libgcc_s_seh-1.dll` hay `libwinpthread-1.dll`. Kiểm tra:

```powershell
objdump -p build/temperature_humidity_monitor.exe | Select-String "DLL Name"
```

Kết quả chỉ còn DLL hệ thống (`KERNEL32`, `USER32`, `GDI32`, `COMCTL32`, `comdlg32`, `ADVAPI32`) và
`api-ms-win-crt-*` (Universal CRT, có sẵn trên Windows 10/11). Chỉ cần chép file `.exe`; `measurements.db`
sẽ được tạo cạnh file `.exe` ở lần chạy đầu.

## 3. Cách dùng

### Với board thật

1. Cắm WSTK (BRD4001A) vào PC. Trong Device Manager cổng hiện là **JLink CDC UART Port (COMx)**.
2. Đóng các chương trình đang giữ cổng (MobaXterm, PuTTY, Simplicity Studio console), nếu không sẽ gặp lỗi `Access is denied`.
3. Chọn cổng trong **COM port**, nhấn **Connect**. Ứng dụng tự gửi `GET CONFIG`, khung **Board configuration** hiện PERIOD/ADV/FILTER.
4. Mỗi chu kỳ đo, khung **Latest measurement**, bảng lịch sử, thống kê và đồ thị được cập nhật, bản ghi được lưu vào DB.
5. **Configure board**: nhập giá trị, nhấn **Set** (hoặc Enter). Giá trị ngoài phạm vi bị chặn ngay, kèm thông báo.
   Khi board trả `OK,...`, ứng dụng tự gửi `GET CONFIG` để khung cấu hình luôn khớp với board.
6. Rút cáp khi đang kết nối: ứng dụng tự chuyển về Disconnected và báo lỗi trên thanh trạng thái.

### Chế độ mô phỏng

Tick **Simulation mode** (khi chưa kết nối cổng COM). Mỗi chu kỳ (mặc định 2 s) ứng dụng tạo một dòng
`DATA,SIMULATION,<nhiệt độ>,<độ ẩm>` (nhiệt độ dao động trong 25–30 °C, độ ẩm 55–70 %, có lọc trung bình trượt
giống firmware) và đưa vào **cùng đường xử lý** với dữ liệu thật: log → phân tích → hiển thị → lưu DB → đồ thị.
Lệnh SET/GET được trả lời giống firmware (cùng phạm vi, cùng chuỗi `OK`/`ERROR`/`CONFIG`); `SET PERIOD` đổi luôn chu kỳ tạo dữ liệu giả.

### Lịch sử, thống kê, đồ thị

- **Range**: Last 10 minutes / Last 1 hour / Last 24 hours / All. **Sensor**: All sensors hoặc từng tên có trong DB.
- **Statistics**: số mẫu, MIN/AVG/MAX nhiệt độ và độ ẩm, tính bằng một câu SQL cho khoảng đã chọn.
- **Live**: đồ thị 100 điểm gần nhất, cập nhật mỗi khi có DATA. **History**: đồ thị theo khoảng đã chọn (tối đa 1000 điểm mới nhất).
- Trục trái là nhiệt độ (đỏ), trục phải là độ ẩm (xanh), trục ngang theo thời gian thực. Khoảng mất dữ liệu trên 3 phút thì đường bị ngắt.
- **Export CSV**: xuất toàn bộ bản ghi của khoảng và cảm biến đang chọn (không giới hạn 1000 dòng), cột `id,timestamp,sensor,temperature,humidity`.

## 4. Giao thức UART

Cấu hình: 115200 baud, 8 bit dữ liệu, không parity, 1 stop bit, không flow control. Mỗi bản tin là một dòng ASCII kết thúc bằng `\r\n`.

| Chiều | Bản tin | Ý nghĩa |
|---|---|---|
| Board → PC | `DATA,<sensor>,<temperature>,<humidity>` | Giá trị đã lọc, 1 chữ số thập phân, ví dụ `DATA,DHT22,-5.3,60.5`. Tên cảm biến tổng quát (DHT22, AHT20…) |
| Board → PC | `CONFIG,PERIOD=<ms>,ADV=<ms>,FILTER=<n>` | Gửi lúc khởi động và khi nhận `GET CONFIG` |
| Board → PC | `OK,<PERIOD\|ADV\|FILTER>` | Lệnh SET thành công |
| Board → PC | `ERROR,<message>` | `PERIOD OUT OF RANGE`, `ADV FAILED`, `FILTER OUT OF RANGE`, `UNKNOWN COMMAND`, `DHT22 READ FAILED` |
| Board → PC | dòng khác | Ví dụ `Sensor node started`: chỉ hiện trong log thô |
| PC → Board | `SET PERIOD <ms>` | Chu kỳ đọc cảm biến, 2000–60000 |
| PC → Board | `SET ADV <ms>` | Chu kỳ quảng bá BLE, 20–10240 |
| PC → Board | `SET FILTER <n>` | Số mẫu lọc trung bình trượt, 1–10 (1 = không lọc) |
| PC → Board | `GET CONFIG` | Hỏi cấu hình hiện tại |

Phía PC chấp nhận `\r`, `\n` hoặc `\r\n`, bỏ dòng rỗng, bỏ cả dòng dài hơn 256 ký tự, thay byte không in được bằng `?`.
Dòng `DATA` có nhiệt độ ngoài −100…150 °C hoặc độ ẩm ngoài 0…100 % bị coi là dòng hỏng.

### Luồng xử lý trong ứng dụng

```
Thread đọc (serial_port.c)                      Thread giao diện (main_window.c)
ReadFile overlapped → ghép byte thành dòng
→ malloc chuỗi → PostMessage(WM_APP_SERIAL_LINE) ─▶ log thô → protocol_parse_line
                                                    → hiển thị → INSERT SQLite → đồ thị → free
Timer mô phỏng (simulation.c) → PostMessage ──────▶ (cùng đường xử lý)
```

Thread đọc không chạm vào control giao diện. Khi Disconnect hoặc đóng ứng dụng: bật cờ dừng, `SetEvent`, `CancelIoEx`,
`WaitForSingleObject` rồi mới đóng handle; các dòng còn trong hàng đợi lúc thoát được `free`.

## 5. Cơ sở dữ liệu

File `measurements.db` nằm cùng thư mục với file `.exe`.

```sql
CREATE TABLE IF NOT EXISTS measurements (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  timestamp TEXT NOT NULL,          -- 'YYYY-MM-DD HH:MM:SS' giờ địa phương
  sensor TEXT NOT NULL,             -- DHT22, AHT20, SIMULATION...
  temperature REAL NOT NULL,        -- °C
  humidity REAL NOT NULL            -- %
);
CREATE INDEX IF NOT EXISTS index_measurements_timestamp ON measurements(timestamp);
CREATE TABLE IF NOT EXISTS events (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  timestamp TEXT NOT NULL,
  direction TEXT NOT NULL,          -- 'RX' hoặc 'TX'
  message TEXT NOT NULL             -- CONFIG, OK, ERROR và các lệnh đã gửi
);
```

Mọi câu lệnh dùng prepared statement (`sqlite3_prepare_v2` + `sqlite3_bind_*`). Bộ lọc khoảng thời gian dùng
tham số cho hàm `datetime` của SQLite: `timestamp>=datetime('now', 'localtime', ?1)` với `?1` là `-10 minutes`,
`-1 hours`, `-24 hours`, hoặc `NULL` cho "All".

Xem dữ liệu bằng SQLite CLI (`pacman -S mingw-w64-ucrt-x86_64-sqlite3` đã có sẵn `sqlite3.exe`):

```bash
sqlite3 build/measurements.db "SELECT * FROM measurements ORDER BY id DESC LIMIT 10;"
sqlite3 build/measurements.db "SELECT sensor, COUNT(*), MIN(temperature), MAX(temperature), AVG(humidity) FROM measurements GROUP BY sensor;"
sqlite3 build/measurements.db "SELECT * FROM events ORDER BY id DESC LIMIT 20;"
```

## 6. Xử lý sự cố

| Hiện tượng | Nguyên nhân / cách xử lý |
|---|---|
| `Cannot open COMx: Access is denied (code 5)` | Cổng đang bị chương trình khác mở (MobaXterm, Simplicity Studio). Đóng chương trình đó rồi Connect lại |
| Danh sách cổng trống | Chưa cắm board hoặc chưa cài driver J-Link. Cắm board rồi nhấn **Refresh** |
| Không có dữ liệu sau khi Connect | Kiểm tra firmware đang chạy (LCD có hiện số), đúng cổng JLink CDC UART |
| `ERROR,DHT22 READ FAILED` | Board đọc cảm biến lỗi, kiểm tra dây DHT22 |
| Thanh trạng thái báo lỗi SQLite | File DB bị khóa hoặc thư mục không có quyền ghi; ứng dụng vẫn chạy nhưng không lưu |
