# Kịch bản kiểm thử nghiệm thu

**Đã thực hiện ngày 02/12/2026.** Phạm vi là Wokwi, Node-RED, Blynk Web và giọng nói trên iPhone. Không yêu cầu giao diện Blynk trên iPhone hoặc linh kiện vật lý. Bảng đầu mô tả cách thử; kết quả thực tế và giới hạn ở bên dưới.

| ID | Thiết lập | Thao tác | Kết quả mong đợi |
|---|---|---|---|
| T1 | Auto, ngưỡng 10000 lux, lux=500 | Chờ lịch mở (hoặc đặt giờ mở gần hiện tại) | Lệnh open được gửi; vị trí tiến đến 100%; Blynk và Node-RED cập nhật |
| T2 | Auto, lux=100000 | Đợi telemetry tiếp theo | Node-RED phát lệnh close; vị trí về 0% |
| T3 | T2 đã đóng | Giảm lux xuống dưới ngưỡng | Rèm vẫn đóng đến lịch mở tiếp theo |
| T4 | Auto, lux dưới ngưỡng | Đến lịch mở trong ngày kế tiếp | Rèm mở |
| T5 | Auto | Thay đổi nhiệt độ DHT22 | Nhiệt độ đổi trên Blynk/Node-RED; không phát lệnh motor |
| T6 | Manual | Bấm Mở rồi Đóng trên Blynk hoặc Dashboard demo | Motor chạy đúng chiều; Node-RED không ghi đè bằng tự động hóa |
| T7 | Manual, lux vượt ngưỡng | Chờ telemetry | Không tự đóng khi đang Manual |
| T8 | Ngắt riêng phiên MQTT của ESP32 demo rồi thả kết nối | Quan sát Serial Monitor và topic availability | ESP32 reconnect, đăng ký lại command topic và gửi telemetry mới |
| T9 | Đã ở vị trí đóng, gửi lại target close | Lặp lệnh close | Không chạy thêm hành trình motor |
| T10 | Wake time nhập sai định dạng | Nhập chuỗi không phải HH:MM | Flow báo định dạng không hợp lệ và giữ giờ đã lưu |
| T11 | Dashboard demo, rèm đang đóng | Bấm “Giả lập giọng nói: Mở” | Node-RED phát lệnh `source: voice`, bật Manual và rèm mở |
| T12 | Dashboard demo | Bấm Auto, Mở thủ công, Đóng thủ công | ESP32 nhận đúng lệnh qua MQTT; trạng thái cập nhật trên dashboard |
| T13 | Đã chạy lịch hôm nay | Đặt `wakeTime` gần hiện tại, bấm “Reset lịch demo” | Lịch được phép chạy lại trong cùng ngày |

## Tiêu chí đạt

- Các kịch bản T1–T13 cho kết quả tương ứng.
- Không có chuyển động vượt quá giới hạn phần mềm 0–800 bước.
- Vị trí hiển thị trên ứng dụng và Dashboard khớp trạng thái firmware.
- MQTT mất kết nối không làm firmware phát hành lệnh ngẫu nhiên; sau reconnect, luồng dữ liệu tiếp tục.

## Kết quả thực tế

Giờ trong bảng là **giờ Việt Nam (UTC+7)**. Lượt cuối dùng ngưỡng **25.000 lux** đang lưu trên máy; ánh sáng thấp 0,1 lux và cao 100.000 lux trên Wokwi vẫn kiểm tra đúng hai phía của ngưỡng. Không thay đổi đồng hồ Windows hoặc phát telemetry giả trong lượt nghiệm thu này.

