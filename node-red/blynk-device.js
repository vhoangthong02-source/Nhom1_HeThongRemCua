const fs = require("node:fs");
const os = require("node:os");
const path = require("node:path");

const localDir = process.env.LOCALAPPDATA || path.join(os.homedir(), ".config");
const tokenFile = path.join(localDir, "IoTCurtainDemo", "blynk.token");
module.exports.host = "sgp1.blynk.cloud";
module.exports.readToken = () => process.env.CURTAIN_BLYNK_TOKEN ||
  (fs.existsSync(tokenFile) && fs.readFileSync(tokenFile, "utf8").trim());
