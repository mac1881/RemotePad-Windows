"""Direct local-network mode. The ESP32 and serial port are optional in this mode."""
import ipaddress
import json
import socket
import threading
import time
import secrets
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlsplit
import re
import io


PROFILES = {
    "eco": (640, 360, 55, 15),
    "balanced": (960, 540, 65, 24),
    "clear": (1280, 720, 75, 15),
}


class FrameSource:
    def __init__(self, image_grab, image_module, screen_size):
        self.image_grab = image_grab
        self.image = image_module
        self.screen_size = screen_size
        self.cv = threading.Condition()
        self.stop = threading.Event()
        self.last_request = 0.0
        self.profile = "balanced"
        self.frame_profile = ""
        self.frame = b""
        self.sequence = 0
        self.error = None
        self.thread = threading.Thread(target=self._run, daemon=True)
        self.thread.start()

    def _run(self):
        grabber = None
        try:
            try:
                import mss
                factory = getattr(mss, "MSS", mss.mss)
                grabber = factory()
                print("Screen capture: MSS")
            except Exception:
                print("Screen capture: Pillow. Install mss for potentially higher FPS.")
            while not self.stop.is_set():
                with self.cv:
                    if time.monotonic() - self.last_request > 1.5:
                        self.cv.wait(0.4)
                        continue
                    profile = self.profile
                started = time.monotonic()
                width, height, quality, fps = PROFILES[profile]
                try:
                    if grabber is not None:
                        try:
                            w, h = self.screen_size()
                            shot = grabber.grab({"left": 0, "top": 0, "width": w, "height": h})
                            image = self.image.frombytes("RGB", shot.size, bytes(shot.bgra), "raw", "BGRX")
                        except Exception:
                            grabber.close()
                            grabber = None
                    if grabber is None:
                        with self.image_grab.grab() as original:
                            image = original.convert("RGB")
                    image.thumbnail((width, height), self.image.Resampling.BILINEAR)
                    output = io.BytesIO()
                    image.save(output, format="JPEG", quality=quality)
                    with self.cv:
                        self.frame = output.getvalue()
                        self.frame_profile = profile
                        self.sequence += 1
                        self.error = None
                        self.cv.notify_all()
                except Exception as exc:
                    with self.cv:
                        self.error = str(exc)
                        self.cv.notify_all()
                self.stop.wait(max(0.0, 1 / fps - (time.monotonic() - started)))
        finally:
            if grabber is not None:
                grabber.close()

    def get(self, profile):
        with self.cv:
            self.profile = profile if profile in PROFILES else "balanced"
            self.last_request = time.monotonic()
            previous = self.sequence
            self.cv.notify_all()
            self.cv.wait_for(lambda: self.stop.is_set() or self.error or
                             (self.sequence > previous and self.frame_profile == self.profile),
                             timeout=1.5)
            if self.error or self.sequence <= previous or self.frame_profile != self.profile:
                return None
            return self.frame

    def close(self):
        self.stop.set()
        with self.cv:
            self.cv.notify_all()
        self.thread.join(timeout=2)


def web_command(fields):
    def value(key):
        return fields.get(key, [""])[0]
    command, text = value("c"), value("text")
    x, y = int(value("dx") or 0), int(value("dy") or 0)
    if command == "MOVE":
        return f"RP:MOVE:{max(-160, min(160, x))}:{max(-160, min(160, y))}"
    if command in ("SCROLL", "HSCROLL"):
        return f"RP:{command}:{max(-32, min(32, x))}"
    if command == "POINT" and text in ("CLICK", "RIGHT", "DOWN", "MOVE", "UP"):
        if 0 <= x <= 10000 and 0 <= y <= 10000:
            return f"RP:POINT:{text}:{x}:{y}"
    if command == "WINDOW" and text in ("MAX", "MIN", "RESTORE", "LEFT", "RIGHT"):
        return f"RP:WINDOW:{text}"
    if command == "APP" and re.fullmatch(r"(NOTEPAD|CALC|EXPLORER|SETTINGS|APP[1-8])", text):
        return f"RP:APP:{text}"
    if command == "KBD" and 0 <= x <= 15 and re.fullmatch(r"[A-Z0-9_]{1,20}", text):
        return f"RP:KBD:{x}:{text}"
    if command in ("TEXT", "CLIP", "PASTE") and re.fullmatch(r"[A-Za-z0-9+/=]{1,320}", text):
        return f"RP:{command}:{text}"
    if command in ("LEFT", "RIGHT", "DOUBLE", "MIDDLE", "HOLD", "RELEASE", "KEEPHOLD",
                   "ALT_TAB", "WIN_D", "WIN_E", "CTRL_L", "ESC", "ENTER", "TAB"):
        return f"RP:KEY:{command}"
    raise ValueError("Bilinmeyen komut.")


