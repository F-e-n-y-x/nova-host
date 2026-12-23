"""Tests for the Nova browser client gateway. Run: python3 -m unittest -v test_nova_web_gateway"""

import asyncio
import os
import subprocess
import sys
import tempfile
import unittest

import nova_web_gateway as g

TOKEN = "a" * 64
OTHER = "b" * 64


class PolicyTests(unittest.TestCase):
    def test_lan_and_tailscale_allowed(self):
        nets = g.networks_for("lan")
        for ip in ("127.0.0.1", "192.168.10.10", "10.1.2.3", "172.20.0.5", "100.100.10.1", "169.254.3.4",
                   "::1", "fe80::1%eth0", "fd7a:115c:a1e0::1", "::ffff:192.168.1.4"):
            self.assertTrue(g.address_allowed(ip, nets), ip)

    def test_public_refused(self):
        nets = g.networks_for("lan")
        for ip in ("8.8.8.8", "100.128.0.1", "172.32.0.1", "2001:4860::8888", "::ffff:1.1.1.1", "fe80:0:0:1::1", "garbage", ""):
            self.assertFalse(g.address_allowed(ip, nets), ip)

    def test_wan_is_capped_at_lan_and_pc_is_loopback_only(self):
        self.assertFalse(g.address_allowed("8.8.8.8", g.networks_for("wan")))
        self.assertTrue(g.address_allowed("192.168.1.2", g.networks_for("wan")))
        pc = g.networks_for("pc")
        self.assertTrue(g.address_allowed("127.0.0.1", pc))
        self.assertTrue(g.address_allowed("::1", pc))
        self.assertFalse(g.address_allowed("192.168.1.2", pc))

    def test_api_allowlist(self):
        self.assertTrue(g.api_allowed("GET", "/api/hosts"))
        self.assertTrue(g.api_allowed("HEAD", "/api/apps"))
        self.assertTrue(g.api_allowed("GET", "/api/host/stream"))
        self.assertTrue(g.api_allowed("POST", "/api/host/cancel"))
        for method, path in (("POST", "/api/host"), ("DELETE", "/api/host"), ("PATCH", "/api/host"), ("POST", "/api/pair"),
                             ("POST", "/api/login"), ("POST", "/api/user"), ("GET", "/api/users"), ("POST", "/api/role"),
                             ("GET", "/api/hosts/../users")):
            self.assertFalse(g.api_allowed(method, path), (method, path))

    def test_host_of(self):
        self.assertEqual(g.host_of("192.168.10.10:47995"), "192.168.10.10")
        self.assertEqual(g.host_of("atom.tail1234.ts.net:47995"), "atom.tail1234.ts.net")
        self.assertEqual(g.host_of("[fd7a::1]:47995"), "[fd7a::1]")
        self.assertEqual(g.host_of("localhost"), "localhost")
        for bad in (None, "", "evil.com/x", "a b", "[fe80::1%eth0]:1", "[zz]:1", "x:y", "user@host", "[::1]x"):
            self.assertIsNone(g.host_of(bad), bad)

    def test_nova_login_url(self):
        self.assertEqual(g.nova_login_url("192.168.10.10:47995", 47990, "/"),
                         "https://192.168.10.10:47990/login?next=%2Fbrowser")
        url = g.nova_login_url("192.168.10.10:47995", 47990, "/nova/play?app=Desktop&display=mirror")
        self.assertTrue(url.startswith("https://192.168.10.10:47990/login?next=%2Fbrowser%3Fcontinue%3D%252Fnova%252Fplay"))
        self.assertEqual(g.nova_login_url("h:1", 47990, "//evil.com"), "https://h:47990/login?next=%2Fbrowser")
        self.assertIsNone(g.nova_login_url("evil.com/", 47990, "/"))

    def test_safe_path(self):
        self.assertEqual(g.safe_path("/nova/play?app=x"), "/nova/play?app=x")
        for bad in (None, "", "//evil.com/x", "https://evil.com", "/\\evil.com", "evil", "/a b", "/x\r\n"):
            self.assertIsNone(g.safe_path(bad), bad)

    def test_play_target(self):
        self.assertEqual(g.play_target(3, 1234, "virtual"), "/stream.html?hostId=3&appId=1234&novaDisplay=virtual")
        self.assertEqual(g.play_target(3, 1234, None), "/stream.html?hostId=3&appId=1234")
        self.assertEqual(g.play_target(3, 1234, "x&corever=0"), "/stream.html?hostId=3&appId=1234")

    def test_pick_app(self):
        apps = [{"app_id": 1, "title": "Desktop"}, {"app_id": 77, "title": "Hades II"}]
        self.assertEqual(g.pick_app(apps, "Hades II", None)["app_id"], 77)
        self.assertEqual(g.pick_app(apps, "hades ii", None)["app_id"], 77)
        self.assertEqual(g.pick_app(apps, None, "1")["title"], "Desktop")
        self.assertIsNone(g.pick_app(apps, "Nope", None))

    def test_pick_pairing(self):
        pending = [{"id": "lan", "address": "192.168.1.5", "name": "nova-web-client"},
                   {"id": "other", "address": "127.0.0.1", "name": "Moonlight"},
                   {"id": "ours", "address": "::ffff:127.0.0.1", "name": "nova-web-client"}]
        self.assertEqual(g.pick_pairing(pending, "nova-web-client")["id"], "ours")
        self.assertIsNone(g.pick_pairing(pending[:2], "nova-web-client"))

    def test_strip_cookie(self):
        self.assertEqual(g.strip_cookie(f"a=1; nova_session={TOKEN}; b=2", "nova_session"), "a=1; b=2")
        self.assertEqual(g.strip_cookie(f"nova_session={TOKEN}", "nova_session"), "")

    def test_session_cache(self):
        now = [0.0]
        cache = g.SessionCache(10, clock=lambda: now[0], limit=2)
        who = g.Identity("admin", "c", TOKEN)
        cache.put(TOKEN, who)
        self.assertEqual(cache.get(TOKEN), (True, who))
        now[0] = 11
        self.assertEqual(cache.get(TOKEN), (False, None))
        cache.put("x", None)
        cache.put("y", None)
        cache.put("z", None)
        self.assertLessEqual(len(cache.items), 2)

    def test_request_parsing(self):
        req = g.parse_request_head(f"GET /x?a=1 HTTP/1.1\r\nHost: h\r\nCookie: a=1; nova_session={TOKEN}\r\n\r\n".encode(), "1.2.3.4")
        self.assertEqual(req.path, "/x")
        self.assertEqual(req.query, {"a": "1"})
        self.assertEqual(req.cookie(g.NOVA_COOKIE), TOKEN)
        with self.assertRaises(g.HttpError):
            g.parse_request_head(b"GET /\r\n\r\n", "x")
        with self.assertRaises(g.HttpError):
            g.parse_request_head(b"GET / HTTP/1.1\r\nBad Header : x\r\n\r\n", "x")

    def test_library_view_keeps_only_names_art_and_display(self):
        tree = {"running_index": 1, "apps": [
            {"name": "Desktop", "image-path": "desktop.png", "nova-display-mode": "mirror", "cmd": "secret-cmd",
             "env": {"TOKEN": "x"}, "prep-cmd": [{"do": "rm -rf"}]},
            {"name": "Clock", "nova-hero": "h.png", "nova-logo": "l.png", "nova-display-mode": "evil"},
            {"cmd": "nameless"}, "garbage"]}
        view = g.library_view(tree)
        self.assertEqual(view, [
            {"index": 0, "name": "Desktop", "poster": True, "hero": False, "logo": False, "display": "mirror", "running": False},
            {"index": 1, "name": "Clock", "poster": False, "hero": True, "logo": True, "display": None, "running": True}])
        self.assertNotIn("secret-cmd", repr(view))
        self.assertEqual(g.library_view(None), [])
        self.assertEqual(g.library_view({"apps": "x"}), [])

    def test_describe_target(self):
        self.assertEqual(g.describe_target("/nova/play?app=Clock&display=mirror"), ("Clock", "Mirror desktop"))
        self.assertEqual(g.describe_target("/nova/play?app=Clock"), ("Clock", None))
        self.assertEqual(g.describe_target("/"), (None, None))
        self.assertEqual(g.describe_target("//evil/nova/play?app=x"), (None, None))

    def test_signin_page_escapes_the_game_name(self):
        page = g.signin_page("https://h:47990/login?next=%2Fbrowser", "h", "/nova/play?app=%3Cscript%3Ealert(1)%3C/script%3E")
        self.assertNotIn(b"<script>", page)
        self.assertIn(b"&lt;script&gt;", page)
        self.assertIn(b'class="btn" href="https://h:47990/login?next=%2Fbrowser"', page)
        self.assertIn(b"moonlight-web-stream", page)  # the credit stays visible

    def test_mw_config(self):
        defaults = {"data_storage": {"path": "x"}, "web_server": {"bind_address": "0.0.0.0:8080", "certificate": None,
                    "first_login_create_admin": True}, "webrtc": {"ice_servers": [{"urls": ["stun:x"]}]},
                    "moonlight": {}, "log": {}, "streamer_path": "./streamer"}
        mw = g.mw_config(defaults, state_dir="/s", lib_dir="/l", upstream_port=5, udp_min=10, udp_max=20,
                         nova_http_port=47989, forwarded_header="X-H", pair_device_name="nova-web-client")
        self.assertEqual(mw["web_server"]["bind_address"], "127.0.0.1:5")
        self.assertFalse(mw["web_server"]["first_login_create_admin"])
        self.assertEqual(mw["web_server"]["forwarded_header"]["username_header"], "X-H")
        self.assertEqual(mw["webrtc"]["ice_servers"], [])
        self.assertEqual(mw["webrtc"]["port_range"], {"min": 10, "max": 20})
        self.assertEqual(mw["data_storage"]["path"], "/s/data.json")
        self.assertEqual(defaults["web_server"]["bind_address"], "0.0.0.0:8080")  # not modified


