#!/usr/bin/env python3
"""Builds the reconstructed game for the browser, with Emscripten.

usage: build_web.py [--run | --explore] [--exclude=<path>,...] [--only=<path>,...]

Compiles every source file under src/ and platform/web/ and links them into
build/web/: index.html, index.js and index.wasm. --run then runs the result
under Node and prints what it printed. --exclude leaves out the source files
whose path contains one of the given texts (a file someone is still writing);
--only keeps, of the files under src/, only those whose path contains one of
the given texts (the platform's files are always built).

--explore builds a second program into build/web-explore/ in which every
function that is not reconstructed yet does nothing and returns zero instead
of stopping the program, runs it under Node, and lists the missing functions
the run reached, in the order it first reached them. The run goes on past
each one as far as it can (a zero where the game expected something real
ends it sooner or later), so the list is the work in front of the program, in
order, in pieces that can be done side by side. The first entry is the same
stop a normal run reports; later entries are reached only with the earlier
ones doing nothing, so the further down, the more of a guess.

Code that is not reconstructed yet is reached through its placeholder,
FUN_<address> or DAT_<address> (src/Decomp/Placeholders.h):
  - a placeholder function is left undefined; calling it stops the program
    with "missing function: ...FUN_<address>...", which names the next
    function to reconstruct on the way the program actually runs
  - a placeholder global is defined here, in build/web/gen/placeholder_data.cpp,
    with the contents it starts with: the executable's initial value for a
    number or an array of numbers, read from its file, and zero otherwise,
    which is right for the ones in the executable's zero-filled data. One the
    executable gives contents that cannot be copied (a class, a pointer, an
    absolute address) is reported, since those contents are still missing

Serve build/web/ over HTTP to run it in a browser: `python3 tools/serve.py`,
then open http://127.0.0.1:8000.

Runs on macOS, Linux and Windows (docs/setup.md): em++, emcc and node are
found on the PATH (em++.bat and emcc.bat on Windows). Without the executable
(game/AoK HD.exe) it still compiles and links, but every placeholder global
starts as zero, so the result is a compile check, not a game.
"""

import json
import math
import os
import re
import shutil
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pe import ROOT, Image, binary_path  # noqa: E402

OUT = os.path.join(ROOT, "build", "web")
SOURCES = [os.path.join(ROOT, "src"), os.path.join(ROOT, "platform", "web")]
INCLUDES = [os.path.join(ROOT, "platform", "web", "include"), os.path.join(ROOT, "platform", "include"),
            os.path.join(ROOT, "src")]
# -ftrivial-auto-var-init=zero: the original was built with /sdl, which zeroes
# objects before their constructors run; zeroing every local does the same
# for the stack (platform/web/runtime.cpp does it for new).
COMPILE_FLAGS = ["-std=c++14", "-fms-extensions", "-fwasm-exceptions", "-O1", "-g2", "-ftrivial-auto-var-init=zero",
                 "-include", os.path.join(ROOT, "platform", "web", "include", "msvc.h"),
                 "-Wno-ignored-attributes", "-Wno-microsoft-cast", "-Wno-unused-value"]
LINK_FLAGS = ["-fwasm-exceptions", "-sERROR_ON_UNDEFINED_SYMBOLS=0", "-sALLOW_MEMORY_GROWTH=1",
              "-sEXIT_RUNTIME=1", "-sASSERTIONS=1", "-sENVIRONMENT=web,node", "--profiling-funcs",
              "-Wl,--wrap=fopen",
              # The float mathematical functions as the executable's C
              # runtime has them: the double one, rounded (platform/web/crt.cpp).
              *("-Wl,--wrap=%sf" % name for name in ("sin", "cos", "tan", "asin", "acos", "atan", "atan2", "sinh",
                                                     "cosh", "tanh", "exp", "log", "log10", "pow")),
              # The saved games' store (platform/web/files.cpp).
              "-lidbfs.js",
              # The game gives the page its turn in PeekMessageW
              # (platform/web/window.cpp), which pauses the program with
              # JavaScript Promise Integration: the browser keeps the paused
              # program's stack, whatever called PeekMessageW (the main loop,
              # or a window procedure or virtual function that pumps messages
              # itself). Node needs --experimental-wasm-jspi for it.
              "-sJSPI=1",
              # The executable's stack: 1 MB reserved (its PE header), which
              # the random map's script controller, a local of
              # TRIBE_Map::generateRandomMap, needs more than Emscripten's
              # default 64 KB of.
              "-sSTACK_SIZE=1048576",
              # Direct3D's drawing (platform/web/d3d9.cpp) is WebGL 2 in
              # webgl.js; D3DX reads image files with Emscripten's stb_image.
              "--js-library", os.path.join(ROOT, "platform", "web", "webgl.js"), "-sSTB_IMAGE=1",
              "--shell-file", os.path.join(ROOT, "platform", "web", "shell.html")]
