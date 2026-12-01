# Đèn cảm biến — App di động cho ESP32

Ứng dụng web di động (một file `index.html`, không cần build) đọc dữ liệu thời gian thực
từ mạch **ESP32 + cảm biến chuyển động PIR** và điều khiển đèn LED qua API JSON của firmware.

- Hiển thị trạng thái đèn, cảm biến chuyển động, số lần chuyển động hôm nay, lần gần nhất.
- Xem lịch sử 20 lần chuyển động gần nhất.
- Điều khiển chế độ: **Tự động / Luôn bật / Tắt**.
- Chỉnh thời gian giữ đèn: 5s · 10s · 30s · 1 phút · 3 phút.
- Tự làm mới mỗi 1 giây, tự kết nối lại khi mất mạng.
- Có **chế độ Demo** để xem thử giao diện khi chưa có phần cứng.
- Đóng gói được thành **APK Android** bằng Capacitor.

## Tải APK (Android)

APK debug có sẵn trong repo:

**[⬇ apk/den-cam-sensor-1.0-debug.apk](https://github.com/nguyenhoanghiep2005thd-svg/laptrinhdidong/raw/main/apk/den-cam-sensor-1.0-debug.apk)**

1. Tải file APK trên điện thoại → mở → cho phép *Cài đặt ứng dụng không rõ nguồn gốc*.
2. Mở app **Đèn cảm biến**, nhập IP của ESP32 (ví dụ `192.168.1.50`) → **Kết nối**.
3. Điện thoại phải kết nối **cùng WiFi** với ESP32.

> APK cho phép gọi HTTP thường (`usesCleartextTraffic`), nên không bị lỗi mixed-content
> như khi mở bản GitHub Pages bằng HTTPS.

## Cấu trúc

```
.
├── index.html                     # Toàn bộ ứng dụng (HTML + CSS + JS)
├── apk/
│   └── den-cam-sensor-1.0-debug.apk  # APK Android (bản debug, ký tự động)
├── capacitor.config.json          # Cấu hình Capacitor (androidScheme http, cleartext)
├── package.json                   # Script copy:web / sync / apk
├── android/                       # Project Android do Capacitor sinh ra
├── firmware/
│   └── esp32_motion_led.ino       # Firmware ESP32 (đã nhúng sẵn app + CORS)
└── tools/
    └── build_firmware.py          # Nhúng index.html vào firmware
```

## Build lại APK

Yêu cầu: Node.js, JDK 21, Android SDK (platform 36, build-tools 36.x).

```bash
npm install
npm run copy:web          # index.html -> www/index.html
npx cap sync android
cd android
./gradlew assembleDebug   # -> app/build/outputs/apk/debug/app-debug.apk
```

- Đổi tên app / package: `capacitor.config.json` (`appName`, `appId`).
- Cần `android:usesCleartextTraffic="true"` trong `android/app/src/main/AndroidManifest.xml`
  để gọi `http://<IP-ESP32>`; cấu hình này đã được set sẵn.

## Cách hoạt động

App gọi trực tiếp 3 endpoint trên ESP32:

| Endpoint | Mô tả |
|----------|-------|
| `GET /api/status` | Trả JSON `{led, motion, mode, hold, today, last, history[]}` |
| `GET /api/mode?m=auto\|on\|off` | Đổi chế độ |
| `GET /api/hold?s=<giây>` | Đổi thời gian giữ đèn (1–600 giây) |

Firmware đã **nhúng sẵn app** và phục vụ nó ngay trên mạch (cùng origin) nên không cần CORS.
Hàm `addCors()` vẫn được giữ để khi chạy app từ laptop/điện thoại khác origin vẫn gọi được API.

---

## Deploy lên ESP32 (khuyên dùng — không cần laptop)

Firmware `firmware/esp32_motion_led.ino` **đã nhúng sẵn toàn bộ app**. Chỉ cần nạp firmware,
rồi điện thoại mở địa chỉ IP của mạch — app **tự kết nối**, không phải nhập IP.

1. Mở `firmware/esp32_motion_led.ino` bằng **Arduino IDE**.
2. Sửa 2 dòng đầu (WiFi):
   ```cpp
   const char* WIFI_SSID = "TEN_WIFI_CUA_BAN";
   const char* WIFI_PASS = "MAT_KHAU_WIFI";
   ```
3. Chọn board **ESP32** và cổng COM → bấm **Upload**.
4. Mở **Serial Monitor** (115200) — ghi lại IP:
   ```
   Mo dia chi nay tren dien thoai: http://192.168.1.50
   ```
5. Điện thoại **cùng WiFi** → mở `http://192.168.1.50` → app tự hiển thị dữ liệu thật.
6. Thêm vào màn hình chính (mục dưới) để dùng như app.

> Muốn sửa giao diện? Chỉnh `index.html` rồi chạy `python tools/build_firmware.py`
> để nhúng lại vào firmware trước khi Upload.

### (Tùy chọn) Chạy app từ laptop

Dùng khi muốn sửa app mà không nạp lại mạch:

```bash
python -m http.server 8099     # trong thư mục dự án (chứa index.html)
```

Điện thoại **cùng WiFi** mở `http://<IP-laptop>:8099`, nhập IP ESP32 → **Kết nối**
(firmware đã bật CORS). Chưa có phần cứng? Bấm **Dùng dữ liệu mẫu (Demo)**.

### Thêm vào màn hình chính (giống app thật)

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
| Build APK lỗi `PKIX path building failed` | Antivirus (Avast/ESET/Kaspersky) quét HTTPS khiến Gradle không tải được dependency. Tạm tắt *SSL scanning* / *Web Shield*, hoặc import root CA của antivirus vào truststore của JDK rồi chạy Gradle với `-Djavax.net.ssl.trustStore=...`. |
| Gradle lỗi `Invalid filename ... \Users\...` khi build | Đường dẫn chứa ký tự có dấu (ví dụ tên user). Đặt `GRADLE_USER_HOME` và Android SDK ở đường dẫn ASCII (ví dụ `D:\gradlehome`, `D:\androidsdk`). |

> App chạy qua `http://` (không phải HTTPS). Một số trình duyệt chặn gọi HTTP khi trang
> được mở bằng HTTPS — hãy mở app bằng `http://` như hướng dẫn ở trên.

---

## Ghi chú kỹ thuật

- Không dùng thư viện ngoài; toàn bộ trong một `index.html`.
- Poll bằng `setTimeout` đệ quy (không chồng request), timeout mỗi lần 4 giây.
- Khi mất kết nối, app tự thử lại mỗi 3 giây và giữ nguyên giao diện.
- Lệnh đổi chế độ/thời gian cập nhật lạc quan (optimistic) rồi hoàn tác nếu gửi thất bại.
- Khi app được ESP32 phục vụ trực tiếp (cùng origin), app tự dò `/api/status` và kết nối luôn.
