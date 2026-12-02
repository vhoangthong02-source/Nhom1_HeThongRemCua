const mqtt = require("mqtt");
const device = require("../blynk-device");

// Blynk addresses MQTT datastreams by template name. V3 uses 1 for manual.
const modeStream = "Auto Mode";
const targetStream = "Open Curtain";

module.exports = function (RED) {
  function BlynkCurtain(config) {
    RED.nodes.createNode(this, config);
    const node = this;
    const token = device.readToken();
    if (!token) {
      node.status({ fill: "grey", shape: "ring", text: "Chưa cấu hình token" });
      return;
    }

    const client = mqtt.connect("mqtts://" + device.host + ":8883", {
      username: "device", password: token, keepalive: 45,
      clean: true, reconnectPeriod: 5000, queueQoSZero: false
    });
    let previous = "";
    let lastUpload = 0;
    let lastReport = 0;
    let manual = false;
    client.on("connect", () => {
      previous = "";
      client.subscribe("downlink/ds/#", (error) => {
        if (error) return node.warn("Blynk từ chối đăng ký datastream.");
        node.status({ fill: "green", shape: "dot", text: "Blynk online" });
      });
    });
    client.on("error", error => node.warn("Blynk MQTT: " + error.message));
    client.on("offline", () => node.status({ fill: "yellow", shape: "ring", text: "Đang kết nối lại" }));
    client.on("message", (topic, bytes) => {
      const value = bytes.toString();
      if (value !== "0" && value !== "1") return;
      if (Date.now() - lastReport > 30000) return;
      if (topic === "downlink/ds/" + modeStream) {
        manual = value === "1";
        node.send({ payload: { mode: manual ? "manual" : "auto" } });
      } else if (topic === "downlink/ds/" + targetStream && manual) {
        node.send({ payload: { mode: "manual", target: value === "1" ? "open" : "close" } });
      }
      // Reconcile switches with the next measured state even if a command was ignored.
      previous = "";
    });
    node.on("input", msg => {
      let data = msg.payload;
      if (Buffer.isBuffer(data)) data = data.toString();
      if (typeof data === "string") {
        try { data = JSON.parse(data); } catch { return; }
      }
      if (!data || !Number.isFinite(data.lux) || !Number.isInteger(data.position_pct) ||
          !["manual", "auto"].includes(data.mode) || !["open", "close"].includes(data.target)) return;
      lastReport = Date.now();
      manual = data.mode === "manual";
      if (!client.connected) return;
      const values = {
        "Ambient Light": Math.round(data.lux * 10) / 10,
        "Curtain Position": data.position_pct,
        [modeStream]: Number(manual),
        [targetStream]: Number(data.target === "open")
      };
      if (Number.isFinite(data.temperature_c)) values.Temperature = data.temperature_c;
      const batch = JSON.stringify(values);
      if (batch === previous && lastReport - lastUpload < 60000) return;
      client.publish("batch_ds", batch);
      previous = batch;
      lastUpload = lastReport;
    });
    node.on("close", done => client.end(true, {}, done));
  }
  RED.nodes.registerType("blynk-curtain", BlynkCurtain);
};
