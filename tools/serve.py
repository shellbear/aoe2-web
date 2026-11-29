#!/usr/bin/env python3
"""Serves the browser build on http://127.0.0.1:8000/.

    python3 tools/serve.py [port]
    GAME_RESOURCES=<your HD folder>/resources python3 tools/serve.py [port]

GAME_RESOURCES serves another copy of the game's resources folder in place
of game/resources (files.json is then made from it on each request), and
GAME_OVERLAY a folder whose files are served in place of the resources' own
of the same path, ignoring case (docs/web-assets.md: a trial's files over a
stand-in tree); files only in the overlay are listed too.

The page is build/web/ (tools/build_web.py); the game's data files are served
under /resources/ from game/resources/, where the browser build reads them
(platform/web/files.cpp fetches each file the first time the game opens
one). Serves byte ranges, and sends the headers that let a page use shared
memory (cross-origin isolation), for when the game moves to threads.
"""

import http.server
import os
import sys
import urllib.parse

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# The page: build/web, or another build of it (build/web-explore) named by
# the environment variable PAGE.
PAGE = os.environ.get("PAGE") or os.path.join(ROOT, "build", "web")
# The real path: game/ may be a link (the units' trees link the repository's).
RESOURCES = os.path.realpath(os.environ.get("GAME_RESOURCES") or os.path.join(ROOT, "game", "resources"))
OVERLAY = os.path.realpath(os.environ["GAME_OVERLAY"]) if os.environ.get("GAME_OVERLAY") else None
# files.json made here (not build/web's) when the data is not game/resources.
DYNAMIC = bool(os.environ.get("GAME_RESOURCES") or OVERLAY)


def tree_files(top):
    """Every file under top: {its path in lower case: (path with /, size, full path)}."""
    found = {}
    for directory, _, names in os.walk(top):
        for name in names:
            full = os.path.join(directory, name)
            rel = os.path.relpath(full, top).replace(os.sep, "/")
            found[rel.lower()] = (rel, os.path.getsize(full), full)
    return found


def data_files():
    files = tree_files(RESOURCES)
    if OVERLAY:
        for key, (rel, size, full) in tree_files(OVERLAY).items():
            files[key] = (files[key][0] if key in files else rel, size, full)
    return files


def manifest():
    import json
    return json.dumps({"files": sorted([rel, size] for rel, size, _ in data_files().values())},
                      separators=(",", ":")).encode()


class Handler(http.server.SimpleHTTPRequestHandler):
    # Set here, not left to the host's tables: Windows' registry may call a
    # .js file text/plain, and a browser only compiles a .wasm file streamed
    # as application/wasm.
    extensions_map = {**http.server.SimpleHTTPRequestHandler.extensions_map,
                      ".wasm": "application/wasm", ".js": "text/javascript", ".mjs": "text/javascript",
                      ".json": "application/json", ".html": "text/html", ".css": "text/css"}

    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=PAGE, **kwargs)

    def translate_path(self, path):
        clean = path.split("?", 1)[0].split("#", 1)[0]
        if clean.startswith("/resources/"):
            relative = urllib.parse.unquote(clean[len("/resources/"):])
            if OVERLAY:
                hit = Handler._overlay.get(relative.lower())
                if hit:
                    return hit[2]
            full = os.path.realpath(os.path.join(RESOURCES, relative))
            if full == RESOURCES or full.startswith(RESOURCES + os.sep):
                return full
            return os.path.join(RESOURCES, ".not-found")    # outside: not found
        return super().translate_path(path)

    def end_headers(self):
        self.send_header("Cross-Origin-Opener-Policy", "same-origin")
        self.send_header("Cross-Origin-Embedder-Policy", "require-corp")
        self.send_header("Cache-Control", "no-cache")
        self.send_header("Accept-Ranges", "bytes")
        super().end_headers()

    def send_head(self):
        """A file, or the part a Range header asks for."""
        if DYNAMIC and self.path.split("?", 1)[0] == "/files.json":
            body = manifest()
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.range_left = None
            import io
            return io.BytesIO(body)
        spec = self.headers.get("Range")
        path = self.translate_path(self.path)
        if spec is None or not spec.startswith("bytes=") or not os.path.isfile(path):
            return super().send_head()
        size = os.path.getsize(path)
        start, _, end = spec[len("bytes="):].partition("-")
        try:
            first = int(start) if start else max(0, size - int(end))
            last = min(int(end), size - 1) if start and end else size - 1
        except ValueError:
            return super().send_head()
        if first > last or first >= size:
            self.send_error(416, "Requested range not satisfiable")
            return None
        f = open(path, "rb")
        f.seek(first)
        self.send_response(206)
        self.send_header("Content-Type", self.guess_type(path))
        self.send_header("Content-Range", f"bytes {first}-{last}/{size}")
        self.send_header("Content-Length", str(last - first + 1))
        self.end_headers()
        self.range_left = last - first + 1
        return f

    def copyfile(self, source, outputfile):
        left = getattr(self, "range_left", None)
        if left is None:
            return super().copyfile(source, outputfile)
        while left > 0:
            block = source.read(min(left, 1 << 20))
            if not block:
                break
            outputfile.write(block)
            left -= len(block)
        self.range_left = None


def main():
    port = int(sys.argv[1]) if len(sys.argv) > 1 else 8000
    if OVERLAY:
        Handler._overlay = tree_files(OVERLAY)
    server = http.server.ThreadingHTTPServer(("127.0.0.1", port), Handler)
    print(f"serving http://127.0.0.1:{port}/ (page: {os.path.relpath(PAGE, ROOT)}, "
          f"data: {RESOURCES}{', overlay: ' + OVERLAY if OVERLAY else ''})")
    server.serve_forever()


if __name__ == "__main__":
    main()
