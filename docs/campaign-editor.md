# The campaign editor

[Source guide](README.md)

`campaign_editor.exe` makes the maps and campaigns. It is a program of MFC 4.2
in [src/campaign_editor](../src/campaign_editor) and
[include/campaign_editor](../include/campaign_editor), and it compiles over 100
files of the game again: the map, its renderer, the tables of creatures, skills
and spells, and the streams. So a change of a shared file of
`src/game` changes both programs. `HOMM4_FIX_BUGS` holds for both, too. Build
both after such a change:

```sh
nix run . -- /path/to/heroes4.exe /path/to/campaign_editor.exe
```

The editor names its integers like the game ([Integer types](integer-types.md)).
A header of its own that uses the names includes `fixed_ints.h`, and
`stdafx.h` gives them to every source.

## Objective Toolkit

The editor was linked with Objective Toolkit and its Foundation Library, which
are not published. [cut.py](../tools/heroes4/cut.py) makes them again out of
your own `campaign_editor.exe`, by the tables in
[cmake/campaign_editor](../cmake/campaign_editor). They hold places, sizes and
names, and no byte of the program.
[objective_toolkit.h](../include/campaign_editor/objective_toolkit.h) declares
what the editor uses. The linker finds the functions of the library by their
decorated names, so the types in that header stay as they are.

## With Clang

The C++17 build leaves the editor out. Tried with its compiler on 29 December
2026, without linking anything:

- 136 of the 193 sources in `src/campaign_editor` compile but for two lines of
  MFC itself: `CMenu::operator==` and `!=` in `afxwin1.inl` have no result type.
  `tools/clang_vc6.py` would have to give them one, as it changes other headers
  of Visual C++ 6.0 for Clang.
- In the other 57 the message maps name a function of the class alone,
  `ON_BN_CLICKED(IDOK, on_ok)`. Clang wants `t_dialog::on_ok` there. That is
  nearly all it finds. Some 25 other lines take the address of a temporary
  `CRect`, use the variable of a loop behind it, write a `DWORD` to a stream or
  name a protected function of `CWinApp`.
- Nobody has linked MFC's static library and Objective Toolkit with `lld-link` yet.
