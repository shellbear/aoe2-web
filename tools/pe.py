"""The game executable as an image: sections, addresses, relocations, imports and
RTTI. Every tool reads the binary through this.

The executable is `game/AoK HD.exe` (see README.md for how it gets there);
AOE2HD_BINARY names another file. Outputs derived from it go to `analysis/`;
AOE2HD_ANALYSIS names another directory.

A 32-bit Windows executable keeps a relocation for every absolute address it
contains, so pointers are found exactly and not guessed: a 4-byte value is an
address if and only if `Image.relocations` lists the place that holds it.
"""

import bisect
import glob
import hashlib
import os
import re
import shutil
import struct
import subprocess
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def binary_path():
    return os.environ.get("AOE2HD_BINARY", os.path.join(ROOT, "game", "AoK HD.exe"))


def analysis_dir():
    path = os.environ.get("AOE2HD_ANALYSIS", os.path.join(ROOT, "analysis"))
    os.makedirs(path, exist_ok=True)
    return path


def llvm_tool(name):
    """The path of an LLVM program (llvm-objdump, llvm-undname), or None.

    In this order: the directory $LLVM_BIN; a Homebrew LLVM (the newest
    versioned one first); the PATH, under its own name or Debian's and
    Ubuntu's versioned names (llvm-objdump-18) and their /usr/lib/llvm-NN;
    the usual Windows install; Xcode's (xcrun), which has llvm-objdump but no
    llvm-undname."""
    exe = name + (".exe" if os.name == "nt" else "")
    places = []
    if os.environ.get("LLVM_BIN"):
        places.append(os.path.join(os.environ["LLVM_BIN"], exe))
    for prefix in ("/opt/homebrew/opt", "/usr/local/opt"):
        versions = glob.glob(os.path.join(prefix, "llvm@*"))
        versions.sort(key=lambda p: int(re.sub(r"\D", "", os.path.basename(p)) or 0), reverse=True)
        places += [os.path.join(p, "bin", exe) for p in [os.path.join(prefix, "llvm")] + versions]
    for place in places:
        if os.path.exists(place):
            return place
    found = shutil.which(name)
    if found:
        return found
    versioned = []
    for directory in os.environ.get("PATH", "").split(os.pathsep):
        versioned += glob.glob(os.path.join(directory, name + "-[0-9]*"))
    versioned += glob.glob(os.path.join("/usr/lib", "llvm-*", "bin", name))
    versioned.sort(key=lambda p: int((re.findall(r"(\d+)", p) or ["0"])[-1]), reverse=True)
    if versioned:
        return versioned[0]
    if os.name == "nt":
        for base in (os.environ.get("ProgramFiles", r"C:\Program Files"), r"C:\Program Files"):
            place = os.path.join(base, "LLVM", "bin", exe)
            if os.path.exists(place):
                return place
    if shutil.which("xcrun"):
        run = subprocess.run(["xcrun", "--find", name], capture_output=True, text=True)
        if run.returncode == 0 and run.stdout.strip():
            return run.stdout.strip()
    return None


def objdump():
    """llvm-objdump, as a command (a list), from llvm_tool."""
    found = llvm_tool("llvm-objdump")
    if found is None:
        raise SystemExit("llvm-objdump not found: install LLVM (macOS: brew install llvm; Debian/Ubuntu: "
                         "apt install llvm; Fedora: dnf install llvm; Windows: winget install LLVM.LLVM) "
                         "or set LLVM_BIN to its bin directory")
    return [found]


class Section:
    def __init__(self, name, start, size, file_offset, file_size, flags):
        self.name = name
        self.start = start            # virtual address
        self.size = size              # virtual size
        self.file_offset = file_offset
        self.file_size = file_size
        self.flags = flags

    @property
    def end(self):
        return self.start + self.size

    @property
    def executable(self):
        return bool(self.flags & 0x20000000)

    @property
    def writable(self):
        return bool(self.flags & 0x80000000)


