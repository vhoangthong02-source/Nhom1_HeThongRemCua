# Hướng dẫn chạy end-to-end

Khởi động Node-RED, Home Assistant và firmware ESP32/Wokwi. Blynk Web, Google Home và Apple Home đã cấu hình trên máy demo. iPhone chỉ dùng cho giọng nói; không cần cài Blynk trên iPhone. Xem [báo cáo tổng hợp](report-outline.md).

## 1. Chuẩn bị MQTT broker

Project đã cấu hình broker demo công khai `broker.emqx.io`, cổng TLS `8883`, không cần username/password. CA certificate cho firmware nằm trong `include/emqx-public-ca.h`; Node-RED đọc cùng CA từ `include/emqx-public-ca.pem`. Các client dùng namespace riêng `iot-curtain-demo-5a82bdcf/bedroom/`.

Các topic mà từng client dùng:

| Client | Publish | Subscribe |
|---|---|---|
| ESP32 | `iot-curtain-demo-5a82bdcf/bedroom/telemetry`, `iot-curtain-demo-5a82bdcf/bedroom/availability` | `iot-curtain-demo-5a82bdcf/bedroom/command` |
| Node-RED | `iot-curtain-demo-5a82bdcf/bedroom/command`, `iot-curtain-demo-5a82bdcf/bedroom/node-red/availability` | `iot-curtain-demo-5a82bdcf/bedroom/telemetry`, `iot-curtain-demo-5a82bdcf/bedroom/voice` |
| Home Assistant | `iot-curtain-demo-5a82bdcf/bedroom/voice` | `iot-curtain-demo-5a82bdcf/bedroom/telemetry`, `iot-curtain-demo-5a82bdcf/bedroom/availability` |

Broker này sẵn sàng cho mô phỏng, không cần tạo tài khoản. Chỉ dùng với demo/Wokwi.

## 2. Điền cấu hình firmware

Sau khi clone, chạy `Copy-Item include/credentials.example.h include/credentials.h` ở thư mục gốc. Cấu hình MQTT và Wi-Fi Wokwi đã điền sẵn. Chỉ cần điền thêm nếu muốn dùng Blynk hoặc ESP32 thật:

- Với bản demo Wokwi, để `BLYNK_AUTH_TOKEN` trong firmware trống. Node-RED đọc token Blynk của máy và đảm nhận kết nối cloud.
- Để nguyên `broker.emqx.io`, port `8883`, username/password rỗng và CA đã có sẵn cho demo.
- Với Wokwi, giữ `CURTAIN_WIFI_SSID` là `Wokwi-GUEST`, mật khẩu rỗng và channel `6`.
- Với ESP32 thật, thay SSID/mật khẩu Wi-Fi và đặt `CURTAIN_WIFI_CHANNEL` là `0` để tự dò kênh.

Bản nộp dùng cấu hình mẫu Wokwi.

## 3. Mở Blynk dashboard

Trong Blynk Console trên máy tính chọn **Devices → Bedroom Curtain**. Khi Wokwi đã gửi telemetry, bật V3, thử V4 và quan sát V2. Có thể chạy thử tự động bằng `npm.cmd --prefix .\node-red run demo` tại thư mục gốc. Để cài trên máy khác, xem [cấu hình Blynk Web](blynk-setup.md).

## 4. Chạy Node-RED

Mở Terminal ở thư mục project và chạy:

```powershell
cd node-red
npm install
npm start
```

Chạy `npm install` một lần sau khi clone hoặc chép project; trên máy này các package đã cài. Giữ Terminal mở. Flow tự nạp broker demo và CA; chờ các node MQTT báo kết nối.

Mở dashboard tại `http://localhost:1880/dashboard/curtain`. Nếu MQTT node báo lỗi, kiểm tra kết nối Internet hoặc thử lại sau ít phút.

## 5. Build và chạy mô phỏng

Mở thư mục gốc project trong VS Code. Chạy **Terminal → Run Build Task → Build ESP32 firmware**. Task này đã build thành công trên máy hiện tại và sẽ tự xử lý đường dẫn OneDrive có dấu. Firmware được tạo ở `.pio/build/esp32dev/firmware.bin`.

