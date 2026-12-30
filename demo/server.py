"""Local demo. Build in a temporary directory and serve this page only."""

import ctypes as c
import json
import subprocess
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
from tempfile import TemporaryDirectory

HERE = Path(__file__).resolve().parent
SRC = HERE.parent / "src"

PORT = 8212


def build(folder):
    global lib
    target = folder / "native.so"
    subprocess.run(
        [
            "cc",
            "-std=c11",
            "-O2",
            "-shared",
            "-fPIC",
            *[
                "s21_compare_functions.c",
                "s21_convert_functions.c",
                "s21_math_functions.c",
                "s21_other_functions.c",
                "s21_utils.c",
            ],
            "-lm",
            "-o",
            target,
        ],
        cwd=SRC,
        check=True,
    )
    lib = c.CDLL(str(target))


class Decimal(c.Structure):
    _fields_ = [("bits", c.c_uint32 * 4)]


def run(data):
    raw = data["value"].strip()
    op = data["op"]
    if op not in ("negate", "floor", "round", "truncate") or len(raw) > 62:
        raise ValueError
    number = raw[1:] if raw.startswith(("-", "+")) else raw
    whole, _, fraction = number.partition(".")
    digits = whole + fraction
    if (
        not digits.isascii()
        or not digits.isdigit()
        or len(fraction) > 28
        or int(digits) >= 2**96
    ):
        return {"error": "Use a 96-bit coefficient and at most 28 fractional digits."}
    x = Decimal()
    for i in range(3):
        x.bits[i] = int(digits) >> (32 * i)
    x.bits[3] = (len(fraction) << 16) | (int(raw.startswith("-")) << 31)
    out = Decimal()
    if getattr(lib, "s21_" + op)(x, c.byref(out)):
        raise ValueError
    value = str(sum(out.bits[i] << (32 * i) for i in range(3)))
    scale = (out.bits[3] >> 16) & 255
    if scale:
        value = value.zfill(scale + 1)
        value = value[:-scale] + "." + value[-scale:]
    return {
        "bits": list(x.bits),
        "scale": len(fraction),
        "value": ("-" if out.bits[3] >> 31 else "") + value,
    }


class Page(BaseHTTPRequestHandler):
    def reply(self, data, mime, status=200):
        self.send_response(status)
        self.send_header("Content-Type", mime + "; charset=utf-8")
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header(
            "Content-Security-Policy",
            "default-src 'self'; frame-ancestors 'none'; base-uri 'none'",
        )
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        routes = {
            "/": ("index.html", "text/html"),
            "/app.js": ("app.js", "text/javascript"),
            "/style.css": ("style.css", "text/css"),
        }
        if self.path not in routes:
            return self.send_error(404)
        filename, mime = routes[self.path]
        self.reply((HERE / filename).read_bytes(), mime)

    def do_POST(self):
        host = self.headers.get("Host")
        if (
            self.path != "/run"
            or host not in (f"127.0.0.1:{PORT}", f"localhost:{PORT}")
            or self.headers.get("Origin", "http://" + host) != "http://" + host
            or self.headers.get_content_type() != "application/json"
        ):
            return self.send_error(403)
        try:
            size = int(self.headers.get("Content-Length", 0))
            if not 0 < size <= 65536:
                raise ValueError
            request = json.loads(self.rfile.read(size))
            if not isinstance(request, dict) or any(
                not isinstance(request.get(key), str) for key in ("op", "value")
            ):
                raise ValueError
            data = json.dumps(run(request), allow_nan=False)
            self.reply(data.encode(), "application/json")
        except (
            KeyError,
            ValueError,
            OverflowError,
            TypeError,
            RecursionError,
            subprocess.TimeoutExpired,
        ):
            self.reply(
                b'{"error":"Check the input and try again."}', "application/json", 400
            )


if __name__ == "__main__":
    with TemporaryDirectory() as folder:
        build(Path(folder))
        with HTTPServer(("127.0.0.1", PORT), Page) as server:
            print(f"Open http://127.0.0.1:{PORT}/", flush=True)
            server.serve_forever()