def run_lan(host, port, screen_enabled, image_grab, image_module, screen_size,
            execute, read_stats, watchdog, release_drag, fail_safe_exception):
    address = ipaddress.ip_address(host)
    if address.version != 4 or not address.is_private or address.is_loopback or address.is_unspecified:
        raise ValueError("Use the PC local IPv4 address.")
    page = Path(__file__).with_name("remote_page.html").read_text(encoding="utf-8")
    key = secrets.token_urlsafe(32)
    page_bytes = page.replace("__TOKEN__", key).encode("utf-8")
    input_lock = threading.Lock()
    stop = threading.Event()
    stats = [None]
    source = FrameSource(image_grab, image_module, screen_size) if screen_enabled else None

    def authenticated(supplied):
        return isinstance(supplied, str) and supplied.isascii() and secrets.compare_digest(supplied, key)

    class Handler(BaseHTTPRequestHandler):
        protocol_version = "HTTP/1.1"

        def setup(self):
            super().setup()
            self.connection.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)

        def log_message(self, *args):
            pass

        def reply(self, status, data=b"", content_type="text/plain; charset=utf-8"):
            self.send_response(status)
            self.send_header("Content-Type", content_type)
            self.send_header("Content-Length", str(len(data)))
            self.send_header("Cache-Control", "no-store")
            self.send_header("Referrer-Policy", "no-referrer")
            self.end_headers()
            try:
                self.wfile.write(data)
            except (BrokenPipeError, ConnectionResetError):
                pass

        def json_reply(self, obj, status=200):
            self.reply(status, json.dumps(obj).encode("utf-8"), "application/json")

        def do_GET(self):
            parsed = urlsplit(self.path)
            query = parse_qs(parsed.query)
            supplied = query.get("token", query.get("key", [""]))[0]
            if not authenticated(supplied):
                self.reply(403, b"Forbidden")
                return
            if parsed.path == "/":
                self.reply(200, page_bytes, "text/html; charset=utf-8")
            elif parsed.path == "/health":
                self.json_reply({"pc": True, "screen": bool(source)})
            elif parsed.path == "/streamcfg":
                self.json_reply({"fast": bool(source), "direct": True, "host": host,
                                 "port": self.server.server_port, "key": key})
            elif parsed.path == "/stats":
                with input_lock:
                    values = stats[0]
                self.json_reply({"values": values})
            elif parsed.path == "/frame" and source:
                frame = source.get(query.get("q", ["balanced"])[0])
                if frame:
                    self.reply(200, frame, "image/jpeg")
                else:
                    self.reply(503, b"Frame unavailable")
            else:
                self.reply(404, b"Not found")

        def do_POST(self):
            try:
                length = int(self.headers.get("Content-Length", "0"))
                if length <= 0 or length > 2048:
                    self.close_connection = True
                    self.reply(400, b"Bad request")
                    return
                fields = parse_qs(self.rfile.read(length).decode("utf-8"), keep_blank_values=True)
                if urlsplit(self.path).path != "/cmd" or not authenticated(fields.get("token", [""])[0]):
                    self.reply(403, b"Forbidden")
                    return
                with input_lock:
                    if fields.get("c", [""])[0] == "STATS":
                        line = read_stats().decode("ascii").strip()
                        stats[0] = [int(n) for n in line.split(":", 2)[2].split(",")]
                    else:
                        execute(web_command(fields))
                self.reply(200, b"OK")
            except fail_safe_exception:
                with input_lock:
                    release_drag()
                self.reply(503, b"Input paused")
            except (ValueError, OSError) as exc:
                print("Could not process command:", exc)
                self.reply(400, b"Bad command")

    class Server(ThreadingHTTPServer):
        daemon_threads = True

    def watch():
        while not stop.wait(0.25):
            with input_lock:
                watchdog()

    server = None
    try:
        server = Server((host, port), Handler)
        threading.Thread(target=watch, daemon=True).start()
        print(f"Direct connection: http://{host}:{server.server_port}/?token={key}")
        print("Open this link only on your own phone. Press Ctrl+C to stop.")
        server.serve_forever(poll_interval=0.25)
    finally:
        stop.set()
        if server:
            server.server_close()
        if source:
            source.close()
        with input_lock:
            release_drag()
