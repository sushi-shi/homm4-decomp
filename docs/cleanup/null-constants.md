# Null pointer constants

Write `NULL` where a pointer or a pointer to a member receives a null value in either image. This includes arguments,
defaults, comparisons, initializers, assignments, returns and assertions. A number, an index or a file sentinel keeps
its numeric value. Use `false` for a C++ `bool`, preserve the Win32 `BOOL` convention and keep the file's choice of
`0` or `'\0'` for the end of a string.

## Checking a change

```sh
homm4 null-constants --errors
homm4 --image editor null-constants --errors
homm4 --image editor null-constants --fix patrol_info_pane
```

Give unit names to limit a pass. Without names the command reads all the sources of that image. The editor pass
reads shared game declarations and writes only the editor's files. Review a shared header in the game pass, then
compare all its consumers in both images.

Clang checks the type at the conversion, with assertions enabled. For a macro argument the command uses the token
at the call. A macro's own replacement text stays in the macro. Only `zero-pointer` sites change with `--fix`.
Read `mixed` sites in their different contexts and check `check-NULL` against the declaration, including overloads.
Inspect dependent template calls, files with diagnostics and code outside the active configuration by hand.
Compare the touched units with VC6, including each call target. In its C++ headers `NULL` expands to `0`.

## Evidence from the game

The shared convention with Heroes III makes pointer uses visible in the reconstruction. It supersedes the
choice of `0` in `c69cea4f6`. The assertions in the debug build of October 2002 preserve examples of the original text.

| Unit | Assert |
| --- | --- |
| `abstract_adv_actor` | `m_cache != 0` |
| `abstract_script_expression` | `table[type] != 0` |
| `abstract_stationary_adv_object` | `m_image_ptr.get() != 0` |
| `adventure_map_window` | `data_ptr != 0` |
| `campaign_file_header` | `m_body_ptr.get() != 0` |
| `transition_calculator` | `tile.tile_ptr != 0` |
| templates of owned pointers | `new_ptr == 0 \|\| new_ptr != m_ptr` |

`config/symbols/variables.tsv` has all of them. The map has `NULL` only in the asserts of Microsoft's own library, such as
`szUserMessage != NULL`.

Preserve an explicit comparison such as `m_cache != NULL` when the evidence shows one. Both this and a bare
`m_cache` occur in conditions. The choice changes the inliner's cost by
[two tuples](../vc6/inliner.md#the-same-code-at-another-cost).
