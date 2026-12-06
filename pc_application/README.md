# Temperature and Humidity Monitor (ứng dụng PC)

Ứng dụng Windows viết bằng **C thuần + Win32 API + SQLite**, giao tiếp UART với board EFR32xG21
(BRD4180B + BRD4001A) chạy firmware `firmware/sensor_node` (2 cảm biến: DHT22 1-Wire và AHT20 I2C).

Chức năng:

- Kết nối cổng COM (J-Link VCOM của WSTK, 115200 8N1, không flow control), tự gửi `GET CONFIG` sau khi kết nối.
- Giao thức **có khung và checksum** kiểu NMEA (`$<nội dung>*<XX>`) cả hai chiều: dòng sai checksum bị đếm và lưu vào
  `rejected_measurements`; lệnh bị board báo `ERROR,CHECKSUM` được tự gửi lại tối đa 2 lần; quá 1 s không có trả lời thì báo `No response`.
- **Phát hiện mất dòng** nhờ số thứ tự chu kỳ đo (`sequence`) trong mỗi dòng `DATA`, nhận ra board vừa khởi động lại.
- **Tự kết nối lại** khi mất cổng ngoài ý muốn (rút USB, `ReadFile` lỗi): thử lại cùng cổng mỗi 2 s.
- Khung **Latest measurement** dạng bảng: mỗi cảm biến một dòng (tối đa 4, tên lấy từ dữ liệu, không viết cứng),
  có cột trạng thái OK / Not found / Read error / CRC error / No data.
- Cấu hình board: `SET PERIOD`, `SET ADV`, `SET FILTER`, `SET SENSOR` (cảm biến đọc), `SET DISPLAY` (nội dung LCD), `GET CONFIG`,
  kiểm tra phạm vi trước khi gửi.
- Lưu dòng `DATA` hợp lệ vào SQLite (`measurements.db` cạnh file `.exe`); dòng vô lý hoặc sai cú pháp vào bảng
  `rejected_measurements`; bản ghi trùng bị bỏ qua nhờ chỉ mục UNIQUE.
- Phân tích dữ liệu: thống kê MIN/MAX/AVG bằng SQL, **so sánh DHT22 − AHT20** (ghép cặp lệch tối đa 1 s bằng SQL JOIN),
  bảng lịch sử, bảng dòng bị loại, đồ thị tự vẽ bằng GDI (mỗi cảm biến một cặp đường), xuất CSV.
- Chế độ mô phỏng 2 cảm biến kèm lỗi giả (mất AHT20, CRC, dòng hỏng, sai checksum, mất 1 chu kỳ, giá trị vô lý, dòng lặp,
  lệnh hỏng hoặc bị mất) để thử khi chưa có board.
- **Reset config**: gửi `RESET CONFIG`, board trả `OK,RESET` rồi `CONFIG,...` mặc định; lúc khởi động board báo cấu hình
  lấy từ flash (`STATUS,CONFIG LOADED`) hay mặc định (`STATUS,CONFIG DEFAULT`).
- **BLE mode** (Câu 3): hiện `BLE: PLAIN`/`BLE: SECURE` (firmware cũ không có trường này thì `BLE: -`), đổi bằng `SET BLE`;
  nút **Test forged** / **Test replay** gửi `TEST FORGED` / `TEST REPLAY` để demo chống giả mạo và phát lại (chỉ bật khi BLE=SECURE).
