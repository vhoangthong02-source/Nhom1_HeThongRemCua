# Cấu hình Blynk

Máy demo đã có template `TMPL622EticGb`, thiết bị `Bedroom Curtain` và dashboard web năm widget. Mở thiết bị, bật **Chế độ thủ công** trước khi bật **Mở rèm**. Tắt **Chế độ thủ công** để dùng lịch và ngưỡng sáng. [Dashboard thiết bị](https://sgp1.blynk.cloud/dashboard/1212916/global/devices/527951/organization/1212916/devices/4356865/dashboard).

## Khôi phục trên máy khác

1. Đăng nhập [Blynk Console](https://blynk.cloud/), vào **Developer Zone → Templates → New Template**. Đặt tên `Bedroom Curtain`, chọn phần cứng **ESP32** và kết nối **Wi-Fi**. [Tạo template](https://docs.blynk.io/en/blynk.console/templates/working-with-templates).
2. Trong **Datastreams** của template, tạo năm mục **Virtual Pin** theo bảng. Lưu template trước khi tạo device.

| Pin | Tên | Kiểu | Phạm vi / ý nghĩa |
|---|---|---|---|
| V0 | Ambient Light | Double | lux, 0–200000 |
| V1 | Temperature | Double | °C, −40 đến 80 |
| V2 | Curtain Position | Integer | 0 đóng, 100 mở |
| V3 | Auto Mode | Integer | 0 Tự động, 1 Thủ công. Nhãn widget là **Chế độ thủ công** |
| V4 | Open Curtain | Integer | 0 Đóng, 1 Mở |

3. Vào **Devices → New Device → From template**, chọn `Bedroom Curtain` rồi mở phần thông tin device để lấy Template ID và Device Auth Token. [Tạo device](https://docs.blynk.io/en/blynk.console/devices/actions-with-devices).
4. Lưu Device Auth Token vào tệp văn bản `%LOCALAPPDATA%\IoTCurtainDemo\blynk.token` hoặc biến môi trường `CURTAIN_BLYNK_TOKEN` của tiến trình Node-RED. Khởi động lại Node-RED. Máy demo hiện tại đã có tệp này. Giữ token trong firmware Wokwi trống khi dùng cầu nối. Mỗi token chỉ hỗ trợ một kết nối thiết bị MQTT đồng thời. [Xác thực Blynk MQTT](https://docs.blynk.io/en/blynk.cloud-mqtt-api/device-mqtt-api/authentication).
5. Node-RED kết nối trực tiếp đến vùng `sgp1.blynk.cloud:8883`. Nếu chuyển sang tài khoản vùng khác, sửa host trong `node-red/blynk-device.js`. Giữ nguyên năm tên datastream trong bảng vì Blynk định tuyến theo tên. Blynk báo Online khi cầu nối kết nối được. Để xác nhận ESP32 đang chạy, kiểm tra telemetry mới trên MQTT hoặc chạy `npm.cmd --prefix .\node-red run demo`. [Datastream qua MQTT](https://docs.blynk.io/en/blynk.cloud-mqtt-api/device-mqtt-api/datastreams).

## Widget trên Blynk Web

Các widget dưới đây đã có trên dashboard máy tính. Không cần cài hoặc bố trí giao diện Blynk trên iPhone; điện thoại chỉ dùng cho Siri hoặc Gemini/Google Home.

- V0: Value Display hoặc Gauge, hiển thị lux.
- V1: Value Display, hiển thị nhiệt độ.
- V2: Gauge 0–100%, hiển thị hành trình phần mềm.
- V3: Switch với OFF=0 (Tự động), ON=1 (Thủ công).
- V4: Switch với OFF=0 (Đóng), ON=1 (Mở). Cầu nối Node-RED gửi lệnh tới ESP32 khi V3=1. V4 thể hiện mục tiêu, còn V2 cho biết vị trí đang thay đổi trong lúc rèm chạy.

Lệnh Google Assistant đi qua Node-RED và cũng chuyển V3 sang Manual. Khi muốn tiếp tục chạy lịch và ngưỡng ánh sáng, gạt V3 về OFF (Tự động).

Trên Blynk Web, bật V3 rồi thử gạt V4. Quan sát V2 và vị trí trên dashboard Node-RED đổi theo chiều tương ứng. Sau đó đưa V3 về 0 để thử lại lịch và ngưỡng sáng.

