# DataNRO HeadlessClient (vG-421WD)

Chương trình C++17 chạy trực tiếp trên router **vG-421WD** (EcoNet EN7521, MIPS32r2 Big-Endian, Linux 3.18.21), đăng nhập vào server TeaMobi, yêu cầu và lưu trữ dữ liệu ảnh/JSON của game Ngọc Rồng Online (NRO) vào thư mục `MAIN_STORAGE_PATH/<type>/<folderName>/`.

## Build

### Windows

```powershell
.\build.ps1
```

Tuỳ chọn debug:
```powershell
.\build.ps1 -DebugBuild
```

*(Tìm Zig theo thứ tự: biến môi trường `$env:ZIG` hoặc `ZIG`, sau đó `zig` trong `PATH`.)*

### Linux / GitHub Actions (Ubuntu)

```sh
chmod +x build.sh
./build.sh
```

Tuỳ chọn debug:
```sh
./build.sh --debug
```

Output: `build/datanro` (ELF32 MIPS BE, static link với `musl` + `libc++`).

## Cấu hình toolchain

- Compiler: Zig `zig` được khai báo trong `PATH` (hoặc qua biến môi trường `ZIG`)
- Target: `mips-linux-musleabi -mcpu=mips32r2 -msoft-float -static -std=c++17 -Os -s`
- Tự động compile tất cả file `src\**\*.cpp` và `libs\**\*.cpp`.

## Deploy lên router

1. Serve thư mục `build\` trên PC:
   ```powershell
   cd build
   python -m http.server 8000
   ```
2. Trên router (telnet `<ip router>`), tải về và chạy:
   ```sh
   curl -fsS -o path-to-datanro-on-router http://<PC_IP>:8000/datanro
   chmod +x path-to-datanro-on-router
   ./path-to-datanro-on-router
   ```

## Cấu hình JSON

Chương trình mặc định đọc `config.json` nằm cạnh file thực thi (`datanro`), hoặc theo đường dẫn truyền qua tham số dòng lệnh / `--config <path>`. Xem mẫu tại `config.example.json`:

### Tham số khởi động (ghi đè cấu hình JSON)

- `-c, --config <path>`: đường dẫn file JSON cấu hình.
- `-m, --max-run-seconds <sec>` (hoặc `--MAX_RUN_SECONDS <sec>`): ghi đè `MAX_RUN_SECONDS`.
- `-o, --overwrite-icons <ids>` (hoặc `--OVERWRITE_ICONS <ids>`): ghi đè `OVERWRITE_ICONS` (ví dụ `"-1"`, `"1,2,3"`, hoặc `""`).
- `-h, --help`: hiển thị hướng dẫn sử dụng.

```json
{
  "MAX_RUN_SECONDS": 3600,
  "OVERWRITE_ICONS": "",
  "DATA": [
    "TeaMobi|dragon10.teamobi.com|14445||your_account|your_password|true|Server8910",
    "TeaMobi|dragon1.teamobi.com|14445||your_account2|your_password2|false|Server1"
  ]
}
```

- `DATA`: mảng chuỗi hoặc 1 chuỗi nhiều dòng phân tách bởi `\n`; mỗi dòng có dạng `type|host|port|unregisteredUser|account|password|downloadSharedAssets|folderName` và sẽ được chạy song song 1 session/dòng.
- `type`: `TeaMobi`, sử dụng `TeaMobi252MsgSender` / `TeaMobi252MsgReceiver`.
- `OVERWRITE_ICONS`: chuỗi phân tách bằng dấu phẩy (ví dụ `"-1"` hoặc `"1,2,3"`) hoặc mảng số nguyên.
- Dữ liệu JSON được lưu tại `MAIN_STORAGE_PATH/<type>/<folderName>/`.