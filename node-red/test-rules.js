const assert = require("node:assert/strict");
const vm = require("node:vm");
const { test } = require("node:test");
const flows = require("./flows.json");
const automation = flows.find(node => node.name === "Quy tắc nắng và lịch sáng");
const telemetryTopic = "iot-curtain-demo-5a82bdcf/bedroom/telemetry";

function controller() {
  const context = new Map();
  let clock = "2026-12-02T06:59:00+07:00";
  class DemoDate extends Date {
    constructor(...args) { super(...(args.length ? args : [clock])); }
  }
  const sandbox = vm.createContext({
    Date: DemoDate, Intl, Buffer,
    flow: { get: key => context.get(key), set: (key, value) => context.set(key, value) },
    node: { warn: () => {} }
  });
  const script = new vm.Script("(function(msg) {\n" + automation.func + "\n})(msg)");
  return {
    context,
    time: value => { clock = value; },
    run: (topic, payload) => {
      sandbox.msg = { topic, payload };
      return script.runInContext(sandbox);
    },
    report: (overrides = {}) => {
      sandbox.msg = { topic: telemetryTopic, payload: {
        lux: 500, temperature_c: 27, position_pct: 0, target: "close",
        target_position_pct: 0, moving: false, mode: "auto", ...overrides
      } };
      return script.runInContext(sandbox);
    }
  };
}

test("T1/T13: opens at the saved time, runs once, reset permits another run", () => {
  const c = controller();
  c.report();
  assert.equal(c.run("curtain.tick")[0], null);
  c.time("2026-12-02T07:00:00+07:00");
  assert.equal(JSON.parse(c.run("curtain.tick")[0].payload).source, "schedule");
  c.report();
  assert.equal(c.run("curtain.tick")[0], null);
  c.run("demoReset");
  assert.equal(JSON.parse(c.run("curtain.tick")[0].payload).target, "open");
});

test("T2/T3: closes at the threshold and stays closed after light drops", () => {
  const c = controller();
  c.run("luxThreshold", 10000);
  const command = c.report({ lux: 10000, position_pct: 100, target: "open" })[0];
  assert.equal(JSON.parse(command.payload).source, "sunlight");
  c.report();
  assert.equal(c.report({ lux: 500 })[0], null);
});

test("T4: the next calendar day is eligible for a fresh scheduled opening", () => {
  const c = controller();
  c.report();
  c.time("2026-12-02T07:00:00+07:00");
  assert.equal(JSON.parse(c.run("curtain.tick")[0].payload).target, "open");
  c.report();
  assert.equal(c.run("curtain.tick")[0], null);
  c.time("2026-12-03T06:59:00+07:00");
  assert.equal(c.run("curtain.tick")[0], null);
  c.time("2026-12-03T07:00:00+07:00");
  assert.equal(JSON.parse(c.run("curtain.tick")[0].payload).target, "open");
  assert.equal(c.context.get("lastMorningDate"), "2026-12-03");
});

test("T5: temperature updates the display without moving the curtain", () => {
  const c = controller();
  const outputs = c.report({ temperature_c: 35 });
  assert.equal(outputs[0], null);
  assert.equal(outputs[2].payload, "35.0");
});

test("T7: Manual suppresses both sunlight and the morning schedule", () => {
  const c = controller();
  assert.equal(c.report({ mode: "manual", lux: 100000, target: "open", position_pct: 100 })[0], null);
  c.time("2026-12-02T07:00:00+07:00");
  assert.equal(c.run("curtain.tick")[0], null);
});

test("T9: an already closed target does not issue another close command", () => {
  const c = controller();
  assert.equal(c.report({ lux: 100000 })[0], null);
});

test("T10: invalid hours retain the last valid schedule", () => {
  const c = controller();
  c.run("wakeTime", "07:30");
  for (const invalid of ["25:61", "7:30", "07:60", "abc", ""]) {
    assert.match(c.run("wakeTime", invalid)[5].payload, /Giờ không hợp lệ/);
    assert.equal(c.context.get("wakeTime"), "07:30");
  }
});

test("sunlight still prevents opening at the scheduled time", () => {
  const c = controller();
  c.report({ lux: 100000 });
  c.time("2026-12-02T07:00:00+07:00");
  assert.equal(c.run("curtain.tick")[0], null);
  assert.equal(c.context.get("curtainTarget"), "close");
});