| ID | Kết quả và bằng chứng | Đánh giá |
|---|---|---|
| T1 | Lịch 09:01 phát `source: schedule` lúc 09:01:07; ESP32 mở tới 100%, mode Auto, lux khoảng 0,098. Dashboard hiển thị 100%. | Đạt trên Wokwi |
| T2 | Lúc 08:58:03, khi bật Auto ở 100.881,1 lux, Node-RED phát `source: sunlight`; ESP32 về 0%. | Đạt trên Wokwi |
| T3 | Từ 08:59:00, giảm xuống 0,098 lux; rèm vẫn 0% cho tới lịch 09:01. | Đạt trên Wokwi |
| T4 | Test đưa đồng hồ riêng qua 02/12 07:00 → 03/12 06:59 → 03/12 07:00; chỉ mốc đủ giờ ngày mới phát mở. | Đạt logic; chưa chạy Wokwi qua 24 giờ |
| T5 | Khoảng 08:54, đổi DHT22 27 → 27,1°C; telemetry, Node-RED và Blynk V1 cập nhật, không phát lệnh motor. Sau đó trả 27°C. | Đạt end-to-end |
| T6 | Script Blynk lúc 08:53:40 gửi mở, đợi ESP32/V2 cùng 100%; gửi đóng, cùng về 0%; 08:53:51 trả Auto. | Đạt end-to-end |
| T7 | 08:55:06 mở Manual; rèm giữ 100% tại 100.881,1 lux đến khi bật Auto lúc 08:58:03. Test logic cũng xác nhận Manual chặn lịch. | Đạt |
| T8 | Ngắt riêng client ESP32 của đồ án: availability false lúc 09:04:52, true lúc 09:04:54. Serial báo reconnect/subscribe. Lệnh mở sau đó đạt 100% lúc 09:06:07. Không dừng broker dùng chung. | Đạt trên Wokwi |
| T9 | 09:04:13 bấm đóng hai lần khi đã 0%; mọi telemetry kế tiếp vẫn 0%, `moving: false`. | Đạt trên Wokwi |
| T10 | Nhập `25:61`: dashboard báo giờ không hợp lệ, thiết lập vẫn 07:00. Bộ test thử thêm chuỗi rỗng, `7:30`, `07:60`, `abc`. | Đạt UI và logic |
| T11 | 09:06:02 bấm Giả lập giọng nói: Mở; command có `source: voice`, `mode: manual`; telemetry 0 → 65 → 100% lúc 09:06:07. | Đạt luồng giả lập voice |
| T12 | Mở/đóng thủ công và Auto trên dashboard được ESP32 phản hồi đúng; sau nghiệm thu trở về Auto, 0%. | Đạt trên Wokwi |
| T13 | Sau lượt lịch trước trong cùng ngày, đặt 09:01 và Reset lịch demo; lịch phát mở lần nữa lúc 09:01:07. Bộ test cũng xác nhận reset cho phép chạy lại. | Đạt |

T2 có thể có lệnh cùng mục tiêu sát nhau khi telemetry trước đó đang tới; firmware nhận mục tiêu tuyệt đối và không cộng thêm hành trình. Tiêu chí là rèm đạt đúng vị trí và không chạy vượt giới hạn, không phải bảo đảm mạng chỉ truyền đúng một gói.

## Giọng nói thật và các kiểm tra bổ sung

- **Google Home:** các lượt trước trong ngày đã có sự kiện `google_assistant_command` từ Cloud, mục tiêu 100% lúc 06:03/06:04 và 0% lúc 06:07:50. Lệnh đóng chuyển qua `source: voice`; ESP32 về 0% khoảng 5 giây sau. Đây là kiểm tra nhánh Google thực, khác với nút T11.
- **Siri/Apple Home:** đã kiểm tra mở/đóng qua HomeKit, ghép iPhone vào phụ kiện và nhận lệnh đóng lúc 08:45:47. ESP32, Blynk và Home Assistant cùng xác nhận 0%. Nhật ký MQTT lưu nguồn `voice`, không lưu bản ghi âm hoặc nguyên văn câu nói Siri.
- **Build:** PlatformIO thành công; RAM 46.456 byte (14,2%), flash 921.941 byte (70,3%).
- **Logic:** `npm.cmd --prefix .\node-red test` đạt **8/8**, không lỗi. Test chạy đúng function lấy từ `flows.json` với context riêng, không thay đổi cấu hình runtime.
- **Kết thúc:** Auto, rèm đóng 0%, nhiệt độ 27°C, giờ mở 07:00, ngưỡng 25.000 lux.

## Chạy lại và đối chiếu

```powershell
npm.cmd --prefix .\node-red test
npm.cmd --prefix .\node-red run demo
```

Lệnh đầu không cần Wokwi. Lệnh thứ hai cần Node-RED/Wokwi và Blynk online, gửi lệnh thật rồi chờ phản hồi mới ở hai đầu hành trình.

- [Nhật ký MQTT lượt cuối](evidence/2026-12-02-mqtt.jsonl): mỗi dòng là một gói broker, thời gian UTC, trường `retained` phân biệt trạng thái lưu và dữ liệu mới. T1–T3/T5–T9/T11–T13 được đối chiếu với telemetry/command này; T10 có quan sát UI và test logic.
- [Kết quả kiểm thử logic](evidence/2026-12-02-rules.txt).
- [Báo cáo đồ án](report-outline.md).

Các phép thử đã đạt trong phạm vi nêu trên. Chưa đo lực kéo, điện năng thực, độ bền cơ khí hoặc vận hành liên tục nhiều ngày.

