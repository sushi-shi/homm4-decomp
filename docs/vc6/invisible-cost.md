# Source that leaves no code and still costs

The [inliner](inliner.md) counts tuples of the first pass, so two texts with the same code can give a caller another budget and
other calls. This page lists what a text can hold that no program shows. It answers two questions about a function whose
calls ask for a few tuples more or fewer: what could it be, and is it likely in this file?

About 430 forms were measured with small functions: the tuples of SP5's first pass, the code with `/O2`, and the code with the flags of
the debug build (`/Od /GZ`). RTM (build 8168) gives the same numbers, except where a second one stands behind a stroke.

The forms of the first two tables give the same bytes in both builds. A few change bytes and keep the size and the places of the calls
(a type of the same size, `a = b = 0`, `else` for `continue`); of the debug build of 2002 only the map exists, so nobody can see these either. The forms of the third
table change the size of the debug build, and the map can prove them or rule them out.

## Costs nothing at all

- `;` alone, parentheses anywhere, a comma for a semicolon, `(*p).x`, `this->x`, `M::x`, `::f()`, `!!x`, `1` or `true`, `0` or `NULL`, `'\4'`, `4U`, `sizeof`
- `i++`, `++i`, `i += 1`; `a < b` as `!(a >= b)`; `x << 2` for `x * 4`; `*(a + i)`; the order in `0 == x`
- `T x = f();` or `T x; x = f();` for a number or a pointer; two locals in one declaration or in two
- a default argument written out, a template argument written out, `new P` or `new P()`, a typedef
- `static`, `extern`, `typedef`, `enum`, `struct`, `using` inside a function, if nothing uses them; a `static const` or an enumerator for a number
- a pointer cast, `const_cast`, a cast of a float; `(E) x` where `x` is an `E`

## Costs something, and nothing shows it

| Form | Tuples | against |
|---|---:|---|
| **Blocks** | | |
| braces round one statement or several, `{}` as a statement | +2 | none; doubled +4 |
| `return;` at the end of a `void` function | +1 | none |
| a label | +1 | |
| `continue;` at the end of a loop's body | +1 | |
| **`else`** | | |
| `else` behind a `return` or `continue` | +4 to +6 | no `else` |
| `else { if (x) f(); }` | +2 | `else if (x) f();` |
| `else ;`, `else {}` | +4, +6 | no `else` |
| `else if (x) {}` | +14 | no `else` |
| **`switch`** | | |
| one `case` more that shares a body | +2 | |
| `case 3: break;` | +4 | |
| `default: break;`, `default: ;` | +2, +1 | no `default` |
| the last `break` | +1 | none |
| `break` behind a `return` | +1 | |
| **Conditions** | | |
| `if (x != 0)`, `if (x == 0)`, for a number or a pointer | +2 | `if (x)`, `if (!x)` |
| `if (b != false)`, `if (b == false)`, also for a call | +3 | `if (b)`, `if (!b)` |
| `if (a) if (b)` | +5 | `if (a && b)` |
| `if (x) ;`, `if (x) {}` | +8, +10 | nothing; `if (a && b) {}` +13, `if (p->x > 1) {}` +15 |
| `if (false) {}` | +9 | nothing |
| `P* p; if (p = f())` | -3 | `P* p = f(); if (p)` |
| `x ? 1 : 2` as `!x ? 2 : 1`, `x != 0 ? 1 : 2` | +1, +2 | |
| **Loops** | | |
| `for (int i = 0; ...)` | +3 | `int i;` in front, or `int i = 0; for (; ...)` |
| `long` or an enumeration for the counter | +2, +7 | `int` |
| `unsigned int` for a counter against `size()` | -2 | `int` |
| `while (n-- != 0)` | +2 | `while (n--)` |
| `const_iterator` | +3 | `iterator` |
| **`const`** | | |
| a local number, bool or pointer | +1, and +1 for each time it is handed on | not in a sum or as an index |
| a parameter that is no reference | +1 for each time it is handed on or compared | not when a member is read through it |
| `P const*`, `P const&` | +1 for each member that is read | `P*`, `P&`; a local `P const*` +1 more |
| a `const` member, or a pointer `T* const`, that the constructor sets from a parameter | +1 | none for a member that is a reference |
| a `const` member function | +1 for each member that it reads | none for calls and for a `mutable` member |
| a local object | +1 for each member that is read | none for calls |
| `int const f()` | +1 | `int f()` |
| `register` | like `const` | |
| **Types of one size** | | |
| `int`, `unsigned`, `long`, an enumeration for one another | +1 for each conversion, written or not | |
| a cast to the type that it has, in any spelling | +1 | |
| `(long) i`, `(unsigned) i` for an `int` parameter | +2 | |
| `bool b = n;`, `(bool) n` | +1 | `n != 0` |
| **Assignments** | | |
| `x = x + y` | +3; +6 for a member through a pointer | `x += y` |
| `x * 7 * 100` | +2 | `x * 700` |
| `a = b = 0` | -2 | two statements |
| `(void) f();` | +2 | `f();` |
| **Objects** | | |
| `T x(f());` | +4/+8 | `T x = f();` |
| `T x(y);` | +8 | `T x = y;` |
| `T x(1, 2);` | +4/-1 | `T x = T(1, 2);`, which makes a copy with RTM |
| `std::string t("a");` | +4 | `std::string t = "a";` |
| **Statements without use** | | |
| `assert(x);` in the release, `((void)0);`, `0;`, `"text";`, `&x;` | +2 | the debug build has a call for an assert |
| `x;`, `(void) x;`, `*p;`, `p->x;`, `a == b;` | +3, +5, +4, +6, +6 | |
| `return` or `break` that nothing reaches | +1 to +5 | |
| **Members and base classes** | | |
| `M::f()` in the own class, `p->B::f()` | +4, +2 | `f()`, `p->f()` |
| a call of a member function that a base class has, at any depth | +2 | one of the class itself |
| a pointer or an object handed on as its base class | +3 | as it is |
| `&a[0]`, `p[0].x` | +1, +2 | `a`, `p->x` |

