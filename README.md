# Robot Bánh Xe Giải Mê Cung Bằng Thuật Toán A* (ESP32-S3)

Dự án nhúng trên **ESP32-S3** (PlatformIO + Arduino Framework) đáp ứng đầy đủ yêu cầu đề tài **Robot giải mê cung bằng thuật toán A\***:
- Biểu diễn mê cung dạng ma trận `0` (ô trống) / `1` (tường).
- Cài đặt thuật toán **A\*** tối ưu cho vi điều khiển (không cấp phát động, hỗ trợ chọn heuristic **Manhattan** hoặc **Euclidean**).
- Tự động biên dịch đường đi ngắn nhất thành chuỗi lệnh lái cho **robot bánh xe 2WD** (`TIẾN 1 Ô`, `RẼ TRÁI 90°`, `RẼ PHẢI 90°`, `QUAY 180°`).
- **Web Dashboard** phát trực tiếp từ Wi-Fi của ESP32-S3 để vẽ mê cung, xem các ô A* duyệt, đường đi ngắn nhất và theo dõi robot chạy theo thời gian thực.

---

## 1. Cấu trúc thư mục

```text
d:\ROBOT
├── platformio.ini             # Cấu hình board ESP32-S3 DevKitC-1
├── include/
│   ├── config.h               # Cấu hình chân GPIO, chế độ SIM/REAL, thông số PWM & thời gian
│   ├── astar.h                # Khai báo cấu trúc dữ liệu & hàm A*
│   ├── motor_controller.h     # Điều khiển robot bánh xe 2WD (non-blocking)
│   └── web_ui.h               # Giao diện Web Dashboard lưu trong Flash (PROGMEM)
└── src/
    ├── astar.cpp              # Cài đặt A* + bộ sinh chuỗi lệnh lái
    ├── motor_controller.cpp   # Xuất PWM điều khiển TB6612FNG / L298N
    └── main.cpp               # Wi-Fi AP, WebServer REST API và vòng lặp thực thi
```

---

## 2. Sơ đồ nối dây ESP32-S3 (L298N + MPU6050 + ToF VL53L0X)

Các chân được chọn tránh toàn bộ chân strapping (`0, 3, 45, 46`), USB (`19, 20`) và Octal PSRAM (`35, 36, 37`).

### A. Nối L298N (2 động cơ)
> **Quan trọng:** Nhớ **rút 2 jumper nhỏ ở chân `ENA` và `ENB`** trên mạch L298N để ESP32-S3 điều tốc bằng PWM.

| Chức năng | ESP32-S3 GPIO | Chân trên L298N |
| :--- | :---: | :---: |
| PWM bánh trái | `GPIO 4` | `ENA` |
| Chiều bánh trái 1 | `GPIO 5` | `IN1` |
| Chiều bánh trái 2 | `GPIO 6` | `IN2` |
| PWM bánh phải | `GPIO 7` | `ENB` |
| Chiều bánh phải 1 | `GPIO 15` | `IN3` |
| Chiều bánh phải 2 | `GPIO 16` | `IN4` |
| Nguồn chung | `GND` | `GND` *(bắt buộc nối chung GND với pin)* |

### B. Nối MPU6050 & ToF (VL53L0X) — dùng chung 1 bus I2C
MPU6050 (địa chỉ `0x68`) và ToF VL53L0X (địa chỉ `0x29`) không trùng địa chỉ nên nối song song chung 2 chân I2C:

| ESP32-S3 | MPU6050 | ToF (VL53L0X) |
| :---: | :---: | :---: |
| `3V3` | `VCC` | `VIN` / `VCC` |
| `GND` | `GND` | `GND` |
| `GPIO 8` | `SDA` | `SDA` |
| `GPIO 9` | `SCL` | `SCL` |

> **Lưu ý nguồn cho L298N:** L298N bị sụt áp khoảng `~2V` nên cấp pin **2S LiPo (7.4V)** hoặc **3S (11.1V)** vào cổng `12V` của L298N. Nếu dùng pin 2S (7.4V), nên cấp nguồn riêng 5V ổn định (mạch hạ áp hoặc cổng 5V từ L298N khi pin > 7V) vào chân `5V` của ESP32-S3.

---

## 3. Hướng dẫn nạp code & chạy thử

### Bước 1: Mở bằng PlatformIO (VS Code)
1. Cài extension **PlatformIO IDE** trong VS Code.
2. Mở thư mục `d:\ROBOT`.
3. Cắm cáp USB vào ESP32-S3, bấm **Upload** (`→`) và mở **Serial Monitor** (`115200 baud`).

### Bước 2: Test trước ở chế độ mô phỏng (chưa cần gắn động cơ)
- Mặc định trong `include/config.h` đang để `#define SIMULATION_MODE 1`.
- Kết nối điện thoại/laptop vào Wi-Fi:
  - **SSID:** `MazeRobot-S3`
  - **Mật khẩu:** `12345678`
- Mở trình duyệt truy cập **`http://192.168.4.1`**.
- Vẽ tường, chọn điểm `S` / `G`, chọn heuristic **Manhattan** hoặc **Euclidean**, bấm **1. Tìm đường A\*** rồi bấm **2. Chạy Robot** để xem robot di chuyển từng ô trên lưới.

### Bước 3: Chuyển sang chạy Robot bánh xe thực tế
1. Mở `include/config.h`:
   - Đổi `#define SIMULATION_MODE 0`.
   - Nếu dùng L298N thì đổi `MOTOR_DRIVER_TB6612` thành `0` và `MOTOR_DRIVER_L298N` thành `1`.
2. Căn chỉnh 4 thông số thực tế trong `include/config.h` (sa bàn chuẩn **8 tờ A4 = 59.4 × 84.0 cm**, lưới **4 × 6 ô**, mỗi ô **14.0 × 14.85 cm**, khung xe 2WD **9 × 9 cm**):
   - `SPEED_FWD_LEFT`, `SPEED_FWD_RIGHT`: chỉnh sao cho xe đi thẳng không lệch trái/phải.
   - `TIME_MOVE_ONE_CELL_MS`: chỉnh đúng bằng thời gian xe đi hết **1 ô mê cung (~14.4 cm)**.
   - `TIME_TURN_90_MS` & `TIME_TURN_180_MS`: chỉnh đúng góc quay **90°** và **180°** trên mặt sàn thực tế.
