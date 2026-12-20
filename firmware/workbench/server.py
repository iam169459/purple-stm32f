import struct
import subprocess
import sys
import threading
import zlib
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlparse

WORKDIR = Path(__file__).resolve().parent
REPO_ROOT = Path(__file__).resolve().parents[2]
FULLSIM = REPO_ROOT / "firmware" / "fullsim"
FRAMES = {
    "boot": "firmware_boot.ppm",
    "menu": "firmware_menu.ppm",
    "files": "firmware_files.ppm",
    "final": "firmware_final.ppm",
}

_firmware_ready = False
_firmware_lock = threading.Lock()


def png_chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)


def encode_png(width, height, raw):
    return b"\x89PNG\r\n\x1a\n" + b"".join(
        [
            png_chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)),
            png_chunk(b"IDAT", zlib.compress(raw)),
            png_chunk(b"IEND", b""),
        ]
    )


def ppm_to_png(data):
    parts = data.split(b"\n", 3)
    if len(parts) != 4 or parts[0] != b"P6":
        raise ValueError("invalid PPM data")
    width, height = map(int, parts[1].split())
    if int(parts[2]) != 255:
        raise ValueError("unsupported PPM depth")
    pixels = parts[3]
    if len(pixels) != width * height * 3:
        raise ValueError("invalid PPM pixel count")
    raw = b"".join(b"\x00" + pixels[y * width * 3 : (y + 1) * width * 3] for y in range(height))
    return encode_png(width, height, raw)


def demo_png():
    width, height = 128, 160
    rows = []
    for y in range(height):
        row = bytearray()
        for x in range(width):
            if y < 13:
                color = (37, 99, 235)
            elif 34 <= y < 146 and ((x // 8 + y // 8) % 2 == 0):
                color = (255, 255, 255)
            else:
                color = (17, 24, 39)
            row.extend(color)
        rows.append(b"\x00" + bytes(row))
    return encode_png(width, height, b"".join(rows))


def run_firmware():
    global _firmware_ready
    if _firmware_ready:
        return
    if not FULLSIM.is_dir():
        raise RuntimeError("full firmware simulator is not present")
    subprocess.run(
        ["make", "-C", str(FULLSIM), "purple-firmware-sim"],
        check=True,
        capture_output=True,
        text=True,
    )
    subprocess.run(
        [str(FULLSIM / "purple-firmware-sim")],
        cwd=FULLSIM,
        check=True,
        capture_output=True,
        text=True,
    )
    _firmware_ready = True


def frame_bytes(frame):
    if frame not in FRAMES:
        raise ValueError("unknown frame")
    if not FULLSIM.is_dir():
        return demo_png()
    with _firmware_lock:
        run_firmware()
        path = FULLSIM / "out" / FRAMES[frame]
        if not path.is_file():
            raise RuntimeError(f"missing firmware frame: {frame}")
        return ppm_to_png(path.read_bytes())


class Handler(SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=str(WORKDIR), **kwargs)

    def send_json(self, status, payload):
        import json

        data = json.dumps(payload).encode()
        self.send_response(status)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        parsed = urlparse(self.path)
        if parsed.path == "/api/health":
            self.send_json(200, {"ok": True})
            return
        if parsed.path == "/api/frame":
            frame = parse_qs(parsed.query).get("frame", ["menu"])[0]
            try:
                data = frame_bytes(frame)
            except Exception as error:
                self.send_json(503, {"error": str(error)})
                return
            self.send_response(200)
            self.send_header("Content-Type", "image/png")
            self.send_header("Content-Length", str(len(data)))
            self.end_headers()
            self.wfile.write(data)
            return
        if parsed.path.startswith("/api/"):
            self.send_json(404, {"error": "not found"})
            return
        super().do_GET()


def main():
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 8765
    server = ThreadingHTTPServer(("127.0.0.1", port), Handler)
    print(f"Purple Workbench: http://127.0.0.1:{port}", flush=True)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()


if __name__ == "__main__":
    main()
