# Node-RED

Thư mục này chứa một runtime Node-RED cục bộ, FlowFuse Dashboard 2.0, flow và cấu hình lưu context. Cần Node.js 22 trở lên.

## Chạy

Từ thư mục `node-red/`:

```powershell
npm install
npm start
```

Node-RED dùng `flows.json` ngay khi khởi động; không cần import thủ công. Flow đã trỏ tới broker demo `broker.emqx.io:8883` và CA TLS. Dashboard: `http://localhost:1880/dashboard/curtain`.

## Cấu hình broker

Broker demo đã cài sẵn trong flow:

- Host: `broker.emqx.io`.
- Port: `8883`; TLS và xác minh chứng chỉ máy chủ bật sẵn.
- Username/password để trống; TLS node đọc CA từ `../include/emqx-public-ca.pem`.
- Topic project dùng tiền tố `iot-curtain-demo-5a82bdcf/bedroom/`.

Node-RED lưu credential đã cấu hình trong `flows_cred.json`; file và key runtime không được commit. Flow context được lưu dưới `context/`, nên giờ mở, ngưỡng và ngày đã xử lý giữ nguyên sau khi khởi động lại.

## Lệnh giọng nói

Home Assistant publish vào `iot-curtain-demo-5a82bdcf/bedroom/voice`. Function node chỉ chuyển tiếp `open`, `close`, `stop` hoặc vị trí 0–100; nó thêm `source: voice` và `mode: manual`. ESP32 nhận lệnh cuối cùng ở `iot-curtain-demo-5a82bdcf/bedroom/command`. Dashboard có nút Auto/Manual, reset lịch và hai nút giả lập lệnh Google Assistant.

## Apple Home và Siri trên iPhone

Node **Apple Home / Siri** chạy cùng Node-RED trên Windows và công bố một phụ kiện HomeKit loại rèm qua Wi-Fi, cổng TCP 51826. Khi ứng dụng Nhà đặt vị trí, node gửi yêu cầu vào chức năng chuẩn hóa lệnh giọng nói. Vị trí hiển thị lấy từ phản hồi MQTT của ESP32. Nếu ESP32 báo mất kết nối hoặc quá 30 giây chưa có số đo mới, phụ kiện báo lỗi liên lạc khi được hỏi trạng thái hoặc nhận lệnh.

1. Chạy Node-RED và giữ tab Wokwi **Simulation** hiển thị. Kết nối iPhone cùng Wi-Fi với máy demo.
2. Trên Windows, mở `%LOCALAPPDATA%\IoTCurtainDemo\AppleHome\ghep-rem.png`. Trên iPhone vào **Nhà → + → Thêm phụ kiện** và quét mã. Chọn tên **Rèm phòng ngủ** khi thêm. Chỉ cần ghép đôi lần đầu. [Hướng dẫn của Apple](https://support.apple.com/vi-vn/104998).
3. Khi Siri đang dùng tiếng Việt, nói **“Hey Siri, mở rèm phòng ngủ”**, đợi ứng dụng Nhà báo 100%, rồi nói **“Hey Siri, đóng rèm phòng ngủ”** và đối chiếu 0% trên dashboard. [Thiết lập nhận giọng Siri](https://support.apple.com/vi-vn/105037).

Mã QR và dữ liệu ghép đôi được giữ trong thư mục AppleHome của tài khoản Windows. Dùng lại thư mục này khi khởi động lại Node-RED để iPhone tiếp tục nhận ra phụ kiện.
