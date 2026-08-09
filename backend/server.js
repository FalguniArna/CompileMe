const express = require("express");
const cors = require("cors");
const http = require("http");
const WebSocket = require("ws");
const { spawn } = require("child_process");
const fs = require("fs");
const path = require("path");
const crypto = require("crypto");
const os = require("os");

const app = express();
app.use(cors());
app.use(express.json());

const server = http.createServer(app);
const wss = new WebSocket.Server({ server });

const COMPILER_PATH = "C:\\Dev\\CompileMe\\compiler.exe";
const MAX_RUNTIME_MS = 60000; // hard safety cap per run

function cleanup(dir) {
  fs.rm(dir, { recursive: true, force: true }, () => {});
}

wss.on("connection", (ws) => {
  let child = null;
  let workDir = null;
  let killTimer = null;

  function endRun() {
    if (killTimer) clearTimeout(killTimer);
    if (workDir) cleanup(workDir);
    child = null;
    workDir = null;
  }

  ws.on("message", (raw) => {
    let msg;
    try { msg = JSON.parse(raw); } catch { return; }

    if (msg.type === "run") {
      if (child) { try { child.kill(); } catch {} endRun(); }

      const { code, language } = msg;
      const langArg = language === "c" ? "c" : "cpp";
      const id = crypto.randomBytes(8).toString("hex");
      workDir = path.join(os.tmpdir(), `compileme-${id}`);
      fs.mkdirSync(workDir);
      const sourcePath = path.join(workDir, "program.mc");
      fs.writeFileSync(sourcePath, code);

      child = spawn(COMPILER_PATH, [sourcePath, langArg]);

      child.stdout.on("data", (chunk) => {
        ws.send(JSON.stringify({ type: "output", data: chunk.toString() }));
      });
      child.stderr.on("data", (chunk) => {
        ws.send(JSON.stringify({ type: "output", data: chunk.toString() }));
      });
      child.on("close", () => {
        ws.send(JSON.stringify({ type: "done" }));
        endRun();
      });

      killTimer = setTimeout(() => {
        if (child) {
          ws.send(JSON.stringify({ type: "output", data: "\n[Terminated: exceeded max runtime]\n" }));
          try { child.kill(); } catch {}
        }
      }, MAX_RUNTIME_MS);

    } else if (msg.type === "input") {
      if (child && child.stdin.writable) {
        child.stdin.write(msg.value + "\n");
      }
    } else if (msg.type === "stop") {
      if (child) { try { child.kill(); } catch {} endRun(); }
    }
  });

  ws.on("close", () => {
    if (child) { try { child.kill(); } catch {} }
    endRun();
  });
});

const PORT = 5000;
server.listen(PORT, () => console.log(`CompileMe backend (WebSocket) running on http://localhost:${PORT}`));