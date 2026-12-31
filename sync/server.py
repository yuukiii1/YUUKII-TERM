#!/usr/bin/env python3
"""Minimal zero-dependency self-hosted E2EE sync server for Yuukii.

Stores ONLY opaque AES-256-CBC ciphertext blobs uploaded by clients.
Run:
    YUUKII_SYNC_TOKEN=change-me python sync/server.py
"""
import os
import re
from http.server import BaseHTTPRequestHandler, HTTPServer

TOKEN = os.environ.get("YUUKII_SYNC_TOKEN", "").strip()
DATA_DIR = os.environ.get("YUUKII_SYNC_DIR", os.path.join(os.path.dirname(__file__), "data"))
PORT = int(os.environ.get("YUUKII_SYNC_PORT", "8787"))
MAX_BYTES = 8 * 1024 * 1024
SAFE_ID = re.compile(r"^[a-zA-Z0-9_-]{1,64}$")


class SyncHandler(BaseHTTPRequestHandler):
    def _auth_ok(self) -> bool:
        if not TOKEN:
            return True
        return self.headers.get("Authorization", "") == f"Bearer {TOKEN}"

    def _blob_path(self):
        parts = self.path.strip("/").split("/")
        if len(parts) != 2 or parts[0] != "sync" or not SAFE_ID.match(parts[1]):
            return None
        os.makedirs(DATA_DIR, exist_ok=True)
        return os.path.join(DATA_DIR, f"{parts[1]}.bin")

    def do_GET(self):
        if not self._auth_ok():
            self.send_error(401, "Unauthorized")
            return
        path = self._blob_path()
        if not path:
            self.send_error(404, "Not found")
            return
        if not os.path.exists(path):
            self.send_error(404, "No ciphertext stored")
            return
        with open(path, "rb") as fh:
            data = fh.read()
        self.send_response(200)
        self.send_header("Content-Type", "application/octet-stream")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def do_PUT(self):
        if not self._auth_ok():
            self.send_error(401, "Unauthorized")
            return
        path = self._blob_path()
        if not path:
            self.send_error(404, "Not found")
            return
        length = int(self.headers.get("Content-Length", "0"))
        if length <= 0 or length > MAX_BYTES:
            self.send_error(400, "Invalid payload size")
            return
        body = self.rfile.read(length)
        with open(path, "wb") as fh:
            fh.write(body)
        self.send_response(200)
        self.send_header("Content-Type", "text/plain")
        self.end_headers()
        self.wfile.write(b"ok")


if __name__ == "__main__":
    print(f"Yuukii E2EE sync server listening on 0.0.0.0:{PORT} (dir={DATA_DIR})")
    HTTPServer(("0.0.0.0", PORT), SyncHandler).serve_forever()
