// Offline research decoder. No serial/CAN I/O.
// Profiles: old = FD standard; mixed = FC variable / FD fixed six bytes.
export function encodeFrame(header, id, payload) {
  if (![0xFD, 0xFC].includes(header) || !Number.isInteger(id) || id < 0 || id > 255 ||
      !Array.isArray(payload) || payload.length < 1 || payload.length > 251 ||
      !payload.every(v => Number.isInteger(v) && v >= 0 && v <= 255)) {
    throw new Error("Invalid frame arguments");
  }
  const body = [payload.length + 3, id, ...payload];
  return [header, ...body, body.reduce((sum, v) => sum + v, 0) & 255];
}

export function parseFrame(bytes, profile = "old") {
  if (!["old", "mixed"].includes(profile)) throw new Error("Unknown profile");
  if (!Array.isArray(bytes) || bytes.length < 5 ||
      !bytes.every(v => Number.isInteger(v) && v >= 0 && v <= 255)) throw new Error("Invalid bytes");
  const header = bytes[0];
  if (header !== 0xFD && !(profile === "mixed" && header === 0xFC)) throw new Error("Invalid header");
  const fixed = profile === "mixed" && header === 0xFD;
  if (fixed ? bytes.length !== 6 : bytes[1] < 4 || bytes[1] > 254 || bytes.length !== bytes[1] + 1) throw new Error("Invalid length");
  if ((bytes.slice(1, -1).reduce((sum, v) => sum + v, 0) & 255) !== bytes.at(-1)) throw new Error("Invalid checksum");
  return {header, id: fixed ? null : bytes[2], payload: bytes.slice(fixed ? 1 : 3, -1), profile};
}

export function decodeFrame(frame) {
  const {profile, id, payload: p} = frame;
  const need = n => { if (p.length < n) throw new Error("Short payload"); };
  const bit = (v, n) => Boolean(v & (1 << n));
  const doors = () => {
    need(1);
    const result = {frontLeft: bit(p[0], 7), frontRight: bit(p[0], 6), rearLeft: bit(p[0], 5), rearRight: bit(p[0], 4)};
    if (profile === "old") Object.assign(result, {trunk: bit(p[0], 3), hood: bit(p[0], 2)});
    return result;
  };
  const u16 = i => p[i] * 256 + p[i+1];
  if (id === 0x40) {
    const result = {doors: doors()};
    if (profile === "mixed") {
      need(8);
      Object.assign(result, {averageSpeed: p[1], speedUnit: bit(p[0], 0) ? "mph" : "km/h", currentConsumption: u16(2)/10, averageConsumption: u16(4)/10, rangeKm: u16(6)});
    }
    return result;
  }
  if (id === 0x12) { need(1); return {keyCode: p[0], released: p[0] === 0, mode: p[0] === 0x11}; }
  if (profile === "old" && id === 0x27) { need(1); return {outdoorC: p[0]/2 - 40}; }
  if (profile === "old" && id === 0x21) {
    need(9);
    const fahrenheit = bit(p[6], 7);
    const setpoint = v => v === 255 ? null : fahrenheit ? v + 60 : v/2 + 15;
    return {power: bit(p[0], 7), ac: bit(p[0], 6), recirculation: bit(p[0], 5), acMax: bit(p[0], 4), auto: bit(p[0], 3), dual: bit(p[0], 2), rearDefog: bit(p[0], 1), frontDefog: bit(p[0], 0), airflow: p[1], fan: p[2], temperatureUnit: fahrenheit ? "F" : "C", leftSetpoint: setpoint(p[3]), rightSetpoint: setpoint(p[4]), rearSetpoint: setpoint(p[8]), rearPower: bit(p[6], 6), rearFan: p[7] & 15, rearAirflow: p[7] >> 4, seatRaw: p[5]};
  }
  return {raw: p};
}
