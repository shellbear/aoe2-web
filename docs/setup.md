# Setting up

There is no native build: the game runs in a web browser, built with
Emscripten.

## What you need

| | |
|---|---|
| Python | 3.9 or newer |
| Emscripten | 6.0 or 7.0 (the build uses `-sJSPI` and `-fwasm-exceptions`; a distribution's package is often too old: take [emsdk](https://emscripten.org/docs/getting_started/downloads.html)) |
| Node.js | 22 or newer, on the PATH |
| A browser | Chrome, Edge or Firefox, recent |
| The game | your own copy of *Age of Empires II HD*, version 5.8, bought on [Steam](https://store.steampowered.com/app/221380/) |

macOS: `brew install python emscripten node`. Linux and Windows: install
emsdk as its page says, then `emsdk install latest && emsdk activate latest`.

## The game's files

Link or copy your game's folder (the one that holds `AoK HD.exe` and
`resources/`) here as `game/`:

    ln -s "<your Steam library>/steamapps/common/Age2HD" game

Nothing in it is changed. The build reads `game/AoK HD.exe` for the starting
values of some of the program's tables, which this repository does not
hold, and the page reads `game/resources/`. `game/` is in `.gitignore`:
never commit it.

## Build and play

    python3 tools/web.py build          # some minutes the first time
    python3 tools/web.py serve          # then open http://127.0.0.1:8000/

`EM_CACHE=<folder>` moves Emscripten's cache when its own place cannot be
written.

## A folder for a web host

    python3 tools/web.py pack own            # the page alone
    python3 tools/web.py pack full --lean    # the page and your own game's files

- `own` holds no game file. The page asks each player for their own game
  folder, copies it into their browser's storage and plays it from there.
  This is the kind for a public address.
- `full` copies your own game's files next to the page, so that it plays at
  once. It is for you alone: your own computer, or a host only you reach.
  `--lean` leaves out what only the campaigns, the credits and the history
  pages read, and the music, which the browser build does not play yet.
  `--fetch-game` has the page fetch, when a game begins, the pictures and
  sounds of the players' civilizations, so that the game does not wait for
  them one by one.

A packed folder is a plain static site: any static host serves it. On
Netlify its `_headers` file lets browsers keep the game's files between
visits.
