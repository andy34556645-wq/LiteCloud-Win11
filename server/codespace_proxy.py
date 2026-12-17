#!/usr/bin/env python3
"""Private Codespaces API relay to one configured HTTPS Windows host."""

import argparse
import json
import os
import re
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.error import HTTPError, URLError
from urllib.parse import urlsplit
from urllib.request import HTTPRedirectHandler, Request, build_opener

GAME_ROUTE = re.compile(r"^/api/games/[a-f0-9]{8}/(start|stop)$")
MAX_BODY = 16 * 1024
MAX_RESPONSE = 2 * 1024 * 1024


def valid_upstream(value):
    if not value:
        return None
    parsed = urlsplit(value)
    if parsed.scheme != "https" or not parsed.hostname or parsed.username or parsed.password:
        return None
    if parsed.path not in ("", "/") or parsed.query or parsed.fragment:
        return None
    return value.rstrip("/")


class NoRedirect(HTTPRedirectHandler):
    def redirect_request(self, request, response, code, message, headers, new_url):
        return None


class Handler(BaseHTTPRequestHandler):
    server_version = "LiteCloudCodespace/1"
    sys_version = ""

    def _allowed_origin(self):
        name = os.environ.get("CODESPACE_NAME", "")
        if not re.fullmatch(r"[a-zA-Z0-9-]+", name):
            return ""
        return f"https://{name}-8000.app.github.dev"

    def _send(self, status, body, content_type="application/json"):
        self.send_response(status)
        origin = self.headers.get("Origin", "")
        allowed = self._allowed_origin()
        if allowed and origin == allowed:
            self.send_header("Access-Control-Allow-Origin", allowed)
            self.send_header("Vary", "Origin")
        self.send_header("Content-Type", content_type)
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def _json(self, status, payload):
        self._send(status, json.dumps(payload, separators=(",", ":")).encode())

    def do_OPTIONS(self):
        if self.headers.get("Origin", "") != self._allowed_origin() or not self._allowed_origin():
            self._json(403, {"error": "origin_not_allowed"})
            return
        self.send_response(204)
        self.send_header("Access-Control-Allow-Origin", self._allowed_origin())
        self.send_header("Vary", "Origin")
        self.send_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS")
        self.send_header("Access-Control-Allow-Headers", "Authorization, Content-Type")
        self.send_header("Access-Control-Max-Age", "300")
        self.send_header("Content-Length", "0")
        self.end_headers()

    def do_GET(self):
        if self.path == "/health":
            self._json(200, {"service": "litecloud-codespace-proxy", "upstream_configured": bool(valid_upstream(os.environ.get("LITECLOUD_WINDOWS_URL", "")))})
            return
        if self.path not in ("/api/games", "/api/status"):
            self._json(404, {"error": "route_not_found"})
            return
        self._relay()

    def do_POST(self):
        if self.path not in ("/api/input",) and not GAME_ROUTE.fullmatch(self.path):
            self._json(404, {"error": "route_not_found"})
            return
        self._relay()

    def _relay(self):
        upstream = valid_upstream(os.environ.get("LITECLOUD_WINDOWS_URL", ""))
        if not upstream:
            self._json(503, {"error": "configure_LITECLOUD_WINDOWS_URL_as_an_HTTPS_origin"})
            return
        authorization = self.headers.get("Authorization", "")
        if not authorization.startswith("Bearer ") or len(authorization) < 39 or len(authorization) > 519:
            self._json(401, {"error": "unauthorized"})
            return
        try:
            size = int(self.headers.get("Content-Length", "0"))
        except ValueError:
            self._json(400, {"error": "invalid_content_length"})
            return
        if size < 0 or size > MAX_BODY:
            self._json(413, {"error": "request_too_large"})
            return
        body = self.rfile.read(size) if size else None
        headers = {"Authorization": authorization, "Accept": "application/json"}
        if body is not None:
            headers["Content-Type"] = "application/json"
        request = Request(upstream + self.path, data=body, headers=headers, method=self.command)
        try:
            with build_opener(NoRedirect).open(request, timeout=10) as response:
                self._send(response.status, response.read(MAX_RESPONSE + 1), response.headers.get("Content-Type", "application/json"))
        except HTTPError as error:
            self._send(error.code, error.read(MAX_RESPONSE + 1), error.headers.get("Content-Type", "application/json"))
        except (URLError, TimeoutError, OSError):
            self._json(502, {"error": "windows_host_unavailable"})

    def log_message(self, fmt, *args):
        print(f"{self.client_address[0]} - {fmt % args}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8080)
    args = parser.parse_args()
    server = ThreadingHTTPServer((args.host, args.port), Handler)
    server.daemon_threads = True
    print(f"LiteCloud Codespaces proxy listening on {args.host}:{args.port}; forwarded port must remain private.")
    server.serve_forever()


if __name__ == "__main__":
    main()
