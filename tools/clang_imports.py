#!/usr/bin/env python3
"""Give the functions of a .def file their plain names in an import library that lld-link wrote.

The DLL exports them without decoration, RIB_request_interface, and the game calls them with it,
_RIB_request_interface@16. The linker of Visual C++ writes one import for both. lld-link writes two when the
function also says __declspec(dllexport), so the library is made without the .def file, and this
marks its imports: the name in the DLL is the symbol without _ and @16.
"""

import argparse
import struct
from pathlib import Path

SHORT_IMPORT = b"\0\0\xff\xff"
NAME_TYPE = 7 << 2          # in the type field of a short import
UNDECORATE = 3 << 2


def exports(definition: Path) -> set[str]:
    lines = [line.split(";")[0].strip() for line in definition.read_text().splitlines()]
    return {line for line in lines[lines.index("EXPORTS") + 1:] if line}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--def", dest="definition", type=Path, required=True)
    parser.add_argument("--library", type=Path, required=True)
    args = parser.parse_args()
    names, data = exports(args.definition), bytearray(args.library.read_bytes())
    at, found = 8, set()
    while at + 60 <= len(data):
        size, body = int(data[at + 48:at + 58]), at + 60
        if data[body:body + 4] == SHORT_IMPORT:
            symbol = data[body + 20:data.index(b"\0", body + 20)].decode("latin-1")
            plain = symbol.removeprefix("_").split("@")[0]
            if plain in names:
                kind, = struct.unpack_from("<H", data, body + 18)
                struct.pack_into("<H", data, body + 18, kind & ~NAME_TYPE | UNDECORATE)
                found.add(plain)
        at = body + size + size % 2
    if missing := sorted(names - found):
        raise SystemExit(f"{args.library}: no import for {', '.join(missing)}")
    args.library.write_bytes(data)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
