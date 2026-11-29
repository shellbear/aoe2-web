#!/usr/bin/env python3
"""Builds the browser page and packs it as a folder for a web host (or to
drag onto Netlify), in one of three kinds:

    python3 tools/pack.py demo [--installer <Age2XTrial.exe>] [--source-url <address> [--source-icon <png>]]
    python3 tools/pack.py full [--game <your HD folder>] [--lean] [--fetch-game | --fetch-all]
    python3 tools/pack.py own
    python3 tools/pack.py all

demo   The free demo: the page, the stand-ins and the Conquerors trial's
       installer, unmodified, with its licence (about 48 MB). A first visit
       makes the demo in the player's browser: nothing to download or pick.
       Not for a commercial purpose (the trial's licence). The installer is
       --installer, or Age2XTrial.exe in the Downloads folder. --source-url
       gives the main menu a sign that opens the project's source code;
       --source-icon puts a PNG picture you give on it (the logo a host
       publishes for links to it, say) in place of the sign's code marks.
full   The full game, packed by somebody who has it: the page and the
       resources folder of your own copy of Age of Empires II HD (--game,
       or game/ here), about 1.8 GB. It plays at once, every civilization
       and map. The game's files are Microsoft's: this folder is for your
       own use, on this computer or a host only you reach. On a public
       address it would hand out the game. --lean leaves out what only the
       campaigns, the credits and the history pages read, and the music the
       browser build does not play yet (more than two thirds):
       random-map and other single games read none of it. A game reads a
       unit's picture when it first draws it, each a pause on a web host:
       --fetch-game has the page fetch, when a game begins, the pictures
       and sounds of its players' civilizations; --fetch-all every file of
       the pack, behind the running game (the whole pack for each visitor).
own    The full game from each player's own copy: the page alone (about
       10 MB). It asks for the player's Age of Empires II HD folder, keeps
       it in the browser and plays it. The site holds no game file, so it
       can be public.

The folders are build/site-demo, build/site-full and build/site-own (--out
names another; build/ is not in the repository, and a packed folder never
goes there). The page is built first (tools/build_web.py); --no-build packs
build/web as it is. tools/demo/make_site.py does the packing, and takes the
paths of the computer that built the page out of it.
"""

import argparse
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# The demo kind needs the stand-ins' script (tools/demo/make_standins.py): a
# copy of the tree without it (the public one) packs the two kinds that
# take a player's own game.
DEMO = os.path.exists(os.path.join(ROOT, "tools", "demo", "make_standins.py"))
KINDS = ("demo", "full", "own") if DEMO else ("full", "own")


def size_of(folder):
    total = count = 0
    for directory, _, names in os.walk(folder):
        for name in names:
            total += os.path.getsize(os.path.join(directory, name))
            count += 1
    return total, count


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("kind", choices=KINDS + ("all",))
    parser.add_argument("--installer", default=os.path.join(os.path.expanduser("~"), "Downloads", "Age2XTrial.exe"),
                        help="the trial's installer for the demo (default: Age2XTrial.exe in Downloads)")
    parser.add_argument("--game", default=os.path.join(ROOT, "game"),
                        help="your Age of Empires II HD folder for the full kind (default: game/ here)")
    parser.add_argument("--lean", action="store_true", help="the full kind without the campaigns', credits' and "
                                                            "history's own files")
    parser.add_argument("--fetch-all", action="store_true", help="the full kind: the page fetches every file "
                                                                 "behind the game")
    parser.add_argument("--fetch-game", action="store_true", help="the full kind: the page fetches what a game's "
                                                                  "civilizations use, when it begins")
    parser.add_argument("--installer-url", help="the demo kind: where the installer is hosted, when the site's host "
                                                "limits a file's size (the folder then does not hold it)")
    parser.add_argument("--source-url", help="the demo kind: the address of the source code, for a sign in the "
                                             "main menu")
    parser.add_argument("--source-icon", help="the demo kind, with --source-url: a PNG picture for the sign")
    parser.add_argument("--out", help="the folder to write (one kind only)")
    parser.add_argument("--no-build", action="store_true", help="pack build/web as it is")
    args = parser.parse_args()
    kinds = KINDS if args.kind == "all" else (args.kind,)
    if args.out and len(kinds) > 1:
        sys.exit("--out names one folder: pack one kind at a time")
    if "demo" in kinds and not os.path.isfile(args.installer):
        sys.exit("the demo needs the trial's installer: %s is not there (--installer <Age2XTrial.exe>)" % args.installer)
    if "full" in kinds and not os.path.isdir(args.game):
        sys.exit("the full kind needs your Age of Empires II HD folder: %s is not there (--game <folder>)" % args.game)
    if not args.no_build:
        subprocess.run([sys.executable, os.path.join(ROOT, "tools", "build_web.py")], cwd=ROOT, check=True,
                       stdout=subprocess.DEVNULL)
    site = os.path.join(ROOT, "tools", "demo", "make_site.py")
    options = {"demo": ["--installer", args.installer] + (["--source-url", args.source_url] if args.source_url else [])
                       + (["--source-icon", args.source_icon] if args.source_icon else [])
                       + (["--installer-url", args.installer_url] if args.installer_url else []),
               "own": ["--own"] + (["--source-url", args.source_url] if args.source_url else []),
               "full": ["--game", args.game] + (["--lean"] if args.lean else [])
                       + (["--fetch-all"] if args.fetch_all else [])
                       + (["--fetch-game"] if args.fetch_game else [])}
    for kind in kinds:
        out = args.out or os.path.join(ROOT, "build", "site-" + kind)
        made = subprocess.run([sys.executable, site, out] + options[kind], cwd=ROOT, stdout=subprocess.DEVNULL)
        if made.returncode:
            sys.exit("%s: not packed (the reason is above)" % kind)
        total, count = size_of(out)
        note = "  (your own game's files: not for a public address)" if kind == "full" else ""
        print("%s: %s (%d files, %.1f MB)%s" % (kind, os.path.relpath(out, ROOT), count, total / 1e6, note))


if __name__ == "__main__":
    main()