NODE_FLAGS = ["--experimental-wasm-jspi"]
# `extern <type> DAT_<address>[<size>];` in any header under src/.
PLACEHOLDER_DATA = re.compile(r"^extern\s+(.+?\bDAT_([0-9a-f]{8})(?:\[\w*\])?)\s*;", re.M)
# A definition of one at the top level of a source (not `extern`).
DATA_DEFINITION = re.compile(r"^(?!extern\b)[A-Za-z_][\w:<>,\s\*&]*[\s\*&]DAT_([0-9a-f]{8})\b[^;\n]*;", re.M)


def program(name):
    """A program on the PATH by its full path: on Windows that finds em++.bat
    and emcc.bat, which subprocess does not look for by the bare name."""
    return shutil.which(name) or name


def read_text(path):
    # The sources are UTF-8 whatever the host's own encoding (Windows').
    with open(path, encoding="utf-8", errors="replace") as f:
        return f.read()


def sources():
    # In the order of their paths, directories too: the link keeps it, and it
    # is the order the static objects are made in, which must be the
    # original's where one's constructor uses another (engine/ before game/).
    for top in SOURCES:
        for directory, subdirectories, files in os.walk(top):
            subdirectories.sort()
            for name in sorted(files):
                if name.endswith(".cpp"):
                    yield os.path.join(directory, name)


# The C types a placeholder's initial value can be written for, with their
# sizes and how their bytes read (struct's codes; the browser is little-endian
# and 32-bit, as the executable is).
SCALAR_TYPES = {
    "char": (1, "b"), "signed char": (1, "b"), "unsigned char": (1, "B"), "BYTE": (1, "B"),
    "bool": (1, "?"), "short": (2, "h"), "unsigned short": (2, "H"), "WORD": (2, "H"),
    "int": (4, "i"), "signed int": (4, "i"), "long": (4, "i"), "unsigned int": (4, "I"),
    "unsigned": (4, "I"), "unsigned long": (4, "I"), "DWORD": (4, "I"), "float": (4, "f"),
    "double": (8, "d"), "long long": (8, "q"), "__int64": (8, "q"), "unsigned long long": (8, "Q"),
}
DECLARATION = re.compile(r"^(?:(?:static|const|volatile)\s+)*(.+?)\s*\bDAT_[0-9a-f]{8}\s*(?:\[(\w+)\])?$")


