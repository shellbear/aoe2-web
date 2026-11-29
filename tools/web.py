#!/usr/bin/env python3
"""The one command for the browser build:

    python3 tools/web.py build                 builds the page into build/web/
    python3 tools/web.py serve [port]          serves it on http://127.0.0.1:8000/
    python3 tools/web.py pack <kind> [...]     a folder for a web host (build/site-<kind>)

build needs Emscripten and, linked or copied here as game/, your own copy of
the game (the folder with "AoK HD.exe" and resources/). serve plays that
build with game/'s files. pack's kinds are demo, full, own and all:
`python3 tools/web.py pack --help` describes them and their options.

Each word runs the script of that name next to this one (build_web.py,
serve.py, pack.py), with the rest of the line passed on.
"""

import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPTS = {"build": "build_web.py", "serve": "serve.py", "pack": "pack.py"}


def main():
    if len(sys.argv) < 2 or sys.argv[1] not in SCRIPTS:
        sys.exit(__doc__)
    sys.exit(subprocess.run([sys.executable, os.path.join(HERE, SCRIPTS[sys.argv[1]])] + sys.argv[2:]).returncode)


if __name__ == "__main__":
    main()
