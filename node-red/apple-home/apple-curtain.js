const crypto = require("node:crypto");
const fs = require("node:fs");
const os = require("node:os");
const path = require("node:path");
const { Accessory, AccessoryEventTypes, Categories, Characteristic, HAPStatus, HAPStorage,
  HapStatusError, MDNSAdvertiser, Service, uuid } = require("@homebridge/hap-nodejs");
const QRCode = require("qrcode");

const homeDir = path.join(process.env.LOCALAPPDATA || path.join(os.homedir(), ".config"), "IoTCurtainDemo", "AppleHome");
const name = "Rèm phòng ngủ";
const port = 51826;
const freshForMs = 30000;

function loadIdentity() {
  const identityFile = path.join(homeDir, "identity.json");
  if (fs.existsSync(identityFile)) return JSON.parse(fs.readFileSync(identityFile, "utf8"));
  let digits;
  do {
    digits = crypto.randomInt(100000000).toString().padStart(8, "0");
  } while (/^(\d)\1{7}$|^12345678$|^87654321$/.test(digits));
  const mac = crypto.randomBytes(6);
  mac[0] = (mac[0] | 2) & 254;
  const identity = {
    username: Array.from(mac, byte => byte.toString(16).padStart(2, "0")).join(":").toUpperCase(),
    pincode: digits.slice(0, 3) + "-" + digits.slice(3, 5) + "-" + digits.slice(5)
  };
  fs.writeFileSync(identityFile, JSON.stringify(identity), { flag: "wx", mode: 0o600 });
  return identity;
}

module.exports = function (RED) {
  fs.mkdirSync(homeDir, { recursive: true });
  HAPStorage.setCustomStoragePath(homeDir);
  function AppleCurtain(config) {
    RED.nodes.createNode(this, config);
    const node = this;
    const identity = loadIdentity();
    const accessory = new Accessory(name, uuid.generate("iot-curtain-demo:bedroom:" + identity.username));
    accessory.getService(Service.AccessoryInformation)
      .setCharacteristic(Characteristic.Manufacturer, "IoT Curtain")
      .setCharacteristic(Characteristic.Model, "ESP32")
      .setCharacteristic(Characteristic.SerialNumber, identity.username.replaceAll(":", ""));
    const service = accessory.addService(Service.WindowCovering, name);
    const current = service.getCharacteristic(Characteristic.CurrentPosition);
    const target = service.getCharacteristic(Characteristic.TargetPosition);
    const movement = service.getCharacteristic(Characteristic.PositionState);
    let lastReport = 0;
    let position = 0;
    let targetPosition = 0;
    let direction = Characteristic.PositionState.STOPPED;
    let expired;

    function requireOnline() {
      if (!lastReport || Date.now() - lastReport > freshForMs) {
        throw new HapStatusError(HAPStatus.SERVICE_COMMUNICATION_FAILURE);
      }
    }
    function offline() {
      lastReport = 0;
      clearTimeout(expired);
      node.status({ fill: "yellow", shape: "ring", text: "Chờ dữ liệu ESP32" });
    }
    current.onGet(() => { requireOnline(); return position; });
    target.onGet(() => { requireOnline(); return targetPosition; });
    movement.onGet(() => { requireOnline(); return direction; });
    target.onSet(value => {
      requireOnline();
      if (!Number.isInteger(value) || value < 0 || value > 100) {
        throw new HapStatusError(HAPStatus.INVALID_VALUE_IN_REQUEST);
      }
      const payload = value === 0 ? { target: "close" } : value === 100 ? { target: "open" } : { position_pct: value };
      node.send({ payload });
    });
    node.on("input", msg => {
      let data = msg.payload;
      if (Buffer.isBuffer(data)) data = data.toString();
      if (typeof data === "string") {
        try { data = JSON.parse(data); } catch { return; }
      }
      if (!data || typeof data !== "object") return;
      if (typeof msg.topic !== "string") return;
      if (msg.topic.endsWith("/availability")) {
        if (data.online === false) offline();
        return;
      }
      const validPercent = value => Number.isInteger(value) && value >= 0 && value <= 100;
      if (msg.retain || !validPercent(data.position_pct) || !validPercent(data.target_position_pct) ||
          typeof data.moving !== "boolean" || !Number.isFinite(data.uptime_s)) return;
      position = data.position_pct;
      targetPosition = data.target_position_pct;
      direction = Characteristic.PositionState.STOPPED;
      if (data.moving && targetPosition !== position) {
        direction = targetPosition > position ? Characteristic.PositionState.INCREASING : Characteristic.PositionState.DECREASING;
      }
      lastReport = Date.now();
      clearTimeout(expired);
      expired = setTimeout(offline, freshForMs);
      current.updateValue(position);
      target.updateValue(targetPosition);
      movement.updateValue(direction);
      node.status({ fill: "green", shape: "dot", text: "Apple Home · " + position + "%" });
    });
    offline();
    accessory.once(AccessoryEventTypes.ADVERTISED, () => {
      QRCode.toFile(path.join(homeDir, "ghep-rem.png"), accessory.setupURI(), { width: 420, margin: 4 })
        .catch(error => node.error("Không tạo được mã QR Apple Home: " + error.message));
    });
    const published = accessory.publish({ ...identity, port, category: Categories.WINDOW_COVERING,
      advertiser: MDNSAdvertiser.CIAO, addIdentifyingMaterial: false })
      .catch(error => node.error("Không khởi động được Apple Home: " + error.message));
    node.on("close", async done => {
      clearTimeout(expired);
      try { await published; await accessory.unpublish(); }
      catch (error) { node.warn(error.message); }
      done();
    });
  }
  RED.nodes.registerType("apple-curtain", AppleCurtain);
};