Wokwi for VS Code đã cài. Trong Command Palette (`Ctrl+Shift+P`), chạy **Wokwi: Request a new License**, đăng nhập Wokwi và xác nhận cấp license; sau đó chạy **Wokwi: Start Simulator**. Extension cần license Wokwi để mô phỏng trong VS Code ([hướng dẫn chính thức](https://docs.wokwi.com/vscode/getting-started)).

Có thể mô phỏng bằng trình duyệt với bản build demo chưa điền token Blynk. Mở [mẫu ESP32 chạy firmware có sẵn](https://wokwi.com/projects/305457271083631168), mở tab **Code → diagram.json** và thay sơ đồ mẫu bằng nội dung `diagram.json` của đồ án. Trong editor, nhấn **F1 → Upload Firmware and Start Simulation…** và chọn file firmware vừa build. Nếu cần khởi động lại, chọn lại file qua lệnh này để nạp firmware đồ án. [Hướng dẫn nạp firmware trên Wokwi Web](https://docs.wokwi.com/guides/esp32#custom-application-firmware).

Nếu cổng mạng Wokwi Web ngắt kết nối, nhập `O` để mở, `C` để đóng hoặc `A` để về Auto trong Serial Monitor. Lệnh nối tiếp chạy trực tiếp trên firmware và vẫn cho xem cảm biến và chuyển động. Cần kết nối MQTT để chạy kịch bản lịch, ánh sáng và dashboard.

Khi Wokwi dùng mặc định `Wokwi-GUEST` với broker công khai và các token trống, firmware thử TLS 8883 trước rồi chuyển sang TCP 1883 nếu TLS kết nối thất bại. Trong lượt demo Web, ESP32 thông báo đã đăng ký topic lệnh sau khi chuyển cổng. Node-RED và Home Assistant dùng TLS 8883.

Mở Serial Monitor ở 115200 baud. ESP32/Wokwi gửi telemetry qua broker; dashboard hiện lux, nhiệt độ, vị trí và chế độ. Dashboard có nút Auto, Mở/Đóng thủ công, **Reset lịch demo** và Giả lập giọng nói Mở/Đóng. Hai nút giọng nói đi qua cùng function Node-RED như lệnh Home Assistant.

Để demo tự động hóa: chọn Auto, đặt `wakeTime` sang phút kế tiếp, bấm **Reset lịch demo** và giữ lux thấp để rèm mở theo lịch. Nút reset xóa dấu “đã chạy lịch hôm nay”, giúp diễn lại lịch nhiều lần trong cùng ngày. Sau đó tăng lux trên cảm biến Wokwi vượt ngưỡng 10.000 lux để rèm đóng. Khi lux giảm, rèm giữ đóng tới lịch mở kế tiếp.

## 6. Giọng nói Google qua iPhone

Trên máy demo chạy `docker compose -f home-assistant/compose.yaml up -d`, mở Home Assistant rồi chọn **Rèm phòng ngủ**. Integration MQTT qua TLS và entity đã cấu hình sẵn. Trên máy mới, làm theo [hướng dẫn cài Home Assistant](../home-assistant/README.md).

Google Home đã liên kết và đồng bộ với Home Assistant Cloud trên máy demo. Trên iPhone, mở ứng dụng Gemini bằng cùng tài khoản Google với Google Home. Chạm micro trong cuộc trò chuyện thường, nói “Mở rèm phòng ngủ”, đợi 100%, rồi nói “Đóng rèm phòng ngủ” và kiểm tra 0% trên dashboard. Chọn **Kết nối** nếu Gemini hiển thị lời mời dùng Google Home lần đầu. [Hướng dẫn Gemini cho iPhone](https://support.google.com/gemini/answer/15335456?co=GENIE.Platform%3DiOS&hl=vi).

Lệnh từ Home Assistant đi qua topic `iot-curtain-demo-5a82bdcf/bedroom/voice`. Node-RED chuyển rèm sang Manual rồi gửi lệnh tới ESP32. Có thể đối chiếu sự kiện `google_assistant_command` trong Home Assistant với vị trí ESP32 khi demo.

## 7. Giọng nói Siri qua iPhone

Máy demo đã ghép phụ kiện **Rèm phòng ngủ** trong ứng dụng Nhà. Giữ Node-RED chạy, tab Wokwi Simulation hiển thị và iPhone cùng Wi-Fi với máy tính. Nói **“Hey Siri, mở rèm phòng ngủ”**, đợi vị trí 100%, rồi nói **“Hey Siri, đóng rèm phòng ngủ”** và kiểm tra 0%. Không cần mở Gemini hoặc Blynk. Nếu chuyển sang iPhone khác, xem [cách ghép Apple Home](../node-red/README.md#apple-home-và-siri-trên-iphone).

Nhấn **Auto** sau khi thử giọng nói để dùng lại lịch/ngưỡng. Trước khi kết thúc demo, trả giờ mở về **07:00** và ngưỡng trên máy này về **25.000 lux**.

## 8. Kiểm thử và báo cáo

```powershell
npm.cmd --prefix .\node-red test
npm.cmd --prefix .\node-red run demo
```

Lệnh đầu chạy 8 kiểm thử logic độc lập, không đổi trạng thái rèm đang chạy. Lệnh thứ hai điều khiển thật mô phỏng qua Blynk, cần Wokwi và Node-RED online. Xem [kết quả T1–T13](test-plan.md) và [báo cáo đồ án](report-outline.md).

## Trục trặc thường gặp

- **Google báo “Rèm phòng ngủ hiện đang ngoại tuyến”.** Đưa tab **Simulation** của Wokwi ra trước và giữ mô phỏng chạy khi nói lệnh trên điện thoại. Chờ Serial Monitor báo `MQTT connected and command topic subscribed.` và xuất hiện số đo mới. Khi Home Assistant hiện vị trí rèm, thử lại câu lệnh. Nếu cổng Wi-Fi Wokwi đã ngắt hẳn, nạp lại firmware của đồ án theo mục Wokwi Web ở trên. Bản demo dùng MQTT keepalive 180 giây trên Wokwi để chịu được các khoảng chạy chậm ngắn. Nếu mô phỏng dừng lâu, broker vẫn báo ngoại tuyến qua Last Will.

- **MQTT không kết nối:** kiểm tra Internet và cổng TLS `8883`; cấu hình demo đã để trống username/password và CA được nạp sẵn.
- **Dashboard không có dữ liệu:** kiểm tra Serial Monitor, trạng thái MQTT node, và topic `iot-curtain-demo-5a82bdcf/bedroom/telemetry`.
- **Rèm không đóng khi nắng:** bảo đảm chế độ Auto, lux vượt ngưỡng trên dashboard và chờ chu kỳ telemetry kế tiếp (5 giây).
- **Wokwi không bắt đầu:** đăng nhập/cấp Wokwi license trước, build firmware rồi mới Start Simulator.
- **ESP32 thật:** hiệu chỉnh `CURTAIN_TRAVEL_STEPS`, chiều quay và cơ cấu; firmware chỉ ước tính vị trí bằng số bước, chưa có công tắc giới hạn.
