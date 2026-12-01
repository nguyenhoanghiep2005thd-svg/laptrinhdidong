#!/usr/bin/env python3
"""Nhúng index.html vào firmware ESP32 (biến INDEX_HTML trong PROGMEM).

Sau khi sửa index.html, chạy lại:  python tools/build_firmware.py
Rồi nạp firmware/esp32_motion_led.ino vào mạch như bình thường.
"""
import pathlib
import sys

root = pathlib.Path(__file__).resolve().parent.parent
html_path = root / "index.html"
ino_path = root / "firmware" / "esp32_motion_led.ino"

html = html_path.read_text(encoding="utf-8")
if ')rawliteral"' in html:
    sys.exit("LỖI: index.html chứa chuỗi kết thúc raw literal ')rawliteral\"'")

ino = ino_path.read_text(encoding="utf-8")
start_tok = 'R"rawliteral('
end_tok = ')rawliteral";'
try:
    i = ino.index(start_tok) + len(start_tok)
    j = ino.index(end_tok, i)
except ValueError:
    sys.exit("LỖI: không tìm thấy khối INDEX_HTML = R\"rawliteral(...) trong .ino")

new = ino[:i] + "\n" + html.rstrip("\n") + "\n" + ino[j:]
ino_path.write_text(new, encoding="utf-8", newline="\n")
print(f"Đã nhúng {len(html)} bytes từ index.html vào {ino_path.name}")