def initial_value(image, declaration, address):
    """The executable's initial value of a placeholder global, as the text of a
    C++ initialiser (a list of the elements' values), or (None, why it is left
    zero) when there is no value to give or it cannot be written: storage the
    file does not hold (zero anyway), a type whose size and layout this does
    not know (a class, a pointer), or an absolute address (relocated, so its
    number is no use in the browser). No image (no executable): no value."""
    if image is None:
        return None, None
    at = int(address, 16)
    section = image.section_of(at)
    if section is None or at >= section.start + section.file_size:
        return None, None
    match = DECLARATION.match(" ".join(declaration.split()))
    if not match or match.group(1) not in SCALAR_TYPES:
        return None, "a type whose layout is not known here"
    size, code = SCALAR_TYPES[match.group(1)]
    count = 1
    if match.group(2) is not None:
        try:
            count = int(match.group(2), 0)
        except ValueError:
            return None, "an array whose size is not a number"
    end = at + size * count
    if image.relocations_in(at, end):
        return None, "it holds an address"
    filed = max(0, min(end, section.start + section.file_size) - at)
    data = image.read(at, filed) + bytes(size * count - filed)
    if not any(data):
        return None, None
    values = struct.unpack("<" + code * count, data)
    if code == "?" and any(b > 1 for b in data):
        return None, "a bool that holds another number"
    texts = []
    for value in values:
        if code == "f":
            if not math.isfinite(value):
                return None, "a float that is not finite"
            texts.append(repr(struct.unpack("<f", struct.pack("<f", value))[0]) + "f")
        elif code == "d":
            if not math.isfinite(value):
                return None, "a double that is not finite"
            texts.append(repr(value))
        elif code == "?":
            texts.append("true" if value else "false")
        elif code in "IQ":
            texts.append(f"{value}u" + ("ll" if code == "Q" else ""))
        elif code == "q":
            texts.append(f"{value}ll" if value != -2 ** 63 else "(-9223372036854775807ll - 1)")
        elif code == "i" and value == -2 ** 31:
            texts.append("(-2147483647 - 1)")
        else:
            texts.append(str(value))
    return (texts[0] if match.group(2) is None else "{" + ", ".join(texts) + "}"), None


def renamed_globals():
    """{new name: DAT_<address>} of the globals that were named after their
    addresses and now have real names (decomp/renames.tsv's lines of class `-`): such a global is still
    made here from its address when no source defines it."""
    names = {}
    path = os.path.join(ROOT, "decomp", "renames.tsv")
    if os.path.exists(path):
        for line in read_text(path).split("\n"):
            parts = line.split("\t")
            if len(parts) >= 3 and parts[0] == "-" and re.fullmatch(r"DAT_[0-9a-f]{8}", parts[1]):
                names[parts[2]] = parts[1]
    return names


def placeholder_data():
    """Writes the definitions of the placeholder globals that the headers
    under src/ declare and no source defines, with the executable's initial
    values where it has some; returns the file."""
    # A renamed placeholder global is read under its DAT_ name (the regular
    # expressions and the address come from it) and written under its new one.
    renamed = renamed_globals()
    by_placeholder = {old: new for new, old in renamed.items()}
    to_old = re.compile(r"\b(" + "|".join(map(re.escape, sorted(renamed, key=len, reverse=True))) + r")\b") \
        if renamed else None
    def read_source(path):
        text = read_text(path)
        return to_old.sub(lambda m: renamed[m.group(1)], text) if to_old else text

    declared, headers, defined = [], [], set()
    for source in sources():
        if not excluded(source):
            defined.update(DATA_DEFINITION.findall(read_source(source)))
    for directory, _, files in os.walk(os.path.join(ROOT, "src")):
        for name in sorted(files):
            if name.endswith(".h") and not excluded(os.path.join(directory, name)):
                path = os.path.join(directory, name)
                found = PLACEHOLDER_DATA.findall(read_source(path))
                # A global two headers declare is defined once.
                seen = {address for _, address in declared}
                found = [d for d in found if d[1] not in defined and d[1] not in seen]
                if found:
                    declared += found
                    headers.append(os.path.relpath(path, os.path.join(ROOT, "src")))
    # Placeholders only a source file declares (in its "Not reconstructed yet"
    # block), with a type of its own this file cannot name: zeroed storage
    # under the same symbol, which a global of the global namespace is.
    in_headers = {address for _, address in declared}
    local = {}
    for source in sources():
        if not excluded(source) and os.path.join(ROOT, "src") in source:
            for declaration, address in PLACEHOLDER_DATA.findall(read_source(source)):
                if address not in in_headers and address not in defined:
                    local.setdefault(address, (declaration, os.path.relpath(source, ROOT).replace(os.sep, "/")))
    image = None
    if os.path.exists(binary_path()):
        image = Image()
    else:
        print(f"warning: no {os.path.relpath(binary_path(), ROOT)}: every placeholder global starts as zero; "
              "this build compiles and links but will not run as the game")
    lines = ["// Generated by tools/build_web.py: the placeholder globals the headers",
             "// under src/ declare, with the executable's initial values where it has",
             "// some, zero-initialised otherwise.", ""]
    lines += [f'#include "{header.replace(os.sep, "/")}"' for header in headers] + [""]

    def left_zero(address, why):
        section = image.section_of(int(address, 16))
        print(f"warning: DAT_{address} starts with contents in the executable ({section.name}); "
              f"here it starts as zero: {why}")

    for address, (declaration, source) in sorted(local.items()):
        lines.append(f"// {declaration} ({source})")
        # The storage is bytes (this file cannot name the type): the
        # declaration's value is given as its bytes.
        value, why = initial_value(image, declaration, address)
        if value is not None:
            match = DECLARATION.match(" ".join(declaration.split()))
            size, _ = SCALAR_TYPES[match.group(1)]
            count = int(match.group(2), 0) if match.group(2) is not None else 1
            data = image.read(int(address, 16), size * count)
            lines.append(f"alignas(16) unsigned char DAT_{address}[0x1000] = "
                         "{" + ", ".join(str(b) for b in data) + "};")
        else:
            lines.append(f"alignas(16) unsigned char DAT_{address}[0x1000];")
            if why:
                left_zero(address, why)
    for declaration, address in sorted(declared, key=lambda d: d[1]):
        value, why = initial_value(image, declaration, address)
        lines.append(declaration + (f" = {value};" if value is not None else ";"))
        if value is None and why:
            left_zero(address, why)
    path = os.path.join(OUT, "gen", "placeholder_data.cpp")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    text = "\n".join(lines) + "\n"
    if by_placeholder:
        text = re.sub(r"\bDAT_[0-9a-f]{8}\b", lambda m: by_placeholder.get(m.group(0), m.group(0)), text)
    if not os.path.exists(path) or read_text(path) != text:
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
    return path


