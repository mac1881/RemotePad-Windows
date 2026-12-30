"""RemotePad v9 Windows receiver. Run with --help for LAN and serial options."""
import argparse
import base64
import ctypes
from ctypes import wintypes
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import io
import ipaddress
import json
import os
from pathlib import Path
import secrets
import shutil
import subprocess
import sys
import threading
import time
from urllib.parse import parse_qs, urlsplit

import serial
from serial.tools import list_ports
# Keep screenshot pixels and mouse coordinates in the same DPI space.
ctypes.windll.user32.SetProcessDPIAware()
import pyautogui as gui

gui.FAILSAFE = True
gui.PAUSE = 0.01
user32 = ctypes.windll.user32
kernel32 = ctypes.windll.kernel32

# SendInput supports Unicode text independently of the Windows keyboard layout.
ULONG_PTR = ctypes.c_size_t


def move_cursor(x, y, relative=False):
    gui.failSafeCheck()
    if relative:
        pos = wintypes.POINT()
        if not user32.GetCursorPos(ctypes.byref(pos)):
            raise OSError("Could not read mouse position.")
        x += pos.x
        y += pos.y
    if not user32.SetCursorPos(int(x), int(y)):
        raise OSError("Could not set mouse position.")


def write_clipboard(text):
    # Use a hidden window as clipboard owner. The system owns the allocation
    # after SetClipboardData succeeds.
    user32.CreateWindowExW.restype = wintypes.HWND
    user32.CreateWindowExW.argtypes = [wintypes.DWORD, wintypes.LPCWSTR, wintypes.LPCWSTR,
        wintypes.DWORD, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int,
        wintypes.HWND, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p]
    user32.OpenClipboard.argtypes = [wintypes.HWND]
    user32.SetClipboardData.argtypes = [wintypes.UINT, wintypes.HANDLE]
    user32.SetClipboardData.restype = wintypes.HANDLE
    user32.DestroyWindow.argtypes = [wintypes.HWND]
    kernel32.GlobalAlloc.argtypes = [wintypes.UINT, ctypes.c_size_t]
    kernel32.GlobalAlloc.restype = ctypes.c_void_p
    kernel32.GlobalLock.argtypes = [ctypes.c_void_p]
    kernel32.GlobalLock.restype = ctypes.c_void_p
    kernel32.GlobalUnlock.argtypes = [ctypes.c_void_p]
    kernel32.GlobalFree.argtypes = [ctypes.c_void_p]
    hwnd = user32.CreateWindowExW(0, "STATIC", "RemotePad", 0, 0, 0, 0, 0,
                                   None, None, None, None)
    if not hwnd:
        raise OSError("Could not create clipboard window.")
    opened = False
    handle = None
    try:
        for _ in range(4):
            if user32.OpenClipboard(hwnd):
                opened = True
                break
            time.sleep(0.01)
        if not opened:
            raise OSError("Windows clipboard is busy.")
        raw = (text + "\0").encode("utf-16-le")
        handle = kernel32.GlobalAlloc(0x0002, len(raw))
        if not handle:
            raise OSError("Could not allocate clipboard memory.")
        ptr = kernel32.GlobalLock(handle)
        if not ptr:
            raise OSError("Could not access clipboard memory.")
        ctypes.memmove(ptr, raw, len(raw))
        kernel32.GlobalUnlock(handle)
        if not user32.EmptyClipboard() or not user32.SetClipboardData(13, handle):
            raise OSError("Could not write to the Windows clipboard.")
        handle = None
    finally:
        if handle:
            kernel32.GlobalFree(handle)
        if opened:
            user32.CloseClipboard()
        user32.DestroyWindow(hwnd)


class MEMORYSTATUSEX(ctypes.Structure):
    _fields_ = [("dwLength", wintypes.DWORD), ("dwMemoryLoad", wintypes.DWORD),
                ("ullTotalPhys", ctypes.c_ulonglong), ("ullAvailPhys", ctypes.c_ulonglong),
                ("ullTotalPageFile", ctypes.c_ulonglong), ("ullAvailPageFile", ctypes.c_ulonglong),
                ("ullTotalVirtual", ctypes.c_ulonglong), ("ullAvailVirtual", ctypes.c_ulonglong),
                ("ullAvailExtendedVirtual", ctypes.c_ulonglong)]