class FakeBackends:
    def __init__(self):
        self.paired = False
        self.pair_calls = 0
        self.session_checks = 0
        self.valid = {TOKEN: "admin"}

    def nova_session(self, token):
        self.session_checks += 1
        user = self.valid.get(token)
        return g.Identity(user, "csrf-" + user, token) if user else None

    def paired_host(self, user):
        return {"host_id": 5, "paired": "Paired"} if self.paired else None

    def pair(self, who):
        assert who.csrf == "csrf-admin"
        self.pair_calls += 1
        self.paired = True
        return "paired"

    def mw_json(self, method, path, user, body=None):
        return {"apps": [{"app_id": 42, "title": "Desktop"}]}

    def nova_library(self, token):
        assert token == TOKEN
        return [{"index": 0, "name": "Desktop", "poster": True, "hero": False, "logo": False, "display": None, "running": False}]

    def nova_art(self, token, index, kind):
        assert token == TOKEN
        return ("image/png", b"\x89PNG-art") if (index, kind) == (0, "poster") else None


class ParentPidTests(unittest.TestCase):
    """An orphaned gateway (Nova gone before it started) exits instead of holding the port."""

    def run_gateway(self, parent_pid):
        with tempfile.TemporaryDirectory() as d:
            args = [sys.executable, os.path.join(os.path.dirname(os.path.abspath(__file__)), "nova_web_gateway.py"), "run",
                    "--lib-dir", d, "--state-dir", os.path.join(d, "state"), "--listen-port", "1", "--upstream-port", "2",
                    "--udp-min", "3", "--udp-max", "4", "--nova-web-port", "5", "--nova-http-port", "6",
                    "--tls-cert", "c", "--tls-key", "k", "--parent-pid", str(parent_pid)]
            p = subprocess.run(args, capture_output=True, text=True, timeout=30)
            return p.returncode, p.stderr, os.path.exists(os.path.join(d, "state"))

    def test_exits_when_nova_is_not_its_parent(self):
        code, err, started = self.run_gateway(os.getpid() + 999999)
        self.assertEqual(code, 1)
        self.assertIn("went away", err)
        self.assertFalse(started)

    def test_runs_when_nova_is_its_parent(self):
        code, err, started = self.run_gateway(os.getpid())
        self.assertEqual(code, 2)  # got past the parent check, then: no web-server in lib-dir
        self.assertTrue(started)