def newest_shadowing_header():
    """The time of the newest file directly in platform/web/include: a header
    there may stand in front of a system header of the same name (the
    unordered containers, msvc_xhash.h), and an object's list of inputs only
    names the header it found when it was compiled, so a header added there
    would otherwise go unnoticed."""
    directory = os.path.join(ROOT, "platform", "web", "include")
    times = [os.path.getmtime(os.path.join(directory, name)) for name in os.listdir(directory)
             if os.path.isfile(os.path.join(directory, name))]
    return max(times) if times else 0


def depfile_inputs(depfile):
    """The inputs a make-style dependency file lists after its target. The
    target ends at the first colon followed by a space or the line's end (a
    Windows path's drive letter is followed by a backslash); a space inside
    a path is written "\\ "."""
    text = read_text(depfile).replace("\\\r\n", " ").replace("\\\n", " ")
    parts = re.split(r":(?=\s)", text, maxsplit=1)
    if len(parts) < 2:
        return None
    return [token.replace("\\ ", " ") for token in re.findall(r"(?:\\ |\S)+", parts[1])]


def compile_one(source):
    obj = os.path.join(OUT, "obj", os.path.relpath(source, ROOT) + ".o")
    depfile = obj + ".d"
    if os.path.exists(obj) and os.path.exists(depfile) and os.path.getmtime(obj) >= newest_shadowing_header():
        inputs = depfile_inputs(depfile)
        if inputs is not None and all(os.path.exists(i) and os.path.getmtime(i) <= os.path.getmtime(obj) for i in inputs):
            return obj
    os.makedirs(os.path.dirname(obj), exist_ok=True)
    command = [program("em++"), *COMPILE_FLAGS, *(f"-I{i}" for i in INCLUDES), "-MMD", "-MF", depfile,
               "-c", source, "-o", obj]
    print("  compile", os.path.relpath(source, ROOT), flush=True)
    subprocess.run(command, check=True)
    return obj


def option_list(name):
    for argument in sys.argv[1:]:
        if argument.startswith(f"--{name}="):
            return [part for part in argument[len(name) + 3:].split(",") if part]
    return None


def excluded(path):
    """Whether --exclude or --only leaves a source or header out."""
    inside_src = path.startswith(os.path.join(ROOT, "src") + os.sep)
    # The options' texts are matched with / between a path's parts on every host.
    path = path.replace(os.sep, "/")
    if any(part in path for part in option_list("exclude") or ()):
        return True
    only = option_list("only")
    if only is not None and inside_src and not path.endswith("Decomp/Placeholders.h"):
        return not any(part in path for part in only)
    return False