class POWER_STATUS(ctypes.Structure):
    _fields_ = [("ACLineStatus", ctypes.c_byte), ("BatteryFlag", ctypes.c_byte),
                ("BatteryLifePercent", ctypes.c_ubyte), ("SystemStatusFlag", ctypes.c_byte),
                ("BatteryLifeTime", wintypes.DWORD), ("BatteryFullLifeTime", wintypes.DWORD)]


previous_times = None


def read_stats():
    global previous_times
    idle, kernel, user = wintypes.FILETIME(), wintypes.FILETIME(), wintypes.FILETIME()
    cpu = -1
    if kernel32.GetSystemTimes(ctypes.byref(idle), ctypes.byref(kernel), ctypes.byref(user)):
        number = lambda t: (t.dwHighDateTime << 32) | t.dwLowDateTime
        current = (number(idle), number(kernel) + number(user))
        if previous_times:
            total = current[1] - previous_times[1]
            unused = current[0] - previous_times[0]
            if total > 0:
                cpu = max(0, min(100, round(100 * (total - unused) / total)))
        previous_times = current
    memory = MEMORYSTATUSEX()
    memory.dwLength = ctypes.sizeof(memory)
    ram = memory.dwMemoryLoad if kernel32.GlobalMemoryStatusEx(ctypes.byref(memory)) else 0
    power = POWER_STATUS()
    bat = power.BatteryLifePercent if kernel32.GetSystemPowerStatus(ctypes.byref(power)) else 255
    bat = bat if bat <= 100 else -1
    disk = shutil.disk_usage(os.environ.get("SystemDrive", "C:") + "\\")
    used = round(100 * disk.used / disk.total) if disk.total else 0
    return f"RP:STATS:{cpu},{ram},{used},{bat}\n".encode("ascii")


class MOUSEINPUT(ctypes.Structure):
    _fields_ = [("dx", wintypes.LONG), ("dy", wintypes.LONG),
                ("mouseData", wintypes.DWORD), ("dwFlags", wintypes.DWORD),
                ("time", wintypes.DWORD), ("dwExtraInfo", ULONG_PTR)]


class KEYBDINPUT(ctypes.Structure):
    _fields_ = [("wVk", wintypes.WORD), ("wScan", wintypes.WORD),
                ("dwFlags", wintypes.DWORD), ("time", wintypes.DWORD),
                ("dwExtraInfo", ULONG_PTR)]


class HARDWAREINPUT(ctypes.Structure):
    _fields_ = [("uMsg", wintypes.DWORD), ("wParamL", wintypes.WORD),
                ("wParamH", wintypes.WORD)]


class INPUTUNION(ctypes.Union):
    _fields_ = [("mi", MOUSEINPUT), ("ki", KEYBDINPUT), ("hi", HARDWAREINPUT)]


class INPUT(ctypes.Structure):
    _fields_ = [("type", wintypes.DWORD), ("data", INPUTUNION)]


send_input = ctypes.WinDLL("user32", use_last_error=True).SendInput
send_input.argtypes = [wintypes.UINT, ctypes.POINTER(INPUT), ctypes.c_int]
send_input.restype = wintypes.UINT


VK = {
    "ESC": 0x1B, "BACKSPACE": 0x08, "TAB": 0x09, "ENTER": 0x0D, "SPACE": 0x20,
    "PAGEUP": 0x21, "PAGEDOWN": 0x22, "END": 0x23, "HOME": 0x24,
    "LEFT": 0x25, "UP": 0x26, "RIGHT": 0x27, "DOWN": 0x28,
    "INSERT": 0x2D, "DELETE": 0x2E, "PRINTSCREEN": 0x2C, "PAUSE": 0x13,
    "APPS": 0x5D, "WINKEY": 0x5B, "NUMLOCK": 0x90, "SCROLLLOCK": 0x91,
    "MINUS": 0xBD, "EQUAL": 0xBB, "SEMICOLON": 0xBA, "QUOTE": 0xDE,
    "COMMA": 0xBC, "PERIOD": 0xBE, "SLASH": 0xBF, "GRAVE": 0xC0,
    "LBRACKET": 0xDB, "RBRACKET": 0xDD, "BACKSLASH": 0xDC,
}
VK.update({f"F{i}": 0x6F + i for i in range(1, 13)})
EXTENDED = {0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x2D, 0x2E,
            0x2C, 0x5B, 0x5D, 0x90}


