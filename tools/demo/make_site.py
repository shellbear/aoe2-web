#!/usr/bin/env python3
"""Writes a static website of the browser demo (docs/web-assets.md), ready to
copy to any web host or to serve locally:

    python3 tools/demo/make_site.py <out> [--installer <Age2XTrial.exe> | --own | --game <HD folder> [--lean]]
    python3 -m http.server -d <out> 8000      (then http://localhost:8000/)

<out> gets build/web's page (index.html, index.js, index.wasm, demo/: run
tools/build_web.py first), the stand-ins (tools/demo/make_standins.py) as
resources/ with their files.json, and demo/site.json.

With --installer, the site also hosts the free Age of Empires II: The
Conquerors trial's installer, and a first visit makes the demo from it at
once (site.json's autoDemo): the player downloads or picks nothing. The
trial's licence (its EULAx.RTF) allows copies that are true and complete,
each with the EULA, and not for commercial purposes. So the installer is
copied byte for byte (checked against the known trial's SHA-256), its
EULA is written next to it and linked from the page, and nothing converted
from the trial is ever written here: the conversion runs in each player's
browser. Never host the site for a commercial purpose, and never commit
<out> (or the installer) to the repository.

Without --installer, the page asks the player for the installer (or their
own HD folder) as before.

With --own, the site is for the full game, from each player's own copy:
the page asks for the player's Age of Empires II HD folder, copies it into
the browser's storage and plays it; no demo, no installer, no stand-ins,
no game file of any kind on the site (site.json's ownOnly).

With --game, the site is the full game with the files of the packer's own
copy of Age of Empires II HD: the page and that copy's resources folder,
whole (about 1.8 GB), which the page reads as a local run does; nothing to
choose or add. The game's files are Microsoft's: such a folder is for the
owner's own use, on a computer or a host only they reach. On a public
address it would hand out the game.

With --lean, --game leaves out what only the campaigns, the credits and
the history pages read (LEAN_SKIP below: the campaigns' files, narration,
slides and map pictures, the credits' and the history's pictures, and the
music and streamed sounds the browser build does not play yet), more than
two thirds of the folder: random-map and other single games read none of it
(checked with the page's ?debug=missing log, docs/web-assets.md). The
campaign menu is then without the expansions' campaigns, and a start
fetches 31 MB for 62.

Every site gets demo/preload.json: the files a start and a game read, which
the page fetches several at a time behind a loading notice instead of one
by one behind a black canvas (platform/web/demo/preload.js; the lists are
platform/web/demo/preload-demo.json and preload-hd.json, recorded from
driven runs: Module.loadedFiles at the main menu and a minute into a game).

The page's code names its source files (__FILE__, for the game's logs) by
the paths of the computer that built it: the site's copy has the tree's
folder replaced, byte for byte and at the same length, by a neutral one, and
the script refuses to write a site in which the builder's home folder or
user name is still found.
"""

import argparse
import base64
import hashlib
import re
import json
import os
import shutil
import struct
import subprocess
import sys
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
PAGE = os.path.join(ROOT, "build", "web")
# The trial's installer as Microsoft published it (38,028,824 bytes).
TRIAL_SHA256 = "bea4e47e27bbb52953cad4517252e50ac2c8ac62336467af2021eab7468a5c9a"
INSTALLER = "Age2XTrial.exe"
EULA = "EULAx.RTF"
EULA_TEXT = "EULA.txt"
# A file every HD resources folder has (platform/web/demo/source.js's mark).
HD_MARK = "_common/dat/empires2_x1_p1.dat"
# What --lean leaves out of a game's resources folder (paths in lower case):
# files only the campaigns, the credits and the history pages read. The
# expansions' campaign files are among them (_packages/*/campaigns, 32 MB):
# the game reads each one whole at its start, only to list the campaigns,
# and they were half of the 62 MB a start fetched; it goes on without them
# (the campaign menu then lacks those campaigns). Not the original
# campaigns' (_common/drs/retail-campaigns, 11 MB): without that folder the
# game stops at its start ("Storage Point #12 ... does not exist"), and
# without its files too ("File not found: ...\\kings\\cam1.cpn").
LEAN_SKIP = [re.compile(pattern) for pattern in (
    r"^en/sound/scenario/",                                     # the campaigns' narration and scenario sounds
    r"^_packages/[^/]+/sounds/en/",                             # the expansions' campaigns' narration
    r"^_packages/[^/]+/textures/(slide[-_]images|backgrounds)/",  # their slides and map pictures
    r"^_packages/[^/]+/campaigns/",                             # the expansions' campaign files
    # The music and the other streamed sounds (the menus' and the end's
    # tunes, the civilizations' themes; 264 MB of MP3): the browser build
    # plays no streamed sound yet (platform/web/deferred.cpp, "deferred:
    # music") and opens none of these; the page makes their folders, empty,
    # which the game stops without (platform/web/files.cpp). To put back
    # when the music is written.
    r"^_common/sound/(music|stream|civ)/",
    # The campaign menu's pictures as their artists' Photoshop files (49 MB).
    r"^_common/textures/.*\.psd$",
    # The campaign menus' and maps' pictures, the credits', the history's.
    r"^_common/slp/(parch\d+|x?credits\d*(_32)?|hist_picx?_32|scr_hist(_32)?|fe_camp_intro"
    r"|x?camdlg\d|(x|f|fe)?cam\d*(bg)?(_32)?)\.(slp|sin)$",
)]

