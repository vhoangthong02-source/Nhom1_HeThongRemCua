const mqtt = require("mqtt");
const { setTimeout: delay } = require("node:timers/promises");
const device = require("./blynk-device");

async function demo() {
  const token = device.readToken();
  if (!token) throw new Error("Chưa có token thiết bị Blynk trên máy này.");
  async function blynk(action, params) {
    const url = new URL("/external/api/" + action, "https://" + device.host);
    url.search = new URLSearchParams({ token, ...params });
    const response = await fetch(url, { signal: AbortSignal.timeout(8000) });
    if (!response.ok) throw new Error("Blynk trả về HTTP " + response.status);
    return response.text();
  }

  const client = mqtt.connect("mqtts://broker.emqx.io:8883", { reconnectPeriod: 1000 });
  let last;
  let sequence = 0;
  let restoreAuto = false;
  client.on("connect", () => client.subscribe("iot-curtain-demo-5a82bdcf/bedroom/telemetry"));
  client.on("message", (topic, bytes, packet) => {
    if (packet.retain) return;
    let data;
    try { data = JSON.parse(bytes.toString()); } catch { return; }
    if (!Number.isFinite(data.uptime_s) || !Number.isInteger(data.position_pct)) return;
    last = data;
    sequence++;
  });
  async function waitForReport(previous, condition) {
    const deadline = Date.now() + 45000;
    while (Date.now() < deadline) {
      if (sequence > previous && condition(last)) return;
      await delay(250);
    }
    throw new Error("Hết thời gian chờ phản hồi ESP32. Hãy kiểm tra Wokwi và Node-RED.");
  }
  async function move(open) {
    const before = sequence;
    const position = open ? 100 : 0;
    await blynk("update", { v4: open ? "1" : "0" });
    await waitForReport(before, d => d.mode === "manual" && !d.moving && d.position_pct === position);
    for (let i = 0; i < 10; i++) {
      if (Number(await blynk("get", { v2: "" })) === position) {
        console.log("ESP32 và Blynk V2 xác nhận vị trí " + position + "%");
        return;
      }
      await delay(500);
    }
    throw new Error("Vị trí V2 trên Blynk chưa khớp với ESP32.");
  }
  try {
    await waitForReport(0, () => true);
    console.log("ESP32 đang gửi dữ liệu:", last.lux, "lux,", last.temperature_c, "°C");
    if ((await blynk("isHardwareConnected", {})).trim() !== "true") throw new Error("Blynk đang Offline.");
    const before = sequence;
    restoreAuto = true;
    await blynk("update", { v3: "1" });
    await waitForReport(before, d => d.mode === "manual");
    if (last.position_pct === 100) await move(false);
    await move(true);
    await move(false);
  } finally {
    try {
      if (restoreAuto) {
        const before = sequence;
        await blynk("update", { v3: "0" });
        await waitForReport(before, d => d.mode === "auto");
        console.log("ESP32 đã trở về chế độ tự động.");
      }
    } finally {
      await client.endAsync(true);
    }
  }
}

demo().catch(error => { console.error(error.message); process.exitCode = 1; });
