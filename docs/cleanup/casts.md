# Casts

Each cast either has a reason or goes. The reason is a function of Windows or of a library, a number that is really cut to
fewer bits, or a type that the debug map proves. In all other cases a variable or parameter has the wrong type.

| Cast | When it is right |
| --- | --- |
| `static_cast` | a smaller number, a base class to its own class where the program knows it, a step of an enumeration without a call of `enum_add` in the debug build |
| `t_type(value)` | the same for a number or an enumeration in a longer expression |
| `dynamic_cast` | a question for the class of an object. It leaves a call of `__RTDynamicCast` with both classes, so the program proves each one |
| `const_cast` | the debug map has a function with `const` and what it needs without. Also the pair of getters with and without `const` |
| `reinterpret_cast` | bytes from a file, a message or a bitmap, and structures of DirectX |
| `(type)value` | only in [counted_ptr.h](../../include/game/counted_ptr.h), where the class is not declared in full |

From `void*` a `static_cast` is enough. A `reinterpret_cast` between two classes of the game is always a wrong type somewhere.

A cast can have a price without a trace in the code. One to the type that the value has already gives no instruction, but
the inliner counts it: [inliner](../vc6/inliner.md#the-same-code-at-another-cost). So take a cast out and
compare the functions that contain it, not only the one with the line. A `double` that goes into a `float` or an `int` calls
`__ftol` or stores and loads again; there the cast only silences the warning, and the code is the same without.

## How to search

```sh
homm4 debt --sites "needless cast"        # to the type that the value has already
homm4 debt --sites "reinterpret_cast"
homm4 debt --sites "const_cast"
homm4 debt --sites "C cast"
```

On 25 December 2026: 3 needless casts (12 stay), 3 `reinterpret_cast` (18 stay), no open `const_cast` (41 stay), 2 casts in
the C form (8 stay). The three `reinterpret_cast` are in `network_manager`, which reads the head of a message from an array of
`char`.
