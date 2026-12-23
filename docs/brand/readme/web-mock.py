"""Serve a built Nova web UI (web-build.sh) with sample data. Usage: web-mock.py <web dir> [port] [address, default 127.0.0.1]"""
import json, mimetypes, pathlib, sys
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

ROOT = pathlib.Path(sys.argv[1]).resolve()
PAIR = [{"id": "a" * 32, "name": "Living room TV", "address": "192.168.1.30", "app": "Moonlight", "form": "tv", "suggested_name": "Moonlight from Living room TV"},
        {"id": "b" * 32, "name": "Pixel 9 Pro", "address": "192.168.1.20", "app": "Nebula", "form": "phone", "suggested_name": "Nebula from Pixel 9 Pro"}]
API = {
    "/api/config": {"status": True, "platform": "linux", "version": "0.3.2", "username": "demo"},
    "/api/configLocale": {"status": True, "locale": "en"},
    "/api/host/info": {"name": "demo-pc", "version": "0.3.2", "platform": "linux", "addresses": [
        {"address": "192.168.1.10", "kind": "lan"}, {"address": "100.101.102.103", "kind": "tailscale"}]},
    "/api/health": {"status": True, "checks": [
        {"id": "clipboard", "status": "warn", "title": "Clipboard sync can't run", "detail": "Install xclip.", "fix": {"kind": "command", "value": "sudo apt install xclip"}, "ignored": False},
        {"id": "encoder", "status": "ok", "title": "Encoder: NVENC", "detail": "", "fix": None, "ignored": False}]},
    "/api/displays": {"status": True, "displays": [
        {"name": "HDMI-0", "kind": "output", "index": 0, "connected": False},
        {"name": ":0", "kind": "screen", "connected": True, "primary": True, "width": 2560, "height": 1080},
        {"name": ":20", "kind": "virtual", "connected": True, "width": 2340, "height": 1080, "refresh_hz": 60},
        {"name": ":1", "kind": "other", "connected": True, "width": 3399, "height": 1224}]},
    "/api/web-client": {"status": True, "installed": True, "enabled": False, "state": "off", "port": 47993, "udp_min": 48100, "udp_max": 48110, "allowed": "lan"},
    "/api/pin": {"status": True, "pairings": PAIR},
    "/api/apps": {"apps": [{"name": "Desktop"}], "running_index": None},
    "/api/clients/list": {"status": True, "named_certs": []},
    "/api/library/sources": {"status": True, "sources": [{"id": "steam", "installed": True, "games": 12},
                                                        {"id": "lutris", "installed": False}, {"id": "heroic", "installed": True}]},
}


class Handler(BaseHTTPRequestHandler):
    def send(self, code, kind, body):
        self.send_response(code)
        self.send_header("Content-Type", kind)
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        path = self.path.split("?")[0]
        if path.startswith("/api/"):
            data = API.get(path)
            return self.send(200 if data else 404, "application/json", json.dumps(data or {"status": False}).encode())
        f = (ROOT / path.lstrip("/")).resolve()
        if not (f.is_relative_to(ROOT) and f.is_file()):
            f = ROOT / "index.html"
        self.send(200, mimetypes.guess_type(f.name)[0] or "application/octet-stream", f.read_bytes())

    def do_POST(self):
        body = json.loads(self.rfile.read(int(self.headers.get("Content-Length") or 0)) or b"{}")
        if self.path.endswith("/config/apply"):
            out = {"status": True, "restart": [k for k in body if k in ("sunshine_name", "port")]}
        elif self.path.endswith("/health/ignore"):
            for check in API["/api/health"]["checks"]:
                if check["id"] == body["id"]:
                    check["ignored"] = body["ignored"]
            out = {"status": True}
        else:
            out = {"status": not self.path.endswith("/pin")}  # every PIN is wrong
        self.send(200, "application/json", json.dumps(out).encode())

    def log_message(self, *args):
        pass


ThreadingHTTPServer((sys.argv[3] if len(sys.argv) > 3 else "127.0.0.1", int(sys.argv[2]) if len(sys.argv) > 2 else 8791), Handler).serve_forever()
