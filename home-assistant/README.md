# Điều khiển bằng Google Assistant

Máy demo đã có integration MQTT qua TLS, entity `cover.rem_phong_ngu` và Google Home đã liên kết. Đã nhận lệnh mở/đóng qua Google Cloud và đối chiếu phản hồi ESP32. Tài khoản quản trị cục bộ là `curtain_demo`, thông tin đăng nhập nằm trong `%LOCALAPPDATA%\IoTCurtainDemo\home-assistant-login.json`. Cách dùng Google trên iPhone nằm ở mục **Liên kết Google Home trên điện thoại** bên dưới. Siri sử dụng [cầu nối Apple Home trong Node-RED](../node-red/README.md#apple-home-và-siri-trên-iphone).

Home Assistant làm cầu nối giữa Google Assistant và MQTT. Lệnh giọng nói đi
theo luồng: Google Assistant → Home Assistant → MQTT
`iot-curtain-demo-5a82bdcf/bedroom/voice` → Node-RED → MQTT
`iot-curtain-demo-5a82bdcf/bedroom/command` → ESP32. Node-RED chuẩn hóa lệnh, chuyển hệ thống
sang Manual để lịch tự động không ghi đè thao tác giọng nói.

## Cấu hình MQTT cover

Từ thư mục gốc project, mở Docker Desktop rồi chạy:

```powershell
docker compose -f home-assistant/compose.yaml up -d
```

1. Mở [Home Assistant cục bộ](http://localhost:8123). Nếu đây là lần chạy đầu,
   tạo tài khoản quản trị cho bản cài này qua màn hình thiết lập.
2. Vào **Settings → Devices & services → Add integration → MQTT**. Nhập
   `broker.emqx.io`, cổng `8883`, để trống username và password. Mở **Other
   settings**, chọn **Broker certificate validation → Auto**. [Cấu hình MQTT](https://www.home-assistant.io/integrations/mqtt/).
3. Trong **Settings → Devices & services → MQTT**, mở tùy chọn của broker. Tắt **Enable discovery**, **Enable birth message** và **Enable last will message** của Home Assistant. Rèm được khai báo trong YAML và dùng topic availability riêng của ESP32. Các tùy chọn này giúp bản demo tránh tự thêm thiết bị của người khác trên broker công cộng.
4. Bản Compose đã tự nạp cấu hình `cover.rem_phong_ngu`. Nếu dùng một máy Home
   Assistant có sẵn, gộp mục `- cover:` trong `mqtt-cover.yaml` vào khóa `mqtt:`
   hiện có. Nếu chưa xuất hiện entity sau khi thêm MQTT, khởi động lại Home Assistant.
5. Chạy ESP32 hoặc Wokwi, chờ entity **Rèm phòng ngủ** báo có kết nối. Thử Mở/Đóng
   trên Home Assistant rồi xem vị trí cập nhật trên dashboard Node-RED.

## Liên kết Google Home trên điện thoại

Trên máy demo, Home Assistant Cloud đã kết nối, Google Home đang bật và chỉ nhận thiết bị **Rèm phòng ngủ**. Thiết bị đã được gán vào khu vực **Bedroom**. Trên bản cài mới, đăng nhập Home Assistant Cloud, vào **Settings → Voice assistants**, bật **Google Home**, rồi chọn **Expose** để chia sẻ rèm. [Kiểm tra danh sách chia sẻ trên máy demo](http://localhost:8123/config/voice-assistants/expose?assistants=cloud.google_assistant).

Tài khoản Google Home của bản demo đã liên kết và đồng bộ. Khi cài trên tài khoản khác, mở Google Home trên điện thoại, chọn **Add → Link app or service → Works with Google**. Tìm **Home Assistant Cloud by Nabu Casa**, đăng nhập bằng tài khoản Nabu Casa của bản cài đó và hoàn tất liên kết. [Hướng dẫn liên kết của Nabu Casa](https://support.nabucasa.com/hc/en-us/articles/25619376817053-Google-Assistant).

Khi entity đã đồng bộ, dùng câu lệnh như **“Đóng rèm phòng ngủ”** hoặc
**“Mở rèm phòng ngủ”**. Lệnh giọng nói chuyển chế độ sang Manual; bật lại
**Tự động** bằng V3 trong Blynk khi muốn dùng lịch và ngưỡng sáng trở lại.

Trên iPhone, mở ứng dụng Gemini bằng cùng tài khoản Google cá nhân với Google Home. Chạm micro ở ô nhập trong cuộc trò chuyện thường rồi nói câu lệnh. Nếu thấy lời mời dùng Google Home với Gemini, chọn **Kết nối**. Để thử riêng việc định tuyến, có thể gõ `@Google Home mở rèm phòng ngủ`. Google yêu cầu bật **Lưu giữ hoạt động** cho kết nối giữa Gemini và Google Home. [Điều khiển nhà thông minh bằng Gemini trên iPhone](https://support.google.com/gemini/answer/15335456?co=GENIE.Platform%3DiOS&hl=vi).

Để ghi nhận nguồn lệnh khi demo, mở **Cài đặt → Công cụ → Sự kiện** trước khi nói. Trong **Lắng nghe các sự kiện**, nhập `google_assistant_command` vào ô **Sự kiện để đăng ký**, nhập `cover.rem_phong_ngu` vào **Lọc sự kiện** rồi chọn **Bắt đầu nghe**. Sau mỗi câu lệnh, đối chiếu sự kiện Google với vị trí 100% khi mở hoặc 0% khi đóng trên dashboard Node-RED. [Sự kiện Home Assistant](http://localhost:8123/config/tools/event) · [Dashboard rèm](http://localhost:1880/dashboard/curtain).

## Cấu hình thủ công

Nếu không dùng Home Assistant Cloud, làm theo hướng dẫn Google Assistant của
Home Assistant và Google Home Developer Console. Cần một endpoint HTTPS công
khai, OAuth/account linking và project Google Home. Tệp
`google-assistant.yaml.example` là phần cấu hình entity để merge sau khi tạo
project; điền project ID vào `secrets.yaml` và đặt service account JSON tại
thư mục cấu hình Home Assistant. Không đưa hai tệp bí mật đó vào Git.

Entity ID trong ví dụ là `cover.rem_phong_ngu`; sửa theo entity ID Home
Assistant thực tế nếu hệ thống tạo tên khác.
