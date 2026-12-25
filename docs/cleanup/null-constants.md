# Null pointer constants

A null pointer is written `0` here, as the authors wrote it, and `NULL` does not occur in `src/game` and `include/game`. Both give
the same code: `NULL` is `0` in the C++ of Visual C++ 6. But the choice is not free, because the debug build of October 2002 has
the text of its asserts, and they quote the source:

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

The same texts show the comparison written out: `m_cache != 0` and not `m_cache`. In a condition both forms occur, and they
cost the inliner [two tuples more or less](../vc6/inliner.md#the-same-code-at-another-cost). Where neither the cost nor an
assert decides, use the form of the rest of the file.

A `bool` receives `false`, and the end of a string is `0` or `'\0'`, as the file has it.
