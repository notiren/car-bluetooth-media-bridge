// Browser-only stand-in for the dashboard's ESP32 endpoints.
const demo = {layout: 1, theme: 2, player: true, raw: false, drive: 0};
const tracks = ["Coastal Road", "Night Drive", "Mountain Pass"];
let track = 0, musicOn = true;

function readings(t) {
    const speed = [65 + 40 * Math.sin(t / 10), 0, 120 + 6 * Math.sin(t / 5)][demo.drive];
    const rpm = speed ? 1200 + speed * 12 + 550 * Math.sin(t / 5) : 800;
    const fuel = 42 - (t % 3600) / 120;
    const hex = n => n.toString(16).toUpperCase().padStart(2, "0");

    // Match the little-endian signals and gauge limits in cars/bmw/kcan.h.
    function field(n, u, d, lo, hi, wl, wh, id, bytes, v) {
        const frame = new Uint8Array(8);
        frame.set(bytes);
        const raw = id + " " + Array.from(frame, hex).join(" ");
        return {k: id, n, u, d, lo, hi, wl, wh, age: 0, raw, v};
    }
    const s = Math.round(speed * 16), r = Math.round(rpm * 4);
    const c = Math.round(138 + 3 * Math.sin(t / 20));
    const a = Math.round(118 + 4 * Math.sin(t / 50));
    const b = Math.round((14.1 + 0.2 * Math.cos(t / 4)) / 0.015);
    const tank = Math.round(fuel * 80), range = Math.round(fuel * 12);
    return [
        field("Speed", "km/h", 0, 0, 260, 0, 260, "1B4", [s, 0xC0 | s >> 8], s / 16),
        field("RPM", "rpm", 0, 0, 7000, -1, 6500, "0AA", [0, 0, 0, 0, r, r >> 8], r / 4),
        field("Coolant", "°C", 0, 40, 130, -99, 110, "1D0", [c], c - 48),
        field("Outside", "°C", 1, -20, 40, 3, 99, "2CA", [a], a / 2 - 40),
        field("Battery", "V", 2, 10, 16, 11.8, 15, "3B4", [b, 0xF0 | b >> 8], b * 0.015),
        field("Fuel", "L", 1, 0, 70, 8, 999, "349", [tank, tank >> 8, tank, tank >> 8], tank / 80),
        field("Range", "km", 0, 0, 800, 50, 9999, "366", [0, range << 4, range >> 4], range)
    ];
}

function demoSettings() {
    function select(label, key, names, order = [...names.keys()]) {
        return `<label>${label}<select name="${key}">${order.map(i =>
            `<option value="${i}" ${demo[key] === i ? "selected" : ""}>${names[i]}</option>`
        ).join("")}</select></label>`;
    }
    function check(label, key) {
        return `<label class="ck"><input type="checkbox" name="${key}" ${demo[key] ? "checked" : ""}>${label}</label>`;
    }
    return `<style>/* SETTINGS_CSS */</style><main><h2>Simulator settings</h2>
        <small>Simulated BMW K-CAN data and player controls. No audio or hardware. Reload to reset.</small>
        <form>${select("Driving scenario", "drive", ["Mixed driving", "Idle", "Highway"])}
        ${select("Dashboard layout", "layout", ["Grid", "Big focus", "Gauges"], [1, 0, 2])}
        ${select("Dashboard theme", "theme", ["Black", "BMW orange", "BMW M", "Night red", "Green LCD", "Light", "Grey"])}
        <div class="cks">${check("Music player", "player")}${check("Raw CAN bytes", "raw")}</div>
        <button>Save</button><a href="/">Back</a></form></main>`;
}

function simulate(url, {body} = {}) {
    if (url.startsWith("/settings")) {
        if (!body) return new Response(demoSettings());
        for (const [key, value] of body) {
            demo[key] = typeof demo[key] === "boolean" ? value === "1" : Number(value);
        }
        return new Response(null, {status: 204});
    }
    if (body) {
        const cmd = body.get("cmd");
        if (cmd === "play" || cmd === "pause") musicOn = cmd === "play";
        else track = (track + (cmd === "next" ? 1 : -1) + tracks.length) % tracks.length;
    }
    const data = {phone: true, player: demo.player && {
        ready: true, playing: musicOn, title: tracks[track], artist: "Demo player · No audio"
    }};
    if (url.startsWith("/api")) Object.assign(data, {
        ver: "BMW K-CAN · Simulator", reset: "Demo", canAge: 0, fps: 140,
        layout: demo.layout, theme: demo.theme, raw: demo.raw,
        m: url.includes("m=1"), f: readings(performance.now() / 1000)
    });
    return new Response(JSON.stringify(data));
}