# The installer's EULA, unpacked by the page's own code (platform/web/demo/unpack.js).
EULA_SCRIPT = """
import fs from "node:fs";
import { pathToFileURL } from "node:url";
const { unpack } = await import(pathToFileURL(process.argv[1]).href);
const files = unpack(fs.readFileSync(process.argv[2]));
for (const [name, bytes] of files)
  if (name.toLowerCase() === "%s") { fs.writeFileSync(process.argv[3], bytes); process.exit(0); }
console.error("no %s in the installer"); process.exit(1);
""" % (EULA.lower(), EULA)


def rtf_text(rtf):
    """The plain text of a simple RTF file (the EULA's: no pictures or tables)."""
    text = re.sub(r"\\'([0-9a-fA-F]{2})", lambda m: bytes([int(m.group(1), 16)]).decode("cp1252"), rtf)
    text = re.sub(r"\\(par|line)\b ?", "\n", text)
    text = re.sub(r"\\tab\b ?", "\t", text)
    # Header groups (fonts, colours, styles, info) carry no text.
    text = re.sub(r"\{\\(\*|fonttbl|colortbl|stylesheet|info)[^{}]*(\{[^{}]*\}[^{}]*)*\}", "", text)
    text = re.sub(r"\\[a-zA-Z]+-?\d* ?", "", text)
    text = text.replace("{", "").replace("}", "")
    lines = [line.strip() for line in text.splitlines()]
    return re.sub(r"\n{3,}", "\n\n", "\n".join(lines)).strip() + "\n"


# The most a picture given for the source code's sign may measure: the
# board's inside (58x44, menuart.js's SOURCE_SIGN) less a margin.
SOURCE_ICON = (46, 36)