class Image:
    def __init__(self, path=None):
        self.path = path or binary_path()
        if not os.path.isfile(self.path):
            raise SystemExit(f"no executable at {self.path}\nsee README.md, \"The game files\"")
        with open(self.path, "rb") as f:
            self.data = f.read()
        pe = struct.unpack_from("<I", self.data, 0x3c)[0]
        if self.data[:2] != b"MZ" or self.data[pe:pe + 4] != b"PE\0\0":
            raise SystemExit(f"{self.path} is not a Windows executable")
        machine, count, self.timestamp = struct.unpack_from("<HHI", self.data, pe + 4)
        optional_size = struct.unpack_from("<H", self.data, pe + 20)[0]
        optional = pe + 24
        if machine != 0x14c or struct.unpack_from("<H", self.data, optional)[0] != 0x10b:
            raise SystemExit(f"{self.path} is not a 32-bit x86 executable")
        self.linker = struct.unpack_from("<BB", self.data, optional + 2)
        self.entry, = struct.unpack_from("<I", self.data, optional + 16)
        self.base, = struct.unpack_from("<I", self.data, optional + 28)
        self.entry += self.base
        self.directories = [struct.unpack_from("<II", self.data, optional + 96 + 8 * i) for i in range(16)]
        self.sections = []
        at = optional + optional_size
        for _ in range(count):
            name = self.data[at:at + 8].rstrip(b"\0").decode("latin1")
            size, address, file_size, file_offset = struct.unpack_from("<IIII", self.data, at + 8)
            flags, = struct.unpack_from("<I", self.data, at + 36)
            self.sections.append(Section(name, self.base + address, size, file_offset, file_size, flags))
            at += 40
        self.text = self.section(".text")
        self._relocations = None
        self._imports = None

    # -- facts about the file ------------------------------------------------

    def sha256(self):
        return hashlib.sha256(self.data).hexdigest()

    def build_date(self):
        return time.strftime("%Y-%m-%d", time.gmtime(self.timestamp))

    def pdb_path(self):
        """The path of the program database the linker recorded, if any."""
        address, size = self.directories[6]
        at = self.offset(self.base + address) if address else None
        for i in range(size // 28 if at is not None else 0):
            kind, _, _, pointer = struct.unpack_from("<IIII", self.data, at + 28 * i + 12)
            if kind == 2 and self.data[pointer:pointer + 4] == b"RSDS":
                end = self.data.find(b"\0", pointer + 24)
                return self.data[pointer + 24:end].decode("latin1")
        return None

    # -- addresses -----------------------------------------------------------

    def section(self, name):
        for section in self.sections:
            if section.name == name:
                return section
        raise SystemExit(f"{self.path} has no {name} section")

    def section_of(self, address):
        for section in self.sections:
            if section.start <= address < section.start + max(section.size, section.file_size):
                return section
        return None

    def in_text(self, address):
        return self.text.start <= address < self.text.end

    def offset(self, address):
        """File offset of an address, or None where the file holds no bytes for
        it (outside the image, or zero-filled)."""
        for section in self.sections:
            if section.start <= address < section.start + section.file_size:
                return section.file_offset + address - section.start
        return None

    def read(self, address, size):
        at = self.offset(address)
        return self.data[at:at + size] if at is not None else None

    def u32(self, address):
        at = self.offset(address)
        if at is None or at + 4 > len(self.data):
            return None
        return struct.unpack_from("<I", self.data, at)[0]

    def cstring(self, address, limit=1024):
        at = self.offset(address)
        if at is None:
            return None
        end = self.data.find(b"\0", at, at + limit)
        return self.data[at:end].decode("latin1") if end >= 0 else None

    # -- relocations ---------------------------------------------------------

    @property
    def relocations(self):
        """Sorted addresses of every 4-byte place that holds an absolute address."""
        if self._relocations is None:
            found = []
            address, size = self.directories[5]
            at = self.offset(self.base + address)
            end = at + size
            while at < end:
                page, block = struct.unpack_from("<II", self.data, at)
                if block == 0:
                    break
                for i in range((block - 8) // 2):
                    entry, = struct.unpack_from("<H", self.data, at + 8 + 2 * i)
                    if entry >> 12 == 3:  # IMAGE_REL_BASED_HIGHLOW
                        found.append(self.base + page + (entry & 0xfff))
                at += block
            found.sort()
            self._relocations = found
        return self._relocations

    def relocations_in(self, start, end):
        r = self.relocations
        return r[bisect.bisect_left(r, start):bisect.bisect_left(r, end)]

    def is_pointer(self, address):
        r = self.relocations
        i = bisect.bisect_left(r, address)
        return i < len(r) and r[i] == address

    # -- imports -------------------------------------------------------------

    @property
    def imports(self):
        """{address of the import slot: (library, function name or ordinal)}."""
        if self._imports is None:
            self._imports = {}
            address, _ = self.directories[1]
            at = self.offset(self.base + address) if address else None
            while at is not None:
                lookup, _, _, name, slots = struct.unpack_from("<IIIII", self.data, at)
                if not name:
                    break
                library = self.cstring(self.base + name)
                table = self.offset(self.base + (lookup or slots))
                index = 0
                while True:
                    value, = struct.unpack_from("<I", self.data, table + 4 * index)
                    if not value:
                        break
                    if value & 0x80000000:
                        function = f"#{value & 0xffff}"
                    else:
                        function = self.cstring(self.base + value + 2)
                    self._imports[self.base + slots + 4 * index] = (library, function)
                    index += 1
                at += 20
        return self._imports

    # -- RTTI ----------------------------------------------------------------

    def type_descriptors(self):
        """{address of a TypeDescriptor: its decorated name, e.g. `.?AVRGE_Map@@`}.

        A TypeDescriptor is {type_info's virtual table, spare, name[]}, so the
        descriptor starts 8 bytes before the name and its first word is a
        pointer.
        """
        found = {}
        for match in re.finditer(rb"\.\?A[VU][\x21-\x7e]{1,1000}?@@\0", self.data):
            for section in self.sections:
                if section.file_offset <= match.start() < section.file_offset + section.file_size:
                    address = section.start + match.start() - section.file_offset - 8
                    if self.is_pointer(address):
                        found[address] = match.group(0)[:-1].decode("latin1")
        return found

    def classes(self):
        """What RTTI says about every polymorphic class.

        Returns a list of dicts, one per virtual table:
          name      decorated class name
          table     address of the table's first slot
          offset    where in the complete object this table's pointer lives
          slots     the functions, in slot order
          bases     [(decorated name, offset in the object)] of the class the
                    table belongs to, the class itself first
        A class with several tables (multiple inheritance) appears once per
        table, with different `offset`s.
        """
        descriptors = self.type_descriptors()
        rdata = self.section(".rdata")
        # A complete-object locator is {signature 0, offset of the table's
        # pointer in the object, constructor displacement, &TypeDescriptor,
        # &ClassHierarchyDescriptor}.
        locators = {}
        for place in self.relocations_in(rdata.start, rdata.end):
            if self.u32(place) in descriptors and self.u32(place - 12) == 0 and self.is_pointer(place + 4):
                locators[place - 12] = descriptors[self.u32(place)]
        tables = []
        for place in self.relocations_in(rdata.start, rdata.end):
            locator = self.u32(place)
            if locator not in locators:
                continue
            slots = []
            slot = place + 4
            while self.is_pointer(slot) and self.in_text(self.u32(slot)):
                slots.append(self.u32(slot))
                slot += 4
            if not slots:
                continue
            tables.append({"name": locators[locator], "table": place + 4, "offset": self.u32(locator + 4),
                           "slots": slots, "bases": self._bases(self.u32(locator + 16), descriptors)})
        # A table runs on into whatever function pointers follow it; cut each
        # where the next one's locator pointer sits.
        starts = sorted(t["table"] for t in tables)
        for t in tables:
            i = bisect.bisect_right(starts, t["table"])
            if i < len(starts):
                t["slots"] = t["slots"][:max(0, (starts[i] - 4 - t["table"]) // 4)]
        return tables

    def _bases(self, hierarchy, descriptors):
        # ClassHierarchyDescriptor {signature, attributes, count, &array}; the
        # array holds pointers to BaseClassDescriptor {&TypeDescriptor,
        # contained bases, member displacement, vbtable displacement, ...}.
        if hierarchy is None or self.offset(hierarchy) is None:
            return []
        count, array = self.u32(hierarchy + 8), self.u32(hierarchy + 12)
        bases = []
        for i in range(min(count or 0, 64)):
            base = self.u32(array + 4 * i)
            if base is None or self.offset(base) is None:
                break
            name = descriptors.get(self.u32(base))
            displacement = self.u32(base + 8)
            if name is not None:
                bases.append((name, displacement))
        return bases

    # -- code ----------------------------------------------------------------

    def listing(self):
        """Path of a linear disassembly of .text, made once and kept in
        analysis/raw/. One instruction per line, `  401000: \tpushl\t%ebp`."""
        raw = os.path.join(analysis_dir(), "raw")
        os.makedirs(raw, exist_ok=True)
        path = os.path.join(raw, "text.asm")
        stamp = path + ".sha256"
        digest = self.sha256()
        if os.path.exists(path) and os.path.exists(stamp) and open(stamp).read().strip() == digest:
            return path
        with open(path, "w") as out:
            subprocess.run(objdump() + ["-d", "--no-show-raw-insn", "--section=.text", self.path],
                           stdout=out, check=True)
        with open(stamp, "w") as f:
            f.write(digest + "\n")
        return path


def demangle_class(name):
    """`.?AVRGE_Map@@` -> `RGE_Map`; `.?AVLine@TextPanel@@` -> `TextPanel::Line`.
    Template and lambda names are returned as they are, without the prefix."""
    body = name[4:-2] if name.startswith(".?A") else name
    if body.startswith("?$") or "<lambda" in body or "?" in body:
        return body
    return "::".join(reversed([piece for piece in body.split("@") if piece]))
