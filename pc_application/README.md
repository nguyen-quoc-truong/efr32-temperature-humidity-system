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

## Cấu trúc thư mục

```
pc_application/
├── .vscode/tasks.json        Task build (Ctrl+Shift+B) và task chạy test
├── src/
│   ├── main.c                WinMain, vòng lặp thông điệp
│   ├── main_window.c/.h      Tạo control, bố trí, xử lý sự kiện, kết nối lại, nối các module
│   ├── serial_port.c/.h      Liệt kê/mở/đóng cổng COM, thread đọc, hàm ghi
│   ├── protocol.c/.h         Tách khung, kiểm checksum, phân tích dòng (DATA, CONFIG, OK, ERROR, STATUS), tạo lệnh có khung (không phụ thuộc Win32)
│   ├── database.c/.h         SQLite: nâng cấp schema, kiểm tra giá trị, insert, thống kê, so sánh, lịch sử, xuất CSV
│   ├── chart.c/.h            Control đồ thị "MeasurementChart" (GDI, double buffering, nhiều cảm biến)
│   ├── simulation.c/.h       Chế độ mô phỏng DHT22 + AHT20
│   ├── application_messages.h  WM_APP_SERIAL_LINE, WM_APP_SERIAL_DISCONNECTED, mã timer, ID control
│   ├── application.rc        Nhúng manifest (tùy chọn)
│   └── application.manifest  Bật giao diện Common Controls v6 và DPI aware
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
- `Run protocol test`: build và chạy `tests/protocol_test.c` (in `147 tests, 0 failed`).

### Bằng dòng lệnh (PowerShell, đứng trong `pc_application`)

```powershell
$env:PATH = "C:\msys64\ucrt64\bin;" + $env:PATH
if (-not (Test-Path build)) { New-Item -ItemType Directory build | Out-Null }
gcc -std=c11 -Wall -Wextra -O2 -o build/temperature_humidity_monitor.exe src/*.c -mwindows -lsqlite3 -lcomctl32 -lcomdlg32 -lgdi32 -ladvapi32
```

Thêm `-static` (như task VS Code) để file `.exe` không cần `libsqlite3-0.dll` khi chạy ngoài MSYS2.

Test protocol:

```powershell
gcc -std=c11 -Wall -Wextra -O2 -Isrc -o build/protocol_test.exe tests/protocol_test.c src/protocol.c
./build/protocol_test.exe
```

### Chạy trên máy không cài MSYS2

Với `-static`, file `.exe` chỉ phụ thuộc DLL hệ thống (`KERNEL32`, `USER32`, `GDI32`, `COMCTL32`, `comdlg32`,
`ADVAPI32`) và `api-ms-win-crt-*` (Universal CRT có sẵn trên Windows 10/11). Kiểm tra:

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
STATUS/ERROR gần nhất của board (`AHT20 connected`, `AHT20 not found`, `Board error: PERIOD OUT OF RANGE`, `Board restarted`) ·
thông báo của ứng dụng (`Board accepted PERIOD`, `No response from board ...`, `Rejected "..." : checksum`).

### Tự kết nối lại (Auto reconnect)

Checkbox **Auto reconnect** (mặc định bật). Khi cổng mất mà không phải do người dùng (rút USB, `ReadFile` lỗi):

- Ứng dụng đóng cổng, giữ tên cổng trên ComboBox, mỗi 2 s thử mở lại **cùng cổng**.
- Ô kết nối hiện `Reconnecting... (attempt N)`, mỗi lần thử ghi một dòng log kèm lý do lỗi.
- Mở được thì báo `Reconnected to COMx after N attempt(s)` và tự gửi `GET CONFIG`.
- Dừng thử khi người dùng bấm **Disconnect**, chọn cổng khác trong ComboBox, hoặc bỏ tick Auto reconnect.
- Bấm Disconnect khi đang kết nối bình thường không kích hoạt tự kết nối lại.

### Chế độ mô phỏng

Tick **Simulation mode** (khi chưa kết nối cổng COM). Bộ mô phỏng gửi đúng các dòng firmware gửi, qua
**cùng đường xử lý** với dữ liệu thật:

- Mọi bản tin có khung `$...*XX` như firmware, trừ dòng `Simulation started` (không khung, giống `Sensor node started`,
  chỉ hiện trong log thô).
- Khởi động: `Simulation started`, `$STATUS,AHT20 CONNECTED*18`, `$CONFIG,PERIOD=2000,ADV=1000,FILTER=3,SENSOR=ALL,DISPLAY=ALL*31`.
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
| Board → PC | `CONFIG,PERIOD=<ms>,ADV=<ms>,FILTER=<n>,SENSOR=<ALL\|DHT22\|AHT20>,DISPLAY=<ALL\|TEMPERATURE\|HUMIDITY>` | Gửi lúc khởi động và khi nhận `GET CONFIG`; 5 trường theo thứ tự bất kỳ |
| Board → PC | `OK,<PERIOD\|ADV\|FILTER\|SENSOR\|DISPLAY>` | Lệnh SET thành công |
| Board → PC | `STATUS,<message>` | Ví dụ `STATUS,AHT20 CONNECTED` |
| Board → PC | `ERROR,<message>` | Lỗi cảm biến `AHT20 NOT FOUND`, `AHT20 CRC ERROR`, `AHT20 BUSY`, `DHT22 READ FAILED`; lỗi lệnh `PERIOD OUT OF RANGE`, `ADV FAILED`, `FILTER OUT OF RANGE`, `UNKNOWN COMMAND`, `CHECKSUM` (board nhận lệnh sai checksum) |
| Board → PC | dòng không khung | Ví dụ `Sensor node started`: chỉ hiện trong log thô |
| PC → Board | `SET PERIOD <ms>` | Chu kỳ đọc cảm biến, 2000–60000 |
| PC → Board | `SET ADV <ms>` | Chu kỳ quảng bá BLE, 20–10240 |
| PC → Board | `SET FILTER <n>` | Số mẫu lọc trung bình trượt, 1–10 (1 = không lọc) |
| PC → Board | `SET SENSOR <ALL\|DHT22\|AHT20>` | Cảm biến board đọc; cảm biến bị tắt không gửi DATA |
| PC → Board | `SET DISPLAY <ALL\|TEMPERATURE\|HUMIDITY>` | Nội dung màn hình LCD |
| PC → Board | `GET CONFIG` | Hỏi cấu hình hiện tại |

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

File `measurements.db` nằm cùng thư mục với file `.exe`. Phiên bản schema lưu trong `PRAGMA user_version` (hiện là 1).

```sql
CREATE TABLE IF NOT EXISTS measurements (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  timestamp TEXT NOT NULL,          -- 'YYYY-MM-DD HH:MM:SS' giờ địa phương
  sensor TEXT NOT NULL,             -- DHT22, AHT20, SIMULATION DHT22...
  temperature REAL NOT NULL,        -- °C, chỉ lưu khi trong [-40, 85]
  humidity REAL NOT NULL,           -- %, chỉ lưu khi trong [0, 100]
  sequence INTEGER                  -- số thứ tự chu kỳ đo từ dòng DATA; bản ghi của phiên bản cũ là NULL
);
CREATE INDEX IF NOT EXISTS index_measurements_timestamp ON measurements(timestamp);
CREATE UNIQUE INDEX IF NOT EXISTS index_measurements_unique ON measurements(sensor, timestamp);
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
```

- **Kiểm tra giá trị**: nhiệt độ ngoài [−40, 85] °C hoặc độ ẩm ngoài [0, 100] % không vào `measurements` mà vào
  `rejected_measurements`; dòng DATA sai cú pháp cũng vậy (lý do bắt đầu bằng `Malformed DATA line`); dòng sai checksum
  hoặc sai khung có lý do `checksum`.
- **Chống trùng**: `INSERT OR IGNORE` dựa trên chỉ mục UNIQUE `(sensor, timestamp)`; bản ghi bị bỏ qua được đếm
  và hiện ở `Duplicates ignored`. Timestamp có độ phân giải 1 s, PERIOD tối thiểu 2 s nên dữ liệu thật không bị mất.
- **Nâng cấp DB cũ an toàn** (trong một transaction, lỗi thì ROLLBACK): thiếu cột `sequence` thì `ALTER TABLE ADD COLUMN`;
  khi `user_version` < 1 thì xóa bản ghi trùng (giữ `id` nhỏ nhất) **trước** khi tạo chỉ mục UNIQUE; cuối cùng
  `PRAGMA user_version=1`. Log ghi lại ví dụ `Database upgraded from schema 0 to 1: column sequence added, 2 duplicate row(s) removed`.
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
```

## 6. Xử lý sự cố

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
