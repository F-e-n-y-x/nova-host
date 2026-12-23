"""Nova's web UI with a full set of sample data, for the pictures in the README. Nothing comes from a real PC.
Usage: web-demo.py <built web dir> <artwork dir> [port] [address]"""
import json, pathlib, sys, time
SRC = pathlib.Path(__file__).with_name("web-mock.py").read_text().rsplit("ThreadingHTTPServer((", 1)[0]
ART = pathlib.Path(sys.argv[2]).resolve()
exec(compile(SRC, "web-mock.py", "exec"))
now = int(time.time())
GAMES = [("Grand Theft Auto V", 271590), ("Black Myth: Wukong", 2358720), ("Marvel's Spider-Man 2", 2651280), ("Far Cry 5", 552520),
         ("Immortals Fenyx Rising", 2221920), ("Marvel's Spider-Man Remastered", 1817070)]
if len(sys.argv) > 5:  # a fuller library
    GAMES += [("Cyberpunk 2077", 1091500), ("Elden Ring", 1245620), ("Hades", 1145360), ("Red Dead Redemption 2", 1174180), ("Stardew Valley", 413150), ("Portal 2", 620)]
apps = [{"name": n, "index": i, "id": str(i + 1), "cmd": f"steam steam://rungameid/{a}", "image-path": f"{a}.jpg", "nova-source": "steam", "nova-display-mode": "virtual"} for i, (n, a) in enumerate(GAMES)]
if len(GAMES) == 6:  # the same eight entries as the Nebula screenshots
    apps += [{"name": n, "index": len(apps) + i, "id": str(98 + i), "image-path": ""} for i, n in enumerate(("Desktop (Virtual display)", "Desktop (Mirror)"))]
perms = {k: True for k in ("input_keyboard", "input_mouse", "input_controller", "input_touch_pen", "clipboard", "launch_apps", "app_profiles", "power", "host_commands")}
def dev(u, n, ago, live=False): return {"uuid": u, "name": n, "enabled": True, "connected": live, "permissions": perms, "paired_at": now - 86400 * 40, "last_connected_at": now - ago}
bit = [58, 61, 60, 63, 62, 59, 61, 64, 62, 60, 57, 61, 63, 62, 64, 61, 60, 62, 63, 61, 59, 62, 64, 63, 61, 62, 60, 63, 62, 61]
SESSION = {"id": 1, "client_uuid": "a1", "client_name": "Galaxy S25 Ultra", "app_name": GAMES[0][0], "started_at": now - 4800,
           "resolution": {"w": 2340, "h": 1080}, "fps_actual": 119.8, "fps_requested": 120, "codec": "HEVC", "hdr": False, "bitrate_kbps": 61000, "virtual_display": ":20",
           "latency_ms": {"capture": 1.1, "encode": 2.9, "send": 0.7, "total": 4.7}, "loss_pct": 0.0, "frames": {"total": 304000, "duplicated": 0},
           "samples": [{"t": i, "bitrate_kbps": b * 1000} for i, b in enumerate(bit)]}
def past(i, c, a, ago, dur, codec, lat, fps, br): return {"id": i, "client_name": c, "app_name": a, "started_at": now - ago, "duration_s": dur, "codec": codec, "avg_latency_ms": lat, "avg_fps": fps, "avg_bitrate_kbps": br, "resolution": {"w": 1920, "h": 1080}}
API["/api/config"] |= {"sunshine_name": "atom"}
API["/api/host/info"] |= {"name": "atom", "os_pretty": "Debian GNU/Linux 13 (trixie)", "gpu": [{"name": "NVIDIA GeForce GTX 1080 Ti", "driver": "nvidia", "driver_version": "580.126.09"}],
                          "encoders": {"active": "nvenc", "codecs": ["H.264", "HEVC"]}, "capture": {"method": "nvfbc", "zero_copy": True}}
API["/api/health"] = {"status": True, "checks": [{"id": "encoder", "status": "ok", "title": "Encoder: NVENC", "detail": "", "fix": None, "ignored": False}]}
API["/api/displays"]["displays"] = [
    {"name": ":20", "kind": "virtual", "connected": True, "width": 2340, "height": 1080, "refresh_hz": 120},
    {"name": ":0", "kind": "screen", "connected": True, "primary": True, "width": 2560, "height": 1440, "refresh_hz": 144}]
API["/api/apps"] = {"apps": apps, "running_index": 0}
API["/api/apps/running"] = {"status": True, "running": True, "since": now - 4800, "display": "virtual", "connected_clients": 1, "app": {"name": GAMES[0][0], "index": 0}}
API["/api/clients/list"] = {"status": True, "named_certs": [dev("a1", "Galaxy S25 Ultra", 0, True), dev("a2", "Living room TV", 86400 * 2), dev("a3", "Steam Deck", 86400 * 5), dev("a4", "Galaxy Tab S9", 86400 * 9)]}
API["/api/sessions"] = {"status": True, "sessions": [SESSION]}
API["/api/sessions/history"] = {"status": True, "sessions": [past(9, "Living room TV", "Far Cry 5", 86400 * 2, 6120, "HEVC", 5.2, 59.9, 38000), past(8, "Steam Deck", "Black Myth: Wukong", 86400 * 5, 4320, "HEVC", 5.6, 59.8, 30000), past(7, "Galaxy S25 Ultra", "Far Cry 5", 86400 * 6, 2880, "HEVC", 4.8, 119.6, 60000)]}
API["/api/pin"] = {"status": True, "pairings": []}
API["/api/config"] |= {"username": "ayush"}
API["/api/web-client"] |= {"enabled": True, "state": "running"}
API["/api/auth/session"] = {"status": True, "username": "ayush", "csrf_token": "x"}
API["/api/update/status"] = {"status": True, "enabled": True, "checked_at": now, "available": False}
API["/api/library/metadata/status"] = {"status": True, "providers": {}}


class Demo(Handler):
    def do_GET(self):
        path = self.path.split("?")[0]
        f = None
        if path == "/api/preview":
            f = ART / ("desktop.jpg" if "%3A0" in self.path and "%3A20" not in self.path else "preview.jpg")
        elif path.startswith("/api/covers/") and path.split("/")[3].isdigit() and int(path.split("/")[3]) < len(GAMES):
            f = ART / f"{GAMES[int(path.split('/')[3])][1]}_library_600x900.jpg"
        elif path == "/api/logs":
            return self.send(200, "text/plain", b"")
        if f:
            return self.send(200, "image/jpeg", f.read_bytes())
        super().do_GET()


ThreadingHTTPServer((sys.argv[4] if len(sys.argv) > 4 else "127.0.0.1", int(sys.argv[3]) if len(sys.argv) > 3 else 8791), Demo).serve_forever()