def key_event(vk, up=False):
    event = INPUT()
    event.type = 1
    flags = (1 if vk in EXTENDED else 0) | (2 if up else 0)
    event.data.ki = KEYBDINPUT(vk, 0, flags, 0, 0)
    if send_input(1, ctypes.byref(event), ctypes.sizeof(INPUT)) != 1:
        raise OSError("Windows rejected the key event.")


def keyboard_key(key, mask):
    gui.failSafeCheck()
    if not 0 <= mask <= 15:
        raise ValueError("Invalid modifier key.")
    if len(key) == 1 and ("A" <= key <= "Z" or "0" <= key <= "9"):
        vk = ord(key)
    elif key in VK:
        vk = VK[key]
    else:
        raise ValueError("Unknown key.")
    modifiers = [code for bit, code in ((1, 0x11), (2, 0x12), (4, 0x10), (8, 0x5B))
                 if mask & bit]
    pressed = []
    try:
        for code in modifiers + [vk]:
            key_event(code)
            pressed.append(code)
    finally:
        release_error = None
        for code in reversed(pressed):
            try:
                key_event(code, up=True)
            except OSError as exc:
                release_error = exc
        if release_error:
            raise release_error


def type_unicode(text):
    gui.failSafeCheck()
    encoded = text.encode("utf-16-le")
    events = []
    for i in range(0, len(encoded), 2):
        unit = int.from_bytes(encoded[i:i + 2], "little")
        for flags in (4, 6):
            event = INPUT()
            event.type = 1
            event.data.ki = KEYBDINPUT(0, unit, flags, 0, 0)
            events.append(event)
    if events:
        array = (INPUT * len(events))(*events)
        if send_input(len(events), array, ctypes.sizeof(INPUT)) != len(events):
            raise OSError("Windows did not accept the complete text.")


KEYS = {
    "ALT_TAB": ("alt", "tab"), "WIN_D": ("win", "d"), "WIN_E": ("win", "e"),
    "CTRL_L": ("ctrl", "l"), "ESC": ("esc",), "ENTER": ("enter",), "TAB": ("tab",),
}

dragging = False
last_drag = 0.0
hold_mode = False
last_minimized = None


def release_drag():
    global dragging, hold_mode
    if dragging:
        try:
            # Release even if the pointer reached PyAutoGUI's fail-safe corner.
            ctypes.windll.user32.mouse_event(0x0004, 0, 0, 0, 0)
        finally:
            dragging = False
            hold_mode = False


def hold_mouse():
    global dragging, hold_mode, last_drag
    gui.failSafeCheck()
    release_drag()
    gui.mouseDown(_pause=False)
    dragging = hold_mode = True
    last_drag = time.monotonic()


def window_action(mode):
    global last_minimized
    gui.failSafeCheck()
    if mode in ("LEFT", "RIGHT"):
        keyboard_key(mode, 8)
        return
    user32.GetForegroundWindow.restype = wintypes.HWND
    user32.ShowWindow.argtypes = [wintypes.HWND, ctypes.c_int]
    user32.IsWindow.argtypes = [wintypes.HWND]
    user32.IsIconic.argtypes = [wintypes.HWND]
    user32.SetForegroundWindow.argtypes = [wintypes.HWND]
    hwnd = user32.GetForegroundWindow()
    if mode == "RESTORE" and last_minimized and user32.IsWindow(last_minimized) and user32.IsIconic(last_minimized):
        hwnd = last_minimized
        last_minimized = None
    if not hwnd:
        return
    if mode == "MIN":
        last_minimized = hwnd
        user32.ShowWindow(hwnd, 6)
    elif mode == "MAX":
        user32.ShowWindow(hwnd, 3)
    elif mode == "RESTORE":
        user32.ShowWindow(hwnd, 9)
        user32.SetForegroundWindow(hwnd)
    else:
        raise ValueError("Unknown window action.")


