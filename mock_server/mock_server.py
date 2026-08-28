#!/usr/bin/env python3
"""
Minimal mock server for the edge-uploader exercise.

Implements just enough of the HEAD / POST / PATCH contract to test the
C++ upload client end to end. 

Storage: files are kept as plain files under ./server_storage/
Run:     python3 mock_server.py [port]   (default port 8080)
"""

import http.server
import os
import sys

STORAGE_DIR = os.path.join(os.path.dirname(__file__), "server_storage")
os.makedirs(STORAGE_DIR, exist_ok=True)


def storage_path(filename: str) -> str:
    # NOTE: no path traversal protection -- fine for a local test server,
    # would need hardening for anything beyond a PoC.
    return os.path.join(STORAGE_DIR, filename)


class UploadHandler(http.server.BaseHTTPRequestHandler):
    def _filename_from_path(self):
        # expects paths like /files/<name>
        parts = self.path.strip("/").split("/", 1)
        if len(parts) != 2 or parts[0] != "files":
            return None
        return parts[1]

    def do_HEAD(self):
        filename = self._filename_from_path()
        if filename is None:
            self.send_response(400)
            self.end_headers()
            return

        path = storage_path(filename)
        if os.path.exists(path):
            size = os.path.getsize(path)
            self.send_response(200)
            self.send_header("Content-Length", str(size))
            self.end_headers()
            print(f"HEAD {filename} -> exists, {size} bytes")
        else:
            self.send_response(404)
            self.end_headers()
            print(f"HEAD {filename} -> not found")

    def do_POST(self):
        filename = self._filename_from_path()
        if filename is None:
            self.send_response(400)
            self.end_headers()
            return

        path = storage_path(filename)
        if os.path.exists(path):
            # Client should have used PATCH -- tells you your uploader's
            # HEAD-check logic has a bug if you ever see this.
            self.send_response(409)
            self.end_headers()
            print(f"POST {filename} -> 409, file already exists")
            return

        length = int(self.headers.get("Content-Length", 0))
        body = self.rfile.read(length)
        with open(path, "wb") as f:
            f.write(body)

        self.send_response(201)
        self.end_headers()
        print(f"POST {filename} -> created, {length} bytes")

    def do_PATCH(self):
        filename = self._filename_from_path()
        if filename is None:
            self.send_response(400)
            self.end_headers()
            return

        path = storage_path(filename)
        if not os.path.exists(path):
            self.send_response(404)
            self.end_headers()
            print(f"PATCH {filename} -> 404, nothing to resume")
            return

        length = int(self.headers.get("Content-Length", 0))
        body = self.rfile.read(length)
        with open(path, "ab") as f:
            f.write(body)

        new_size = os.path.getsize(path)
        self.send_response(200)
        self.send_header("Content-Length", "0")
        self.end_headers()
        print(f"PATCH {filename} -> appended {length} bytes, total {new_size}")

    def log_message(self, format, *args):
        pass  # suppress default access log; we print our own lines above


if __name__ == "__main__":
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 8080
    server = http.server.HTTPServer(("0.0.0.0", port), UploadHandler)
    print(f"Mock server listening on http://localhost:{port}")
    print(f"Storage: {STORAGE_DIR}")
    server.serve_forever()