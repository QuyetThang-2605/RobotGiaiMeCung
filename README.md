# Robot Dò Line Giải Mê Cung Bằng Thuật Toán A* (ESP32-S3)

Dự án nhúng trên **ESP32-S3** (PlatformIO + Arduino Framework) cho **robot bánh xe 2WD dò vạch đen giải mê cung bằng thuật toán A\*** trên sa bàn **`59.4 × 59.4 cm` (lưới `6 × 6` ô, mỗi ô `9.9 × 9.9 cm`, vạch đen 20 mm)**.

- **Tầng lập kế hoạch:** Thuật toán **A\*** (Manhattan / Euclidean) chạy trực tiếp trên ESP32-S3, tìm đường ngắn nhất (`18 ô` từ `S (4,0)` tới `G (1,5)`) và biên dịch thành chuỗi lệnh lái.
- **Tầng di chuyển:** **Cảm biến hồng ngoại TCRT5000 (PD bám vạch đen)** kết hợp **MPU6050** quay góc 90°/180° và tự bắt khóa lại tâm vạch đen.
- **Giao diện điều khiển:** ESP32-S3 tự phát Wi-Fi **`MazeRobot-S3`** + Web Dashboard **`http://192.168.4.1`** (hiển thị 5 mắt hồng ngoại trực tiếp, chỉnh thông số PWM/ms ngay trên điện thoại, nút `Reset` & `Dừng khẩn`).

---

## 1. Cấu trúc dự án

```text
d:\ROBOT
├── platformio.ini                 # Cấu hình board ESP32-S3 DevKitC-1
├── include/
│   ├── config.h                   # Chân GPIO, chế độ SIM/REAL, thông số sa bàn 59.4x59.4 cm
│   ├── astar.h                    # Thuật toán A* (Manhattan & Euclidean) + sinh lệnh lái
│   ├── line_sensor.h              # Driver cảm biến hồng ngoại TCRT5000 (5 mắt / 3 mắt)
│   ├── imu_mpu6050.h              # Driver MPU6050 (Wire.h) quay chuẩn 90°/180°
│   ├── motor_controller.h         # Điều khiển L298N + PD bám line đen (non-blocking)
│   └── web_ui.h                   # Web Dashboard nhúng trong Flash (PROGMEM)
├── src/
│   ├── astar.cpp
│   ├── line_sensor.cpp
│   ├── imu_mpu6050.cpp
│   ├── motor_controller.cpp
│   └── main.cpp                   # Wi-Fi AP (MazeRobot-S3), REST API & vòng lặp thực thi
├── print/
│   └── map2_vach_den.pdf          # Bản vẽ in sa bàn vạch đen 6x6 tỷ lệ thật 1:1 (59.4 x 59.4 cm)
└── tools/
    ├── test_astar.py              # Bộ kiểm thử tự động A* & cú pháp JS
    ├── sim_server.py              # Mô phỏng Web Dashboard trên PC (http://localhost:8899)
    └── export_print_8xA4.py       # Script xuất PDF bản vẽ tỷ lệ 1:1
```

---

## 2. Sơ đồ nối dây ESP32-S3 (`L298N + Hồng ngoại + MPU6050 + ToF`)

### A. Nối mạch cầu H L298N (2 động cơ)
> **Lưu ý:** Rút 2 jumper nhỏ ở chân **`ENA` và `ENB`** trên L298N để ESP32-S3 điều tốc bằng PWM.

| Chức năng | ESP32-S3 GPIO | Chân trên L298N |
| :--- | :---: | :---: |
| PWM bánh trái | `GPIO 4` | `ENA` |
| Chiều bánh trái 1 | `GPIO 5` | `IN1` |
| Chiều bánh trái 2 | `GPIO 6` | `IN2` |
| PWM bánh phải | `GPIO 7` | `ENB` |
| Chiều bánh phải 1 | `GPIO 15` | `IN3` |
| Chiều bánh phải 2 | `GPIO 16` | `IN4` |
| Nguồn chung | `GND` | `GND` *(bắt buộc nối chung GND với pin)* |

### B. Nối cảm biến hồng ngoại dò line đen (`TCRT5000` 5 mắt hoặc 3 mắt)
> Nếu dùng thanh **3 mắt**, đổi `#define IR_SENSOR_COUNT 3` trong `include/config.h` và chỉ cần nối `GPIO 11, 12, 13`. Nếu module ngược logic (vạch đen ra `LOW`), đổi `#define IR_BLACK_IS_HIGH 0`.

| Vị trí mắt hồng ngoại | ESP32-S3 GPIO | Ghi chú |
| :--- | :---: | :--- |
| Ngoài cùng trái (`L2`) | `GPIO 10` | *(bỏ qua nếu dùng loại 3 mắt)* |
| Trái (`L1`) | `GPIO 11` | Bắt buộc |
| Giữa (`C`) | `GPIO 12` | Bắt buộc (khóa tâm vạch đen) |
| Phải (`R1`) | `GPIO 13` | Bắt buộc |
| Ngoài cùng phải (`R2`) | `GPIO 14` | *(bỏ qua nếu dùng loại 3 mắt)* |
| Nguồn | `3V3` / `5V` & `GND` | Nối chung `GND` với ESP32-S3 |

### C. Nối MPU6050 & ToF (VL53L0X) — dùng chung bus I2C
| ESP32-S3 | MPU6050 (`0x68`) | ToF VL53L0X (`0x29`) |
| :---: | :---: | :---: |
| `3V3` | `VCC` | `VIN` / `VCC` |
| `GND` | `GND` | `GND` |
| `GPIO 8` | `SDA` | `SDA` |
| `GPIO 9` | `SCL` | `SCL` |

---

## 3. Hướng dẫn sử dụng

1. **In sa bàn vạch đen:** Mở [map2_vach_den.pdf](print/map2_vach_den.pdf), in **Trang 2 → Trang 7** ở chế độ **Actual Size (100%)**, dán ghép `2 × 3` theo Trang 1 (`59.4 × 59.4 cm`).
2. **Nạp firmware ESP32-S3:** Đổi `#define SIMULATION_MODE 0` trong `include/config.h` khi gắn lên xe thật rồi nạp:
   ```powershell
   python -m platformio run -d d:\ROBOT -t upload
   ```
3. **Kết nối điện thoại / laptop:** Bật nguồn xe (giữ yên ~1 giây để MPU6050 hiệu chuẩn), bắt Wi-Fi **`MazeRobot-S3`** (mật khẩu **`12345678`**) và mở **`http://192.168.4.1`**.
4. **Kiểm tra & chạy:**
   - Mở tab **`Thông số`** kiểm tra 5 đèn mắt hồng ngoại (`L2..R2`) và `MPU6050: OK`, test nhanh bằng cụm **`▲ Tiến / ◀ Trái / ▶ Phải / ↻ 180°`**.
   - Đặt xe ngay tâm ô **`S (4,0)`** hướng Đông → bấm **`Tìm đường A*`** → bấm **`Chạy Robot ▶`** (dừng gấp bấm **`Dừng khẩn`**, chạy lại bấm **`↻ Reset`**).
