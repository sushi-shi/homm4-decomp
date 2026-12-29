"""The editor needs its own copy of the compiler headers, including the MFC message maps."""
from __future__ import annotations

import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch

from clang import cindex

from homm4.core import clang


class HeaderMirror(unittest.TestCase):
    def test_editor_conversions_keep_source_positions(self):
        source = """namespace std { struct string { string(const char*); }; }
struct CString { operator const char*() const; };
template<class T> T maximum(T a, T b);
template<class T> struct t_hero_name_enumerator {};
template<class t_client> void visit(t_hero_name_enumerator<t_client>& enumerator);
void run(CString m_name, long cyItem) {
\tstd::string  name = m_name;
\tstruct { long cy; } sizeCheck;
\tmaximum(0, (cyItem - sizeCheck.cy) / 2);
\tvisit(t_hero_name_enumerator<int>());
}
"""
        with patch.object(clang.image, "IS_GAME", True):
            self.assertEqual(clang.for_clang(source), source)
        with patch.object(clang.image, "IS_GAME", False):
            parsed = clang.for_clang(source)
        self.assertEqual(list(map(len, source.splitlines())), list(map(len, parsed.splitlines())))
        for token in ("name ", "m_name", "enumerator);", "cyItem", "sizeCheck"):
            self.assertEqual(parsed.rindex(token), source.rindex(token))
        unit = cindex.Index.create().parse("page.cpp", ["-std=c++98"], [("page.cpp", parsed)])
        self.assertEqual([d.spelling for d in unit.diagnostics], [])

    def test_script_description_lookup_before_subtype_definitions(self):
        text = clang.descriptions("namespace std { struct string {}; }") + """
template<class T> struct script {
    std::string get_description(T const& value) const { return ::get_description(value); }
};
template struct script<t_editor_script_boolean_expression>;
template struct script<t_editor_script_numeric_expression>;
"""
        unit = cindex.Index.create().parse("script.cpp", ["-std=c++98"], [("script.cpp", text)])
        self.assertEqual([d.spelling for d in unit.diagnostics], [])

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
