"""The editor needs its own copy of the compiler headers, including the MFC message maps."""
from __future__ import annotations

import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch

from clang import cindex

from homm4.core import clang


class HeaderMirror(unittest.TestCase):
    def test_compiler_search_order_and_mfc_include(self):
        root = Path(self.enterContext(TemporaryDirectory()))
        for folder in ("sdk/include", "vc/include", "vc/mfc/INCLUDE"):
            directory = root / folder
            directory.mkdir(parents=True)
            (directory / "BOTH.H").write_text(folder)
        (root / "vc/mfc/INCLUDE/AFXWIN.H").write_text("only in MFC")
        self.enterContext(patch.object(clang, "MIRROR", root / "gen/headers"))
        self.enterContext(patch.object(clang, "directx", return_value=root / "sdk"))
        self.enterContext(patch.object(clang, "toolchain", return_value=root / "vc"))
        self.enterContext(patch.object(clang, "toolchain_includes", return_value=["mfc/INCLUDE"]))
        clang.mirror.cache_clear()
        self.addCleanup(clang.mirror.cache_clear)
        self.assertEqual((clang.mirror() / "both.h").read_text(), "sdk/include")
        self.assertEqual((clang.mirror() / "afxwin.h").read_text(), "only in MFC")

    def test_message_map_member_uses_the_declaring_window(self):
        head = clang.message_maps("""
class Button;
typedef void (Button::*AFX_MSGMAP_ENTRY)();
#define DECLARE_MESSAGE_MAP() static const AFX_MSGMAP_ENTRY _messageEntries[];
#define BEGIN_MESSAGE_MAP(theClass, baseClass) const AFX_MSGMAP_ENTRY theClass::_messageEntries[] = {
""")
        macros = clang.PATCHES["afxmsg_.h"]("#define ON_CLICK(memberFxn) &memberFxn,\n#define ON_WM_SIZE() &OnSize,\n")
        source = head + macros + """
class Button { public: DECLARE_MESSAGE_MAP() void click(); void OnSize(); };
BEGIN_MESSAGE_MAP(Button, Base)
    ON_CLICK(click)
    ON_WM_SIZE()
};
"""
        unit = cindex.Index.create().parse("map.cpp", ["-std=c++98"], [("map.cpp", source)])
        self.assertEqual([d.spelling for d in unit.diagnostics], [])
        refs = {c.spelling for c in unit.cursor.walk_preorder() if c.kind == cindex.CursorKind.DECL_REF_EXPR}
        self.assertTrue({"click", "OnSize"}.issubset(refs))
