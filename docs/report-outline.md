# Báo cáo đồ án: Hệ thống rèm cửa tự động theo ánh sáng và lịch trình

**Môn học:** Internet of Things (IoT)  
**Ngày nghiệm thu:** 02/12/2026  
**Phạm vi:** ESP32 mô phỏng trên Wokwi, MQTT, Node-RED, Blynk Web trên máy tính và giọng nói trên iPhone. Giao diện Blynk trên iPhone không thuộc phạm vi.

## 1. Bài toán và mục tiêu

Rèm cửa cần đóng khi ánh sáng ngoài trời quá mạnh và mở vào buổi sáng theo giờ sinh hoạt. Đồ án xây dựng hệ thống tự động đo ánh sáng, điều khiển động cơ cuốn rèm theo ngưỡng và lịch, đồng thời cho phép thao tác từ giao diện web hoặc bằng giọng nói.

Các mục tiêu gồm đọc LDR/DHT22, truyền dữ liệu qua MQTT, điều khiển động cơ bước bằng ESP32, xử lý lịch/ngưỡng trên Node-RED và đồng bộ trạng thái lên Blynk. DHT22 dùng để quan sát nhiệt độ, không tham gia quyết định đóng rèm. Giọng nói Google đi qua Home Assistant Cloud; Siri sử dụng cầu nối Apple Home trong Node-RED.

## 2. Kiến trúc và luồng dữ liệu

```mermaid
flowchart LR
    L[LDR và DHT22] --> E[ESP32 trên Wokwi]
    E --> A[A4988 và động cơ bước]
    E <-->|MQTT| M[EMQX]
    M <-->|telemetry và command| N[Node-RED]
    N <--> D[Dashboard trên máy tính]
    N <--> B[Blynk Cloud và Blynk Web]
    G[Gemini / Google Home trên iPhone] <--> C[Home Assistant Cloud]
    C <--> H[Home Assistant MQTT Cover]
    H <-->|voice và trạng thái| M
    S[Siri / Apple Home trên iPhone] <-->|HomeKit qua Wi-Fi| N
```

ESP32 lấy mẫu theo chu kỳ 5 giây, gửi độ sáng, nhiệt độ, phần trăm mở và chế độ. Node-RED đánh giá điều kiện tự động rồi gửi mục tiêu về ESP32. ESP32 tạo xung STEP/DIR và phản hồi vị trí tính theo số bước. Dashboard và Blynk hiển thị dữ liệu phản hồi này.

Nhánh Blynk dùng node cầu nối riêng, nên firmware Wokwi không cần token Blynk. Nhánh Google dùng entity `cover.rem_phong_ngu`, được chia sẻ qua Home Assistant Cloud/Nabu Casa. Nhánh Siri công bố phụ kiện HomeKit **Rèm phòng ngủ** trên Windows, nhận yêu cầu từ iPhone cùng Wi-Fi. Cả hai nhánh giọng nói chuyển yêu cầu thành lệnh Manual trước khi gửi tới ESP32.

## 3. Phần cứng mô phỏng

| Thành phần | Chức năng | Kết nối chính |
|---|---|---|
| ESP32 DevKit | Cảm biến, MQTT, động cơ | Wi-Fi Wokwi-GUEST |
| LDR | Đo độ sáng | AO → GPIO34; 3,3 V và GND |
| DHT22 | Đo nhiệt độ | SDA → GPIO4; 3,3 V và GND |
| A4988 | Driver stepper | STEP → GPIO18; DIR → GPIO19; RESET nối SLEEP |
| Stepper | Mô phỏng trục rèm | Hai cuộn dây nối 1A/1B và 2A/2B của A4988 |

Sơ đồ đầy đủ nằm trong `diagram.json`. Hành trình phần mềm giới hạn 0–800 bước: 0 bước là đóng 0%, 800 bước là mở 100%. Nếu nhận lại mục tiêu đã đạt, firmware không chạy thêm hành trình.

ADC LDR có độ phân giải 12 bit. Điện áp được quy đổi thành điện trở rồi thành lux với điện trở cố định 10 kΩ, RL10 = 50 kΩ và gamma = 0,7. Mức đặt 100.000 lux trên Wokwi cho kết quả khoảng 100.881,1 lux; mức 0,1 lux cho khoảng 0,098 lux do lượng tử hóa và mô hình quy đổi. Số đo hiển thị do ESP32 gửi, không đặt cứng trên giao diện.

Mô phỏng kiểm tra tín hiệu và trình tự điều khiển; chưa đánh giá nguồn công suất, tải kéo, ma sát hoặc hành trình rèm vật lý.

## 4. Thiết kế phần mềm

### 4.1. Firmware

