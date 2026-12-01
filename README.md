# Đèn cảm biến — App di động cho ESP32

Ứng dụng web di động (một file `index.html`, không cần build) đọc dữ liệu thời gian thực
từ mạch **ESP32 + cảm biến chuyển động PIR** và điều khiển đèn LED qua API JSON của firmware.

- Hiển thị trạng thái đèn, cảm biến chuyển động, số lần chuyển động hôm nay, lần gần nhất.
- Xem lịch sử 20 lần chuyển động gần nhất.
- Điều khiển chế độ: **Tự động / Luôn bật / Tắt**.
- Chỉnh thời gian giữ đèn: 5s · 10s · 30s · 1 phút · 3 phút.
- Tự làm mới mỗi 1 giây, tự kết nối lại khi mất mạng.
- Có **chế độ Demo** để xem thử giao diện khi chưa có phần cứng.

## Cấu trúc

```
.
├── index.html                     # Toàn bộ ứng dụng (HTML + CSS + JS)
├── README.md
└── firmware/
    └── esp32_motion_led.ino       # Firmware gốc + đã thêm CORS cho API
```

## Cách hoạt động

App gọi trực tiếp 3 endpoint trên ESP32:

| Endpoint | Mô tả |
|----------|-------|
| `GET /api/status` | Trả JSON `{led, motion, mode, hold, today, last, history[]}` |
| `GET /api/mode?m=auto\|on\|off` | Đổi chế độ |
| `GET /api/hold?s=<giây>` | Đổi thời gian giữ đèn (1–600 giây) |

Vì app chạy trên máy chủ khác (laptop/điện thoại) nên firmware **phải trả header CORS**.
File `firmware/esp32_motion_led.ino` đã bật sẵn CORS (hàm `addCors()`), bạn chỉ cần nạp lại.

---

## Các bước chạy

### 1. Nạp firmware (đã có CORS)

1. Mở `firmware/esp32_motion_led.ino` bằng **Arduino IDE**.
2. Sửa 2 dòng đầu:
   ```cpp
   const char* WIFI_SSID = "TEN_WIFI_CUA_BAN";
   const char* WIFI_PASS = "MAT_KHAU_WIFI";
   ```
3. Chọn board **ESP32** và cổng COM, bấm **Upload**.
4. Mở **Serial Monitor** (115200) — ghi lại dòng:
   ```
   Mo dia chi nay tren dien thoai: http://192.168.1.50
   ```
   → `192.168.1.50` chính là **IP của ESP32** bạn sẽ nhập vào app.

### 2. Chạy app (trên laptop, cùng WiFi với ESP32)

Mở Terminal tại thư mục dự án (chứa `index.html`):

```bash
# Windows (PowerShell/CMD/Git Bash) — nếu có Python:
python -m http.server 8099

# hoặc dùng Node:
npx serve -l 8099 .
```

Xem IP LAN của laptop:

```bash
ipconfig        # Windows: dòng "IPv4 Address", ví dụ 192.168.1.10
```

> Nếu Windows hỏi tường lửa → chọn **Allow access** cho Python/Node.

### 3. Mở app trên điện thoại

1. Điện thoại kết nối **cùng một mạng WiFi** với laptop và ESP32.
2. Mở trình duyệt, vào: `http://<IP-laptop>:8099` — ví dụ `http://192.168.1.10:8099`.
3. Ở màn hình "Kết nối tới đèn cảm biến", nhập **IP của ESP32** (bước 1), bấm **Kết nối**.
   - Chưa có phần cứng? Bấm **Dùng dữ liệu mẫu (Demo)**.

### 4. Thêm vào màn hình chính (giống app thật)

- **Android (Chrome):** menu ⋮ → *Thêm vào Màn hình chính*.
- **iPhone (Safari):** nút Chia sẻ → *Thêm vào Màn hình chính*.

---

## Cài đặt trong app

Vào tab **Cài đặt** để:

- Đổi **IP của ESP32** (khi DHCP cấp IP mới) → *Lưu & kiểm tra*.
- Bật/tắt **Dữ liệu mẫu (Demo)**.
- Chọn **tần suất cập nhật** 1s / 2s / 5s.

Cấu hình được lưu trong `localStorage` của trình duyệt, mở lại không cần nhập lại.

---

## Khắc phục sự cố

| Hiện tượng | Nguyên nhân & cách xử lý |
|-----------|--------------------------|
| "Mất kết nối", pill đỏ | Sai IP ESP32, khác WiFi, hoặc ESP32 chưa nạp firmware có CORS. Kiểm tra Serial Monitor, bấm pill để thử lại. |
| App báo lỗi trên console trình duyệt: *blocked by CORS policy* | Chưa nạp lại firmware mới (thiếu `addCors()`). |
| Điện thoại mở `http://<IP-laptop>:8099` không được | Laptop chặn tường lửa, hoặc điện thoại khác mạng. Cho phép Python/Node qua firewall, kiểm tra cùng WiFi. |
| Trang mở được nhưng không có dữ liệu | ESP32 và laptop khác dải mạng (ví dụ 2.4GHz vs 5GHz guest). Đưa về cùng mạng LAN. |
| IP ESP32 thay đổi mỗi lần khởi động | Vào router gán DHCP tĩnh cho MAC của ESP32, hoặc cập nhật lại IP trong tab Cài đặt. |

> App chạy qua `http://` (không phải HTTPS). Một số trình duyệt chặn gọi HTTP khi trang
> được mở bằng HTTPS — hãy mở app bằng `http://` như hướng dẫn ở trên.

---

## Ghi chú kỹ thuật

- Không dùng thư viện ngoài; toàn bộ trong một `index.html`.
- Poll bằng `setTimeout` đệ quy (không chồng request), timeout mỗi lần 4 giây.
- Khi mất kết nối, app tự thử lại mỗi 3 giây và giữ nguyên giao diện.
- Lệnh đổi chế độ/thời gian cập nhật lạc quan (optimistic) rồi hoàn tác nếu gửi thất bại.
