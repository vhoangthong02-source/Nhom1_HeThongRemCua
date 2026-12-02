# Rèm cửa tự động theo ánh sáng và lịch trình

Đồ án mô phỏng rèm phòng ngủ bằng ESP32, LDR, DHT22 và động cơ bước. Wokwi trao đổi MQTT với Node-RED, Blynk Cloud và Home Assistant. Blynk dùng Web trên máy tính; iPhone chỉ dùng giọng nói Siri hoặc Gemini/Google Home. Không cần cài Blynk trên iPhone. Xem [báo cáo đồ án](docs/report-outline.md).

## Chức năng

- Đo độ sáng LDR và nhiệt độ DHT22. Nhiệt độ chỉ dùng để hiển thị.
- Chế độ Tự động: Node-RED đóng rèm khi lux đạt ngưỡng; đến giờ mở buổi sáng, rèm mở nếu trời dưới ngưỡng.
- Chế độ Thủ công: công tắc Blynk V3 tạm dừng lịch và lệnh tự động; V4 mở hoặc đóng rèm.
- Dashboard Node-RED hiển thị lux, nhiệt độ, vị trí và chế độ, đồng thời cho chỉnh ngưỡng lux và giờ mở.
- Câu lệnh Google Assistant đi qua Home Assistant → MQTT `iot-curtain-demo-5a82bdcf/bedroom/voice` → Node-RED → MQTT `iot-curtain-demo-5a82bdcf/bedroom/command` → ESP32. Lệnh giọng nói chuyển hệ thống sang Thủ công để tự động hóa không ghi đè thao tác.

## Phần cứng mô phỏng và chân nối

| Thiết bị | Kết nối ESP32 |
|---|---|
| LDR AO | GPIO34 |
| DHT22 SDA | GPIO4 |
| A4988 STEP | GPIO18 |
| A4988 DIR | GPIO19 |
| A4988 RESET/SLEEP | Nối chung |

Sơ đồ Wokwi nằm ở `diagram.json`. Hành trình mô phỏng là 800 bước, từ 0% (đóng) đến 100% (mở). Vị trí được ước tính từ số bước, không có cảm biến giới hạn hay phản hồi vị trí vật lý.

## Chuẩn bị

Hướng dẫn chạy từ đầu đến cuối, cấu hình từng client MQTT và kiểm tra mô phỏng nằm ở [`docs/run-end-to-end.md`](docs/run-end-to-end.md).

1. Mở thư mục đồ án trong VS Code. Cài PlatformIO IDE để build firmware.
2. MQTT công khai đã cấu hình sẵn tại `broker.emqx.io:8883`, không cần tài khoản. CA nằm trong `include/emqx-public-ca.h`; topic riêng của project bắt đầu bằng `iot-curtain-demo-5a82bdcf/bedroom/`.
3. Tại thư mục gốc, chạy `Copy-Item include/credentials.example.h include/credentials.h` để tạo cấu hình Wokwi. Nếu dùng ESP32 thật, thay Wi-Fi và đặt `CURTAIN_WIFI_CHANNEL` thành `0`.
4. Node-RED đọc token Blynk trên máy và đồng bộ năm datastream với thiết bị `Bedroom Curtain`. [Cấu hình Blynk](docs/blynk-setup.md).
5. Cài và chạy Node-RED cục bộ:

   ```powershell
   cd node-red
   npm install
   npm start
   ```

   Mở `http://localhost:1880`; broker và TLS đã cấu hình sẵn. Dashboard ở `http://localhost:1880/dashboard/curtain`, có nút Auto/Manual, reset lịch demo và giả lập lệnh Google Assistant.
6. Build firmware bằng **Terminal → Run Build Task → Build ESP32 firmware** rồi nạp file `.pio/build/esp32dev/firmware.bin` trên Wokwi Web theo [hướng dẫn](docs/run-end-to-end.md#5-build-và-chạy-mô-phỏng). Wokwi for VS Code là lựa chọn thêm nếu đã có license.
7. Google Home đã liên kết với máy demo. Để thử lệnh bằng micro iPhone hoặc cài trên tài khoản khác, xem [hướng dẫn Google Assistant](home-assistant/README.md).
8. Để dùng **“Hey Siri, đóng rèm phòng ngủ”**, ghép phụ kiện **Rèm phòng ngủ** vào ứng dụng Nhà bằng mã QR cục bộ. [Hướng dẫn Apple Home](node-red/README.md#apple-home-và-siri-trên-iphone).

Node-RED lưu context lịch/ngưỡng vào `node-red/context/` nhờ `node-red/settings.js`. Tệp broker credentials và dữ liệu runtime bị Git bỏ qua.

## Quy tắc điều khiển

- Mặc định: Tự động, mở lúc 07:00 theo `Asia/Ho_Chi_Minh`, ngưỡng đóng 10.000 lux.
- Khi lux bằng hoặc lớn hơn ngưỡng, Node-RED gửi lệnh đóng; rèm không tự mở lại chỉ vì lux giảm.
- Tại giờ mở, rèm mở nếu lux dưới ngưỡng; nếu vẫn nắng mạnh thì giữ đóng.
- Blynk V3 bật Manual; V4 điều khiển mở/đóng. Câu lệnh giọng nói cũng bật Manual.
- Vị trí phần mềm bị giới hạn 0–800 bước. Cần hiệu chỉnh hành trình và bổ sung công tắc giới hạn trước khi dùng với rèm thật.

## MQTT

| Hướng | Topic | Nội dung |
|---|---|---|
| ESP32 → broker | `iot-curtain-demo-5a82bdcf/bedroom/telemetry` | lux, nhiệt độ, vị trí, mục tiêu, chế độ và uptime |
| Node-RED → ESP32 | `iot-curtain-demo-5a82bdcf/bedroom/command` | lệnh open/close/stop hoặc vị trí phần trăm |
| Home Assistant → Node-RED | `iot-curtain-demo-5a82bdcf/bedroom/voice` | lệnh giọng nói được kiểm tra và chuẩn hóa |
| ESP32 → broker | `iot-curtain-demo-5a82bdcf/bedroom/availability` | trạng thái online/offline và Last Will |

Sơ đồ kiến trúc ở [`docs/architecture.md`](docs/architecture.md); kết quả nghiệm thu ở [`docs/test-plan.md`](docs/test-plan.md); báo cáo đồ án hoàn chỉnh ở [`docs/report-outline.md`](docs/report-outline.md).

## Giới hạn

- Google Home đã điều khiển rèm mô phỏng mở 100% và đóng 0%. Khi demo bằng iPhone, giữ Wokwi chạy trong tab đang hiển thị trên máy tính để ESP32 nhận lệnh kịp thời.
- Wokwi mô phỏng tín hiệu cảm biến và góc quay động cơ, không mô phỏng lực kéo, ma sát hoặc tải thực.
- Broker công khai dùng chung và có thể chậm/không ổn định; topic project có hậu tố riêng để demo. Không dùng broker này cho rèm vật lý.