The forms add up. The conversions show in names (`H`, `I`, `J`, `W4`) wherever a function takes or returns the value.

## Costs something, and the debug build shows it

| Form | Tuples | Seen in the debug build |
|---|---:|---|
| `if (b == true)`, `if (b != true)` | +3 | 1 byte |
| a local that nobody uses, without a value | 0 | 9 to 25 bytes, by the frame |
| a local for a constant | +4 | 20 bytes; an `int` takes 7 and [a dword of the frame](../matching/README.md#forms-of-2002) |
| `do { ... } while (0)`, `if (true) { ... }`, `while (0);` | +7 to +9 | 6 to 9 bytes |
| `if (0) f(x);` | +13 | 16 bytes and a call |
| `goto` to the end for `return` | +4 | 4 bytes |
| `x ? true : false` | +2 to +4 | 2 bytes less |
| `if (!x) ; else f();` | +4 | 2 bytes |
| an empty `switch`, an empty loop | +12, +10 | 21, 11 bytes |
| a call of an inline function that has an empty body | +4 to +15 | the call |
| `p.get() != 0`, `p.get()->x` for a counted pointer | +4 | the call |

A call of an empty inline function is a copy like any other: it takes a share of the budget and is one more site for the calls behind it. So
it is not the same as so many tuples. `t_adventure_ai::do_turn` 0x0047b720 lacks 62 to 74 tuples and five calls of the debug build. Five empty
functions there cost 65, and with them no amount from 0 to 48 tuples more makes it exact; the same cost without copies does.

## Is it a habit of the file?

A form that fills a gap in one function proves nothing, as many forms have the same cost. It is a witness if another function of the same writer
needs it. The budgets of 12,158 exact functions were worked out again with each form at all its places. "Needs the other" counts the functions
that would then lose a call or a copy, so the form does not stand there everywhere.

| Form, wherever it could stand | Functions with a place | Needs the other | Units |
|---|---:|---:|---:|
| `if (p)` for `if (p != 0)` | 2918 | 136 | 68 |
| `b == false` for `!b` | 1362 | 59 | 31 |
| `if (a) if (b)` for `&&` | 2296 | 176 | 80 |
| `x = x + y` for `x += y` | 895 | 57 | 32 |
| `int i;` in front of the loop | 573 | 17 | 13 |
| `for (int i` where ours has it in front | 654 | 33 | 26 |
| `else` behind a `return` | 1893 | 105 | 44 |
| **no** `else` behind a `return` | 93 | 11 | 9 |
| a closing `return;` | 3127 | 59 | 35 |
| braces round single statements of an `if` without `else` | 3786 | 144 | 66 |
| the same in an `if` with `else` | 815 | 28 | 22 |
| the same in loops | 464 | 22 | 11 |
| **no** braces round a single `if`, `for` or `while` inside an arm | 703 | 12 | 10 |
| **no** braces round any other single statement | 31 | 0 | 0 |
| braces round each `case` | 177 | 10 | 8 |
| `const` on every local that never changes | 1905 | 45 | 30 |
| `const` on every parameter that never changes | 1529 | 22 | 14 |
| `T x(f())` for `T x = f()` | 778 | 46 | 31 |
| `T x(y)` for `T x = y` | 230 | 12 | 7 |
| **no** asserts | 847 | 30 | 16 |

What it says:

- `if (p != 0)`, `x += y`, `for (int i = 0;`, `&&`, `T x = f()` are the forms of the team. Where a function asks for something else, look for another cause first.
- **Braces round a nested statement were a habit**, `if (a) { for (...) ...; }`: without them 12 functions lose a call, among them the readers of the map
  header (14 tuples), of the player, of the battlefield (10 each) and `create_building_windows` 0x008aed50 (12).
- **Braces round a simple statement are proven nowhere.** No exact function needs them, and 169 cannot have them everywhere. `t_town::read`
  and `update_text_and_creators` are exact with some, which are chosen and not proven.
- For a loop whose body is one statement the traces of 563 units say the same. When that statement is an `if` or another loop, nine exact functions
  need the braces and two cannot have them. When it is a simple one, none needs them and nine cannot have them, among them
  `t_battlefield::initialize` 0x00561150 (95.90 with them, compiled with both compilers).
- A closing `return;` was no habit either: of 210 exact functions that return nothing and take an object with a destructor by value, 50 would have other calls.
- `else` behind a `return` is needed in 11 functions, five of them readers, up to 30 tuples of it in that of the map header.
- `const` on a parameter is no habit: the names of 2002 show `T* const` in one function only, `add_text` of the campaign dialog. `== true` is proven by the
  debug build in more than twenty units, `sorted_clip_list` and `image_sequence` among them, so `== false` is likely there too.
