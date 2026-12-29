#!/usr/bin/env python3
"""Serves test/input/file-upload.html and answers its form's POST /echo with
each part's field name, file name, size and SHA-256 (README "File inputs").

    python3 port/webkit/test/input/upload-echo.py [port]    (default 8765)

then open http://<this Mac's address>:<port>/ on the PS5.
"""
import hashlib
import html
import sys
from email.parser import BytesParser
from email.policy import HTTP
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

PAGE = Path(__file__).with_name("file-upload.html")


class Handler(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path.split("?")[0] not in ("/", "/file-upload.html"):
            self.send_error(404)
            return
        body = PAGE.read_bytes()
        self.send_response(200)
        self.send_header("Content-Type", "text/html; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_POST(self):
        if self.path.split("?")[0] != "/echo":
            self.send_error(404)
            return
        length = int(self.headers.get("Content-Length") or 0)
        data = self.rfile.read(length)
        kind = self.headers.get("Content-Type", "")
        message = BytesParser(policy=HTTP).parsebytes(b"Content-Type: " + kind.encode() + b"\r\n\r\n" + data)
        rows = []
        if message.is_multipart():
            for part in message.iter_parts():
                payload = part.get_payload(decode=True) or b""
                rows.append((part.get_param("name", header="content-disposition") or "?",
                             part.get_filename() or "", part.get_content_type(), len(payload),
                             hashlib.sha256(payload).hexdigest() if part.get_filename() else payload[:80].decode("utf-8", "replace")))
        lines = [f"{n} | {f} | {t} | {s} bytes | {h}" for n, f, t, s, h in rows]
        print(f"POST /echo: {length} bytes, {len(rows)} parts", file=sys.stderr)
        for line in lines:
            print("  " + line, file=sys.stderr)
        body = ("<!doctype html><meta charset=utf-8><title>Echo</title>"
                "<body style='font:20px system-ui;background:#111;color:#eee;margin:24px 40px'>"
                f"<h1>{len(rows)} parts, {length} bytes</h1><pre>" +
                html.escape("\n".join(lines) or "(not multipart: " + kind + ")") +
                "</pre><p><a style='color:#9cf' href='/'>Back</a></p>").encode()
        self.send_response(200)
        self.send_header("Content-Type", "text/html; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)


if __name__ == "__main__":
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 8765
    print(f"http://0.0.0.0:{port}/", file=sys.stderr)
    ThreadingHTTPServer(("0.0.0.0", port), Handler).serve_forever()