`src/main.cpp` sử dụng Arduino framework, PubSubClient, ArduinoJson, DHT và AccelStepper. Vòng lặp duy trì kết nối, xử lý lệnh và chạy bộ điều khiển bước. Các lệnh gồm mở, đóng, dừng, đặt phần trăm vị trí và chuyển Auto/Manual.

MQTT có reconnect và đăng ký lại command topic. Last Will báo offline; kết nối lại phát online và telemetry mới. Wokwi dùng keepalive 180 giây để chịu được các khoảng mô phỏng chạy chậm; cấu hình thông thường dùng 45 giây. Khi gateway Wokwi không duy trì được TLS, cấu hình demo công khai chuyển sang TCP 1883. Node-RED và Home Assistant vẫn dùng TLS 8883.

### 4.2. Giao thức MQTT

Broker là `broker.emqx.io`; tiền tố topic là `iot-curtain-demo-5a82bdcf/bedroom/`.

| Hậu tố | Hướng | Nội dung |
|---|---|---|
| `telemetry` | ESP32 → các dịch vụ | Lux, nhiệt độ, vị trí, mục tiêu, moving, mode, uptime |
| `command` | Node-RED → ESP32 | Mục tiêu và chế độ |
| `voice` | Home Assistant → Node-RED | Yêu cầu mở/đóng/dừng/phần trăm |
| `availability` | ESP32 → các dịch vụ | `online: true/false`, retained và Last Will |

Ví dụ telemetry ghi nhận trong nghiệm thu:

```json
{"lux":100881.1,"temperature_c":27,"position_pct":0,"target":"close","target_position_pct":0,"moving":false,"mode":"auto","uptime_s":941}
```

Lệnh mở từ nhánh giọng nói có dạng:

```json
{"source":"voice","mode":"manual","target":"open"}
```

### 4.3. Quy tắc Node-RED

1. **Manual:** tiếp tục cập nhật cảm biến nhưng lịch và ánh sáng không thay đổi mục tiêu.
2. **Auto:** lux đạt/vượt ngưỡng thì đóng. Lux giảm đơn thuần không mở lại rèm.
3. Lịch dùng múi giờ `Asia/Ho_Chi_Minh`. Khi giờ hiện tại đạt/vượt giờ mở và lịch chưa xử lý trong ngày, mở nếu lux dưới ngưỡng; nếu còn nắng mạnh thì giữ đóng và đánh dấu đã xử lý ngày đó.
4. Ngày mới được thực hiện lịch mới. **Reset lịch demo** cho phép diễn lại trong cùng ngày.

Mặc định khi chưa có context: mở 07:00, ngưỡng 10.000 lux. Máy demo hiện dùng ngưỡng 25.000 lux do người dùng chỉnh. Context lưu trên đĩa giữ cấu hình và ngày đã xử lý sau khi khởi động lại. Giờ sai định dạng HH:MM bị từ chối và không ghi đè giờ hợp lệ.

### 4.4. Blynk Web và giọng nói

| Pin | Nội dung | Widget web |
|---|---|---|
| V0 | Độ sáng lux | Giá trị cảm biến |
| V1 | Nhiệt độ °C | Giá trị cảm biến |
| V2 | Vị trí 0–100% | Gauge |
| V3 | 0 Auto, 1 Manual | Chế độ thủ công |
| V4 | 0 Đóng, 1 Mở | Mở rèm |

Blynk Web đã có đủ năm widget. Bật V3 trước khi đổi V4; V2 cho biết vị trí phản hồi. Tắt V3 hoặc bấm Auto để dùng lại lịch/ngưỡng. Online của Blynk phản ánh kết nối cầu nối; cần telemetry mới để xác nhận ESP32 đang chạy.

Google Home đã liên kết tài khoản. Trên iPhone, dùng micro trong cuộc trò chuyện Gemini để nói “Mở rèm phòng ngủ” hoặc “Đóng rèm phòng ngủ”. iPhone cũng đã ghép Apple Home và có thể dùng “Hey Siri, đóng rèm phòng ngủ” mà không mở Gemini. Node Apple Home đọc vị trí từ ESP32 và từ chối thao tác khi dữ liệu quá 30 giây hoặc ESP32 báo offline.

## 5. Triển khai và vận hành

VS Code dùng PlatformIO để build; Node-RED chạy trên Windows; Home Assistant chạy bằng Docker Compose. Blynk mở trên trình duyệt máy tính, iPhone chỉ dùng cho giọng nói.

Tại thư mục gốc:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1
npm.cmd --prefix .\node-red install
npm.cmd --prefix .\node-red start
```

Giữ terminal Node-RED chạy. Trong terminal khác, bật nhánh Google:

```powershell
docker compose -f home-assistant/compose.yaml up -d
```

Mở `http://localhost:1880/dashboard/curtain`. Trên Wokwi Web, dùng `diagram.json` của đồ án và **F1 → Upload Firmware and Start Simulation…** để nạp `.pio/build/esp32dev/firmware.bin`. Giữ tab Simulation hiển thị, chờ Serial báo MQTT đã kết nối. Nếu cần chạy lại, nạp lại firmware qua lệnh này vì nút Restart trên trang mẫu có thể chạy lại chương trình mẫu.

