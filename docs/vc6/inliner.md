# Which calls the compiler replaces by a copy

`C2.DLL` decides about inlining before anything else, function by function. `homm4 vc6 check` works out every
decision from these rules and compares it with what the compiler did. Names in `code style` are places of `config/vc6/names.tsv`.

## The rules

1. **The budget of a function is twice its own cost**, at least 1000 (`inlineBudgetFloor`) and at most 35000
   (`inlineBudgetCap`). The cost is the number of tuples that the first pass wrote ([README](README.md#cost)). So a function that is
   itself longer than 500 tuples can take in more than a short one.
2. **The calls of a body are listed first, then decided in their order.** Calls that can never be a copy are left out of the
   list; see below.
3. **A callee with a cost of at most 40 (`inlineFreeCost`) is always copied** and takes nothing from the budget.
4. **A larger one is copied when its cost fits into what is left of the budget**, and then takes that much.
5. **The calls inside a copy are decided at once, before the next call of the body.** They get `what is left / the
   sites left in the body`, this one included. What they spend is taken from the body's budget too.
6. Nothing is copied deeper than 8 levels, and nothing with a cost once the function has grown to more than 35000
   (`inlineSizeCap`).

`__forceinline` skips the budget. `inline`, a body in the class and a template do not: they only make the first pass keep the body
whatever its cost. An ordinary function is kept below 175 (`inlineSaveLimit`), and then it is treated like an
inline one.
An example on each side in adventure_map: a cost of 173 was copied, 178 was a call.

A `static` function is kept whatever its cost, like an `inline` one; a function in an unnamed namespace is not, because its name is
external for this compiler. Seen in the campaign editor's editor_army: `read_patrol_info` costs 349. As a `static` function it was
listed and took 349 from the budget of `t_editor_army::t_impl::t_impl(…, std::streambuf&, int)` 0x005603e0, although it stayed a
call. In the unnamed namespace it takes nothing, and only then the calls behind it are the ones of the original.

## What follows from them

- **One more call late in a function changes the calls before it.** Rule 5 divides by the number of sites left, so every nested
  budget of the earlier calls gets smaller. A call too many or too few shows up in nested copies first: `begin()` or
  `_Buynode` is a call at one place and a copy at another.
- A free call counts as a site. Three small accessors at the end of a function are three more parts to divide by.
- **The end of a block destroys its objects even where nothing arrives.** The first pass leaves the destructors at `}` out only
  if the last statement of that very block is a `return`, `break` or `continue`. After `if (...) { return a; } else { return b; }`,
  a `switch` or an endless loop that is left by `return` only, or an inner block with the `return`, it writes them once
  more. The second pass removes them as dead code, but each was a site and was paid for. So `else` after a `return`
  leaves no trace in the code and gives other calls before it. When `predict-inline` wants as many sites more at the end as the
  outer blocks have objects with a destructor, it is this. Example: `select_wandering_destination` 0x004814b0 has four.
- **An `else` after a `return` or `continue` costs 4 tuples and makes no code**, and 2 more when nothing reaches the end of
  the function then. The debug build does not show it either. So a function that agrees with the debug build in every
  call and wants a few tuples more may have such an `else`. Example: `get_random_name` 0x004d9ef0.

  | Source | Cost |
  |---|---|
  | `if (x) return 1; g(1); return 2;` | 32 |
  | `if (x) return 1; else g(1); return 2;` | 36 |
  | `if (x) return 1; else { g(1); return 2; }` | 38 |
  | `while (h(x)) { if (h(1)) { g(2); continue; } g(1); }` | 53 |
  | `while (h(x)) { if (h(1)) g(2); else g(1); }` | 58 |

- **`T result(left);` costs more than `T result = left;`** for a class with constructors, and the code and the debug build are the
  same: 8 tuples for a class that is copied bit by bit or has a destructor, 4 for one with a copy constructor of its own. For a
  number, an enum or a structure without constructors both cost the same. The original has `result(left)` in the operators of
  `t_screen_point`, `t_map_point_2d` and `t_map_point_3d` (its 312 exact users of `+` and `-` on `t_screen_point` allow no other
  cost than 53), and `result = left` in those of `t_rational` (49 to 51 only, by `raw_cell_hit_test` 0x00564540).

- **An `operator=` made by the compiler costs 42 when it assigns one base class, and 39 when it assigns one member.** One written
  by hand for a base (`base::operator=(other); return *this;`) costs 40. As 40 is free, the cost can tell a member from a base.
  Example: `t_handler_1`.

- **A destructor made by the compiler costs 35 for one member and 16 more for each further one**; a base class adds 17. So one
  with a single counted pointer is free, one with two is not.
- **`t_base::f(x)` costs 2 more than `f(x)`** when the class does not have an `f` of its own. The code and the debug build are the
  same. It matters at the limit of 40: `t_adventure_object::set_global_id` has 41 with the name of the base.

- **An object in a branch that is never taken leaves a mark.** When a constant decides a branch, in the function itself or in
  a copy that was called with a constant, the second pass removes the code but keeps the exception state of each object in it.
  Such a state has no action in the unwind map. An object with an empty destructor still has one.
  So a state without an action in the original names a dead branch with one object: `key_down` 0x004be7b0 has two from
  `sleep_selected_army(false)` and `(true)`, each of which removes one of two message texts. `vector::swap` leaves one (the branch
  for unequal allocators) and a `std::string` operation with a `try` block two.

### The same code at another cost

Two texts can have the same release code and the same debug code and still move the budget: `if (x)` and `if (x != 0)`, `a && b` and
two nested `if`s, a pair of braces, a `const`. They explain a few tuples too many or too few when every call agrees with the debug
build. [Source that leaves no code and still costs](invisible-cost.md) lists the forms with their cost, what the debug build would
show, and in how many functions each one is ruled out or needed. Choose the form that the rest of the file uses; none of them is a
reason to write what nobody would write.

"One pair of braces would fit" can always be read as "one `assert` would fit", for both cost 2, and the assert is the likelier one:
the game has hundreds, and `create_buttons` 0x0083eeb0 was solved by one. In the debug build an assert is a call of `__assert`, so
a function that agrees with it there lacks none that the 1.x versions had; what an add-on brought it cannot show. Then look at the
types: `mark_gate` 0x00577b00 has to cost 175 or more so that its two callers call it. It costs 174 with a `t_map_point_2d` for the cell
and 177 with a `t_map_point_3d`, and both have the same release code and the same distances between the calls of the debug build.
An assert is ruled out there: the release of July 2002 (Simplified Chinese 1.1) calls it too, and the debug build of October has none.

The declaration of a class does not count: `struct` or `class`, who may use a member, a copy constructor of its own, members in a
structure or in a union, `mutable`, `throw()`; nor does a local type.

Code that a constant switches off (`if (false)`, or a condition that is false only when its function is copied) costs as much as
other code and leaves no instruction. It can still be seen: an object with a destructor in it leaves a state without an action
in the exception table, one for each copy. The library does the same: `vector::swap` has a branch for unequal allocators.
`reinforce_army` 0x00487270 has one such state, and `shuffle_armies` 0x00486f80 two: the artifact list of `swap_artifacts`, which is
switched off. The Mac version keeps an empty function where such a call stood.

Three signs name such a block when nothing calls for it in the code. `t_adventure_ai::do_turn` 0x0047b720 has all of them:

- **The function lacks a large amount of its own cost**, here 62 to 74 tuples with both compilers. Conversions of a type explain a few
  tuples, not sixty.
- **The original has more lines.** `PROFILE_BLOCK` keeps the line numbers of Complete's own source (the `#line` above it). Between the marks of `do_turn` and
  `start_turn` lie 71 lines, in our text 52; over the next 623 lines the two differ by one.
- **The debug build has calls there that the release lacks**, four behind the first `m_log.flush()` and one behind the second.

The exception table then says what is in the block: here no state without an action, so no object with a destructor. A trial with
four and one calls of a member function under `if (false)` is exact with both compilers. Functions that are empty in the release are out: five
copies take shares of the budget, and no cost from 0 to 48 beside them gives the calls of the original. What the calls are is not known.

### What a helper costs is proven

A function that lacks cost can lack it in its own text or in what is copied into it. The two count differently: 1 tuple more in the
function itself raises its budget by 2, 1 tuple more in a copied function lowers it by 1 for each copy.

For the shared helpers the exact functions answer it. Change the cost of such a helper by 1 in the replay, or the price of each call
of it, and some exact function gets other calls. So these have the right cost to the tuple:

- `t_counted_object::add_reference` (34) and `remove_reference` (59);
- the constructors, the destructor and the assignments of `t_counted_ptr`, and those of `t_counted_ptr_base` but for its two plain
  constructors, which may cost up to 3 more;
- `t_external_string::get` (41) and the conversion to a string;
- `get<T>` (52) and `put<T>` (51) of a stream, `t_streambuf_read_failure()` and `t_streambuf_write_failure()` (54 each);
- the destructor and the assignment of `t_handler_1`.

An open function whose copies are only such helpers lacks something of its own.

If one of its copies is a helper that is not in this list, the helper may be what is too cheap or too dear. Both compilers together say
it: work out for each helper how many tuples more or fewer give the right calls, with SP5 and with RTM, and keep the helpers with a number
that suits both. Two examples:

- `stamp_object_image` 0x00406f00 was wrong with the text of the debug build, and no change of the function itself was right for
  both. `t_abstract_adventure_map::get_screen_point`, which its shadow copies, with 1 to 5 tuples more is.
- `operator+(t_level_map_point_2d const&, t_map_point_2d const&)` must cost 45 to 49. So it has `result = left`, although the other operators
  of its header have `result(left)`, which would make it 53: the transitions of the roads 0x008c3180 and three more functions are wrong then.

A form that is dearer with RTM alone crosses the limit of 40 there alone, so a const container is the first thing to try when only the
Chinese edition differs ([the table](#sp3-and-sp5)).

The name of a function in the debug build fixes the price of its calls, because it tells the class, the result and each parameter.

## Calls that are never replaced

| `homm4 vc6 predict-inline` says | Meaning |
|---|---|
| defined in another unit | no body here. If the original has a copy, the body belongs into a header |
| through a pointer | a virtual call or a call through a variable |
| not inline, cost N of 175 or more | an ordinary function that is too large to be kept |
| the first pass keeps no copy of it | it takes `...`, or stands under `#pragma auto_inline(off)` |
| has a try block, has a \_\_try block, is naked | |
| has exception states, the caller has none | the callee owns an object with a destructor, and nothing in the calling function itself does |
| has exception states, called from a copy | the code of the pass has this case; no call of our units is one |
| recursive | the function is being copied already |
| an argument is an object that is built in place | an object with a constructor is passed by value and built on the stack by a conversion or another constructor. Neither that call nor the calls among its arguments are copied |
| returns an object and has exception states | **the copy is made, paid for and then thrown away.** `operator+` of `std::string` is the usual case: each costs the budget 73 |

Apart from these, an ordinary function that is a call although the budget has room for it costs 175 or more. C1XX.DLL clears the
mark for copies through a second switch too (SP5, 0xd8120), but of 64 small test functions only the one under the pragma and the
one with `...` lost it: statics of a function, a file and a class, thread and imported variables, local classes, unnamed namespaces, `goto`,
`throw()`, `__asm`, `try`, `_alloca`, recursion and calling conventions all keep it. Six more places clear the switch for a
symbol of a kind that we have not identified.

## Against the original

`homm4 vc6 predict-inline TARGET` shows each call of a function under its source line: `copy` or `call`, why, and a mark
where the original has something else.

```
   30 | m_bitmaps = g_bitmaps.get();
        t_cached_ptr<t_bitmap_group>::~t_cached_ptr<t_bitmap_group> copy  cost 60 of 1164
          t_cached_ptr_base::remove_reference            call  cost 59, budget 58    <-- the original has a copy: budget 59 or more
One of these changes gives all of them:
  9 to 37 tuples more in the function itself
```

Here the source had `t_screen_point origin(0, 0);` where the original assigns the point in a statement. Ways to use it:

- **Begin with the first mark** and run it again after each change: the decisions after it depend on it.
- **A budget that is too small** asks for more code of the function itself, or for fewer calls after the place; one that is too
  large for the opposite. `homm4 vc6 cb` counts the tuples of each line. What is missing is a statement or a helper
  of the original, not a filler.
- **"spent for nothing"**: the function was paid for and then not copied, because it returns an object and has exception
  states. A shorter body of it leaves more for the calls after it.
- **"no call" at a function of another unit** is no inlining: the source has a call too many, or the compiler merged two equal ones.
- **"no address is known for ours, but ... has the same code"** means that the linker may have kept another function in place of ours
  ([folds.tsv](../../config/retail/folds.tsv)), or that the source should name the other one.
- **"The calls agree"** and the function still differs: look elsewhere, at registers, the order of blocks or the source.

The last lines come from working out the decisions again, with up to 600 tuples more or fewer in the function itself and
up to 12 sites more or fewer at its end, or with up to 60 tuples more or fewer in one of the functions that it calls:

- **"One of these changes gives all of them"**: every call that such a change can move is then the original's. One missing
  statement is a likely reason. When a few tuples in a small helper are enough, compare that helper first: with its size
  in the debug build (`homm4 sema shape`) and with other functions of the original that contain it.
- **"The first of them needs one of these"**: there is more than one reason. Find the first one and run it again.
- **"No change of its length or of its end alone gives the first of them"**: the reason stands before the mark.

The marks are worked out from the calls that both functions have, by address, and can be wrong. Units compiled with another
`inlineBudgetFloor` (500 and 2000) stood for a wrong source once. Of 476 exact functions whose decisions changed, all marks were
right in 378 and the first one in 437; 6 had no mark although they differed. The 1,656 functions whose decisions stayed the
same had none. The decisions worked out for the other floor, from the trace of the untouched compiler, were those of
the changed compiler in 5,646 of 5,648 functions, 917 of which the floor had changed.

These numbers were measured before the lengths of called functions were tried too. In 145 such functions (46 units, a floor of
2000) all marks were right in 89 with them and in 90 without; the first one was right in 123 both times.

## SP3 and SP5

The rules and all the numbers are the same. SP5 seems to copy more because its first pass writes fewer tuples
for a returned object, which it builds directly in its place:

| Source | SP5 has |
|---|---|
| `return T(...);` | 2 tuples less |
| `T x = f();` | 5 tuples less |

`list::begin()` costs 43 instead of 45, `end()` 38 instead of 40. Compiled by SP3, 19 of 787 functions of 35 units of this game
get another set of copies.

Where the limit of 40 lies between the two numbers, the same call is free with SP5 and paid with the older build (RTM, build 8168, counts
like SP3), and every call behind it has that much less left:

| Source | SP5 | SP3, RTM |
|---|---:|---:|
| `end()` of a const list or map (38 and 40 if it is not const: free with both) | 39 | 41 |
| `bitset::operator[]` | 39 | 41 |

So when a function is exact with SP5, and with RTM some call behind a loop is made that ours copies, ask whether the container is const.
The debug build does not show it. `t_adventure_map::remove_by_deletion_marker` 0x004df4b0 was solved like that. A member called through its
base class is the other case that nothing shows: `t_abstract_tile&` for `t_abstract_adventure_tile&` makes six calls cheaper by 2 each (the reference itself costs 3),
and `t_adventure_map::remove_visibility` 0x004e0a60 is exact with both compilers.

SP5's second pass has one new reason to refuse a callee, a mark on functions that take `...`. The first pass keeps no
such body in either build, so it changes nothing.
