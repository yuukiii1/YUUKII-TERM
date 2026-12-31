#!/usr/bin/env python3
"""Lightweight mobile & Linux web companion for Yuukii (zero external dependencies).

Gives iOS, Android, and Linux browsers a touch-friendly remote command console
over your LAN or Cloudflare/SSH tunnel.

Run:
    YUUKII_REMOTE_TOKEN=change-me python sync/mobile-remote.py
"""
import html
import json
import os
import subprocess
from http.server import BaseHTTPRequestHandler, HTTPServer

TOKEN = os.environ.get("YUUKII_REMOTE_TOKEN", "").strip()
PORT = int(os.environ.get("YUUKII_REMOTE_PORT", "8788"))

PAGE = """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1">
<title>yuukii remote</title>
<style>
  :root { --bg:#0d0f12; --surf:#161a20; --ink:#e6edf3; --muted:#7d8590; --acc:#7aa2f7; --err:#f7768e; }
  * { box-sizing:border-box; margin:0; padding:0; font-family:ui-monospace,Consolas,monospace; }
  body { background:var(--bg); color:var(--ink); display:flex; flex-direction:column; height:100dvh; }
  header { background:var(--surf); padding:10px 14px; border-bottom:1px solid #262c36; display:flex; justify-content:space-between; align-items:center; }
  header b { color:var(--acc); letter-spacing:.08em; }
  #out { flex:1; overflow:auto; padding:12px 14px; white-space:pre-wrap; font-size:13px; line-height:1.45; }
  form { display:flex; gap:8px; padding:10px; background:var(--surf); border-top:1px solid #262c36; }
  input { flex:1; background:var(--bg); color:var(--ink); border:1px solid #2f3744; padding:10px; font-size:14px; }
  input:focus { outline:none; border-color:var(--acc); }
  button { background:var(--acc); color:var(--bg); border:0; padding:0 16px; font-weight:700; cursor:pointer; }
  .err { color:var(--err); }
</style>
</head>
<body>
<header><b>YUUKII REMOTE</b><span style="color:var(--muted);font-size:12px">mobile / linux web</span></header>
<pre id="out">ready. enter a command below.\n</pre>
<form id="f">
  <input id="t" type="password" placeholder="token" style="max-width:110px">
  <input id="c" type="text" placeholder="command (e.g. git status)" autocomplete="off">
  <button type="submit">run</button>
</form>
<script>
const out = document.getElementById('out'), f = document.getElementById('f'), c = document.getElementById('c'), t = document.getElementById('t');
t.value = localStorage.getItem('yk_tok') || '';
f.onsubmit = async (e) => {
  e.preventDefault();
  const cmd = c.value.trim(); if (!cmd) return;
  localStorage.setItem('yk_tok', t.value);
  out.textContent += '\\n$ ' + cmd + '\\n';
  c.value = '';
  const r = await fetch('/run', { method:'POST', headers:{ 'Content-Type':'application/json', 'Authorization':'Bearer ' + t.value }, body:JSON.stringify({ cmd }) });
  const j = await r.json();
  out.textContent += (j.output || j.error || '(no output)') + '\\n';
  out.scrollTop = out.scrollHeight;
};
</script>
</body>
</html>
"""


class RemoteHandler(BaseHTTPRequestHandler):
    def _auth_ok(self) -> bool:
        if not TOKEN:
            return False
        return self.headers.get("Authorization", "") == f"Bearer {TOKEN}"

    def do_GET(self):
        self.send_response(200)
        self.send_header("Content-Type", "text/html; charset=utf-8")
        self.end_headers()
        self.wfile.write(PAGE.encode("utf-8"))

    def do_POST(self):
        if self.path != "/run":
            self.send_error(404)
            return
        if not self._auth_ok():
            self.send_response(401)
            self.send_header("Content-Type", "application/json")
            self.end_headers()
            self.wfile.write(json.dumps({"error": "unauthorized (set YUUKII_REMOTE_TOKEN)"}).encode())
            return
        n = int(self.headers.get("Content-Length", "0"))
        body = json.loads(self.rfile.read(n).decode("utf-8") or "{}")
        cmd = str(body.get("cmd", "")).strip()
        if not cmd:
            self.send_error(400)
            return
        try:
            proc = subprocess.run(cmd, shell=True, capture_output=True, text=True, timeout=30)
            out = (proc.stdout or "") + (proc.stderr or "")
            res = {"code": proc.returncode, "output": html.unescape(out[:16000])}
        except Exception as exc:
            res = {"error": str(exc)}
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.end_headers()
        self.wfile.write(json.dumps(res).encode("utf-8"))


if __name__ == "__main__":
    if not TOKEN:
        print("WARNING: YUUKII_REMOTE_TOKEN is not set; /run will reject all requests.")
    print(f"Yuukii mobile/Linux remote listening on 0.0.0.0:{PORT}")
    HTTPServer(("0.0.0.0", PORT), RemoteHandler).serve_forever()
