# Kiến trúc hệ thống

```mermaid
flowchart LR
    W[Wokwi hoặc ESP32 thật<br/>LDR + DHT22 + A4988/Stepper]
    B[EMQX public MQTT over TLS]
    N[Node-RED<br/>lịch + ngưỡng + dashboard]
    C[Blynk Cloud / Web trên máy tính]
    H[Home Assistant<br/>MQTT Cover]
    G[Gemini / Google Home trên iPhone]
    S[Siri / Apple Home trên iPhone]

    W -->|telemetry + availability| B
    B -->|telemetry| N
    N -->|lệnh tự động| B
    B -->|command| W
    N <-->|Blynk MQTT / V0–V4| C
    N <-->|cấu hình + trạng thái| D[Node-RED Dashboard]
    G <-->|Home Assistant Cloud| H
    S <-->|HomeKit cùng Wi-Fi| N
    H -->|iot-curtain-demo-5a82bdcf/bedroom/voice| B
    B -->|voice command| N
```

## Điều khiển

- Ở Auto, Node-RED gửi lệnh close khi lux ≥ ngưỡng.
- Lệnh đóng do nắng được giữ đến lịch mở kế tiếp. Đến giờ mở, rèm mở nếu lux dưới ngưỡng; nếu còn nắng mạnh thì giữ đóng.
- Blynk V3 bật Manual, V4 điều khiển rèm. Node-RED không phát lệnh tự động trong Manual.
- Home Assistant nhận lệnh giọng nói qua Google Assistant và publish vào topic voice. Node-RED kiểm tra lệnh, thêm `mode: manual`, rồi chuyển tiếp đến ESP32. Người dùng bật lại Auto bằng Blynk V3.
- Dashboard Node-RED có nút giả lập lệnh voice và nút Auto/Manual để demo khi chưa liên kết Blynk hoặc Google Home.
- ESP32 nhận target tuyệt đối trong hành trình 0–800 bước. Lệnh vị trí phần trăm được giới hạn trong 0–100.

## MQTT và giao diện

- Telemetry: `iot-curtain-demo-5a82bdcf/bedroom/telemetry`
- Command đến ESP32: `iot-curtain-demo-5a82bdcf/bedroom/command`
- Voice command đến Node-RED: `iot-curtain-demo-5a82bdcf/bedroom/voice`
- Availability/Last Will ESP32: `iot-curtain-demo-5a82bdcf/bedroom/availability`
- Blynk V0: lux; V1: nhiệt độ; V2: vị trí; V3: chế độ; V4: mở/đóng.

Google Home đã liên kết qua Home Assistant Cloud trên máy demo. Cấu hình nằm trong `home-assistant/README.md`. Siri sử dụng node Apple Home trong Node-RED, không phụ thuộc nhánh Google. iPhone chỉ đảm nhiệm giọng nói; Blynk dùng giao diện web trên máy tính.