def read_png(path):
    """(width, height, RGBA bytes) of a PNG file: 8 bits a channel, not
    interlaced; grey, grey with alpha, colour, colour with alpha or a
    palette."""
    with open(path, "rb") as f:
        data = f.read()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        sys.exit("%s is not a PNG file" % path)
    at, chunks, palette, alpha = 8, [], None, None
    while at < len(data):
        length, kind = struct.unpack(">I4s", data[at:at + 8])
        body = data[at + 8:at + 8 + length]
        if kind == b"IHDR":
            width, height, depth, colour, _, _, interlace = struct.unpack(">IIBBBBB", body)
        elif kind == b"PLTE":
            palette = body
        elif kind == b"tRNS":
            alpha = body
        elif kind == b"IDAT":
            chunks.append(body)
        at += 12 + length
    if depth != 8 or interlace:
        sys.exit("%s: only PNG pictures of 8 bits a channel, not interlaced, are read" % path)
    channels = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}[colour]
    raw, stride = zlib.decompress(b"".join(chunks)), width * channels
    rows, previous = [], bytearray(stride)
    for y in range(height):
        kind = raw[y * (stride + 1)]
        row = bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for i in range(stride):
            left = row[i - channels] if i >= channels else 0
            up, corner = previous[i], previous[i - channels] if i >= channels else 0
            if kind == 1:
                row[i] = (row[i] + left) & 255
            elif kind == 2:
                row[i] = (row[i] + up) & 255
            elif kind == 3:
                row[i] = (row[i] + (left + up) // 2) & 255
            elif kind == 4:
                p = left + up - corner
                nearest = min((abs(p - left), 0, left), (abs(p - up), 1, up), (abs(p - corner), 2, corner))[2]
                row[i] = (row[i] + nearest) & 255
        rows.append(row)
        previous = row
    out = bytearray()
    for row in rows:
        for x in range(width):
            p = row[x * channels:(x + 1) * channels]
            if colour == 0:
                out += bytes((p[0], p[0], p[0], 255))
            elif colour == 2:
                out += bytes((p[0], p[1], p[2], 255))
            elif colour == 3:
                out += palette[3 * p[0]:3 * p[0] + 3] + bytes((alpha[p[0]] if alpha and p[0] < len(alpha) else 255,))
            elif colour == 4:
                out += bytes((p[0], p[0], p[0], p[1]))
            else:
                out += p
    return width, height, bytes(out)


def fit_icon(width, height, pixels, most_wide, most_high):
    """The picture no larger than the given size, its shape kept, by the
    nearest pixels; a clear margin around it (a logo's "clear space") is cut
    off first, so that the picture itself fills the board."""
    rows = [y for y in range(height) if any(pixels[4 * (y * width + x) + 3] >= 128 for x in range(width))]
    columns = [x for x in range(width) if any(pixels[4 * (y * width + x) + 3] >= 128 for y in range(height))]
    if rows and columns and (len(rows) < height or len(columns) < width):
        x0, x1, y0, y1 = columns[0], columns[-1] + 1, rows[0], rows[-1] + 1
        pixels = b"".join(pixels[4 * (y * width + x0):4 * (y * width + x1)] for y in range(y0, y1))
        width, height = x1 - x0, y1 - y0
    scale = min(most_wide / width, most_high / height, 1.0)
    new_wide, new_high = max(1, round(width * scale)), max(1, round(height * scale))
    out = bytearray()
    for y in range(new_high):
        sy = min(height - 1, int((y + 0.5) * height / new_high))
        for x in range(new_wide):
            sx = min(width - 1, int((x + 0.5) * width / new_wide))
            out += pixels[4 * (sy * width + sx):4 * (sy * width + sx) + 4]
    return new_wide, new_high, bytes(out)


def copy_tree(source, target):
    """A folder copied whole: on a Mac as clones (cp -c: no time or room
    taken until a copy is changed), else file by file."""
    if sys.platform == "darwin" and subprocess.run(["cp", "-cR", source, target], stderr=subprocess.DEVNULL).returncode == 0:
        return
    shutil.rmtree(target, ignore_errors=True)
    shutil.copytree(source, target)


def neutral_root(root):
    """A path as long as the tree's folder that names no one."""
    name = b"/aoe-2-decompiled"
    return name + b"/" * (len(root) - len(name)) if len(root) >= len(name) else b"/" * len(root)


def scrub(out, given=()):
    """The tree's folder taken out of the page's code (same length: the
    wasm's data keeps its offsets), then every file checked for the home
    folder and the user's name. The installer and its EULA are Microsoft's,
    copied as they are, and so is a game's resources folder (--game).
    `given` are texts the packer put in on purpose (the source's address,
    which may well hold the same name as the computer's user): they are
    left out of the check."""
    root = ROOT.encode()
    for name in ("index.wasm", "index.js", "index.html"):
        path = os.path.join(out, name)
        with open(path, "rb") as f:
            data = f.read()
        if root in data:
            with open(path, "wb") as f:
                f.write(data.replace(root, neutral_root(root)))
    home = os.path.expanduser("~")
    private = [home.encode(), os.path.basename(home).encode()]
    game_files = os.path.isfile(os.path.join(out, "resources", *HD_MARK.split("/")))
    for directory, folders, names in os.walk(out):
        if game_files and directory == out and "resources" in folders:
            folders.remove("resources")
        for name in names:
            if name in (INSTALLER, EULA, EULA_TEXT):
                continue
            with open(os.path.join(directory, name), "rb") as f:
                data = f.read()
            for text in given:
                data = data.replace(text.encode(), b"")
            if any(p and p in data for p in private):
                sys.exit("%s still names this computer's user or home folder: not a site to publish"
                         % os.path.join(directory, name))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("out")
    parser.add_argument("--installer", help="the trial's Age2XTrial.exe, hosted unmodified")
    parser.add_argument("--installer-url", help="with --installer: where the installer is hosted instead (a host "
                                                "whose files are limited in size keeps it elsewhere, whole and "
                                                "unmodified, next to its EULA); the folder then does not hold it")
    parser.add_argument("--own", action="store_true", help="a site for each player's own game: it asks for their folder")
    parser.add_argument("--source-url", help="where the site's source code is: the line under the game gets a "
                                             "link to it, and the demo's main menu a sign that opens it")
    parser.add_argument("--source-icon", help="with --source-url: a PNG picture of your own choosing for the sign "
                                              "(a host's published logo, say), in place of the code marks")
    parser.add_argument("--game", help="an Age of Empires II HD folder (or its resources folder): the full game, "
                                       "with that copy's files; for the owner's own use")
    parser.add_argument("--lean", action="store_true", help="with --game: without the campaigns', credits' and "
                                                            "history's own files")
    parser.add_argument("--fetch-all", action="store_true", help="with --game: the page fetches every file behind "
                                                                 "the running game, so no read waits in a game")
    parser.add_argument("--fetch-game", action="store_true", help="with --game: the page fetches, when a game "
                                                                  "begins, the pictures and sounds of its players' "
                                                                  "civilizations")
    args = parser.parse_args()
    if (args.lean or args.fetch_all or args.fetch_game) and not args.game:
        sys.exit("--lean, --fetch-all and --fetch-game go with --game")
    if sum(1 for chosen in (args.own, args.installer, args.game) if chosen) > 1:
        sys.exit("one of --installer, --own and --game")
    game = None
    if args.game:
        game = args.game if os.path.isfile(os.path.join(args.game, *HD_MARK.split("/"))) else os.path.join(args.game, "resources")
        if not os.path.isfile(os.path.join(game, *HD_MARK.split("/"))):
            sys.exit("%s is not Age of Empires II HD's folder (no resources/%s)" % (args.game, HD_MARK))

    for name in ("index.html", "index.js", "index.wasm", "demo"):
        if not os.path.exists(os.path.join(PAGE, name)):
            sys.exit("build/web/%s is missing: run python3 tools/build_web.py first" % name)
    if args.installer:
        with open(args.installer, "rb") as f:
            digest = hashlib.sha256(f.read()).hexdigest()
        if digest != TRIAL_SHA256:
            sys.exit("%s is not the trial's installer as published (SHA-256 %s): only a true and "
                     "complete copy may be hosted" % (args.installer, digest))

    out = args.out
    if os.path.exists(out):
        if not os.path.isfile(os.path.join(out, "index.wasm")):
            sys.exit("%s exists and is not a site this script wrote: give a new folder" % out)
        shutil.rmtree(out)
    os.makedirs(out)
    for name in ("index.html", "index.js", "index.wasm"):
        shutil.copy2(os.path.join(PAGE, name), out)
    shutil.copytree(os.path.join(PAGE, "demo"), os.path.join(out, "demo"))

    resources = os.path.join(out, "resources")
    left_out = 0
    if game:
        copy_tree(game, resources)
        if args.lean:
            for directory, _, names in os.walk(resources):
                for name in names:
                    full = os.path.join(directory, name)
                    path = os.path.relpath(full, resources).replace(os.sep, "/").lower()
                    if any(pattern.search(path) for pattern in LEAN_SKIP):
                        left_out += os.path.getsize(full)
                        os.remove(full)
    elif not args.own:
        subprocess.run([sys.executable, os.path.join(ROOT, "tools", "demo", "make_standins.py"), resources],
                       check=True, stdout=subprocess.DEVNULL)
    files = []
    for directory, _, names in os.walk(resources):
        for name in names:
            full = os.path.join(directory, name)
            files.append([os.path.relpath(full, resources).replace(os.sep, "/"), os.path.getsize(full)])
    with open(os.path.join(out, "files.json"), "w") as f:
        json.dump({"files": sorted(files)}, f, separators=(",", ":"))

    # The game's own files: the page reads them as a local run does, with
    # nothing to choose.
    site = {"chooser": not game}
    if args.lean:
        site["noCampaigns"] = True      # the main menu's campaign button is hidden
    if args.own:
        site["ownOnly"] = True
    if args.installer_url and not args.installer:
        sys.exit("--installer-url goes with --installer (the same file, for its licence's text)")
    if args.installer:
        if not args.installer_url:
            shutil.copyfile(args.installer, os.path.join(out, "demo", INSTALLER))
        subprocess.run(["node", "--input-type=module", "-e", EULA_SCRIPT,
                        os.path.join(ROOT, "platform", "web", "demo", "unpack.js"),
                        args.installer, os.path.join(out, "demo", EULA)], check=True)
        # A readable copy for the page's link (a browser shows RTF as markup).
        with open(os.path.join(out, "demo", EULA), encoding="cp1252") as f:
            eula = rtf_text(f.read())
        with open(os.path.join(out, "demo", EULA_TEXT), "w", encoding="utf-8") as f:
            f.write(eula)
        site.update({"autoDemo": True, "installerUrl": args.installer_url or "demo/" + INSTALLER,
                     "eulaUrl": "demo/" + EULA_TEXT, "installerHosted": True})
    if args.source_icon and not args.source_url:
        sys.exit("--source-icon goes with --source-url")
    if args.source_url:
        site["sourceUrl"] = args.source_url
    if args.source_icon:
        # The picture as the sign takes it: made to fit the board's inside
        # (SOURCE_ICON, nearest pixels, so it comes out in blocks as the
        # menu's old art is), its pixels as they are. The page reads it when
        # it makes the demo (platform/web/demo/source.js, menuart.js).
        width, height, pixels = fit_icon(*read_png(args.source_icon), *SOURCE_ICON)
        icon = {"width": width, "height": height, "rgba": base64.b64encode(pixels).decode()}
        with open(os.path.join(out, "demo", "source-icon.json"), "w") as f:
            json.dump(icon, f)
        site["sourceIcon"] = "demo/source-icon.json?v=" + hashlib.sha256(pixels).hexdigest()[:8]
    site["resources"] = hashlib.sha256(json.dumps(sorted(files)).encode()).hexdigest()[:12]
    with open(os.path.join(out, "demo", "site.json"), "w") as f:
        json.dump(site, f, indent=1)
    # What the page fetches ahead of the game (platform/web/demo/preload.js):
    # the files a start and a game read, as recorded from the demo or from
    # the HD game (the lists next to preload.js).
    with open(os.path.join(ROOT, "platform", "web", "demo", "preload-demo.json" if args.installer else "preload-hd.json")) as f:
        ahead = json.load(f)
    # The resources kept by the browser: a later visit reads them from its
    # cache with no request (Netlify's _headers; a host that does not read
    # the file answers as before). Their addresses carry the version
    # written into site.json above (?v=), a digest of the files' list: a
    # browser that kept one pack's files does not take them for another
    # pack's at the same address (a demo put where a full game was got the
    # game's own files for its stand-ins, and stopped: file system error 35).
    with open(os.path.join(out, "_headers"), "w") as f:
        f.write("/resources/*\n  Cache-Control: public, max-age=31536000, immutable\n")
    if game:
        # Only what this copy holds (a lean one holds less).
        held = {path.lower() for path, _ in files}
        ahead = {name: [path for path in paths if path.lower() in held] for name, paths in ahead.items()}
        if args.fetch_game:
            ahead["game"] = True    # what a game's players' civilizations use, when it begins (prefetch.cpp)
        if args.fetch_all:
            ahead["all"] = True     # then every other file, behind the game (preload.js)
    with open(os.path.join(out, "demo", "preload.json"), "w") as f:
        json.dump(ahead, f, separators=(",", ":"))
    # A path the site does not have is answered as not found: a host that
    # has no such page answers with the front page instead (Cloudflare
    # Pages), and the page would take that for a file.
    with open(os.path.join(out, "404.html"), "w") as f:
        f.write("<!doctype html><meta charset=\"utf-8\"><title>Not found</title><p>Not found.</p>\n")
    scrub(out, [text for text in (args.source_url, args.installer_url) if text])
    if game:
        print("wrote %s: the page and the game's %d files%s, for your own use (not a public address)"
              % (out, len(files), " (%d MB of campaign, credits and history files left out)" % (left_out // 1000000)
                 if args.lean else ""))
    elif args.own:
        print("wrote %s: the page for the player's own game, no game file" % out)
    else:
        print("wrote %s: the page, %d stand-in files%s" % (out, len(files),
              ", the trial's installer and its EULA" if args.installer else ""))


if __name__ == "__main__":
    main()
