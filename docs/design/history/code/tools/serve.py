"""Local server with the two headers that browser threads require."""

import functools
import http.server
import pathlib
import sys

# Traces can arrive from anyone who has the shared URL, so both sizes are capped.
MAX_BODY = 16 * 1024
MAX_FILE = 20 * 1024 * 1024


class Handler(http.server.SimpleHTTPRequestHandler):
    def do_POST(self):
        length = self.headers.get("Content-Length", "")
        if self.path != "/trace" or not length.isdigit() or int(length) > MAX_BODY:
            self.send_error(400)
            return
        body = self.rfile.read(int(length)).replace(b"\r", b" ").replace(b"\n", b" ")
        log = pathlib.Path(self.directory).resolve().parent / "traces.jsonl"
        if not log.exists() or log.stat().st_size < MAX_FILE:
            with log.open("ab") as file:
                file.write(body + b"\n")
        self.send_response(204)
        self.end_headers()

    def list_directory(self, path):
        self.send_error(404)

    def end_headers(self):
        self.send_header("Cross-Origin-Opener-Policy", "same-origin")
        self.send_header("Cross-Origin-Embedder-Policy", "require-corp")
        self.send_header("Cache-Control", "no-store")
        super().end_headers()


if __name__ == "__main__":
    directory = sys.argv[1] if len(sys.argv) > 1 else "build/web"
    port = int(sys.argv[2]) if len(sys.argv) > 2 else 8080
    handler = functools.partial(Handler, directory=directory)
    http.server.ThreadingHTTPServer(("127.0.0.1", port), handler).serve_forever()
