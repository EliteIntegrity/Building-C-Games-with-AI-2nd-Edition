// Chapter 29's look check, not part of the game: serves the web build's
// page on 127.0.0.1, starts Microsoft Edge, headless and muted, with a
// profile of its own, and shows the page as a phone held sideways, 844 by
// 390 at three times the pixels, with touch. Then it follows a plan, a step
// to a line:
//   wait <ms>        let the page run this long
//   tap <x> <y>      a finger down and up, at a point of the page
//   key <name>       a key down and up: F1, ArrowUp, ArrowDown, ArrowLeft,
//                    ArrowRight, Enter, Space
//   shot <file.png>  save what the page shows
//   node web_shot.mjs <msedge.exe> <page folder> <profile folder> <plan>
import { spawn } from "node:child_process";
import { readFileSync, writeFileSync, existsSync, statSync } from "node:fs";
import http from "node:http";
import path from "node:path";

const [, , edgePath, folder, profile, planPath] = process.argv;
const port = Number(process.env.WEB_PORT || 8417);
const cdpPort = Number(process.env.CDP_PORT || 9417);
const width = 844;
const height = 390;
const scale = 3;
const types = { ".html": "text/html; charset=utf-8",
    ".js": "text/javascript; charset=utf-8", ".wasm": "application/wasm" };

const server = http.createServer((req, res) => {
    let name = decodeURIComponent(new URL(req.url, "http://x").pathname);
    if (name.endsWith("/")) name += "index.html";
    const file = path.join(folder, path.normalize(name));
    if (!file.startsWith(path.resolve(folder)) || !existsSync(file) ||
        statSync(file).isDirectory()) {
        res.writeHead(404);
        res.end();
        return;
    }
    res.writeHead(200, { "Content-Type":
        types[path.extname(file)] || "application/octet-stream",
        "Cache-Control": "no-store" });
    res.end(readFileSync(file));
});
await new Promise((done) => server.listen(port, "127.0.0.1", done));
const url = `http://127.0.0.1:${port}/`;

const sleep = (ms) => new Promise((done) => setTimeout(done, ms));
const edge = spawn(edgePath, [
    "--headless=new", `--remote-debugging-port=${cdpPort}`,
    `--user-data-dir=${profile}`, "--mute-audio", "--no-first-run",
    "--no-default-browser-check", "--disable-extensions",
    `--window-size=${width},${height}`, "about:blank"], { stdio: "ignore" });

async function devtools(where) {
    for (let tries = 0; tries < 150; ++tries) {
        try {
            const answer = await fetch(`http://127.0.0.1:${cdpPort}${where}`);
            return await answer.json();
        } catch {
            await sleep(200);
        }
    }
    throw new Error("Edge's DevTools never answered");
}

const page = (await devtools("/json/list")).find((t) => t.type === "page");
const socket = new WebSocket(page.webSocketDebuggerUrl);
await new Promise((done) => { socket.onopen = done; });
let lastId = 0;
const waiting = new Map();
socket.onmessage = (message) => {
    const said = JSON.parse(message.data);
    if (said.id && waiting.has(said.id)) {
        waiting.get(said.id)(said);
        waiting.delete(said.id);
    }
};
function send(method, params = {}) {
    return new Promise((done) => {
        const id = ++lastId;
        waiting.set(id, done);
        socket.send(JSON.stringify({ id, method, params }));
    });
}

const keys = {
    F1: { code: "F1", vk: 112 }, Enter: { code: "Enter", vk: 13 },
    ArrowUp: { code: "ArrowUp", vk: 38 },
    ArrowDown: { code: "ArrowDown", vk: 40 },
    ArrowLeft: { code: "ArrowLeft", vk: 37 },
    ArrowRight: { code: "ArrowRight", vk: 39 },
    Space: { code: "Space", vk: 32, key: " " },
};

await send("Page.enable");
await send("Emulation.setDeviceMetricsOverride", {
    width, height, deviceScaleFactor: scale, mobile: true,
    screenOrientation: { type: "landscapePrimary", angle: 90 } });
await send("Emulation.setTouchEmulationEnabled",
    { enabled: true, maxTouchPoints: 5 });
await send("Page.navigate", { url });
console.log(`web: opened ${url}`);

for (const line of readFileSync(planPath, "utf8").split(/\r?\n/)) {
    const words = line.trim().split(/\s+/);
    if (words[0] === "" || words[0].startsWith("#")) {
        continue;
    }
    console.log(`web: ${line.trim()}`);
    if (words[0] === "wait") {
        await sleep(Number(words[1]));
    } else if (words[0] === "tap") {
        const x = Number(words[1]);
        const y = Number(words[2]);
        await send("Input.dispatchTouchEvent",
            { type: "touchStart", touchPoints: [{ x, y }] });
        await sleep(90);
        await send("Input.dispatchTouchEvent",
            { type: "touchEnd", touchPoints: [] });
    } else if (words[0] === "key") {
        const k = keys[words[1]];
        const key = k.key || words[1];
        await send("Input.dispatchKeyEvent", { type: "rawKeyDown", key,
            code: k.code, windowsVirtualKeyCode: k.vk });
        await sleep(60);
        await send("Input.dispatchKeyEvent", { type: "keyUp", key,
            code: k.code, windowsVirtualKeyCode: k.vk });
        await sleep(60);
    } else if (words[0] === "shot") {
        const shot = await send("Page.captureScreenshot", { format: "png" });
        writeFileSync(words[1], Buffer.from(shot.result.data, "base64"));
        console.log(`web: saved ${words[1]}`);
    } else {
        throw new Error(`no such step: ${words[0]}`);
    }
}
const said = await send("Runtime.evaluate", { expression:
    "document.querySelector('canvas') ? " +
    "document.querySelector('canvas').width + 'x' + " +
    "document.querySelector('canvas').height : 'no canvas'" });
console.log(`web: the canvas is ${said.result.result.value}`);
socket.close();
const version = await devtools("/json/version");
const browser = new WebSocket(version.webSocketDebuggerUrl);
await new Promise((done) => { browser.onopen = done; });
browser.send(JSON.stringify({ id: 1, method: "Browser.close" }));
await sleep(1500);
browser.close();
edge.kill();
server.close();
console.log("web: done");