def link(objects, out_dir, extra=()):
    """Links into out_dir/index.html; returns the undefined symbols, which the
    linker turns into stops."""
    os.makedirs(out_dir, exist_ok=True)
    target = os.path.join(out_dir, "index.html")
    # The objects go in a response file: hundreds of paths are longer than a
    # Windows command line (and em++.bat's cmd.exe) takes. Emscripten reads it
    # as a shell would: each path quoted, with / between its parts.
    response = os.path.join(out_dir, "objects.rsp")
    with open(response, "w", encoding="utf-8", newline="\n") as f:
        for obj in objects:
            f.write('"' + obj.replace(os.sep, "/").replace('"', '\\"') + '"\n')
    run = subprocess.run([program("em++"), "@" + response, *LINK_FLAGS, *extra, "-o", target],
                         capture_output=True, text=True)
    if run.returncode != 0:
        sys.exit(run.stderr)
    # The page's modules (platform/web/demo: the source chooser and the
    # demo's converters), which the page imports from demo/.
    demo = os.path.join(ROOT, "platform", "web", "demo")
    if os.path.isdir(demo):
        shutil.copytree(demo, os.path.join(out_dir, "demo"), dirs_exist_ok=True)
    return sorted(set(re.findall(r"undefined symbol: (\S+)", run.stderr)))


def leb128(data, at, signed=False):
    value = shift = 0
    while True:
        byte = data[at]
        at += 1
        value |= (byte & 0x7f) << shift
        shift += 7
        if not byte & 0x80:
            if signed and byte & 0x40:
                value -= 1 << shift
            return value, at


def function_imports(path):
    """{name: (parameter types, result types)} of the functions a WebAssembly
    module imports, the types as 'i32', 'i64', 'f32' or 'f64'."""
    data = open(path, "rb").read()
    names = {0x7f: "i32", 0x7e: "i64", 0x7d: "f32", 0x7c: "f64"}
    types, imports, at = [], {}, 8
    while at < len(data):
        section, at = data[at], at + 1
        size, at = leb128(data, at)
        end = at + size
        if section == 1:
            count, at = leb128(data, at)
            for _ in range(count):
                at += 1  # 0x60, a function type
                parameters, at = leb128(data, at)
                params = [names.get(b, "?") for b in data[at:at + parameters]]
                at += parameters
                results, at = leb128(data, at)
                types.append((params, [names.get(b, "?") for b in data[at:at + results]]))
                at += results
        elif section == 2:
            count, at = leb128(data, at)
            for _ in range(count):
                length, at = leb128(data, at)
                at += length  # module
                length, at = leb128(data, at)
                name, at = data[at:at + length].decode(), at + length
                kind, at = data[at], at + 1
                if kind == 0:
                    index, at = leb128(data, at)
                    imports[name] = types[index]
                elif kind == 1:
                    at += 1
                    flags, at = leb128(data, at)
                    _, at = leb128(data, at)
                    if flags & 1:
                        _, at = leb128(data, at)
                elif kind == 2:
                    flags, at = leb128(data, at)
                    _, at = leb128(data, at)
                    if flags & 1:
                        _, at = leb128(data, at)
                elif kind == 3:
                    at += 2
                else:
                    at += 2  # a tag: attribute and type index
        at = end
    return imports


C_TYPES = {"i32": "int32_t", "i64": "int64_t", "f32": "float", "f64": "double"}


