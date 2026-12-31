# Yuukii E2EE Sync Server

Self-hostable, zero-dependency ciphertext store for Yuukii settings, snippets, profiles, and tunnels.

## Run with Python
```bash
YUUKII_SYNC_TOKEN="your-secret-token" python sync/server.py
```

## Run with Docker
```bash
docker build -t yuukii-sync sync/
docker run -p 8787:8787 -e YUUKII_SYNC_TOKEN="your-secret-token" -v $(pwd)/sync-data:/data yuukii-sync
```

## Client Config (`%APPDATA%\yuukii\sync-config.json`)
```json
{
  "url": "http://localhost:8787/sync/main",
  "token": "your-secret-token",
  "passphrase": "your-encryption-passphrase"
}
```

Files are encrypted locally with AES-256-CBC (PBKDF2, 100k iterations) before upload. The server stores only ciphertext.
