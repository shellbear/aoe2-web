// strings.js: the Conquerors trial's texts as HD 5.8's key-value files.
//
// The trial's language.dll and language_x1.dll hold the game's texts as
// RT_STRING resources (the expansion's DLL over the base game's, as the
// trial's executable reads them); HD reads them from two text files instead
// (src/engine/localization/localizationmanager.cpp, KeyValueFileParser):
//   _common/strings/key-value/non-localized-key-value-strings-utf8.txt
//       the random map and AI script keywords (8500 to 8599, 8700 to 8799)
//       and the AI's file lists (20400 to 20499, 20800 to 20899);
//   en/strings/key-value/key-value-strings-utf8.txt
//       every other text.
// strings-extra.txt (next to this file) adds the texts HD's skirmish path
// looks up that the trial does not have, written for this project.
//
// export async function convert(input): input a Map of the installer's
// paths to Uint8Array, the result a Map of resources paths to Uint8Array
// (the demo's converter contract, docs/web-assets.md). Plain JS: runs in the
// browser and in Node.

const COMMON_FILE = '_common/strings/key-value/non-localized-key-value-strings-utf8.txt';
const ENGLISH_FILE = 'en/strings/key-value/key-value-strings-utf8.txt';

// The DLLs, base game first: a later one's text wins.
const DLLS = ['language.dll', 'language_x1.dll'];

// Texts HD moved to other numbers: [first, last, by]. The trial's own number
// keeps its text too. The expansion civilizations' computer player names
// (4800 to 4899, each civilization's count then its names) are at 5800 to
// 5899 in HD (src/game/dlc/civilization.cpp); the civilizations' names
// (10230 Random, 10231 Britons to 10248 Koreans) at 10270 to 10288.
const RENUMBERED = [[4800, 4899, 1000], [10230, 10248, 40]];

function isCommonKey(key) {
    if (!/^[0-9]+$/.test(key))
        return false;
    const id = Number(key);
    return (id >= 8500 && id <= 8599) || (id >= 8700 && id <= 8799) || (id >= 20400 && id <= 20499)
        || (id >= 20800 && id <= 20899);
}

// A file of the input by its path, ignoring case and the slashes' kind.
function findInput(input, name) {
    const wanted = name.toLowerCase().replace(/\\/g, '/');
    for (const [path, bytes] of input) {
        const p = path.toLowerCase().replace(/\\/g, '/');
        if (p === wanted || p.endsWith('/' + wanted))
            return bytes;
    }
    return null;
}

// The RT_STRING texts of a PE file: a Map of the string's id to its text.
export function readStringTable(bytes) {
    const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
    const pe = view.getUint32(0x3c, true);
    if (view.getUint32(pe, true) !== 0x4550)
        throw new Error('not a PE file');
    const sections = view.getUint16(pe + 6, true);
    const optionalSize = view.getUint16(pe + 20, true);
    const optional = pe + 24;
    const magic = view.getUint16(optional, true);
    const directories = optional + (magic === 0x20b ? 112 : 96);
    const resourceRva = view.getUint32(directories + 2 * 8, true);
    const table = [];
    for (let i = 0; i < sections; i++) {
        const s = optional + optionalSize + i * 40;
        const virtualSize = view.getUint32(s + 8, true);
        const rva = view.getUint32(s + 12, true);
        const rawSize = view.getUint32(s + 16, true);
        const raw = view.getUint32(s + 20, true);
        table.push({rva, size: Math.max(virtualSize, rawSize), raw});
    }
    const offset = rva => {
        for (const s of table) {
            if (rva >= s.rva && rva < s.rva + s.size)
                return rva - s.rva + s.raw;
        }
        throw new Error('address outside the sections: ' + rva.toString(16));
    };
    const texts = new Map();
    if (resourceRva === 0)
        return texts;
    const base = offset(resourceRva);
    const entries = at => {
        const named = view.getUint16(at + 12, true);
        const ids = view.getUint16(at + 14, true);
        const list = [];
        for (let i = 0; i < named + ids; i++)
            list.push([view.getUint32(at + 16 + i * 8, true), view.getUint32(at + 20 + i * 8, true)]);
        return list;
    };
    const decoder = new TextDecoder('utf-16le');
    for (const [type, typeEntry] of entries(base)) {
        if (type !== 6 || !(typeEntry & 0x80000000))
            continue;
        for (const [block, blockEntry] of entries(base + (typeEntry & 0x7fffffff))) {
            if (!(blockEntry & 0x80000000))
                continue;
            for (const [, languageEntry] of entries(base + (blockEntry & 0x7fffffff))) {
                const dataRva = view.getUint32(base + languageEntry, true);
                let q = offset(dataRva);
                for (let j = 0; j < 16; j++) {
                    const length = view.getUint16(q, true);
                    q += 2;
                    if (length)
                        texts.set((block - 1) * 16 + j, decoder.decode(bytes.subarray(q, q + 2 * length)));
                    q += 2 * length;
                }
            }
        }
    }
    return texts;
}