def point_action(mode, nx, ny):
    global dragging, last_drag
    if mode not in ("CLICK", "RIGHT", "DOWN", "MOVE", "UP"):
        raise ValueError("Unknown mouse action.")
    if not (0 <= nx <= 10000 and 0 <= ny <= 10000):
        raise ValueError("Invalid screen coordinates.")
    gui.failSafeCheck()
    width, height = gui.size()
    x = round(nx * (width - 1) / 10000)
    y = round(ny * (height - 1) / 10000)
    move_cursor(x, y)
    if mode == "DOWN":
        release_drag()
        gui.mouseDown(_pause=False)
        dragging = True
        last_drag = time.monotonic()
    elif mode == "UP":
        release_drag()
    elif mode == "MOVE" and dragging:
        last_drag = time.monotonic()
    elif mode in ("CLICK", "RIGHT"):
        release_drag()
        if mode == "CLICK":
            gui.click(_pause=False)
        else:
            gui.rightClick(_pause=False)


def open_app(name):
    windows = os.environ.get("WINDIR", r"C:\Windows")
    apps = {"NOTEPAD": os.path.join(windows, "System32", "notepad.exe"),
            "CALC": os.path.join(windows, "System32", "calc.exe"),
            "EXPLORER": os.path.join(windows, "explorer.exe")}
    if name in {f"APP{i}" for i in range(1, 9)}:
        config = Path(__file__).with_name("apps.json")
        try:
            entries = json.loads(config.read_text(encoding="utf-8"))
            value = entries.get(name, "")
            path = Path(value) if isinstance(value, str) and value else None
        except (OSError, ValueError, AttributeError) as exc:
            raise ValueError("Could not read apps.json.") from exc
        if not path or not path.is_absolute() or path.suffix.lower() != ".exe" or not path.is_file():
            raise ValueError(f"{name} requires a valid .exe path in apps.json.")
        subprocess.Popen([str(path)])
    elif name == "SETTINGS":
        os.startfile("ms-settings:")
    elif name in apps:
        subprocess.Popen([apps[name]])
    else:
        raise ValueError("Bilinmeyen uygulama.")


def execute(line):
    global last_drag
    fields = line.split(":")
    if len(fields) < 3 or fields[0] != "RP":
        return
    command = fields[1]
    if command == "MOVE" and len(fields) == 4:
        dx, dy = (max(-160, min(160, int(v))) for v in fields[2:])
        move_cursor(dx, dy, relative=True)
    elif command == "SCROLL" and len(fields) == 3:
        amount = max(-32, min(32, int(fields[2])))
        if amount:
            gui.scroll(amount, _pause=False)
    elif command == "HSCROLL" and len(fields) == 3:
        amount = max(-32, min(32, int(fields[2])))
        if amount:
            gui.failSafeCheck()
            user32.mouse_event(0x1000, 0, 0, ctypes.c_uint32(amount * 120).value, 0)
    elif command == "KEY" and len(fields) == 3:
        key = fields[2]
        if key == "LEFT":
            gui.click(_pause=False)
        elif key == "RIGHT":
            gui.rightClick(_pause=False)
        elif key == "DOUBLE":
            gui.doubleClick(interval=0.08, _pause=False)
        elif key == "MIDDLE":
            gui.click(button="middle", _pause=False)
        elif key == "HOLD":
            hold_mouse()
        elif key == "RELEASE":
            release_drag()
        elif key == "KEEPHOLD":
            if hold_mode and dragging:
                gui.failSafeCheck()
                last_drag = time.monotonic()
        elif key in KEYS:
            gui.hotkey(*KEYS[key], interval=0.02)
    elif command == "POINT" and len(fields) == 5:
        point_action(fields[2], int(fields[3]), int(fields[4]))
    elif command == "WINDOW" and len(fields) == 3:
        window_action(fields[2])
    elif command == "APP" and len(fields) == 3:
        gui.failSafeCheck()
        open_app(fields[2])
    elif command == "KBD" and len(fields) == 4:
        keyboard_key(fields[3], int(fields[2]))
    elif command in ("TEXT", "CLIP", "PASTE") and len(fields) == 3:
        raw = base64.b64decode(fields[2], validate=True)
        if len(raw) > 240:
            raise ValueError("Text is too long.")
        text = raw.decode("utf-8")
        if any((ord(c) < 32 and not (command in ("CLIP", "PASTE") and c in "\n\r\t")) or ord(c) == 127 for c in text):
            raise ValueError("Only single-line text is supported.")
        if command in ("CLIP", "PASTE"):
            write_clipboard(text)
            if command == "PASTE":
                gui.hotkey("ctrl", "v", _pause=False)
        else:
            type_unicode(text)