class GatewayTests(unittest.IsolatedAsyncioTestCase):
    async def asyncSetUp(self):
        self.seen = []

        async def upstream(reader, writer):
            head = await reader.readuntil(b"\r\n\r\n")
            self.seen.append(head.decode())
            if b"Upgrade: websocket" in head:
                writer.write(b"HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n\r\n")
                await writer.drain()
                while data := await reader.read(100):
                    writer.write(b"echo:" + data)
                    await writer.drain()
            else:
                writer.write(b"HTTP/1.1 200 OK\r\nContent-Length: 5\r\nConnection: close\r\n\r\nhello")
                await writer.drain()
            writer.close()

        self.up = await asyncio.start_server(upstream, "127.0.0.1", 0)
        up_port = self.up.sockets[0].getsockname()[1]
        self.static = tempfile.TemporaryDirectory()
        os.makedirs(os.path.join(self.static.name, "nova-ui", "fonts"))
        for name, data in (("nova-ui/star.svg", b"<svg/>"), ("nova-ui/fonts/geist-sans-400.woff2", b"wOF2"),
                           ("nova-ui/picker.js", b"private"), ("secret.txt", b"secret")):
            with open(os.path.join(self.static.name, name), "wb") as f:
                f.write(data)
        self.cfg = dict(g.DEFAULTS, upstream_port=up_port, forwarded_header="X-Nova-Secret-1f2e", revalidate_seconds=0.2,
                        auth_cache_seconds=0.1, static_dir=self.static.name, version="moonlight-web-stream v2.10.0 (abc)")
        self.backends = FakeBackends()
        self.gw = g.Gateway(self.cfg, self.backends)
        self.server = await asyncio.start_server(self.gw.handle, "127.0.0.1", 0)
        self.port = self.server.sockets[0].getsockname()[1]

    async def asyncTearDown(self):
        self.server.close()
        self.up.close()
        self.static.cleanup()

    async def request(self, raw: bytes):
        r, w = await asyncio.open_connection("127.0.0.1", self.port)
        w.write(raw)
        await w.drain()
        head = await r.readuntil(b"\r\n\r\n")
        body = b""
        text = head.decode()
        for line in text.split("\r\n"):
            if line.lower().startswith("content-length:"):
                body = await r.readexactly(int(line.split(":")[1]))
        w.close()
        return text, body

    def get(self, path, cookie=TOKEN, extra=""):
        c = f"Cookie: nova_session={cookie}\r\n" if cookie else ""
        return self.request(f"GET {path} HTTP/1.1\r\nHost: 192.168.10.10:47995\r\n{c}{extra}\r\n".encode())

    async def test_signed_out_gets_nova_sign_in_link_and_api_401(self):
        head, body = await self.get("/nova/play?app=Desktop", cookie=None)
        self.assertIn("200 OK", head)
        self.assertIn(b"https://192.168.10.10:47990/login?next=%2Fbrowser%3Fcontinue%3D%252Fnova%252Fplay", body)
        head, _ = await self.get("/api/hosts", cookie=None)
        self.assertIn("401", head)
        head, _ = await self.get("/api/hosts", cookie=OTHER)  # a session Nova doesn't know
        self.assertIn("401", head)
        head, _ = await self.get("/api/hosts", cookie="short")
        self.assertIn("401", head)
        self.assertEqual(self.seen, [])

    async def test_nova_down_is_not_signed_out_and_not_cached(self):
        def down(token):
            self.backends.session_checks += 1
            raise ConnectionRefusedError(111, "Connection refused")
        real, self.backends.nova_session = self.backends.nova_session, down
        head, body = await self.get("/stream.html")
        self.assertIn("503", head)
        self.assertIn("Retry-After: 3", head)
        self.assertIn(b"Nova is starting", body)
        self.assertIn(b'http-equiv="refresh"', body)
        self.assertNotIn(b"Sign in", body)
        head, _ = await self.get("/api/hosts")
        self.assertIn("503", head)
        self.backends.nova_session = real  # Nova is back: the next request checks again
        head, body = await self.get("/stream.html")
        self.assertIn("200 OK", head)
        self.assertEqual(self.backends.session_checks, 3)

    async def test_session_is_cached_briefly(self):
        await self.get("/stream.html")
        await self.get("/stream.html")
        self.assertEqual(self.backends.session_checks, 1)
        await asyncio.sleep(0.15)
        await self.get("/stream.html")
        self.assertEqual(self.backends.session_checks, 2)

    async def test_forged_forwarded_user_never_reaches_upstream(self):
        await self.get("/api/hosts", cookie=None, extra="X-Forwarded-User: admin\r\nX-Nova-Secret-1f2e: admin\r\n")
        self.assertEqual(self.seen, [])
        head, body = await self.get("/api/hosts", extra="x-forwarded-user: mallory\r\nX-NOVA-SECRET-1F2E: mallory\r\n"
                                                        "Authorization: Bearer abc\r\nCookie: mws=1\r\n")
        self.assertIn("200 OK", head)
        self.assertEqual(body, b"hello")
        sent = self.seen[-1]
        self.assertIn("X-Nova-Secret-1f2e: admin\r\n", sent)
        self.assertNotIn("X-Forwarded-User", sent)
        self.assertNotIn("mallory", sent)
        self.assertNotIn("Authorization", sent)
        self.assertNotIn(TOKEN, sent)  # Nova's session cookie stays with Nova
        self.assertIn("Cookie: mws=1", sent)

    async def test_api_outside_allowlist_refused(self):
        body = b'{"address":"10.0.0.9","http_port":47989}'
        head, _ = await self.request(f"POST /api/host HTTP/1.1\r\nHost: h\r\nOrigin: https://h\r\nCookie: nova_session={TOKEN}\r\n"
                                     f"Content-Length: {len(body)}\r\n\r\n".encode() + body)
        self.assertIn("403", head)
        head, _ = await self.get("/api/users")
        self.assertIn("403", head)
        self.assertEqual(self.seen, [])

    async def test_first_visit_pairs_and_play_redirects(self):
        head, _ = await self.get("/nova/play?app=Desktop&display=mirror")
        self.assertIn("Location: /stream.html?hostId=5&appId=42&novaDisplay=mirror", head)
        self.assertEqual(self.backends.pair_calls, 1)
        await self.get("/")
        self.assertEqual(self.backends.pair_calls, 1)
        head, _ = await self.get("/nova/play?app=Desktop&display=evil")
        self.assertIn("400", head)
        head, _ = await self.get("/nova/play?app=Nope")
        self.assertIn("404", head)

    async def test_root_pairs_before_proxying(self):
        head, body = await self.get("/")
        self.assertEqual(self.backends.pair_calls, 1)
        self.assertEqual(body, b"hello")

    async def test_websocket_origin_check_tunnel_and_session_end(self):
        ws = (f"GET /api/host/stream HTTP/1.1\r\nHost: x\r\nOrigin: https://evil\r\nCookie: nova_session={TOKEN}\r\n"
              "Upgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: k\r\nSec-WebSocket-Version: 13\r\n\r\n")
        head, _ = await self.request(ws.encode())
        self.assertIn("403", head)
        r, w = await asyncio.open_connection("127.0.0.1", self.port)
        w.write(ws.replace("https://evil", "https://x").encode())
        await w.drain()
        head = await r.readuntil(b"\r\n\r\n")
        self.assertIn(b"101 Switching Protocols", head)
        w.write(b"ping")
        await w.drain()
        self.assertEqual(await r.read(100), b"echo:ping")
        self.assertIn("X-Nova-Secret-1f2e: admin", self.seen[-1])
        # Signing out of Nova closes the stream at the next re-check.
        del self.backends.valid[TOKEN]
        data = await asyncio.wait_for(r.read(100), 3)
        self.assertEqual(data, b"")
        w.close()

    async def test_public_assets_are_an_exact_allowlist(self):
        head, body = await self.get("/nova/assets/star.svg", cookie=None)
        self.assertIn("200 OK", head)
        self.assertIn("Content-Type: image/svg+xml", head)
        self.assertEqual(body, b"<svg/>")
        head, body = await self.get("/nova/assets/fonts/geist-sans-400.woff2", cookie=None)
        self.assertIn("font/woff2", head)
        self.assertEqual(body, b"wOF2")
        for path in ("/nova/assets/picker.js", "/nova/assets/../secret.txt", "/nova/assets/%2e%2e/secret.txt",
                     "/nova/assets/fonts/../../secret.txt", "/nova/assets/"):
            head, _ = await self.get(path, cookie=None)
            self.assertIn("404", head, path)
        self.assertEqual(self.seen, [])
        self.assertEqual(self.backends.session_checks, 0)

    async def test_session_library_and_art_need_a_session(self):
        for path in ("/nova/session", "/nova/library", "/nova/art?index=0&kind=poster"):
            head, body = await self.get(path, cookie=None)
            self.assertIn("200 OK", head)  # the sign-in page, not data
            self.assertIn(b"Sign in with Nova", body)
        head, body = await self.get("/nova/session")
        info = __import__("json").loads(body)
        self.assertEqual(info["user"], "admin")
        self.assertEqual(info["signout_url"], "https://192.168.10.10:47990/logout")
        self.assertEqual(info["upstream"]["source"], g.MWS_URL)
        self.assertIn("v2.10.0", info["upstream"]["version"])
        head, body = await self.get("/nova/library")
        self.assertEqual(__import__("json").loads(body)["apps"][0]["name"], "Desktop")
        self.assertEqual(self.seen, [])  # answered by the gateway, never proxied

    async def test_art_is_validated_and_sandboxed(self):
        head, body = await self.get("/nova/art?index=0&kind=poster")
        self.assertIn("200 OK", head)
        self.assertIn("Content-Type: image/png", head)
        self.assertIn("sandbox", head)
        self.assertEqual(body, b"\x89PNG-art")
        head, _ = await self.get("/nova/art?index=0&kind=hero")
        self.assertIn("404", head)
        for bad in ("/nova/art?index=-1", "/nova/art?index=0&kind=../x", "/nova/art?index=abc", "/nova/art?index=1234567"):
            head, _ = await self.get(bad)
            self.assertIn("400", head, bad)

    async def test_state_changing_nova_routes_refuse_other_methods(self):
        head, _ = await self.request(f"POST /nova/session HTTP/1.1\r\nHost: h\r\nCookie: nova_session={TOKEN}\r\n"
                                     "Content-Length: 0\r\n\r\n".encode())
        self.assertIn("404", head)

    async def test_upstream_down_gives_a_page_to_browsers(self):
        self.cfg["upstream_port"] = 1  # nothing listens there
        head, body = await self.get("/stream.html", extra="Accept: text/html\r\n")
        self.assertIn("502", head)
        self.assertIn(b"responding", body)
        head, body = await self.get("/api/hosts")
        self.assertIn("502", head)
        self.assertNotIn(b"<html", body)

    async def test_refuses_peer_outside_policy(self):
        gw = g.Gateway(dict(g.DEFAULTS, allow="lan"), FakeBackends())
        gw.networks = g.networks_for("pc")[1:]  # ::1 only, so 127.0.0.1 is "outside"
        server = await asyncio.start_server(gw.handle, "127.0.0.1", 0)
        port = server.sockets[0].getsockname()[1]
        r, w = await asyncio.open_connection("127.0.0.1", port)
        w.write(b"GET / HTTP/1.1\r\nHost: x\r\n\r\n")
        await w.drain()
        try:
            data = await r.read(100)
        except ConnectionResetError:
            data = b""
        self.assertEqual(data, b"")  # closed without an answer
        w.close()
        server.close()


if __name__ == "__main__":
    unittest.main()