def explore_stubs(undefined, wasm):
    """Writes C definitions for the undefined functions that do nothing but
    record that the run reached them; returns the file."""
    signatures = function_imports(wasm)
    lines = ["// Generated by tools/build_web.py --explore.", "", "#include <stdint.h>", "#include <stdio.h>",
             "#include <string.h>", "",
             "static const char *reached[4096];", "static int reachedCount;", "",
             "void explore_reached(const char *name)", "{",
             "    for (int i = 0; i < reachedCount; i++)",
             "        if (strcmp(reached[i], name) == 0)", "            return;",
             "    if (reachedCount < 4096)", "        reached[reachedCount++] = name;",
             '    printf("explore: reached %s\\n", name);', "}", ""]
    for index, name in enumerate(undefined):
        if name not in signatures:
            continue
        parameters, results = signatures[name]
        result = C_TYPES[results[0]] if results else "void"
        params = ", ".join(f"{C_TYPES[t]} a{i}" for i, t in enumerate(parameters)) or "void"
        lines.append(f'{result} stub{index}({params}) __asm__("{name}");')
        lines.append(f'{result} stub{index}({params})')
        lines.append("{")
        lines.append(f'    explore_reached("{name}");')
        if results:
            lines.append("    return 0;")
        lines.append("}")
        lines.append("")
    path = os.path.join(OUT, "gen", "explore_stubs.c")
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    return path


def data_manifest():
    """Writes build/web/files.json, the list of the game's data files (path
    under game/resources with / between its parts, and size), which the page
    reads at its start to know what it can fetch."""
    resources = os.path.join(ROOT, "game", "resources")
    files = []
    for directory, _, names in os.walk(resources):
        for name in sorted(names):
            path = os.path.join(directory, name)
            files.append([os.path.relpath(path, resources).replace(os.sep, "/"), os.path.getsize(path)])
    files.sort()
    text = json.dumps({"files": files}, separators=(",", ":"))
    target = os.path.join(OUT, "files.json")
    os.makedirs(OUT, exist_ok=True)
    if not os.path.exists(target) or open(target).read() != text:
        with open(target, "w") as f:
            f.write(text)


def node_environment():
    """Node's environment for a run: the game's data folder, which
    platform/web/files.cpp reads as C:\\AoE2HD\\resources."""
    return dict(os.environ, AOE2_GAME_RESOURCES=os.path.join(ROOT, "game", "resources"))


def demangle(names):
    tool = shutil.which("c++filt") or shutil.which("llvm-cxxfilt")
    if tool is None:
        return names
    run = subprocess.run([tool], input="\n".join(names) + "\n", capture_output=True, text=True)
    return run.stdout.split("\n")[:len(names)] if run.returncode == 0 else names


def explore(objects):
    out_dir = os.path.join(ROOT, "build", "web-explore")
    undefined = link(objects, out_dir)
    stubs = explore_stubs(undefined, os.path.join(out_dir, "index.wasm"))
    obj = os.path.join(OUT, "obj", "explore_stubs.c.o")
    subprocess.run([program("emcc"), "-O1", "-c", stubs, "-o", obj], check=True)
    link(objects + [obj], out_dir)
    run = subprocess.run([program("node"), *NODE_FLAGS, os.path.join(out_dir, "index.js")], cwd=out_dir, capture_output=True, text=True,
                         env=node_environment())
    reached = [line[len("explore: reached "):] for line in run.stdout.splitlines() if line.startswith("explore: reached ")]
    other = [line for line in (run.stdout + run.stderr).splitlines()
             if not line.startswith("explore: reached ") and line.strip()]
    print(f"the run reached {len(reached)} functions that are not reconstructed yet, in this order:")
    for name, readable in zip(reached, demangle(reached)):
        address = re.search(r"FUN_([0-9a-f]{8})", name)
        print(f"  {('0x' + address.group(1).lstrip('0')) if address else '':>10}  {readable}")
    print("how the run ended:")
    for line in other[-6:]:
        print("  " + line[:160])


def main():
    # Compiled side by side (half the machine's processors); the objects keep
    # the sources' order, which the link depends on.
    with ThreadPoolExecutor(max(1, (os.cpu_count() or 2) // 2)) as pool:
        objects = list(pool.map(compile_one, [s for s in [*sources(), placeholder_data()] if not excluded(s)]))
    if "--explore" in sys.argv:
        explore(objects)
        return
    undefined = link(objects, OUT)
    data_manifest()
    print(f"built {os.path.relpath(os.path.join(OUT, 'index.html'), ROOT)}; {len(undefined)} functions not "
          "reconstructed yet are linked as stops")
    if "--run" in sys.argv:
        subprocess.run([program("node"), *NODE_FLAGS, os.path.join(OUT, "index.js")], cwd=OUT, env=node_environment())


if __name__ == "__main__":
    main()