def capture_jpeg(image_grab, image_module):
    # Primary display only. Resize and compress to fit the ESP32 frame buffer.
    with image_grab.grab() as original:
        image = original.convert("RGB")
    image.thumbnail((480, 270), image_module.Resampling.LANCZOS)
    while True:
        for quality in (65, 48, 32, 20):
            buffer = io.BytesIO()
            image.save(buffer, format="JPEG", quality=quality, optimize=False)
            data = buffer.getvalue()
            if len(data) <= 12288:
                return data
        if image.width <= 160 or image.height <= 90:
            raise ValueError("Screenshot is too large.")
        image.thumbnail((int(image.width * 0.75), int(image.height * 0.75)),
                        image_module.Resampling.LANCZOS)


def screen_worker(port, write_lock, viewing, stopping, image_grab, image_module):
    while not stopping.is_set():
        if not viewing.wait(0.5):
            continue
        try:
            jpeg = capture_jpeg(image_grab, image_module)
            with write_lock:
                if viewing.is_set() and not stopping.is_set():
                    packet = f"RP:FRAME:{len(jpeg)}\n".encode("ascii") + jpeg
                    if port.write(packet) != len(packet):
                        raise OSError("Incomplete screen frame received.")
        except Exception as exc:
            print("Could not send screen preview:", exc)
            if stopping.wait(5):
                return
        if stopping.wait(2.5):
            return


def start_stream(host, port, image_grab, image_module):
    address = ipaddress.ip_address(host)
    if address.version != 4 or not address.is_private or address.is_loopback:
        raise ValueError("Use the PC local IPv4 address for the stream.")
    key = secrets.token_urlsafe(32)
    lock = threading.Lock()
    cached = [0.0, b"", ""]

    class Handler(BaseHTTPRequestHandler):
        def log_message(self, *args):
            pass

        def do_GET(self):
            parsed = urlsplit(self.path)
            query = parse_qs(parsed.query)
            supplied = query.get("key", [""])[0]
            profile = query.get("q", ["balanced"])[0]
            if profile not in ("eco", "balanced", "clear"):
                profile = "balanced"
            width, height, quality = {"eco": (640, 360, 45), "balanced": (960, 540, 65),
                                      "clear": (1280, 720, 75)}[profile]
            if parsed.path != "/frame" or not secrets.compare_digest(supplied, key):
                self.send_error(403)
                return
            try:
                with lock:
                    now = time.monotonic()
                    if now - cached[0] >= 0.18 or not cached[1] or cached[2] != profile:
                        with image_grab.grab() as original:
                            image = original.convert("RGB")
                        image.thumbnail((width, height), image_module.Resampling.LANCZOS)
                        output = io.BytesIO()
                        image.save(output, format="JPEG", quality=quality)
                        cached[:] = [now, output.getvalue(), profile]
                    data = cached[1]
                self.send_response(200)
                self.send_header("Content-Type", "image/jpeg")
                self.send_header("Cache-Control", "no-store")
                self.send_header("Content-Length", str(len(data)))
                self.end_headers()
                self.wfile.write(data)
            except (OSError, ValueError):
                try:
                    self.send_error(503)
                except OSError:
                    pass

    server = ThreadingHTTPServer((host, port), Handler)
    server.daemon_threads = True
    threading.Thread(target=server.serve_forever, daemon=True).start()
    return server, key


def watchdog():
    if dragging and time.monotonic() - last_drag > 4:
        release_drag()