// A text as a key-value file's quoted value: the parser's escapes, the
// DLLs' carriage returns dropped.
function escapeText(text) {
    return text.replace(/\r/g, '').replace(/\\/g, '\\\\').replace(/"/g, '\\"').replace(/\n/g, '\\n')
        .replace(/\t/g, '\\t');
}

// The key-value lines of strings-extra.txt as [key, escaped text] pairs (the
// file is in the key-value format already, so its texts stay as written).
const ABOUT_NOTICE = '9247';

export function parseKeyValue(text) {
    const pairs = [];
    for (const raw of text.split(/\r?\n/)) {
        const line = raw.trim();
        if (line === '' || line.startsWith('//'))
            continue;
        const m = /^([0-9A-Za-z_]+)[ \t]+"((?:[^"\\]|\\.)*)"[ \t]*(\/\/.*)?$/.exec(line);
        if (!m)
            throw new Error('strings-extra.txt: cannot read the line: ' + line);
        pairs.push([m[1], m[2]]);
    }
    return pairs;
}

// strings-extra.txt's text, from beside this module (fetched in the browser,
// read from the disk in Node).
let extraText = null;
async function loadExtra() {
    if (extraText !== null)
        return extraText;
    const url = new URL('./strings-extra.txt', import.meta.url);
    if (url.protocol === 'file:') {
        const fs = await import('node:fs/promises');
        extraText = await fs.readFile(url, 'utf8');
    } else {
        const response = await fetch(url);
        if (!response.ok)
            throw new Error('strings-extra.txt: ' + response.status);
        extraText = await response.text();
    }
    return extraText;
}

function sortKeys(a, b) {
    const na = /^[0-9]+$/.test(a), nb = /^[0-9]+$/.test(b);
    if (na && nb)
        return Number(a) - Number(b);
    if (na !== nb)
        return na ? -1 : 1;
    return a < b ? -1 : a > b ? 1 : 0;
}

function keyValueFile(title, entries) {
    const lines = ['//', '// ' + title, '//', ''];
    for (const key of [...entries.keys()].sort(sortKeys))
        lines.push(key + ' "' + entries.get(key) + '"');
    lines.push('');
    return new TextEncoder().encode(lines.join('\r\n'));
}

// extra: strings-extra.txt's text (optional: read from beside this module).
export async function convert(input, extra) {
    const texts = new Map();
    for (const name of DLLS) {
        const bytes = findInput(input, name);
        if (bytes === null)
            throw new Error('strings: the installer has no ' + name);
        for (const [id, text] of readStringTable(bytes))
            texts.set(String(id), escapeText(text));
    }
    for (const [first, last, by] of RENUMBERED) {
        for (let id = first; id <= last; id++) {
            if (texts.has(String(id)) && !texts.has(String(id + by)))
                texts.set(String(id + by), texts.get(String(id)));
        }
    }
    for (const [key, text] of parseKeyValue(extra === undefined ? await loadExtra() : extra))
        texts.set(key, text);
    // The About dialog's last text (9247, the trial's notice) is followed by a
    // sentence of our own (strings-extra.txt's DEMO_ABOUT_NOTE): that this is
    // an unofficial reconstruction. The trial's own words stay as they are.
    // One line, straight after the notice: the dialog's buttons are right
    // under the text's place, and a second line was drawn over them.
    if (texts.has(ABOUT_NOTICE) && texts.has('DEMO_ABOUT_NOTE'))
        texts.set(ABOUT_NOTICE, texts.get(ABOUT_NOTICE) + '\\n' + texts.get('DEMO_ABOUT_NOTE'));

    const common = new Map(), english = new Map();
    for (const [key, text] of texts)
        (isCommonKey(key) ? common : english).set(key, text);
    const output = new Map();
    output.set(COMMON_FILE, keyValueFile('Script keywords, from the trial\'s language DLLs (strings.js)', common));
    output.set(ENGLISH_FILE, keyValueFile('Texts from the trial\'s language DLLs and strings-extra.txt (strings.js)',
                                          english));
    return output;
}