Hướng dẫn chi tiết nằm trong [run-end-to-end.md](run-end-to-end.md). Cấu hình tài khoản và ghép đôi đã có trên máy demo, không cần ghép lại mỗi lần chạy.

## 6. Kiểm thử và kết quả

Nghiệm thu dựa trên telemetry từ firmware ESP32 đang chạy trên Wokwi, trạng thái cloud và kiểm thử trực tiếp mã function trong flow với context riêng. Lượt nghiệm thu cuối không phát telemetry tự tạo để thay cho ESP32.

Build PlatformIO đạt: RAM 46.456/327.680 byte (14,2%), flash 921.941/1.310.720 byte (70,3%). Bộ `npm.cmd --prefix .\node-red test` có 8 kiểm thử đạt, bao gồm ngày kế tiếp, chống chạy lịch lặp, Manual, ánh sáng và giờ nhập sai. Trường hợp đổi ngày dùng đồng hồ trong bộ kiểm thử; chưa chạy Wokwi liên tục qua 24 giờ.

Lệnh `npm.cmd --prefix .\node-red run demo` mở rồi đóng qua Blynk, đợi telemetry mới, đối chiếu V2 tại 100%/0% và trả Auto. Khi mở Manual ở 100.881,1 lux, rèm giữ 100%; bật Auto thì đóng 0%. DHT22 đổi 27 → 27,1°C làm Node-RED/Blynk cập nhật mà không phát lệnh motor. Trong lượt lịch 09:01, Node-RED gửi `source: schedule` và ESP32 đạt 100%.

Home Assistant ghi nhận `google_assistant_command` từ Cloud với mục tiêu 100% và 0%; ESP32 phản hồi tương ứng. Nhánh HomeKit đã thử mở/đóng độc lập; sau khi iPhone ghép phụ kiện, lệnh đóng đưa ESP32, Home Assistant và Blynk về 0%.

Chi tiết T1–T13 nằm trong [test-plan.md](test-plan.md); dữ liệu MQTT của lượt cuối nằm trong [evidence/2026-12-02-mqtt.jsonl](evidence/2026-12-02-mqtt.jsonl).

## 7. Kịch bản trình bày

1. Giới thiệu Wokwi và dashboard, chỉ ra cảm biến, ESP32, driver và động cơ.
2. Chọn Auto, giảm ánh sáng, đặt giờ mở sang phút kế tiếp rồi Reset lịch demo. Quan sát mở đến 100%.
3. Tăng ánh sáng lên 100.000 lux để tự đóng. Giảm ánh sáng để chứng minh rèm không mở lại ngay.
4. Trên Blynk Web bật Chế độ thủ công, thử mở/đóng và đối chiếu V2 với dashboard.
5. Dùng Siri trên iPhone nói mở rồi đóng rèm. Trình diễn thêm Google qua Gemini nếu cần thể hiện nhánh Google Assistant của đề tài.
6. Khôi phục 07:00, 25.000 lux và Auto.

## 8. Đánh giá và hướng phát triển

Hệ thống đã thực hiện chu trình cảm biến → MQTT → xử lý → chấp hành → phản hồi, với điều khiển tự động, thủ công và giọng nói. Blynk Web đáp ứng giao diện demo, không cần Blynk trên iPhone.

Giới hạn hiện tại là mô phỏng cơ khí, vị trí tính theo số bước và phụ thuộc mạng. Khi firmware khởi động lại, phần mềm giả định rèm ở vị trí đóng; bộ rèm thật cần tìm điểm gốc bằng công tắc giới hạn. Wokwi chạy nền lâu có thể chậm hoặc mất MQTT. Nhánh Google cần Home Assistant Cloud còn hoạt động; Siri cùng Wi-Fi dùng cầu nối cục bộ.

Hướng phát triển gồm công tắc hành trình, hiệu chỉnh số bước theo rèm, kiểm tra lực kéo/nguồn động cơ, lưu trạng thái sau mất điện và triển khai broker riêng. Đây là mở rộng ngoài phạm vi mô phỏng đã nghiệm thu; đồ án chưa đo mức tiết kiệm điện thực tế.

## 9. Tài liệu dự án

- [Tổng hợp chức năng và cách chạy](../README.md).
- [Hướng dẫn end-to-end](run-end-to-end.md).
- [Blynk Web](blynk-setup.md).
- [Home Assistant và Google](../home-assistant/README.md).
- [Node-RED và Apple Home/Siri](../node-red/README.md).
- [Kết quả nghiệm thu](test-plan.md).