def main():
    if len(sys.argv) == 1:
        print("Usage: py -3 remote_pad.py COM5 --screen")
        print("Direct Wi-Fi: py -3 remote_pad.py --lan-host 192.168.1.20 --screen")
        print("Available ports:", ", ".join(p.device for p in list_ports.comports()) or "n/a")
        return
    parser = argparse.ArgumentParser()
    parser.add_argument("com", nargs="?", help="ESP32 COM port, for example COM5")
    parser.add_argument("--screen", action="store_true", help="Enable screen sharing")
    parser.add_argument("--stream-host", help="IPv4 address of the Windows mobile hotspot")
    parser.add_argument("--stream-port", type=int, default=8765)
    parser.add_argument("--lan-host", help="PC local IPv4 address for direct connection")
    parser.add_argument("--lan-port", type=int, default=8765)
    args = parser.parse_args()
    if args.lan_host and (args.com or args.stream_host):
        parser.error("--lan-host cannot be used together with a COM port or --stream-host.")
    if not args.lan_host and not args.com:
        parser.error("Specify a COM port or --lan-host.")
    if args.stream_host and not args.screen:
        parser.error("--stream-host requires --screen.")
    if not 1 <= args.stream_port <= 65535 or not 1 <= args.lan_port <= 65535:
        parser.error("Invalid port.")
    allow_screen = args.screen
    ImageGrab = Image = None
    if allow_screen:
        try:
            from PIL import ImageGrab, Image
        except ImportError:
            print("Install Pillow first: py -3 -m pip install --upgrade pillow")
            return
    print("Starting RemotePad v9. Press Ctrl+C or move the mouse to the top-left corner to stop.")
    print("Screen sharing:", "enabled (starts from phone)" if allow_screen else "disabled")
    if args.lan_host:
        from lan_mode import run_lan
        try:
            run_lan(args.lan_host, args.lan_port, allow_screen, ImageGrab, Image,
                    lambda: tuple(gui.size()), execute, read_stats, watchdog,
                    release_drag, gui.FailSafeException)
        except (ValueError, OSError) as exc:
            print("Could not start direct connection:", exc)
        return
    with serial.Serial(args.com, 115200, timeout=0.05, write_timeout=8) as port:
        stream_server = None
        stream_config = b"RP:STREAM:OFF\n"
        if args.stream_host:
            try:
                stream_server, stream_key = start_stream(
                    args.stream_host, args.stream_port, ImageGrab, Image)
                stream_config = (f"RP:STREAM:{args.stream_host}:{args.stream_port}:{stream_key}\n"
                                 .encode("ascii"))
                print("Wi-Fi screen server:", args.stream_host, args.stream_port)
            except (OSError, ValueError) as exc:
                print("Could not start Wi-Fi screen stream; using USB preview:", exc)
        write_lock = threading.Lock()
        viewing = threading.Event()
        stopping = threading.Event()
        worker = None
        if allow_screen:
            worker = threading.Thread(target=screen_worker,
                args=(port, write_lock, viewing, stopping, ImageGrab, Image), daemon=True)
            worker.start()
        pending = bytearray()
        dropping = False
        heartbeat = 0.0
        config_due = 0.0
        print("Port is open. Connect your phone to the RemotePad Wi-Fi network.")
        try:
            while True:
                now = time.monotonic()
                if now >= heartbeat and write_lock.acquire(blocking=False):
                    try:
                        port.write(b"RP:READY:1\n" if allow_screen else b"RP:READY:0\n")
                        if now >= config_due:
                            port.write(stream_config)
                            config_due = now + 5
                        heartbeat = now + 1
                    finally:
                        write_lock.release()
                watchdog()
                data = port.read(max(1, min(port.in_waiting, 256)))
                for byte in data:
                    if byte == 10:
                        if not dropping:
                            try:
                                line = pending.rstrip(b"\r").decode("ascii")
                                if line == "RP:VIEW:1" and allow_screen:
                                    viewing.set()
                                elif line == "RP:VIEW:0":
                                    viewing.clear()
                                elif line.startswith("RP:NET:"):
                                    print("ESP32 yerel adresi: http://" + line[7:])
                                elif line == "RP:STATS:GET":
                                    if write_lock.acquire(blocking=False):
                                        try:
                                            port.write(read_stats())
                                        finally:
                                            write_lock.release()
                                else:
                                    execute(line)
                            except (ValueError, OSError) as exc:
                                print("Could not process command:", exc)
                        pending.clear()
                        dropping = False
                    elif not dropping:
                        if len(pending) >= 512:
                            pending.clear()
                            dropping = True
                        else:
                            pending.append(byte)
        finally:
            stopping.set()
            viewing.set()
            if worker:
                worker.join(timeout=9)
            release_drag()
            if stream_server:
                stream_server.shutdown()
                stream_server.server_close()


if __name__ == "__main__":
    try:
        main()
    except (KeyboardInterrupt, gui.FailSafeException):
        print("\nRemotePad stopped.")
    except serial.SerialException as exc:
        print("Serial port error. Check the COM number and close any serial monitors:", exc)