- Khung **Mesh network**: hiện dòng `MESH` do `firmware/mesh_server` gửi mỗi 10 s (gói nhận/mất/trùng/chuyển tiếp, ping, RTT,
  ước lượng trễ một chiều), lưu vào bảng `mesh_statistics`, **Export mesh CSV**. Xem [Mesh network](#mesh-network).
- **Đồng bộ lên Supabase** (PostgreSQL online) trên thread riêng: đăng nhập email/mật khẩu, tự làm mới token, gửi lô
  100 bản ghi mỗi 5 s, mất mạng thì giữ dữ liệu trong SQLite và thử lại 5/10/20/40/60 s, bản ghi bị cloud từ chối được
  đánh dấu riêng; **Verify cloud** so số bản ghi 7 ngày giữa SQLite và cloud; **Download from cloud** truy vấn có lọc
  trên server. Xem [mục 6](#6-đồng-bộ-cloud-supabase).

## Cấu trúc thư mục

```
pc_application/
├── .vscode/tasks.json        Task build (Ctrl+Shift+B) và task chạy test
├── src/
│   ├── main.c                WinMain, vòng lặp thông điệp
│   ├── main_window.c/.h      Tạo control, bố trí, xử lý sự kiện, kết nối lại, nối các module
│   ├── serial_port.c/.h      Liệt kê/mở/đóng cổng COM, thread đọc, hàm ghi
│   ├── protocol.c/.h         Tách khung, kiểm checksum, phân tích dòng (DATA, CONFIG, MESH, OK, ERROR, STATUS), tạo lệnh có khung (không phụ thuộc Win32)
│   ├── database.c/.h         SQLite: nâng cấp schema, kiểm tra giá trị, insert, thống kê, so sánh, lịch sử, xuất CSV, bảng mesh_statistics
│   ├── chart.c/.h            Control đồ thị "MeasurementChart" (GDI, double buffering, nhiều cảm biến)
│   ├── simulation.c/.h       Chế độ mô phỏng DHT22 + AHT20 (nhớ cấu hình như flash, trả lời RESET CONFIG, SET BLE, TEST), mô phỏng mesh_server
│   ├── cloud_settings.c/.h   Đọc/ghi cloud_settings.ini (GetPrivateProfileString), kiểm tra URL và loại khóa
│   ├── cloud_sync.c/.h       Thread đồng bộ Supabase: đăng nhập, refresh token, gửi lô, thử lại, Verify, Download
│   ├── cloud_dialogs.c/.h    Hộp thoại Cloud settings, bảng Verify cloud, cửa sổ Download from cloud (không cần .rc)
│   ├── http_client.c/.h      HTTPS bằng WinHTTP (timeout 10 s), trả mã HTTP, thân và Content-Range
│   ├── json_writer.c/.h      Tạo JSON có escape và đọc chuỗi/số trong JSON phẳng, không dùng thư viện ngoài
│   ├── application_messages.h  WM_APP_SERIAL_*, WM_APP_CLOUD_*, mã timer, ID control
│   ├── application.rc        Nhúng manifest (tùy chọn)
│   └── application.manifest  Bật giao diện Common Controls v6 và DPI aware
├── tests/protocol_test.c     Chương trình console kiểm thử protocol.c
├── cloud_settings.example.ini  Mẫu cấu hình cloud (giá trị giả); file thật cloud_settings.ini nằm trong .gitignore
└── build/                    Kết quả build (đã nằm trong .gitignore)
```

## 1. Cài đặt công cụ

1. Cài MSYS2 từ <https://www.msys2.org> (mặc định vào `C:\msys64`).
2. Mở **MSYS2 UCRT64** và cài trình biên dịch cùng SQLite:

   ```bash
   pacman -Syu
   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-sqlite3
   ```

3. Kiểm tra: `C:/msys64/ucrt64/bin/gcc.exe --version` phải in ra phiên bản.

> Nếu `gcc.exe` không chạy (báo "not a valid application" hoặc file có kích thước 0 byte), cài lại gói:
> `pacman -S mingw-w64-ucrt-x86_64-gcc` trong MSYS2 UCRT64.

## 2. Build

### Bằng VS Code

Mở **thư mục `pc_application`** (File → Open Folder), nhấn **Ctrl+Shift+B**. Task mặc định
`Build temperature humidity monitor` chỉ cần `gcc`, **không gọi `windres`** và không dùng `application.rc`:
tạo `build/` rồi biên dịch toàn bộ file `.c`, link tĩnh, ra `build/temperature_humidity_monitor.exe`.

Task tùy chọn (Terminal → Run Task…):

- `Compile resources`: `windres` biên dịch `src/application.rc` (manifest) thành `build/application_resource.o`.
  Trên một số máy `windres` báo `popen ... Access is denied`; khi đó bỏ qua task này, ứng dụng vẫn chạy đủ chức năng.
- `Build temperature humidity monitor with manifest`: giống build mặc định nhưng link thêm manifest
  (control kiểu Windows 10/11 và tự co giãn theo DPI).
- `Run protocol test`: build và chạy `tests/protocol_test.c` (in `153 tests, 0 failed`).

### Bằng dòng lệnh (PowerShell, đứng trong `pc_application`)

```powershell
$env:PATH = "C:\msys64\ucrt64\bin;" + $env:PATH
if (-not (Test-Path build)) { New-Item -ItemType Directory build | Out-Null }
gcc -std=c11 -Wall -Wextra -O2 -o build/temperature_humidity_monitor.exe src/*.c -mwindows -lsqlite3 -lwinhttp -lcomctl32 -lcomdlg32 -lgdi32 -ladvapi32
```

Thêm `-static` (như task VS Code) để file `.exe` không cần `libsqlite3-0.dll` khi chạy ngoài MSYS2.

Test protocol:

```powershell
gcc -std=c11 -Wall -Wextra -O2 -Isrc -o build/protocol_test.exe tests/protocol_test.c src/protocol.c
./build/protocol_test.exe
```

### Chạy trên máy không cài MSYS2

Với `-static`, file `.exe` chỉ phụ thuộc DLL hệ thống (`KERNEL32`, `USER32`, `GDI32`, `COMCTL32`, `comdlg32`,
`ADVAPI32`, `WINHTTP`) và `api-ms-win-crt-*` (Universal CRT có sẵn trên Windows 10/11). Kiểm tra:

```powershell
objdump -p build/temperature_humidity_monitor.exe | Select-String "DLL Name"
```

## 3. Cách dùng

### Với board thật

1. Cắm WSTK (BRD4001A) vào PC. Trong Device Manager cổng hiện là **JLink CDC UART Port (COMx)**.
2. Đóng các chương trình đang giữ cổng (MobaXterm, PuTTY, Simplicity Studio console), nếu không sẽ gặp lỗi `Access is denied`.
3. Chọn cổng trong **COM port**, nhấn **Connect**. Ứng dụng tự gửi `$GET CONFIG*7C`, khung **Board configuration** hiện
   Period, Advertising, Filter window, **Sensor mode** (`All (DHT22 and AHT20)`, `DHT22 only`, `AHT20 only`) và
   **Display mode** (`All (temperature and humidity)`, `Temperature only`, `Humidity only`).
4. Mỗi chu kỳ board gửi `$DATA,<sequence>,DHT22,...*XX` rồi khoảng 80 ms sau `$DATA,<sequence>,AHT20,...*XX` (cùng sequence).
   Khung **Latest measurement** có một dòng cho mỗi cảm biến: tên, nhiệt độ, độ ẩm, giờ nhận, trạng thái.
5. **Configure board**: nhập giá trị, nhấn **Set** (hoặc Enter). Giá trị ngoài phạm vi bị chặn ngay, kèm thông báo.
   **Sensors** (All, DHT22, AHT20) và **LCD display** (All, Temperature, Humidity) chọn trong ComboBox rồi nhấn **Set**
   bên cạnh; lần đầu nhận CONFIG thì ComboBox được chọn sẵn theo board.
   Khi board trả `OK,...`, ứng dụng tự gửi `GET CONFIG` để khung cấu hình luôn khớp với board.
6. **Reset config** (trong Configure board): hỏi xác nhận (mặc định No), gửi `$RESET CONFIG*7F`. Board (firmware lưu cấu hình
   trong NVM3) trả `$OK,RESET*7D` rồi tự gửi `$CONFIG,...` mặc định; ứng dụng không gửi thêm `GET CONFIG`, xóa các ô nhập
   và ComboBox để chúng được điền lại theo CONFIG mới. Log ghi `Board configuration reset to defaults, waiting for CONFIG`.
7. Lúc board khởi động: `$STATUS,CONFIG LOADED*XX` (cấu hình đọc từ flash) hiện `Board started: configuration loaded from flash`,
   `$STATUS,CONFIG DEFAULT*XX` (flash trống hoặc hỏng) hiện `Board started: default configuration` ở ô trạng thái board.
8. **BLE mode** (firmware Câu 3 gửi thêm trường `BLE=PLAIN|SECURE` trong CONFIG): khung Board configuration có dòng `BLE:`
   (`PLAIN`, `SECURE`, hoặc `-` với firmware cũ gửi CONFIG 5 trường). Chọn **PLAIN**/**SECURE** trong ComboBox **BLE mode**
   rồi nhấn **Apply**: gửi `SET BLE PLAIN` / `SET BLE SECURE`, board trả `OK,BLE`, ứng dụng tự `GET CONFIG`.
9. **Test forged** / **Test replay** chỉ bật khi đang kết nối (cổng COM hoặc mô phỏng) **và** CONFIG gần nhất có `BLE=SECURE`.
   Board trả `OK,TEST FORGED` / `OK,TEST REPLAY` (phát gói giả mạo hoặc gói cũ trong vài chu kỳ đo, bên nhận phải loại),
   hoặc `ERROR,TEST NEEDS BLE SECURE` / `ERROR,TEST NO OLD PACKET YET` (cần ít nhất 5 gói mã hóa trước khi phát lại).
   Kết quả hiện ở thanh trạng thái và log như các lệnh khác; không gửi `GET CONFIG` sau `OK,TEST ...` vì cấu hình không đổi.

### Gửi lệnh và chờ trả lời

- Mọi lệnh được thêm khung trước khi gửi, ví dụ `SET PERIOD 5000` thành `$SET PERIOD 5000*42`. Log thô hiện đúng chuỗi đã gửi.
- Sau mỗi lệnh ứng dụng chờ 1 s. `OK,...`, `ERROR,...` (lỗi lệnh, không phải lỗi cảm biến) hoặc `CONFIG,...` (trả lời
  `GET CONFIG`) là trả lời. Hết 1 s không có thì ô thông báo hiện `No response from board to "<lệnh>" within 1000 ms`.
- Nếu board trả `ERROR,CHECKSUM` trong lúc đang chờ (lệnh bị nhiễu trên đường xuống), ứng dụng tự gửi lại đúng lệnh đó,
  tối đa 2 lần (log ghi `resending ... (retry 1 of 2)`); lần thứ 3 vẫn lỗi thì báo `giving up`.
- Chỉ chờ lệnh mới nhất: gửi lệnh khác khi lệnh trước chưa có trả lời thì bỏ chờ lệnh trước.

### Trạng thái cảm biến

| Cột Status | Khi nào |
|---|---|
| `OK` | Vừa nhận DATA hoặc `STATUS,<cảm biến> CONNECTED` |
| `Not found` (đỏ) | `ERROR,<cảm biến> NOT FOUND` (ví dụ chưa cắm AHT20; firmware báo lúc khởi động và mỗi 10 s) |
| `Read error` (đỏ) | `ERROR,<cảm biến> READ FAILED` hoặc `ERROR,<cảm biến> BUSY` |
| `CRC error` (đỏ) | `ERROR,<cảm biến> CRC ERROR` |
| `No data` (xám) | Quá 3 chu kỳ đo (theo PERIOD trong CONFIG) không có DATA mà không có lỗi nào |

Khi quá 3 chu kỳ không có DATA, giá trị cũ của dòng chuyển sang màu xám; nếu lỗi gần nhất là Not found/Read error/CRC
error thì cột Status vẫn hiện lỗi đó (đỏ) vì nó cho biết nguyên nhân. DATA mới luôn đưa dòng về `OK`.
Tên cảm biến trong ERROR/STATUS được tách theo dạng `<tên> <sự kiện>` nên cảm biến mới không cần sửa code.
Lỗi lệnh (`PERIOD OUT OF RANGE`, `ADV FAILED`, `FILTER OUT OF RANGE`, `UNKNOWN COMMAND`) không gắn vào cảm biến nào.

### Thanh trạng thái

4 ô: kết nối (`Connected to COM5`, `Reconnecting... (attempt 3)`, `Simulation mode`) · số bản ghi ·
STATUS/ERROR gần nhất của board (`AHT20 connected`, `AHT20 not found`, `Board error: PERIOD OUT OF RANGE`, `Board restarted`,
`Board started: configuration loaded from flash`) ·
thông báo của ứng dụng (`Board accepted PERIOD`, `No response from board ...`, `Rejected "..." : checksum`,
`Cloud login OK: ...`, `Cloud offline, data kept in SQLite and uploaded later`, `Cloud back online`, `Cloud session expired: ...`).

### Tự kết nối lại (Auto reconnect)

Checkbox **Auto reconnect** (mặc định bật). Khi cổng mất mà không phải do người dùng (rút USB, `ReadFile` lỗi):

- Ứng dụng đóng cổng, giữ tên cổng trên ComboBox, mỗi 2 s thử mở lại **cùng cổng**.
- Ô kết nối hiện `Reconnecting... (attempt N)`, mỗi lần thử ghi một dòng log kèm lý do lỗi.
- Mở được thì báo `Reconnected to COMx after N attempt(s)` và tự gửi `GET CONFIG`.
- Dừng thử khi người dùng bấm **Disconnect**, chọn cổng khác trong ComboBox, hoặc bỏ tick Auto reconnect.
- Bấm Disconnect khi đang kết nối bình thường không kích hoạt tự kết nối lại.

### Mesh network

Khi PC nối với board chạy `firmware/mesh_server`, mỗi 10 s board gửi:

```
$MESH,RECEIVED=120,LOST=3,LOSS=2.4,DUPLICATE=1,RELAYED=0,RESTART=0,PING=11/12,RTT=48,AVERAGE_RTT=52*XX
```

Khung **Mesh network** (cột phải, dưới khung Cloud) gồm 4 dòng:

- `Received`, `Lost`, `Loss (%)`, `Duplicates`
- `Relayed`, `Sensor restarts`, `Ping (received/sent)`
- `RTT last (ms)`, `RTT average (ms)`, `One-way delay estimate (ms)` = RTT average / 2 (ước lượng, coi hai chiều trễ như nhau)
- `Last update: HH:MM:SS`

Trước khi có dòng MESH nào khung hiện `No mesh data`. Quá 30 s không có dòng MESH mới thì chữ chuyển xám, dòng cuối thêm
`Mesh data stale (no MESH line for over 30 s)` và log ghi một lần. Mỗi dòng MESH hợp lệ được lưu một bản ghi vào bảng
`mesh_statistics` (không đồng bộ lên Supabase). Dòng MESH sai cú pháp vào `rejected_measurements` với lý do
`Malformed MESH line: ...`. **Export mesh CSV** xuất bảng `mesh_statistics` theo **Range** đang chọn, cột
`id,timestamp,received,lost,loss_percent,duplicate,relayed,restart,ping_received,ping_sent,rtt_milliseconds,average_rtt_milliseconds`.

mesh_server còn gửi `DATA` với tên `MESH_DHT22` / `MESH_AHT20` (xử lý như DATA thường), `STATUS,MESH SERVER STARTED`
(ô trạng thái board hiện `Mesh server started`) và `STATUS,SENSOR NODE RESTARTED` (hiện `Sensor node restarted`, được đếm
trong `Sensor restarts` chứ không tính là mất gói). Cả hai dòng STATUS đều được ghi vào log và bảng `events`.

### Chế độ mô phỏng

Tick **Simulation mode** (khi chưa kết nối cổng COM). Bộ mô phỏng gửi đúng các dòng firmware gửi, qua
**cùng đường xử lý** với dữ liệu thật:

- Mọi bản tin có khung `$...*XX` như firmware, trừ dòng `Simulation started` (không khung, giống `Sensor node started`,
  chỉ hiện trong log thô).
- Khởi động: `Simulation started`, `$STATUS,AHT20 CONNECTED*18`, `$CONFIG,PERIOD=2000,ADV=1000,FILTER=3,SENSOR=ALL,DISPLAY=ALL,BLE=PLAIN*31`.
- Mỗi chu kỳ (mặc định 2 s) sequence tăng 1 (chu kỳ đầu là 1): `$DATA,<n>,DHT22,...`, sau 80 ms `$DATA,<n>,AHT20,...`.
  AHT20 lệch DHT22 0,1–0,8 °C và 1–4 %.
- Thỉnh thoảng: `ERROR,AHT20 NOT FOUND` (AHT20 "bị rút"; mỗi 10 s thử lại, báo `NOT FOUND` hoặc `STATUS,AHT20 CONNECTED`),
  `ERROR,AHT20 CRC ERROR`, `ERROR,DHT22 READ FAILED`, DATA có độ ẩm 150, dòng DATA sai cú pháp `$DATA,<n>,DHT22,2#.4,61.0*XX`,
  gửi lặp một dòng DATA (để thử chống trùng), và khoảng 1/40 dòng DATA bị đổi 1 ký tự sau khi tính checksum (để thử
  `Checksum errors`).
- **Một lần** mỗi khi bật mô phỏng (sau chu kỳ thứ 2, xác suất 1/15 mỗi chu kỳ) bỏ qua 1 sequence: cả DHT22 và AHT20 đều
  thiếu chu kỳ đó, `Lost lines` tăng 2 và log ghi `Lost 1 line(s) from SIMULATION DHT22: sequence 10 -> 12`.
- Lệnh: bộ mô phỏng bỏ khung và kiểm checksum như firmware (sai thì trả `ERROR,CHECKSUM`), xử lý `SET SENSOR`
  (tắt cảm biến nào thì không gửi DATA của cảm biến đó, sequence vẫn tăng) và `SET DISPLAY`. Để thử gửi lại và timeout,
  khoảng 1/8 lệnh được trả `ERROR,CHECKSUM` dù đúng và khoảng 1/20 lệnh bị bỏ qua (không trả lời → `No response`).
  Khi `GET CONFIG` sau một lệnh SET bị bỏ qua, khung Board configuration chưa cập nhật: bấm **Get config** lại.
- Tên cảm biến lưu DB có tiền tố `SIMULATION ` (`SIMULATION DHT22`, `SIMULATION AHT20`). Bộ mô phỏng vẫn gửi
  `DATA,DHT22,...` (tên hợp lệ theo giao thức, không có dấu cách); cửa sổ chính thêm tiền tố vì biết dòng đến từ bộ mô phỏng
  (`word_parameter` của `WM_APP_SERIAL_LINE` là `LINE_SOURCE_SIMULATION`, dòng từ cổng COM mang số phiên ≥ 1).
- Lệnh SET/GET được trả lời giống firmware; `SET PERIOD` đổi luôn chu kỳ tạo dữ liệu giả.
- Bộ mô phỏng giả lập flash: mỗi `SET` thành công được "lưu", tắt rồi bật lại Simulation mode thì báo
  `STATUS,CONFIG LOADED` và dùng lại cấu hình cũ (lần đầu là `STATUS,CONFIG DEFAULT`). `RESET CONFIG` trả `OK,RESET`
  rồi `CONFIG,...` mặc định giống firmware.
- Dữ liệu mô phỏng cũng được đồng bộ lên cloud (tên cảm biến có `SIMULATION`), nên thử được toàn bộ mục 6 khi chưa có board.
- **BLE**: CONFIG giả có `,BLE=PLAIN` mặc định; `SET BLE PLAIN|SECURE` trả `OK,BLE` và được "lưu flash" như các lệnh SET khác
  (`RESET CONFIG` đưa về `PLAIN`). `TEST FORGED` / `TEST REPLAY` trả `OK,...` khi đang SECURE, ngược lại
  `ERROR,TEST NEEDS BLE SECURE`; `TEST REPLAY` trong 5 chu kỳ đầu sau khi bật SECURE trả `ERROR,TEST NO OLD PACKET YET`.
- **Simulate mesh server** (checkbox cạnh Simulation mode, tick trước hoặc trong lúc mô phỏng): bộ mô phỏng gửi thêm
  `STATUS,MESH SERVER STARTED`, mỗi 10 s một dòng `$MESH,...` hợp lệ với số liệu tăng dần hợp lý (thỉnh thoảng mất 1 gói,
  1 gói trùng bị mesh_server bỏ, RTT ngẫu nhiên 30–90 ms, thỉnh thoảng 1 ping không được trả lời), và gửi DATA với tên
  `MESH_DHT22` / `MESH_AHT20` (lưu DB là `SIMULATION MESH_DHT22` / `SIMULATION MESH_AHT20`). Như mesh_server thật, các dòng
  lỗi cảm biến (`ERROR,AHT20 NOT FOUND`...) không được chuyển tiếp. Bỏ tick trong lúc mô phỏng thì dòng MESH ngừng, sau 30 s
  khung Mesh network chuyển xám (cách thử trạng thái `Mesh data stale`).

**Cách thử Câu 3 bằng mô phỏng**:

1. Tick **Simulate mesh server** rồi tick **Simulation mode**. Sau khoảng 10 s khung Mesh network có số liệu, log có
   `RX $MESH,...`; `sqlite3 build/measurements.db "SELECT * FROM mesh_statistics ORDER BY id DESC LIMIT 5;"` có bản ghi mới.
2. Board configuration hiện `BLE: PLAIN`, nút Test forged / Test replay bị mờ. Chọn **SECURE** trong BLE mode, nhấn **Apply**:
   log `TX $SET BLE SECURE*1E`, `RX $OK,BLE*63`, CONFIG mới có `BLE=SECURE`, hai nút Test được bật.
3. Nhấn **Test replay** ngay: `Board error: TEST NO OLD PACKET YET`. Đợi hơn 10 s rồi nhấn lại: `Board accepted TEST REPLAY...`.
   Nhấn **Test forged**: `Board accepted TEST FORGED...`.
4. Bỏ tick **Simulate mesh server**, đợi hơn 30 s: khung Mesh network xám và báo `Mesh data stale`.
5. Nhấn **Export mesh CSV** để xuất bảng `mesh_statistics` theo Range.

### Lịch sử, thống kê, so sánh, đồ thị

- **Range**: Last 10 minutes / Last 1 hour / Last 24 hours / All. **Sensor**: All sensors hoặc từng tên có trong DB.
- **Statistics**: số mẫu, số dòng bị loại trong khoảng, `Duplicates ignored` (số bản ghi trùng bị bỏ qua từ lúc mở ứng dụng),
  MIN/AVG/MAX nhiệt độ và độ ẩm, và dòng `Lost lines: N    Checksum errors: N    (since start)` đếm từ lúc mở ứng dụng.
- **Sensor comparison (DHT22 − AHT20)**: số cặp, chênh lệch nhiệt độ/độ ẩm của cặp mới nhất và trung bình trong khoảng.
  Khi đang chọn `SIMULATION DHT22`/`SIMULATION AHT20` hoặc đang mô phỏng thì so sánh cặp cảm biến giả.
- **Đồ thị**: mỗi cảm biến một cặp đường. Cùng đại lượng cùng màu (nhiệt độ đỏ, trục trái; độ ẩm xanh, trục phải),
  phân biệt cảm biến bằng kiểu nét theo thứ tự xuất hiện trong dữ liệu: thứ nhất nét liền, thứ hai nét gạch, thứ ba
  nét chấm, thứ tư gạch chấm (firmware gửi DHT22 trước AHT20 nên DHT22 liền, AHT20 gạch). Chú thích dạng
  `DHT22 Temperature`, `AHT20 Humidity`. Khoảng trống lớn hơn 3 lần PERIOD thì đường bị ngắt. Chọn một cảm biến
  trong **Sensor** thì chỉ vẽ cảm biến đó.
- **Live**: 200 điểm gần nhất (khoảng 100 điểm mỗi cảm biến); lúc mở ứng dụng nạp dữ liệu 10 phút gần nhất.
  **History**: theo khoảng đã chọn (tối đa 1000 điểm mới nhất).
- Dưới đồ thị: **Measurements** (bảng lịch sử) hoặc **Rejected lines (latest 100)** (thời điểm, dòng gốc, lý do).
- **Export CSV**: xuất toàn bộ bản ghi của khoảng và cảm biến đang chọn, cột `id,timestamp,sensor,temperature,humidity`.

## 4. Giao thức UART

Cấu hình: 115200 baud, 8 bit dữ liệu, không parity, 1 stop bit, không flow control.

### Khung bản tin

Mọi bản tin hai chiều là một dòng ASCII dạng

```
$<nội dung>*<XX>\r\n
```

`XX` là 2 chữ số hex HOA của phép XOR tất cả ký tự giữa `$` và `*` (giống NMEA). Ví dụ `OK,PERIOD`:
`O ^ K ^ , ^ P ^ E ^ R ^ I ^ O ^ D = 0x2D` → `$OK,PERIOD*2D`. Một số khung đúng: `$GET CONFIG*7C`, `$SET PERIOD 5000*42`,
`$SET SENSOR DHT22*0C`, `$ERROR,CHECKSUM*79`.

Phía PC kiểm tra giống `remove_frame` của firmware:

| Dòng nhận được | Xử lý |
|---|---|
| Không bắt đầu bằng `$` (ví dụ `Sensor node started`) | Chỉ hiện trong log thô, không phân tích |
| `$...*XX` đúng checksum | Bỏ khung rồi phân tích nội dung |
| Thiếu `*`, sau `*` không phải đúng 2 chữ số hex rồi hết dòng, hoặc checksum khác | `Checksum errors` + 1, log ghi chi tiết (ví dụ `Checksum 2E, calculated 2D`), lưu vào `rejected_measurements` với `reason = 'checksum'` |

Chữ số hex thường (`*4b`) được chấp nhận như firmware (`isxdigit`), firmware luôn gửi chữ HOA. Lấy dấu `*` đầu tiên.

### Bản tin

| Chiều | Nội dung (trong khung) | Ý nghĩa |
|---|---|---|
| Board → PC | `DATA,<sequence>,<sensor>,<temperature>,<humidity>` | Giá trị đã lọc, 1 chữ số thập phân, ví dụ `$DATA,15,DHT22,25.3,60.5*4B`. `sequence` là số thứ tự chu kỳ đo (uint32): DHT22 và AHT20 cùng chu kỳ có cùng sequence, tăng 1 mỗi chu kỳ, về 1 sau khi board reset |
| Board → PC | `CONFIG,PERIOD=<ms>,ADV=<ms>,FILTER=<n>,SENSOR=<ALL\|DHT22\|AHT20>,DISPLAY=<ALL\|TEMPERATURE\|HUMIDITY>[,BLE=<PLAIN\|SECURE>]` | Gửi lúc khởi động và khi nhận `GET CONFIG`; 5 trường (firmware cũ) hoặc 6 trường có `BLE` (firmware Câu 3), thứ tự bất kỳ, mỗi trường đúng 1 lần; giá trị BLE lạ thì cả dòng bị bỏ qua |
| Board → PC | `MESH,RECEIVED=<n>,LOST=<n>,LOSS=<a>.<b>,DUPLICATE=<n>,RELAYED=<n>,RESTART=<n>,PING=<received>/<sent>,RTT=<ms>,AVERAGE_RTT=<ms>` | mesh_server gửi mỗi 10 s. Đúng 9 trường, thứ tự bất kỳ, mỗi khóa đúng 1 lần; `LOSS` là số nguyên + dấu chấm + đúng 1 chữ số; `PING` có received ≤ sent. Sai thì là `PROTOCOL_LINE_INVALID_DATA` kèm lý do (`Duplicate key RTT`, `Invalid LOSS value`, `Wrong field count 8, expected 9`...) |
| Board → PC | `OK,<PERIOD\|ADV\|FILTER\|SENSOR\|DISPLAY\|BLE>` | Lệnh SET thành công |
| Board → PC | `OK,TEST FORGED` / `OK,TEST REPLAY` | Board bắt đầu phát gói tấn công demo |
| Board → PC | `OK,RESET` | Đã khôi phục cấu hình mặc định và lưu flash, ngay sau đó board gửi `CONFIG,...` |
| Board → PC | `STATUS,<message>` | Ví dụ `STATUS,AHT20 CONNECTED`; lúc khởi động `STATUS,CONFIG LOADED` hoặc `STATUS,CONFIG DEFAULT`; mesh_server gửi `STATUS,MESH SERVER STARTED` và `STATUS,SENSOR NODE RESTARTED` |
| Board → PC | `ERROR,<message>` | Lỗi cảm biến `AHT20 NOT FOUND`, `AHT20 CRC ERROR`, `AHT20 BUSY`, `DHT22 READ FAILED`; lỗi lệnh `PERIOD OUT OF RANGE`, `ADV FAILED`, `FILTER OUT OF RANGE`, `UNKNOWN COMMAND`, `CHECKSUM` (board nhận lệnh sai checksum), `TEST NEEDS BLE SECURE`, `TEST NO OLD PACKET YET` |
| Board → PC | dòng không khung | Ví dụ `Sensor node started`: chỉ hiện trong log thô |
| PC → Board | `SET PERIOD <ms>` | Chu kỳ đọc cảm biến, 2000–60000 |
| PC → Board | `SET ADV <ms>` | Chu kỳ quảng bá BLE, 20–10240 |
| PC → Board | `SET FILTER <n>` | Số mẫu lọc trung bình trượt, 1–10 (1 = không lọc) |
| PC → Board | `SET SENSOR <ALL\|DHT22\|AHT20>` | Cảm biến board đọc; cảm biến bị tắt không gửi DATA |
| PC → Board | `SET DISPLAY <ALL\|TEMPERATURE\|HUMIDITY>` | Nội dung màn hình LCD |
| PC → Board | `GET CONFIG` | Hỏi cấu hình hiện tại |
| PC → Board | `RESET CONFIG` | Khôi phục cấu hình mặc định (khung `$RESET CONFIG*7F`) |
| PC → Board | `SET BLE <PLAIN\|SECURE>` | Kiểu gói quảng bá BLE của sensor_node, trả `OK,BLE` |
| PC → Board | `TEST FORGED` | Phát gói giả mạo (sai tag) để thử bên nhận, chỉ khi BLE=SECURE |
| PC → Board | `TEST REPLAY` | Phát lại một gói mã hóa cũ, chỉ khi BLE=SECURE và đã có ít nhất 5 gói mã hóa |

Lệnh dài nhất `$SET DISPLAY TEMPERATURE*54` có 27 ký tự, nhỏ hơn bộ đệm dòng 48 byte của firmware.

Phía PC chấp nhận `\r`, `\n` hoặc `\r\n`, bỏ dòng rỗng, bỏ cả dòng dài hơn 256 ký tự, thay byte không in được bằng `?`.
Dòng `DATA` đúng checksum nhưng sai cú pháp (sai số trường, sequence không phải số, tên cảm biến có ký tự lạ, số không hợp lệ)
được nhận ra là `PROTOCOL_LINE_INVALID_DATA` kèm lý do và lưu vào `rejected_measurements`. Phạm vi giá trị do lớp database kiểm tra.

### Phát hiện mất dòng

Ứng dụng nhớ sequence của dòng `DATA` gần nhất **của từng cảm biến** (tên đã kèm tiền tố mô phỏng):

| Sequence mới so với sequence trước | Xử lý |
|---|---|
| Tăng đúng 1 | Bình thường |
| Tăng k + 1 (k ≥ 1) | `Lost lines` + k, log `Lost k line(s) from DHT22: sequence 10 -> 12` |
| Bằng | Dòng lặp, không tính (database bỏ bản ghi trùng) |
| Nhỏ hơn | Board vừa reset: log `Board restarted: ...`, ô trạng thái board hiện `Board restarted`, không tính mất, mọi cảm biến lấy mốc mới |

- Sequence được kiểm tra với mọi dòng DATA đúng cú pháp, kể cả dòng có giá trị vô lý bị loại sau đó (dòng đó đã tới nơi).
  Dòng sai checksum hoặc sai cú pháp không đọc được sequence nên chu kỳ của nó được tính là mất.
- Không tính mất khi cảm biến không gửi DATA vì lý do đã biết: sau `ERROR,<cảm biến> ...` hoặc `STATUS,<cảm biến> CONNECTED`
  cảm biến đó lấy mốc mới; sau `OK,SENSOR`, khi `SENSOR` trong CONFIG đổi, khi kết nối/kết nối lại cổng COM và khi bật/tắt
  mô phỏng thì mọi cảm biến lấy mốc mới.
- Sequence được lưu vào cột `sequence` của bảng `measurements`.

### Luồng xử lý trong ứng dụng

```
Thread đọc (serial_port.c)                      Thread giao diện (main_window.c)
ReadFile overlapped → ghép byte thành dòng
→ malloc chuỗi → PostMessage(WM_APP_SERIAL_LINE, số phiên) ─▶ bỏ dòng của phiên cũ → log thô → protocol_parse_line
                                                    → kiểm tra phạm vi → INSERT OR IGNORE → hiển thị → đồ thị → free
Timer mô phỏng (simulation.c) → PostMessage(..., LINE_SOURCE_SIMULATION) ─▶ (cùng đường xử lý, thêm tiền tố SIMULATION)
Thread đọc báo lỗi → WM_APP_SERIAL_DISCONNECTED ─▶ đóng cổng → TIMER_RECONNECT mỗi 2 s (nếu Auto reconnect)
```

Thread đọc không chạm vào control giao diện. Khi Disconnect hoặc đóng ứng dụng: bật cờ dừng, `SetEvent`, `CancelIoEx`,
`WaitForSingleObject` rồi mới đóng handle; các dòng còn trong hàng đợi lúc thoát được `free`.

## 5. Cơ sở dữ liệu

File `measurements.db` nằm cùng thư mục với file `.exe`. Phiên bản schema lưu trong `PRAGMA user_version` (hiện là 3). DB mở ở chế độ `journal_mode=WAL` để thread đồng bộ
(kết nối SQLite riêng, busy timeout 5 s) đọc/ghi cột `synced` trong lúc thread giao diện vẫn insert.

```sql
CREATE TABLE IF NOT EXISTS measurements (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  timestamp TEXT NOT NULL,          -- 'YYYY-MM-DD HH:MM:SS' giờ địa phương
  sensor TEXT NOT NULL,             -- DHT22, AHT20, SIMULATION DHT22...
  temperature REAL NOT NULL,        -- °C, chỉ lưu khi trong [-40, 85]
  humidity REAL NOT NULL,           -- %, chỉ lưu khi trong [0, 100]
  sequence INTEGER,                 -- số thứ tự chu kỳ đo từ dòng DATA; bản ghi của phiên bản cũ là NULL
  synced INTEGER NOT NULL DEFAULT 0 -- 0 chờ gửi cloud, 1 đã có trên cloud, 2 cloud từ chối (không gửi lại)
);
CREATE INDEX IF NOT EXISTS index_measurements_timestamp ON measurements(timestamp);
CREATE UNIQUE INDEX IF NOT EXISTS index_measurements_unique ON measurements(sensor, timestamp);
CREATE INDEX IF NOT EXISTS index_measurements_synced ON measurements(synced);
CREATE TABLE IF NOT EXISTS rejected_measurements (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  timestamp TEXT NOT NULL,
  raw_line TEXT NOT NULL,           -- dòng gốc board gửi
  reason TEXT NOT NULL              -- ví dụ "Humidity 150.0 out of range [0, 100]" hoặc "checksum"
);
CREATE TABLE IF NOT EXISTS events (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  timestamp TEXT NOT NULL,
  direction TEXT NOT NULL,          -- 'RX' hoặc 'TX'
  message TEXT NOT NULL             -- CONFIG, OK, ERROR, STATUS và các lệnh đã gửi
);
CREATE TABLE IF NOT EXISTS mesh_statistics (     -- schema 3: mỗi dòng MESH hợp lệ một bản ghi, KHÔNG đồng bộ lên cloud
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  timestamp TEXT NOT NULL,                        -- cùng định dạng measurements
  received_count INTEGER NOT NULL,
  lost_count INTEGER NOT NULL,
  loss_tenths INTEGER NOT NULL,                   -- LOSS x 10, ví dụ 24 là 2.4 %
  duplicate_count INTEGER NOT NULL,
  relayed_count INTEGER NOT NULL,
  restart_count INTEGER NOT NULL,
  ping_received_count INTEGER NOT NULL,
  ping_sent_count INTEGER NOT NULL,
  round_trip_milliseconds INTEGER NOT NULL,
  average_round_trip_milliseconds INTEGER NOT NULL
);
CREATE INDEX IF NOT EXISTS index_mesh_statistics_timestamp ON mesh_statistics(timestamp);
```

- **Kiểm tra giá trị**: nhiệt độ ngoài [−40, 85] °C hoặc độ ẩm ngoài [0, 100] % không vào `measurements` mà vào
  `rejected_measurements`; dòng DATA sai cú pháp cũng vậy (lý do bắt đầu bằng `Malformed DATA line`); dòng sai checksum
  hoặc sai khung có lý do `checksum`.
- **Chống trùng**: `INSERT OR IGNORE` dựa trên chỉ mục UNIQUE `(sensor, timestamp)`; bản ghi bị bỏ qua được đếm
  và hiện ở `Duplicates ignored`. Timestamp có độ phân giải 1 s, PERIOD tối thiểu 2 s nên dữ liệu thật không bị mất.
- **Nâng cấp DB cũ an toàn** (trong một transaction, lỗi thì ROLLBACK): thiếu cột `sequence` hoặc `synced` thì
  `ALTER TABLE ADD COLUMN` (bản ghi cũ có `synced = 0` nên sẽ được đẩy lên cloud); khi `user_version` < 1 thì xóa bản ghi
  trùng (giữ `id` nhỏ nhất) **trước** khi tạo chỉ mục UNIQUE; tạo chỉ mục `synced`; tạo bảng `mesh_statistics` nếu chưa có;
  cuối cùng `PRAGMA user_version=3`. DB schema 2 (đã có `measurements` nhưng chưa có `mesh_statistics`) được ghi log
  `Database upgraded from schema 2 to 3: column(s) added: none, table(s) added: mesh_statistics, 0 duplicate row(s) removed`;
  DB mới tạo thì không có dòng này.
- **So sánh cảm biến**: mỗi bản ghi DHT22 được JOIN với bản ghi AHT20 gần nhất lệch tối đa 1 s (cùng một lần đo;
  bằng nhau thì lấy bản ghi sau vì AHT20 gửi sau DHT22 80 ms), rồi tính `AVG(first.temperature - second.temperature)`.

Mọi câu lệnh dùng prepared statement (`sqlite3_prepare_v2` + `sqlite3_bind_*`). Bộ lọc khoảng thời gian dùng
tham số cho hàm `datetime` của SQLite: `timestamp>=datetime('now', 'localtime', ?1)`.

Xem dữ liệu bằng SQLite CLI:

```bash
sqlite3 build/measurements.db "PRAGMA user_version;"
sqlite3 build/measurements.db "SELECT * FROM measurements ORDER BY id DESC LIMIT 10;"
sqlite3 build/measurements.db "SELECT * FROM rejected_measurements ORDER BY id DESC LIMIT 10;"
sqlite3 build/measurements.db "SELECT sensor, COUNT(*), AVG(temperature), AVG(humidity) FROM measurements GROUP BY sensor;"
sqlite3 build/measurements.db "SELECT synced, COUNT(*) FROM measurements GROUP BY synced;"
sqlite3 build/measurements.db "SELECT * FROM mesh_statistics ORDER BY id DESC LIMIT 10;"
```

## 6. Đồng bộ cloud (Supabase)

Ứng dụng đẩy bảng `measurements` của SQLite lên bảng `public.measurements` trên Supabase qua REST (PostgREST),
**chỉ dùng publishable/anon key** và quyền của user đã đăng nhập; Row Level Security bảo đảm mỗi user chỉ ghi và đọc
dữ liệu của chính mình. SQLite luôn là nơi ghi đầu tiên: mất mạng hay chưa đăng nhập thì dữ liệu vẫn được lưu và chờ gửi.

### 6.1. Tạo bảng trên Supabase

1. Tạo project trên <https://supabase.com>. **Authentication → Users → Add user → Create new user**: nhập email và mật
   khẩu, tick **Auto Confirm User** (nếu không, phải xác nhận email trước khi đăng nhập được).
2. **SQL Editor → New query**, chạy:

```sql
create table public.measurements (
  id          bigint generated always as identity primary key,
  device_id   text        not null,                 -- DeviceId trong cloud_settings.ini
  local_id    bigint      not null,                 -- id của bản ghi trong SQLite
  sensor      text        not null,                 -- DHT22, AHT20, SIMULATION DHT22...
  measured_at timestamptz not null,                 -- gửi dạng 2026-12-05T20:12:39+07:00
  temperature real        not null check (temperature between -40 and 85),
  humidity    real        not null check (humidity between 0 and 100),
  sequence    bigint,                               -- NULL với bản ghi của phiên bản cũ
  user_id     uuid        not null default auth.uid() references auth.users (id) on delete cascade,
  created_at  timestamptz not null default now(),
  constraint measurements_device_local_unique unique (device_id, local_id)  -- gửi lại không tạo bản trùng
);

create index measurements_device_time_index on public.measurements (device_id, measured_at desc);

alter table public.measurements enable row level security;

create policy "Users insert own measurements" on public.measurements
  for insert to authenticated
  with check (user_id = (select auth.uid()));

create policy "Users read own measurements" on public.measurements
  for select to authenticated
  using (user_id = (select auth.uid()));
```

Không có policy `update`/`delete`: ứng dụng chỉ thêm và đọc. Role `anon` (chưa đăng nhập) không có policy nào nên không đọc
hay ghi được gì.

3. **Project Settings → API Keys**: chép **Project URL** và **Publishable key** (`sb_publishable_...`; project cũ dùng
   **anon public** key dạng `eyJ...`). **Không bao giờ** dùng secret key (`sb_secret_...`) hay `service_role` key: khóa
   đó bỏ qua RLS. Ứng dụng kiểm tra và từ chối cả hai loại (giải mã phần payload của JWT để tìm `service_role`).

### 6.2. Cấu hình `cloud_settings.ini`

File nằm **cạnh file `.exe`** (ví dụ `build/cloud_settings.ini`), đọc/ghi bằng `GetPrivateProfileString`/
`WritePrivateProfileString`. Cách dễ nhất: mở ứng dụng, bấm **Cloud settings**, điền rồi **Save** hoặc **Login** (ứng dụng
tự ghi file). Hoặc chép `cloud_settings.example.ini` thành `build/cloud_settings.ini` rồi sửa:

```ini
[Cloud]
Url=https://your-project-ref.supabase.co
ApiKey=sb_publishable_REPLACE_WITH_YOUR_PUBLISHABLE_KEY
Email=student@example.com
DeviceId=LAB-PC-01
```

| Khóa | Ý nghĩa |
|---|---|
| `Url` | Project URL, bắt buộc `https://` (chỉ `http://localhost` và `http://127.0.0.1` được phép để thử với server giả lập) |
| `ApiKey` | Publishable key hoặc anon key |
| `Email` | User Supabase Auth |
| `DeviceId` | Tên máy trên cloud (cột `device_id`), mặc định là tên máy tính |

- **Mật khẩu không bao giờ được ghi xuống đĩa**: chỉ nhập trong ô Password (ẩn ký tự) rồi bấm **Login**; mật khẩu được gửi
  một lần, bị xóa khỏi bộ nhớ (`SecureZeroMemory`) ngay sau đó. Access token và refresh token chỉ nằm trong bộ nhớ của thread
  đồng bộ, không ghi vào file hay log. Vì vậy **mỗi lần mở ứng dụng phải Login lại** (Status `Login required`).
- `cloud_settings.ini` đã nằm trong `.gitignore`; chỉ commit file mẫu `cloud_settings.example.ini`.

### 6.3. Khung Cloud trên giao diện

```
Cloud (Supabase)
Status: Online                                        [Cloud settings] [Sync now      ]
Account: student@example.com   Device: LAB-PC-01      [Verify cloud  ] [Download from cloud]
Pending: 0   Synced: 6620   Rejected by cloud: 1
Last sync: 2026-12-05 20:17:36
```

| Status | Ý nghĩa |
|---|---|
| `Not configured` | Thiếu Url/ApiKey/Email trong cấu hình |
| `Login required` (đỏ) | Chưa đăng nhập, đăng nhập sai, hoặc refresh token bị từ chối (phiên hết hạn, bị thu hồi) |
| `Logging in...` | Đang gửi email/mật khẩu |
| `Online` (xanh) | Đã đăng nhập, không còn gì để gửi hoặc đang chờ chu kỳ 5 s tiếp theo |
| `Syncing` (xanh) | Đang gửi một lô |
| `Offline - retry in N s` (đỏ) | Mất mạng, timeout hoặc server lỗi 5xx; N đếm ngược từng giây |

`Pending`, `Synced`, `Rejected by cloud` là số bản ghi `synced = 0`, `1`, `2` trong SQLite. Sync now, Verify cloud và
Download from cloud chỉ bấm được khi đã đăng nhập.

### 6.4. Luồng đồng bộ

```
Thread giao diện                         Thread đồng bộ (cloud_sync.c, kết nối SQLite riêng)
────────────────                         ─────────────────────────────────────────────────────
DATA hợp lệ → INSERT (synced = 0)
Login (mật khẩu) ─── yêu cầu + SetEvent ─▶ POST /auth/v1/token?grant_type=password
                                           → access_token, refresh_token, expires_in (chỉ trong RAM)
                                         ┌─▶ mỗi 5 s (hoặc Sync now):
                                         │   token còn < 60 s → POST ...?grant_type=refresh_token
                                         │   SELECT ≤ 100 bản ghi synced = 0 ORDER BY id
                                         │   POST /rest/v1/measurements?on_conflict=device_id,local_id
                                         │        Prefer: resolution=ignore-duplicates,return=minimal
                                         │   ├─ 200/201  → UPDATE synced = 1 (1 transaction); còn tồn thì gửi
                                         │   │             tiếp ngay, tối đa 10 lô liền rồi xử lý yêu cầu khác
                                         │   ├─ 401      → refresh 1 lần rồi gửi lại; refresh bị từ chối → Login required
                                         │   ├─ mất mạng, timeout, 408, 429, 5xx, 403
                                         │   │           → Offline, chờ 5, 10, 20, 40, 60, 60... s (dữ liệu vẫn synced = 0)
                                         │   └─ 4xx khác (ví dụ 400 vi phạm check)
                                         │               → gửi lại từng bản ghi: bản ghi lỗi synced = 2 + log lỗi
                                         │                 của Supabase, bản ghi tốt synced = 1
                                         └── WaitForMultipleObjects(stop_event, wake_event, timeout)
WM_APP_CLOUD_STATUS / LOG / VERIFY_RESULT / DOWNLOAD_RESULT ◀── PostMessage(cấu trúc malloc, bên nhận free)
```

- Thread đồng bộ **không chạm vào control** nào: chỉ `PostMessage` các thông điệp `WM_APP_CLOUD_*` mang dữ liệu cấp phát
  bằng `malloc`, cửa sổ chính hiển thị rồi `free`. Dữ liệu dùng chung (cấu hình, yêu cầu) được bảo vệ bằng `CRITICAL_SECTION`.
- `measured_at` gửi theo ISO 8601 kèm múi giờ máy tính (`2026-12-05T20:12:39+07:00` ở Việt Nam), `local_id` là `id`
  của SQLite, `device_id` lấy từ cấu hình. Không gửi `id`, `user_id`, `created_at` (cloud tự điền).
- Gửi lại một lô đã lên cloud (ví dụ mất mạng đúng lúc đang chờ trả lời) không tạo bản trùng nhờ
  `UNIQUE(device_id, local_id)` + `resolution=ignore-duplicates`.
- 403 được coi là lỗi tạm (thử lại) chứ không đánh dấu bị từ chối, vì 403 thường do cấu hình policy sai, không phải do dữ liệu:
  sửa policy xong thì dữ liệu tự lên.
- Khi đóng ứng dụng: `SetEvent(stop_event)`, `WaitForSingleObject` tối đa 15 s (mỗi yêu cầu HTTP có timeout 10 s), các thông
  điệp còn trong hàng đợi được `free`, rồi mới đóng DB.

### 6.5. Verify cloud (kiểm tra nhất quán)

Với 7 ngày gần nhất (ngày theo giờ máy tính), so sánh:

- **Local (synced)**: `SELECT substr(timestamp, 1, 10), COUNT(*) FROM measurements WHERE synced = 1 GROUP BY 1`.
- **Cloud**: mỗi ngày một yêu cầu
  `GET /rest/v1/measurements?select=id&device_id=eq.<DeviceId>&measured_at=gte.<ngày>T00:00:00+07:00&measured_at=lt.<ngày sau>T00:00:00+07:00`
  với header `Prefer: count=exact` và `Range: 0-0`, lấy tổng sau dấu `/` của `Content-Range` (ví dụ `0-0/6521`).

Kết quả hiện trong bảng `Date | Local (synced) | Cloud | Result` (`OK`, `MISMATCH`, `ERROR`) và ghi log từng ngày, ví dụ
`Verify 2026-12-05: local 6521, cloud 6521, OK` và `Verify cloud (device LAB-PC-01): 0 of 7 day(s) mismatch`.
Bản ghi `synced = 0` (chưa gửi) và `synced = 2` (bị từ chối) không được tính.

### 6.6. Download from cloud (truy vấn có lọc trên server)

Lấy **100 bản ghi mới nhất** của thiết bị này từ cloud, lọc ngay trên server theo **Range** và **Sensor** đang chọn ở khu History:

```
GET /rest/v1/measurements?select=measured_at,sensor,temperature,humidity,sequence,created_at
    &device_id=eq.LAB-PC-01&measured_at=gte.2026-12-05T20%3A04%3A06%2B07%3A00&sensor=eq.SIMULATION%20AHT20
    &order=measured_at.desc&limit=100
```

Giá trị trong query được mã hóa phần trăm (`+` của múi giờ thành `%2B`, dấu cách thành `%20`).
(`Range = All` thì bỏ điều kiện `measured_at`, `All sensors` thì bỏ điều kiện `sensor`.) Kết quả hiện trong cửa sổ ListView:
Time, Sensor, Temperature, Humidity, Sequence, Created at (cloud), giờ đổi về giờ máy tính.

### 6.7. Cách thử

1. **Đăng nhập**: Cloud settings → nhập mật khẩu sai → Login: log `Cloud login failed: HTTP 400: Invalid login credentials`,
   Status `Login required`. Nhập đúng → `Cloud login OK: ... (token valid 3600 s)`, Status `Online`; `Pending` giảm dần về 0
   (DB cũ nhiều bản ghi được gửi 10 lô liền mỗi chu kỳ). Kiểm tra `cloud_settings.ini` không có mật khẩu.
2. **Mô phỏng**: tick Simulation mode, mỗi 5 s log `Cloud sync: N record(s) uploaded (local_id a..b)`. Trên Supabase:
   **Table Editor → measurements** thấy các dòng `SIMULATION DHT22`/`SIMULATION AHT20`.
3. **Mất mạng**: tắt Wi-Fi khoảng **1 phút**. Status `Offline - retry in N s` (đỏ, đếm ngược), log
   `Cloud offline: Send request: server name not resolved (no internet?) (code 12007). Data kept in SQLite, retry in 5 s`, rồi 10, 20, 40 s; `Pending` tăng dần
   (dữ liệu vẫn vào SQLite, đồ thị vẫn chạy). Bật Wi-Fi lại: chậm nhất sau một lần chờ (≤ 60 s) log
   `Cloud back online, offline queue uploaded`, `Pending` về 0. Bấm **Verify cloud**: mọi ngày `OK`.
4. **Bản ghi bị cloud từ chối**: đóng ứng dụng, chèn một bản ghi vượt check của cloud rồi mở lại và Login:
   ```bash
   sqlite3 build/measurements.db "INSERT INTO measurements(timestamp, sensor, temperature, humidity, sequence) VALUES (datetime('now','localtime'), 'TEST BAD', 99.0, 50.0, 1);"
   ```
   Log `Cloud rejected local_id N (TEST BAD ..., 99.0 C, 50.0 %): HTTP 400: new row for relation "measurements" violates
   check constraint "measurements_temperature_check" (code 23514)`, `Rejected by cloud: 1`, các bản ghi khác vẫn lên.
5. **Token hết hạn**: để ứng dụng chạy quá 1 giờ: log `Cloud token refreshed (valid 3600 s)` trước khi hết hạn; nếu server
   vẫn trả 401 thì `Cloud request returned 401, refreshing token` rồi gửi lại. Đăng xuất phiên trên Supabase (hoặc đổi mật
   khẩu user) → refresh bị từ chối → Status `Login required`, dữ liệu chờ trong SQLite.
6. **Verify cloud** và **Download from cloud**: chọn Range `Last 10 minutes`, Sensor `SIMULATION AHT20`, bấm Download:
   chỉ có bản ghi của cảm biến đó trong 10 phút, mới nhất trước.
7. **Đóng ứng dụng** khi đang Offline hoặc đang gửi: cửa sổ đóng ngay (thread dừng trong thời gian timeout của yêu cầu đang chạy).

> Xóa `measurements.db` thì `id` đếm lại từ 1: các `local_id` này đã có trên cloud nên bị bỏ qua như bản trùng và Verify
> báo `MISMATCH`. Khi làm lại DB, đổi `DeviceId` (ví dụ `LAB-PC-01-B`) hoặc xóa dữ liệu cũ trên cloud:
> `delete from public.measurements where device_id = 'LAB-PC-01';` (chạy trong SQL Editor).

## 7. Xử lý sự cố

| Hiện tượng | Nguyên nhân / cách xử lý |
|---|---|
| `Cannot open COMx: Access is denied (code 5)` | Cổng đang bị chương trình khác mở (MobaXterm, Simplicity Studio). Đóng chương trình đó rồi Connect lại |
| `Reconnecting... (attempt N)` tăng mãi | Board chưa cắm lại hoặc Windows gán số COM khác. Bấm Disconnect, Refresh, chọn cổng mới |
| Danh sách cổng trống | Chưa cắm board hoặc chưa cài driver J-Link. Cắm board rồi nhấn **Refresh** |
| Dòng AHT20 báo `Not found` | Chưa cắm AHT20 hoặc sai dây I2C; firmware thử lại mỗi 10 s, cắm vào là tự về `OK` |
| Dòng cảm biến xám `No data` | Quá 3 chu kỳ không có DATA: kiểm tra board còn chạy, cáp USB |
| `windres: popen ... Access is denied` | Dùng task build mặc định (không cần windres) |
| `No response from board to "..."` | Board không chạy firmware mới, đang reset, hoặc chọn nhầm cổng. Bấm **Get config** thử lại; xem log thô có dòng nào từ board không |
| `Checksum errors` tăng nhanh | Nhiễu đường truyền, sai baud rate, hoặc firmware cũ chưa có khung (mọi dòng `DATA,...` không khung chỉ hiện trong log thô) |
| Thanh trạng thái báo lỗi SQLite | File DB bị khóa hoặc thư mục không có quyền ghi; ứng dụng vẫn chạy nhưng không lưu |
| `Cloud login failed: HTTP 400: Invalid login credentials` | Sai email/mật khẩu, hoặc user chưa xác nhận email (Authentication → Users) |
| `HTTP 401: Invalid API key` | `ApiKey` sai project hoặc chép thiếu ký tự |
| `Cloud offline: HTTP 403 ...` lặp lại | Policy RLS chưa tạo hoặc sai; xem lại SQL ở mục 6.1. Dữ liệu vẫn chờ trong SQLite |
| `Cloud offline: ... server name not resolved (no internet?)` | Mất mạng hoặc sai `Url`; ứng dụng tự thử lại, tối đa 60 s một lần |
| Verify báo `MISMATCH` (cloud ít hơn) | Đã xóa `measurements.db` nên `id` đếm lại từ 1 và trùng `local_id` cũ: cloud bỏ qua. Đổi `DeviceId` hoặc xóa dữ liệu cũ của thiết bị đó trên cloud |
| Status `Login required` sau khi mở ứng dụng | Bình thường: mật khẩu và token không được lưu xuống đĩa, bấm Cloud settings → Login |
