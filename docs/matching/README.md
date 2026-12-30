# Matching one function

(A function that is exact and may still be written otherwise than the original: [The second target](second-target.md).)

This goes through one function from the machine code to a score of 100%. The function is
`insert_commas` in the unit `abbreviate_number`, which writes 1234567 as 1,234,567.

## 1. Read the original

```sh
homm4 sema rva 0x00401450       # which unit and function an address belongs to
homm4 sema disasm 0x00401450    # its machine code; calls have names where one is known
homm4 sema xref 0x00401450      # who refers to it
```

The loop divides by 1000 and calls `format_string` with a string at `0x00a49650`:

```sh
homm4 sema rva 0x00a49650       # '%03i'
```

`config/symbols/functions.tsv` holds the name `?insert_commas@@YA?AV?$basic_string@...@@H@Z`. The decorated name
gives the return type and the parameters: `std::string insert_commas(int)`. It is of kind `static`.

## 2. Write it

The source file has the name of the unit, `src/game/abbreviate_number.cpp`:

```cpp
VA(0x00401450, 0x20b)
static std::string insert_commas(int number)
{
	std::string result;

	while (number >= 1000)
	{
		result = "," + format_string("%03i", number % 1000) + result;
		number /= 1000;
	}
	if (number > 0 || result.empty())
		result = format_string("%i", number) + result;
	return result;
}
```

`VA` ties the definition to its address. The size stands in `config/retail/functions.tsv`, and a wrong one stops
the build. A new unit also needs an entry in `config/units.toml`:

```toml
[[unit]]
unit = "abbreviate_number"
source = "src/game/abbreviate_number.cpp"
flags = "game_o2_ob2_mt_gx_gr"
```

## 3. Compile and compare

```sh
homm4 build --fast abbreviate_number
```

This prints each function whose score moved, and then what could not be compared, for example:

```
[build]   unnamed: _k_suffixes has no address; it may be 0x970358 (6 uses)
```

The proposal comes from the place where the original has its reference. Check that the address holds what you
think (`homm4 sema rva`), then write `DATA_AT(0x00970358)` above the variable. Vendor data and what the compiler
makes on its own get a row in `config/retail/names.tsv` instead.

Then look at the first difference:

```sh
homm4 sema diff insert_commas --summary      # all views in one table, and what to look at next
homm4 sema diff insert_commas --structure    # blocks side by side
homm4 sema diff insert_commas --source       # the same with our source lines
homm4 sema diff insert_commas --why-bytes    # the first byte that differs, and its kind
```

With the condition written as `result.empty() || number > 0`, the score falls to 98.60%. The summary says `branches flips`, names
the source line and proposes `--branches` as the next view. The original tests `number` first.

When the statements look right and the code still differs, ask the compiler ([docs/vc6](../vc6/README.md)):

```
homm4 vc6 predict-inline 0x00401450    # a call too many or too few: every call, copied or not, and why
homm4 vc6 predict-inline 0x00401450 0x00401600 --out DIR    # several at once: one start for all, one file for each
homm4 vc6 flow 0x00401450              # an epilogue or the end of a block too many or too few
homm4 vc6 registers 0x00401450         # then: the first value with another register or place in the frame, and why
```

The second also tells when our function is the original's as soon as another function stands before it. Then
nothing is wrong with its source: the unit lacks a function in front of it, often the initializer of a constant in a header.

## 4. Commit

Commit the source, and not the tables of scores: `homm4 status update` writes them after a build of all units.

## References that need a reason

- **A folded function.** The linker kept one copy of functions with equal bytes and equal references, but it never
  mixed the two kinds: ordinary functions were folded with ordinary ones, inline and template functions with their
  like. 49 bodies stand in the executable exactly twice, once of each kind, for example `xor eax, eax; ret`. Of the
  6,000 ordinary functions only five equal pairs are left. So the copy that a vftable or a call names also says
  whether the function was ordinary or inline. A call to a folded function may go to an address with another name. If
  the bodies are equal *and* there is a reason why ours was folded there, add a row to `config/retail/folds.tsv`.
  The five pairs lead to a static variable or function of their own object, and such functions LINK never folds. So a pair that
  stands twice has a static below it, and one that was folded has none. The copies of an inline function or of a template that
  LINK kept in a later object than the first one that calls the address had another name than those in front: another type, or a
  function of each file.
- **A tier C name** in `config/symbols/functions.tsv` may be wrong. A claim in the source replaces it.
- **`missing`** in one unit and **`extra`** in its neighbour can mean that the border between the two units in
  `config/retail/link-order.tsv` is wrong. Units without ordinary functions have uncertain borders.

## Everything about one function

`homm4 evidence TARGET...` runs one after the other what the sections below explain: the score, `sema diff` in three views, the
code of the executable, the compiler's inline decisions, the debug build with the reading note, the Chinese edition and the Mac's
calls. `--only` and `--skip` choose sections, `--out DIR` writes a file for each. It has no logic of its own.

## Two helpers with the same code

Some pairs of helpers give the same code on Windows, and the debug build has only the places of the calls, not whom they
call. There the [Mac program](mac-program.md) can speak: CodeWarrior keeps a function of its own for each type and calls a
virtual function through the table of the class that the source names. Compared on 25 December 2026, all 6,909 paired
functions with 65,880 calls:

| The pair | What the Mac shows | Other than ours |
| --- | --- | --- |
| `get<T>` and `put` for types of one size: `int`, `long`, `unsigned long`, an enum | the type: 65 functions, 1,995 calls in 551 of ours. `0x56c7c0` is `int`, `0x56c9a0` is `long` | 44 functions, all changed |
| `stream << value` and `put(stream, value)`, also for reading | the operator. For `bool` and `unsigned char` it is copied and no call stands there | `t_resource_file_dir::write` and `t_adventure_frame::game_over`, both changed |
| a virtual function through a second base class or through the derived class: `get_hero()` and `get_const_hero()` | the place of the table: `4:0x20` and `0:0xfc`. 14,784 calls in 3,549 functions | three, all changed. `t_adventure_frame::dig` also turns with the number of symbols in front of it |
| the same, if the second base class only hands on to one table: `get_creature()`, `get_attack_range()` | nothing | |
| `get()`, the conversion, `->` and `*` of a counted or cached pointer | nothing: both compilers copy them, one load is left | |
| a const and a plain getter, or a twin in the base class, each with its own address | which one is called | none |
| two functions of equal code, which LINK folds to one address: `get_type()` and `get_model_type()`, the const and the plain `get_current_player()` | the call leads to another function than that of the pair, with the same code. All 7,594 paired functions compared | five calls, all changed: `on_move_begin`, `sink_object`, the `initialize` of the town and of the gateway, `process_arriving_caravans_list_waiting_caravans` |

The rules of the Mac's page hold here, too. The type counts only where the function lives on unchanged: of 86 functions
whose types differed 26 are the Mac's own code, which writes an array or a point value by value. The type must also be
exact: a value of another type than the member makes a copy, so `put<int>` on an `unsigned long` member cannot stand, and
then the member is the `int`. That gave 7 members their types. Build the users of the header, too: `get<int>` goes into a
`long` member at `t_saved_game_header::version`, and with an `int` there `t_adventure_map::read` copies other helpers.
`config/reviews/mac.tsv` has a row for each function.

## Statements that the release code cannot show

Two spellings can give the same release code, and an inlined function has none of its own. For such questions there is
the debug build of October 2002: its linker map gives the size of every function and the offsets of its calls. Without
optimization each statement keeps its own code, so equal sizes and offsets mean, almost always, the same statements.

The build is of October 2002, but its source is that of the 1.x versions: it has every class of theirs, and not the 38 that 2.2
brought with the add-on, such as the network code, the Coliseum and the passwords. So a function that agrees with it can still have a
statement of 2.2 or later in Complete. As long as it is not exact, look for that too.

```sh
homm4 sema shape abbreviate_number              # every function of a unit, those of its headers included
homm4 sema shape get_grail_spell_bonus          # one function: where it differs, with our source lines
homm4 sema shape t_owned_ptr::reset             # a member of a template: all its instances. The first time it compiles every unit with one
homm4 sema shape --helpers adv_shrine           # inline functions that its first user no longer calls, and shorter functions
homm4 sema first                                # inline functions that a unit of ours uses before their first user of 2002
homm4 sema first --lost                         # the other direction: inline functions of 2002's object that ours never calls
```

Use it when a unit is written, also when all its functions are exact, and for each new class or template in a header. It
is evidence only. No score depends on it.

| Result | Meaning |
|---|---|
| `equal` | same size, calls at the same offsets |
| `size differs`, `calls differ` | another statement, declaration or type. Look at one function to see where |
| `not used there` | the function agrees, but this unit did not use it. The linker keeps an inline function from the first object that holds it, and here that is a later one. So the unit calls something else |
| `not in the debug map` | new in Complete, or with another signature; or we call a function that the original did not |
| `not in our source` | the unit had this function. If it is inline, the unit also used it |

An example. The release code of `get_grail_spell_bonus` was exact, but this came out:

```
  first difference: our call 1 of 2 stands at +23, call 1 of the debug build's 3 at +28: __chkesp
  +0 to +23 of ours (0x23 bytes, calls inside: none) is +0 to +43 there (0x43 bytes, calls inside: 28)
  +0    ; src/game/abstract_grail_data_source.cpp:12 | {
  +f    ; src/game/abstract_grail_data_source.cpp:13 | if (gets_global_grail_effects(town_type))
```

From call 1 on, everything agrees. In front of it the debug build has 0x20 bytes and one call more: two comparisons of
a parameter, three arguments and a call. That is `assert(town_type >= 0 && town_type < k_town_type_count);`.

With as many calls on both sides, the command compares each stretch between two calls:

```
  +40e to +5e8, the call of ?push_back@...: 15 bytes more there, 0x1e9 for 0x1da
```

**A rule of thumb for each place.** The debug build is older, and many of its differences are not in the statement where they show.
The command adds a word where the length of a difference fits such a cause:

| Word | What the length fits |
|---|---|
| `the signature` | 2002 has the callee with other parameters: a push more or less, 1 to 7 bytes |
| `the class` | the class was smaller there: 3 bytes for each offset of a member or a virtual function from 0x80 on |
| `the frame` | the function had fewer or smaller locals, or others lie near EBP: 3 bytes for each mention. In front of the first call: [the prologue](#forms-of-2002) with another number of locals |
| `the constant` | in front of the first call: one local more that is set to a number |
| `the registers` | 1 or 2 bytes behind an earlier difference |

```
  +17d to +18b, the call of ?get_screen_rect@...: 3 bytes fewer there, 0xb for 0xe (rule of thumb: the frame)
```

In the list of a unit a function has the mark `[rule of thumb: ...]` if a word fits every place. The word is a guess from the length and
no proof. `the frame` can still be a wrong name of a local, or one local too many. Look at the places without a word first.

**The first user.** The debug map lists an inline function, or an instance of a template, under the first object of the link
that holds it. So no unit that was linked before that one used it. `homm4 sema first` lists every place where ours does:

```
equal                 char get(streambuf &)
    first in combat_header_table; ours in army: t_army::read(streambuf &, int)
```

`t_army::read` has the size and the calls of the debug build, and yet it cannot read a `char`: army is linked long before
combat_header_table. The type is another one, `signed char` here. The same argument finds `get()` where the original had
`operator->`, a helper of a later version, and a container of another type. It excludes and does not say what stood there. For
that, look at Complete's code and at the functions the unit did use. Where the caller is not `equal`, or not in the debug map,
Complete may really have a new statement there.

Often a sister of the function is what the unit did use: another way out of a counted pointer (`p.get()`, the conversion, `p->`,
`*p`), or the same function with or without `const`. Both calls are as long, so `equal` does not show it. `homm4 debt --sites
"call 2002 lacks"` lists these places with the sisters. In `t_player::get_income_text`, `(*garrison).get()` could not be, since
score_computer is the first object with it, and `operator*` comes first in player. `add_creature_array_income(**garrison, ...)`
then gave the size and every call of the debug build. So try the sister before you change anything else in such a function.
A file that has changed since its debug object was made is not in the list. With the names of units the command compiles them first.

**A lost call.** The other direction names calls that no release shows, since the inline function has no effect there: an assertion, a
local that nothing reads, `a != b` where ours has `!(a == b)`. `homm4 sema first --lost` lists the inline functions that the object of 2002
holds and nothing of ours calls, and where the caller must be. Behind its ordinary functions an object has the inline ones in the order of
their first use, so the caller stands between the callers of the neighbours. Members of a class template say nothing about the place: they
stand together, in the order of the class.

```
adventure_path_finder: t_adventure_enemy_marker::get_army() const
    called there by one of 1 that differ: find_enemy
```

A row with `every function there counts as equal` is a wrong call in one of them, or in an inline function that is lost, too. In the other rows Complete's change can explain it. A
type that only 2002 has gets one line for the unit: a container of another length, a pointer of another kind.


The debug map also names the asserts of inline functions: the text of each stands in it as a string (`??_C@_...`), next to the
path of its header. An `assert` of a `.cpp` file has only its size.

The number of bytes narrows a missing statement down, for locals of four bytes:

| statement | bytes |
|:---|---:|
| `x = 0` | 7 |
| `x = y` | 6 |
| `x++`, `x += 5` | 9 |
| `if (x)` | 6 |
| the jump of an `else` | 2 |
| `int const k = 5`, even when each use is folded | 7 |
| an early `return;`, `return false;` or `return 5;`, 3 more if the end is more than 127 bytes away | 2, 4 or 7 |
| `x = c ? a : b` instead of `if` and `else` | 6 more, for a temporary |
| `assert(x != 0);`, with a call | 26, or 29 from line 128 on |
| the same with `x >= 0 && x < 7` | 6 more, and 3 more again if the number is above 127 |
| the same with a member `m_x` | 3 more for each comparison, or 6 if it lies above offset 0x7f |
| `assert(!text.empty());`, or another member that returns `bool`, with two calls | 40 from line 128 on |
| the first call of a function that had none, for `__chkesp` | 10, with another call |
| `private t_uncopyable` as base, in each constructor, with a call | 8, or 11 behind another base |
| `x = std::numeric_limits<int>::max()` | a call, where a number has none |

A single byte is a register. `add`, `sub`, `and` and `cmp` with a constant above 127, and loads and stores of a global, take
one byte less with EAX, and each load takes the next of EAX, ECX and EDX. So one load more or less changes such instructions
further down by a byte. In `compute_rows` of `scale_bitmap`, 5 bytes in one stretch and 3 in the next were one copy of an
`int` in front of both, `int fraction = start_fraction;`. In the release build that copy leaves no instruction, but it
decides which registers the loop uses.

Each mention of a local that lies more than 0x80 bytes from EBP takes 3 bytes more. Its place comes from its name:

- The scopes of a function follow each other in the order of the source, an inner one behind the one that holds it. The
  variable of a `for` belongs to the scope around the loop.
- In a scope the locals are sorted into 16 buckets. With `h = (h >> 4) + 4 * h + c` over the characters of the name, the
  bucket is `((h >> 16) ^ (h & 0xffff)) % 16`. In one bucket the local declared last comes first.
- Temporaries come behind the locals.

So 3, 6 or 9 bytes can be only the name of a variable; a difference that 3 does not divide is a statement, a type or the
length of a jump. In `t_bitmap_layer_16::copy`, 10 bytes in front
of a `memset` were `dest_shift = 0;`. A loop further down had 14 bytes more there; with its two branches exchanged it was 15.

The gaps between calls name some statements by themselves. `if (!f(x)) return false;` in a function that has one local with a
destructor gives a gap of 0x1c from `f` to the destructor and one of 0x14 from there to a call like `m_x.swap(y)`, or 0x17
with `this` far from EBP. In `t_stack_with_backpack::read_from_map` these two gaps showed a call of the function of the base
class, which only returns true and leaves nothing in the release code but other decisions of the inliner.

- The debug build is older than Complete. A difference can be a real change, and then the release code decides.
- It still proves the rest of a function that Complete changed. Take Complete's additions out of a copy and compare that one. For
  `t_adventure_frame::evaluate_victory_condition` the copy has all 126 calls at their places, and it needs `is_out` in the first loop
  and `owner` in the last branch for it.
- A call that only the debug build has is not always debug text: `t_abstract_combat_creature::redistribute_artifacts` asks three
  virtual functions there, while the releases of March and July 2002 have Complete's code, which asks one.
- Offsets do not name what is called, nor show constants, offsets of members or the direction of a comparison.
- The size of an inline function and of the last function of a unit is known to 16 bytes only.
- An `assert` hands over its line number, which takes 3 bytes more from line 128 on. `homm4 sema shape` accepts these 3 bytes.
- Initializers are compared in order, because their numbers move with every header. Where the debug build lacks the two
  of `<string>`, the command says so: the common header is younger.

### Functions of the debug build that our source lacks

`config/reviews/absent.tsv` lists the ordinary and static functions of the debug build that our source does not have, or has under
another name, one line for each. The inline functions are in `config/inlines/lost.tsv`. A function that comes back into the source loses its
line.

| Verdict | Meaning |
|---|---|
| `renamed`, `moved` | Complete has it, under the name or in the class or file of the column `ours` |
| `reworked` | what it did is done by `ours` in Complete, in another way |
| `dropped` | its unit, its class or what it worked on is not in Complete: the link order, the type information or a vftable shows it |
| `not determinable` | nothing in Complete calls it, and its size and calls in the debug build do not settle what it contained |
| `open` | not finished |

`not determinable` says nothing about whether Complete's source still had the function. The linker leaves out what nobody calls, so
the code looks the same either way (only [the choice among equal functions](#what-the-choice-among-equal-functions-says) does not).
It only says that we cannot write the body without guessing, and a guessed body does not go into the source. A dead function whose body the size and calls do settle is in the source, under
`Dead in retail (never called).` Bodies that fit but cannot stand there yet are in [lost-bodies.md](../reference/lost-bodies.md).

## Forms of 2002

A function that is exact in Complete and differs from the debug build of 2002 has a form that the developers did not write, or
Complete changed it. [The page of open forms](../todos/debug-forms.md) says for each unit how many functions are equal, changed by
Complete, explained, and open, and for each open one what was compiled already. Read it before you try a form:

```sh
homm4 sema open sound                           # what is left in a unit, with the last note of each function
homm4 sema open                                 # the number of open functions of each unit
homm4 sema open --clue param                    # the open functions with one of the lengths that had a known cause elsewhere
homm4 sema open --write-readme                  # the page again, after notes or sources have changed
```

**Trying forms.** These commands do the work, and none of them changes `src/` or `include/`:

```sh
homm4 sema forms get_value > build/value.forms   # the definition as the first form of a file; write more behind lines `//// NAME`
homm4 sema forms get_value build/value.forms     # hundreds of forms in one compile: how far each is from 2002, and which are exact, too
homm4 sema forms get_value --climb              # makes the forms itself: every single change of the text, and joins of those that settle a place
homm4 sema frame get_value                      # which locals lay within 0x80 bytes of EBP in 2002, by the mentions between two calls
```

`--climb` takes a minute and finds what is one or two spellings away: a name for a part, an early `return`, a loop of another kind, a local that
nothing reads. It cannot invent a call that we do not know or two changes that only fit together, so read the distances
as a sentence as well, see below. A constructor or destructor takes one compile for each form. What it finds has the right bytes, no more: a name `value_` stands where the word is not known, and a form that nobody would write is none.

`sema frame` is for a function whose calls all agree and whose distances differ by 3, 6, 9 bytes. It names the local that lies on the
other side: another name, another scope, or a variable used twice. With what it says about all locals the names can be worked out
before anything is compiled: list words for each local, and keep those whose [bucket](#statements-that-the-release-code-cannot-show)
(`homm4.sema.frame.bucket`) puts all of them on the right side at once. `write_saved_game` and the five lists of
`process_arriving_caravans` got theirs so. A name found in this way fits, no more: several do.

**The note.** Whoever looks at an open function leaves a note, also when nothing came out. The newest part stands first:

```sh
homm4 sema inlines --read --again --note 'tried 2026-12-25: two locals more (+6), the loop from the back (one call too many);
untried: the point as a temporary in the call' 't_x::f(int)'
```

| The newest part of the note | State |
|---|---|
| `tried DATE: without the question for the expansion: equal` | changed by Complete. A copy without the change was compiled and has the size and the calls of 2002 |
| `changed: the version field is Complete's` | the same, said by hand: a release or a class proves the change, though one part of it may not have been compiled |
| `explained: compiled with a call whose answer nobody reads: equal` | explained: a call, a block or another version of the debug build alone. No release has it and we cannot write it, so it is not in our source |
| `tried DATE: ...; untried: ...`, or `read DATE: ...` without a trial | open, with an idea that nobody compiled |
| `tried DATE: ...` | open, and no idea is left |
| `not looked at`, `-`, or no note | open, and nobody looked |

Four differences need no note, since the command recognizes them: the line number of an assertion, the base
`t_adventure_frame_listener` alone, a parameter that only Complete has and that is handed on, and a destructor or a copy that the
compiler makes for a class whose members Complete's code proves.

An idea without a trial is the most valuable line. "Only read" is no answer: of 25 notes that were only read, 4 were wrong and 4
incomplete when somebody else compiled them; of 25 by trial, 1 and 4. A trial shows that the note is enough to explain the
difference. It does not show that the source of 2002 read like this.

**What nothing reads.** Some functions are equal to 2002 only with a local that nothing reads, a constant with a name or a value kept
in a local. That goes into the source when the function stays exact in Complete with both compilers. Its name is ours, so a comment
says so: `// Chosen for the match, not proven: 2002 has 7 bytes here that nothing reads; the name is ours.` A call of a function that
we do not know, or a block whose content we would have to make up, stays out, and the row is "explained".

**What can be wrong at all.** The last word of a row, "unchanged in", names the older programs that have the code of our text
(`config/retail/older-versions.tsv`, written by `homm4 debug-map --versions`). The source of the debug build is that of the 1.x
versions. So a function that stands in 1.0 of March or in 1.1 of July 2002 had one text from then until Complete, and its difference
is ours to find. If only 2.2 has it, the change can have come with the add-on. "No address" means that Complete copies the function
into every caller. Then several forms can be equal to 2002, and the callers decide between them, or an older program that still has
the function: compile the whole unit.

1.0 and 1.1 were compiled with `/Gr` and without the precompiled header. So the command compiles our sources once more in this way
and compares these objects; Complete's own bytes would miss each function whose code the flag changes, about 2,300.

So a note that says "changed by Complete" at a function that 1.1 has with our code contradicts itself, unless the debug branch had a
version of its own. Of 578 rows "changed" with only 2.2 behind them, 549 have other code in 1.1, too, so their text did change after
July; 13 have ours there. Of these and of eleven rows before them nine were source that we lacked, and each was a thing that leaves
nothing in a release.

**What a release does not show.** Ask these in turn when 2002 has more or less than ours and 1.1 has Complete's code. The first
column is what the debug build has more, unless it says otherwise:

| 2002 | The source | Found at |
|---|---|---|
| one call where ours has two or more | a small function of the class, which the release expands: `do_quit(0)` for the two statements of its body. Look whether our statements are the body of a neighbour | `t_adventure_frame::do_save_and_quit` |
| 12 bytes for a `bool` member, 15 for one behind 0x80, 6 for a local number, 9 for a global one | the same question once more: `!m_loops && f() && !m_loops`. The optimizer keeps one | `t_bink_window::on_idle` |
| 8 bytes and a call at the start of a constructor | a base class with an empty constructor, `t_uncopyable` | constructor of `t_adventure_enemy_marker` |
| 6 bytes, 7 with a constant, 11 for a struct of 8 bytes | a copy or a local that nothing reads | `t_resource_file_dir::allocate` |
| 26 or 29 bytes and more, one call | an assertion: its line, its file and its text are pushed | `on_terrain_changed` of the small map |
| calls that no release has | a block under `#ifdef _DEBUG` | `t_town::initialize` |
| a call that no release has, and no assertion | a function of the unit that has no effect and that nobody calls; its answer goes into a local that nobody reads | `ai_value_of_magic_skill_increase` calls `ai_value_of_additional_hit_points` |
| 9 bytes, `mov reg, 1`, `test`, `je`, and the next load takes another register | a condition that is always true: `while (true)`, `&& true` | every endless loop |
| a comparison and its own `return false` | one that never holds: an `unsigned` below 0, or a value that both branches in front have asked already | not settled, `t_linkage_data::read_from_map` |
| 2 to 7 bytes for each block, no call | the function leaves early, `if (width != 800 && ...) return DDENUMRET_OK;`, where ours puts the rest into a block. The condition is turned and ends with the value and a jump | `check_display_mode_bits` |
| 7 bytes, and 1 more where it is negated or multiplied | a constant with a name that is no `const`: `int distance = 3;`, then `x = -distance` | `t_combat_obstacle_placer::place_obstacle` |
| 5 bytes at a question for the size of a text or a container | `if (!text.empty())` for `if (text.size() != 0)`. An `int` for the size gives the same 5 bytes, but the compiler of the Chinese edition refuses it | `t_spellbook_detail_window::set_spell` |
| 6 bytes at a comparison with a call | the answer has a name first, `int other = b.get_depth(); if (depth < other)` | `set_drawing_order` |
| 6 bytes in front of the constructor of a small struct | `t_point_2d a(0, 0)` for `a`: each 0 is a push of 2 bytes | `compute_next_waypoint` |
| the length of a whole expression | it stands there a second time, and we use the local or the member that has its value. The optimizer keeps one | `compute_next_waypoint` |
| one call, and 24, 25 or 29 bytes between a call and it (3 fewer below line 128) | an assertion about the answer of that call: compared with 0, with a local, or a `bool` | `t_combat_ai_melee_action::perform_action` |
| two calls with 18 and 24 bytes in front, for an element of an array of counted pointers | `assert(m_cursors[index].window != 0)`: the 0 is pushed, and `operator!=` of `t_counted_ptr` answers with a `bool` | `t_battlefield::get_melee_cursor` |
| 4 to 6 bytes fewer | the answer of a call is used in the condition and has no name | `t_combat_obstacle_placer::examine` |
| 3 bytes fewer at the end of a loop | `break` where ours has `continue`, or an `else` | `process_arriving_caravans_generate_external_armies` |
| 3, 6 or 9 bytes, more or less | other names of locals, [see above](#statements-that-the-release-code-cannot-show): `homm4 sema frame` | constructor of `t_compound_object_model` |

**The order of statements.** `/Od` gives each statement the next of EAX, ECX and EDX, and some instructions are shorter with EAX: `and al, 1` has
2 bytes, `and cl, 1` 3; `and eax, 0xff` 5, `and ecx, 0xff` 6; `add eax, 0x1000` and `mov eax, [global]` 5, with the others 6. So one byte more
here and one byte less there is an order: a statement stands at another place. The release hides it, because it merges the stores and
turns statements that do not touch each other (`t_army::init`, `auto_arrange`).
An assertion counts in this order, too: each load of its condition takes a register, and the assertion itself one more. So one byte at an
`add reg, 0x2000` or `and reg, 0xff` far behind an assertion can say that its condition has the right length and the wrong number of loads:
`cmp [local], 0` takes 6 bytes with its jump and no register, `assert(false)` 6 and one, a member 9 and one (`overflow_compress`,
`underflow_compress`).

**All of it at once.** A form can cost Complete's code in part and be exact as a whole. In `compute_next_waypoint` the `const_iterator` alone
takes too much of the budget for expanded calls, and points that are built without their two zeros give it back. In `place_obstacle` one
variable for both loops is not exact, together with the name for the distance it is. So combine what settles a place alone before you give it up:
write each single change as a form of its own, measure them with `homm4 sema forms`, join those that settle different places, and go on
from the nearest one. That way a change is found whose use shows only behind another one.

**The distances as a sentence.** Between two calls of 2002 stand the rest of the first one, whole statements, and what the second one
needs. Take the known parts off, and what is left is often one statement. The table is for a frame below 0x80; a local beyond it costs 3
bytes more for each use.

| Bytes | What they are |
|---|---|
| 5 | the call itself |
| 3 | `add esp` behind a function that is no member, or `mov [local], eax`: its answer is kept |
| 4, 2 | an argument from a local or its address; a small number |
| 3, 6, 9 | `this` for a function: a local; a member below 0x80, by its address; one beyond 0x80 |
| 2 | `mov ecx, eax`: a function of the answer in front |
| 0 | a static function without arguments behind a statement |
| 4, 9 | a question about the answer as a number or a pointer; as a `bool`, both with the jump |
| 5 | a comparison of the answer with a local, with the jump |
| 7, 8, 12 | `f() && g()`, `f() \|\| g()` between the two calls, for a local `this`: the answer of `f` against 0; against a small number; as a `bool` |
| 6, 9, 8 | `if (local == 3)`; the same with a member; two locals; each with the jump |
| 17 | line, file and text of an assertion and the jump over it; 14 below line 128 |
| 7, 10 | a number stored in a local; in a member beyond 0x80 |
| 16 | `index-- > 0` with its jump; 18 as `if (index-- <= 0) break;`, a loop ends 2 bytes later with the jump back |
| 8 at the start, and the frame 4 larger | the constructor of a local that nothing uses: `std::list<...>::iterator i;` (`t_adventure_frame::set_army_mode`) |
| 18 | the four constants of a `dynamic_cast` and a local pointer |
| 4, 7 | the address of a temporary, near or far: the function returns an object by value (`get_client_rect()`, not a member that is a rectangle) |
| 19 | `continue` or `return` while one object with a destructor lives: the test, its jump, the state, `this` for the destructor; 2 or 5 for a jump stand behind the call. It looks like an assertion, but no `add esp` follows |
| 21, 18 | `if`/`else` that stores one of two numbers in a local; the same as `?:` |
| 9 | a question about a global: `cmp [global], 0` and its jump |
| 3 more | `limit *= 8;` as a statement of its own; in one expression with the sum in front the factor goes into its `lea` |

An assertion is found from its end: 15 bytes and a question in front of a call, and 3 of `add esp` in front of the next. The test says of
which kind the answer is, and the bytes in front of the call before say on what it was asked. With that, look for the functions of that
kind in `config/symbols/shapes.tsv`. Five functions of combat were settled so on 26 December, after a search over all changes of one
statement had found nothing: it cannot invent a call. More than one form can have the length, so write beside the assertion
when the words are ours.

**The registers as a count.** Without optimization the compiler hands out EAX, ECX and EDX in turn, through the whole function and
across calls and statements. Each value that is loaded for an expression takes the next one: a local, a parameter, a member, a global,
also the constant of `if (false)` or `while (true)`. The `this` that goes into ECX for a call does not count, nor does a number that is
pushed or stored directly. Some instructions are a byte shorter with EAX (`and eax, 0xff`, `add eax, 0x170`, loads and stores of a
global), so a row of places that are 1 longer here and 1 shorter there, behind a place that is already known, says how many loads the
debug build has more or less up to there, modulo 3. Work it out for each place before you compile:

| What is seen | What it says |
|---|---|
| the same +1, -1 pattern at every place behind one point | one load more or less in front of that point: an argument that is a variable where ours has a number, a test of a constant, a copy |
| the pattern stops at a point | a second difference there, which brings the count back |
| a place fits with the count of the place in front, and the next one does not | the load stands between the two, although no length differs there |
| the end of the function is 2 longer | `ret 4` for `ret`: a parameter more (`t_adventure_frame::do_end_turn`) |
| a jump behind a test is short where ours is long | the block ends within 127 bytes: less stands inside it. A long one where ours is short: the rest of the function stands inside |
| the last distance, to `__chkesp`, is 1 or 3 shorter | no `pop esi`: the function has no virtual call and none through a pointer; `add esp` with one byte: the frame is below 0x80 |

In `window_handler` two arguments that are `g_full_screen` in 2002 and `false` in Complete left 3 bytes at the end. The count said that
the last block needs as many loads as ours and is 3 shorter with two more in front: only `if (!g_changing_resolutions) { ... }` with
the size in front of the colors has that. In `set_resolution` of `windows_game` the same count refuted a reading that had every call at
its place.

A form that is equal to 2002 and exact in Complete still needs the second judge: `homm4 second-target UNIT`. That block of
`window_handler` is both, and the program of the Chinese edition falls to 89.9 with it, so Complete's text has the early `break` and
the block is a change of Complete. The command needs the Chinese program and its compiler in `build/`; without them it says what is
missing.

A function of 2002 with other parameters, or of a class that Complete dropped, can be compiled all the same: declare a stand-in inside
the form, `extern bool start_new_campaign_of_2002(t_counted_ptr<t_adventure_map>& map);`, and use a member of the same kind for a
member that is gone (a counted pointer beyond 0x80 for `m_session`). `net_drop` and `new_campaign` of the adventure frame were read
from their distances and were equal at the first compile so. A member function with other parameters needs a class: a form may have
types in front of its definition, so `struct t_probe { void game_over(t_game_over_result result, int team); };` there and
`((t_probe*)this)->game_over(k_game_over_lost, -1)` in the body give the call of 2002 (`evaluate_victory_condition`, `do_end_turn`).
Such a stand-in also tells the shape of a call whose name is lost: in `dig` a member of the frame with two addresses and a member
object with two small numbers are equal to 2002, a function of the army is not, although all three have the same lengths.

A constructor needs more, since 2002's class has other members: write a class of its own behind the source of the unit, with 2002's
base classes and one member of the right kind for each constructor call of 2002 (a counted pointer for a plain one, a list where the
distance is 4 longer for the allocator, a member that takes a parameter where a parameter is pushed), and its constructor with the
body. `homm4 sema forms FUNCTION --behind FILE --as NAME` compiles such a text behind the source and compares its function with
2002's. The names do not matter, the distances do. The constructor of the adventure frame came out so with its size and all 74 calls;
only then the 13 bytes behind one `new` showed as a local that keeps its answer. For a long function with many calls compare call by
call, not by a diff of the distances, which slips where a statement repeats: `set_resolution` of the frame (369 calls) had seven
changes of Complete and two spellings of ours, and each showed as the first place where the two rows part. Read such a place by its
bytes: 6 more behind a `new` and one register later from there on is its answer kept in a local; 8 bytes less in the frame, with two
temporaries that come within 0x80, is one local less (`origin` used again); a destructor at the end with `mov byte` for the state
means that another local is still alive, so a temporary of the last statement or a named local.

**What the debug build does not show.** The other way round, a form that is equal to 2002 can move one jump or one expanded call in
Complete. Do not give it up as "changed": two spellings with one length there give two codes here. Try these with it before that:
an `else` behind a branch that always returns (`t_army::ai_value`), the variable of a loop declared in front of it (`get_supreme_artifact`),
a nested `if` for `&&`, and a local for a part that is used once. `homm4 sema forms` tries all combinations in one compile. Its copies are
not virtual: in a virtual function each `this` can have other bytes there, so compare with the difference of the form that is known.

**The same function in another place.** Complete moved functions to other units and classes, and the comparison pairs by the whole name.
So "only in Complete" can be wrong: look for the bare name in `config/symbols/shapes.tsv` first. `t_cloud_animation` stands in the
unnamed namespace of `fireball` there, `t_scroll_window` is the class `t_day_scroll` of `adventure_frame`, and `sum_land_transitions`
takes a `t_adventure_tile` in `adventure_map`. Two of the three then showed a form that ours did not have.

**Four witnesses.** The size and the calls are not all that the map says.

| Witness | What it decides | Command |
|---|---|---|
| the bytes between two calls | statements, locals, types, the order of two calls | `homm4 sema shape FUNCTION` |
| the bytes in front of the first call | the number of locals, see below | the same; it says `the frame` or `the constant` |
| the real constants | `x / 200.0f` or `x * 0.005f`. The release has a product for both, and both have one length in the debug build. But 2002 lists each number under the first object that needs it, so no object in front of that one has it | `homm4 debug-map --cause constant` |
| the texts of inline functions | the words of an assertion, and which header holds it | `homm4 debug-map --cause string`, `--text` |

And two judges for a form that is equal to 2002: Complete's code, and the Traditional Chinese program, which another compiler made from
the same source (`homm4 second-target`).

**The prologue.** It reserves the frame and fills it with 0xcc. Measured on our own debug objects:

| Dwords of the frame | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 and more |
|---|---|---|---|---|---|---|---|---|---|---|
| Bytes | 8 | 17 | 24 | 20 | 23 | 26 | 29 | 32 | 35 | 21, or 19 without a `this`; 6 more from 32 dwords on |

A fourth dword makes the function 4 bytes shorter, and from the tenth on another local does not show there. So "3 bytes more in front
of the first call" is a local that nothing reads if our frame has 4 to 8 dwords. With 3 dwords it cannot be one. There it is a
constant, `int const k = 5;`, which takes 7 bytes and a dword: `compute_edge_light` had been noted as "one local more" and was equal
with `int const k_light_range = k_maximum_light - k_minimum_light;`.

**Forms that worked.** Each was found at a function that is now equal to 2002 and exact in Complete:

| What differs | The form of 2002 | Found at |
|---|---|---|
| 6 bytes for each product of real numbers | several factors, `x * 1500.0f * 0.9f`. The release folds them into one | `t_adv_treasure_chest::ai_value` |
| the calls of an expression with real numbers have another order | one expression in place of two statements. The optimizer calls the functions in another order than `/Od` | `t_lighthouse::ai_value` |
| 7 bytes and a dword of the frame, no call | `int const k = 5;` in the function | `t_freeze_animation::on_idle` |
| 2 bytes at a call without arguments | the object is a global one | `operator()` of `keyword_replacer` |
| calls that leave no code in the release | a loop of assertions over a global object | the same |
| 3 or 6 bytes in front of the first call, the rest is equal | a second variable where ours changes the first in its place | `get_depth` |
| some bytes between a constructor and the call that takes the object | the object is a temporary in the call, `f(a, b, t_x(new t_y))` | constructor of `t_abstract_town` |
| two distances of the same length at different calls | two declarations change places. Compare what stands at one distance, not what has one name | `t_minor_type_strings::get_string` |
| 3 bytes at the first use of a parameter in a constructor | the member that was set from it: `m_actor.f()` for `actor.f()` | constructor of `t_cloud_animation` |
| 2 bytes behind each condition of a loop | `continue;` where ours holds the rest of the loop in a block | `sum_land_transitions` |
| 8 bytes and a call at the start of a constructor | a base class with an empty constructor, `t_uncopyable` | constructor of `t_adventure_enemy_marker` |
| 11 bytes behind a call that returns a reference or an iterator | a copy of an 8-byte struct that nothing reads | `t_resource_file_dir::allocate` |
| several forms are equal | the caller that has a copy of the function decides | `number_needs_decimal` |

If only the name of a constant differs in Complete after such a change, look into `config/retail/names.tsv`: we named the constant after
our spelling, and the name is ours to change (`homm4 delink --unit` after it).

## The flags

`/nologo /c /O2 /Ob2 /GX /GR /MT`, compiler build 8966 (SP5), default calling convention. Each was tested on the
16 functions of `abbreviate_number` unless the table says otherwise.

| Flag | Result |
|---|---|
| `/O2` | needed; with `/O1` nearly every function differs |
| `/Ob2` | needed: the initializer at `0x004024b0` contains the function it would otherwise jump to. `creature_array` alone has `/Ob1`: its initializer at `0x00642bf0` jumps to that function, no call of an ordinary function is replaced by a copy, and its functions agree only so. No other initializer of the game has such a jump |
| `/GX`, `/GR` | needed: exception handlers; type records in front of the vftables |
| `/MT` | the static runtime is in the executable; `/MD` gives other code. `/ML` gives the same code here |
| `/Oi` (part of `/O2`) | needed: `strlen` is expanded |
| `/Oy-` | no: every function differs |
| `/Op` | no: `ai_bonus_for_luck` at `0x00519230` multiplies right after `fild`; with `/Op` a store and a load stand between |
| `/G6`, `/Oa`, `/Ow` | no: other code. `/G5` gives the same code as the default |
| `/Gr`, `/Gz` | no: the decorated names say `__cdecl` |
| `/GF` | no: string literals stand in `.data`; `/GF` puts them in `.rdata` |
| `/DNDEBUG` | needed. The game's source has asserts: the debug map lists the text of about 120 that stand in inline functions, such as `m_cache != 0` in `C:\work\game\cached_ptr.h`. The executable holds none of these texts |
| `/YX` | no. The initializer of a constant that a header defines (`static const t_point k_origin(3, 4);`) stands in front of all functions of its unit in all 363 units that have one, for example at `0x0042d410` in `adv_altar`. With `/YX`, whether the header file is new or read again, this compiler writes it behind the last function, together with the deleting destructors of the header's classes |
| `/Yu`, `/Yc` | proven twice, see [the precompiled header](#the-precompiled-header) |

The debug build used `/nologo /c /Od /GZ /GX /GR /MTd`. The numbers are functions that agree with its linker map, of 184
in seven units unless the table says otherwise (an inline function counts in each unit):

| Flag | Result |
|---|---|
| `/Od`, `/GZ`, `/GX` | needed; without `/GZ` 45 agree, without `/GX` 166 |
| `/Ob1`, `/Oi`, `/G6`, `/Ge` | no: fewer agree |
| `/Gr` | no: the decorated names say `__cdecl` |
| `/ZI` | no: 3 agree. It makes every frame 64 bytes larger |
| `/Zi`, `/Z7`, `/Gm`, `/Gi` | unknown: the code is the same with and without them |
| `/Op`, `/Oy`, `/G5`, `/Gs` | no effect on these functions |
| `/Gy` | no: ordinary functions follow each other without alignment |
| `/GF`, `/Gf` | no: they would give each literal a name such as `??_C@_01FMCB@k?$AA@`. The map has such names only for literals in inline functions and templates, which always get one |
| `/MTd`, `/GR` | `LIBCMTD` and the type records are in the map. `/MTd` defines `_DEBUG` |
| `/DNDEBUG` | no: with it the functions with an `assert` differ |
| compiler | SP5: 237 functions of 14 units agree, with SP3 233 |
| linker | no incremental linking, which would add `@ILT` jumps; no folding: only `??_E` and `??_G` share addresses |

Its zlib is the release library: all 68 functions agree with the flags of the release build and none with `/Od`.

zlib 1.1.3 was compiled by build 8447 (SP3) as C with `/O2 /MT /Gr`. All of its functions that the game contains
match, which also checks the tools: they compare known source with the original.

## What the numbers of `_$E` say

The debug map gives most initializers as `_$E` and a number. The compiler draws these numbers from one counter for
the whole unit, headers included. Measured with one-line sources:

- A static data member declared in a class takes one number. A class template with static members takes them again for
  each instance: `std::map<int, int>` takes two, `_Nil` and `_Nilrefs`.
- A constant with a constructor takes three.
- `<string>` and the headers that include it bring the count to 14, `<iostream>` adds eleven more.
- The declaration `extern`, a local static variable and a function take none.

So a number checks the headers in front of a constant against the original ones, unit by unit, and tells their order, since a
constant takes its number where its header stands. It says nothing about the code: all functions of `abbreviate_number` matched
with the wrong numbers. `homm4 debug-map --numbers UNIT` prints ours beside those of the debug build and the headers that ours
come from.

What this decided about headers:

- The debug build had no common header like `precompiled.h`: units that include nothing of the kind begin at 13 or 14.
- `battlefield.h` has `battlefield_size.h` in front of `ai_combat_data_cache.h`.
- `artifact.h` does not know the effects that have a class of their own. They stand in a header behind `artifact_prop_ability.h`.
- A function that only calls `replace_keywords` or `get_mouse_position` does not see the classes `t_keyword_replacer` and
  `t_windows_game`. 27 units and about ten said so, against four that did.
- 43 units include `<iostream>` in the debug build and 43 in Complete, but only 24 are the same.
- `debug_message.h` reads `<iostream>`: every source that sends such a message and its own source have the initializers.
- In the debug build `adv_object_model.h` itself had `<iostream>`, as its first include. All 14 units that include it have the
  initializers there, and with the line all 14 have as many as in the debug build. Every header that it reads is also read by units
  without them. `adv_mages_chest` and `adv_medicine_wagon` included it, too, by the same numbers. `adv_border_gate`,
  `adv_border_guard` and `adv_keymaster_tent` read `<iostream>` between `army.h` and the end of `basic_dialog.h`, and `mine` and
  `town` later than their `adv_object_model.h` stands with us: which header brought it there is not known.
- A source does not always begin with its own header: `dialog_campaign` and `dialog_campaign_selection` have `tile_size.h` behind 15
  initializers, which is `adventure_map.h` with no other header in front of it. Their own headers stand in the alphabet.
- `adventure_ai.h` only names `t_hero`: with `hero.h` in it `tile_size.h` stood six numbers too late in `adventure_ai`. It has the
  classes `t_ai_army_builder` and `t_creature_purchaser`, in this order: all its readers have two numbers more in the debug build, those
  of the map of `t_creature_purchaser`; while the class had a header of its own, only the readers of that header did not lack them.
- `adventure_frame.h` had a header with an adventure object in front, for the units that include it first have three numbers more there:
  those of `adventure_object_memory_cache.h` and `abstract_stationary_adv_object.h`. Which header it was the numbers do not say.
- The debug build has no `t_adventure_frame_listener`, and `t_adventure_frame` has no `can_act`, `get_displayed_day` or
  `get_displayed_player_number`. A source that needs `adventure_frame.h` only for these did not include it there, and its numbers differ.
- A header that a source reads and does not use is tested the other way round: without it the source must compile, stay exact, and come
  closer to the numbers of 2002. So eleven sources lost `font.h`, `town.h` or `adv_actor_model.h`: `get_font` gives a pointer that they
  only hand on. `homm4 order` must be asked, too: `skill_choice_dialog` and `script_conditional_action` have the initializers of
  `adventure_map.h` in Complete and not in 2002.

### `<iostream>` without a use

Nothing in our text prints to a stream of `<iostream>`. Where the initializers are, the header is left over from something that
the release dropped, or that somebody had taken out:

| units | what explains the header |
|:---|:---|
| the 18 with a `catch (std::exception& error)` | most likely a message with the exception in it. All 43 handlers for `std::exception` have a place on the stack for the object. The compiler gives one only to a named object (measured; without a name it writes 0), but only the handler in `t_battlefield::end_combat` reads it. That one still builds the text "send_remote_combat_completed threw exception " and what the exception says, and nothing reads the text |
| `windows_game`, `sorted_clip_list`, `main_menu`, `mage_guild_window`, `dialog_garrison` | their messages: the debug build has the three calls of each |
| `adventure_frame` | `net_async_disconnected`: the debug build has the three calls of one message more than ours |
| `campaign_file`, `campaign_file_header` | not explained. The debug build reads it in front of the header of the class |
| `combat_ai_defend_action`, `combat_ai_move_action`, `combat_ai_ranged_area_action`, `combat_ai_ranged_single_action`, `combat_ai_spell_single_action`, `combat_ai_wait_action` | not explained. The debug build reads it behind all others, in each of the six under the same number, 59 |
| `blacksmith_window`, `dialog_score`, `heroes4`, `high_scores`, `score_computer`, `stationary_combat_object` | not explained |
| `combat_grid_colors`, `cross_campaign_carryover`, `network_peer`, `turn_duration_timer` | not explained. Only Complete has it, so the debug build cannot say |

In the units that are not explained no function of the debug build has the calls of a message. The 39 units
whose calls look like it were compared function by function, too: outside the network code all of them are ordinary calls.

The functions of `combat_window` and `adventure_frame` that send to the other computer are longer in the debug build and send two
messages each, but they are older code: that build has no `t_network_message` and no `t_network_manager`, it sent a
`CommMsgBuffer` through `t_network_session`. They say nothing about the text of Complete.

Most other headers of the library would not show if nothing used them. Only those with static objects leave initializers, such as
`<iostream>`, `<locale>` and `<fstream>` (see the table of `precompiled.h` below).

**Complete decides, 2002 only proposes.** Before an include goes because of a number, build the unit and ask
`homm4 order UNIT`: a line "missing" or "initializers" says that Complete's unit has the constants of that header.
`script_conditional_action` had `adventure_map.h` so, which 2002 has not.

When a number is wrong, look for the header whose numbers are missing or too many in several units, and for what those units have
in common that the others lack. In one unit alone many headers explain a difference of 2.

What only Complete has can never agree: 49 headers, a map in `adventure_frame.h`, the statics of `resource_directory.h` and
`cross_campaign_carryover.h`.

`abstract_adventure_map.h` had two causes at once, which hid each other. It only names `t_apply_height_map_result`, whose
`std::map<int, int>` takes 2; the struct stands at the top of the source. And it includes `isometric_map.h` behind
all others and has the view cell itself, behind the tile. With both, 299 units have all numbers of 2002, with one of them 257 at
most. When no single change explains a header, try pairs of which one takes numbers and the other gives some.

Two differences can cancel each other. Six units had all numbers of 2002 without `ai_town_data_cache.h` in `adventure_path_finder.h`,
but they also read `adventure_frame.h`, whose map only Complete has: the 2 numbers of the path finder are still missing there. The
place of the map in Complete's `adventure_ai` had shown that it is not that header.

A header can also reach a unit in two ways, and then taking away one of them shows nothing. `town.h` came with `player.h` through
`caravan_set.h` and through `town_list.h`; both only name `t_town`. Taking away one gave no unit its numbers, taking away both gave them to 12.
By the include lists 320 of 539 units have all numbers of 2002 now. Most of what is left are differences of single units, for which
several headers would do.

The order can decide about code: `add_damage` at `0x00555ef0` is the original's only with a large header in front of
`attackable_object.h`.

## The order of the members of a template

A debug object of 2002 has the members of a class template that its unit uses in the order of the class, whatever the order of
the definitions behind it:

1. first those whose body stands in the class,
2. then those that are only declared there, in the order of their declarations; of several with one name the last declared
   comes first.

So the class can be put in order from many units at once. `t_owned_ptr` had its operators in front of `release`, `reset` and `swap`:
30 pairs of 201 stood against 2002; with the right order none does. In `t_cached_ptr` the private functions come first. Both rules
were found by moving one declaration at a time and reading our debug object again. A virtual function that the class itself
adds cannot move, its place in the vftable is fixed.

Whether a body stands in the class or behind it shows from the neighbours of other classes: a body in the class stands among the
classes, one behind it among the function templates (`std::find`, `bound_handler`). Two instances of one class tell it too. If
`advance_line` for 32 bits comes in front of `byte_increment` for 24 bits, both bodies stand in the class. So the members of
`t_abstract_bitmap` but four went into the class, and those of `t_map_segment_overlay` and `t_owned_array` out of it. The number of a
line checks it: the asserts of `t_abstract_bitmap::init` then stand in front of line 128, as in 2002.

Among the inline functions of a unit the debug build of 2002 has, inside of one round, three groups one after the other. Found by
moving one definition at a time in 18 units, and reading our debug object again:

1. inline functions and members of ordinary classes, in the order of the text;
2. members of class templates, by the place where each *class* is completed first, in a header or in the source;
3. instances of function templates, in the order in which they are asked for. A member template belongs here, a constructor, too.

| What stands elsewhere than in 2002 | What it says |
|---|---|
| all members of one class template, later with us | in 2002 a header completed the class, with us only the source does. Either a header was read earlier, or it had one more member or inline function then |
| the same, earlier with us | a header of ours has a structure or an inline function that it did not have in 2002. In `resource_dir` it is `t_resource_directory`, which only Complete has |
| the destructor of an ordinary class, among the inline functions of the headers | it is written, `~t_a() {}`. The one that the compiler makes stands behind the function that needs it (`t_adventure_tile_texture`; `t_metatile_info` has none) |
| one inline function behind the others of its class | it is defined behind the class (`t_discount_visitor::get_result`) |
| what the compiler makes itself, such as an assignment, among the functions of a class | their bodies stand behind the class (`t_button`) |
| two classes of one header the other way round | their order, with a declaration in front of the first (`t_scaled_animation_cache`, `t_pixel_format`) |
| an inline function of a class of the source, in front of those of a header | the class had a header of its own, which was read first (`t_adv_obelisk_marker`) |
| one member of a class template alone, such as `size` | an ordinary function calls it that does not call it with us. No header changes that |

Whether an object is made by `t_a x = y` or by `t_a x(y)` changes nothing here, and the places of thunks are chance.

Complete is a later version, so the last word on each such change has `homm4 order`. An include that puts 20 functions of
`resource_dir` in the order of 2002 puts one of Complete at a wrong place, so it stays out. Differences to 2002 that are Complete's
own work: `player` (its registrations are in the order of their ids now), `main_menu` (`set_loaded_game_players` and its
neighbours), `palette_creator`, `dialog_view_world`, `default_artifacts`, `resource_dir`, `town` (the network message of the lost
caravans asks for the number of heroes), `quicksand` (the destructor of the spell) and `skeleton_transformer_window` (`size()` as the
end of two loops, which was `k_size`).

Open is `script_target_type.h`. In `script_army_boolean_expression`, `script_adjust_cur_spell_points` and
`script_adjust_luck_or_morale` one instance stands elsewhere. It is at its place only if `read_script_target_from_map` is one
function template for all kinds of targets *and* the header completes `t_read_script_target_from_map_helper` for the army, the hero
and the stack. Either alone, explicit specializations, `friend`, a typedef and a base class do not do it. What the header had there is
not known.
The campaign editor says the same of the function: its copy for a player (0x5a2bb0) stands among the class templates of the headers, between
the ranges of the materials and the actions, where a function template stands that `t_read_script_target_from_map_helper` asks for.
Written so, with the number of targets from `t_script_target_count`, it stands there in ours too. The 31 units of the game that read the
header stay in order and exact but for one function: `choose_next_month_creature` (0x4d8ef0) exchanges two loads, since the header has
another number of symbols then. One more would do. So the header stays as it is until it is known which.

## What .bss says

An object that reads the precompiled header with `/Yu` lists its uninitialized variables so:

1. In the reverse order of their first use or definition. An `extern` alone counts for nothing; a use in an inline function of
   a header counts. The body of a static function counts where it is defined, although its code stands behind its first user.
2. Behind them those that the source sets to zero (`= 0`, `= false`), in the order of their definitions. A flag at the end of
   its unit was written with `= false`.
3. The static variable of an `inline` function is a common symbol: LINK puts all of them behind the units, from `0x00ad3a78` on.
   So the address of a function's static variable says whether the function was `inline`.

4. A local static that no statement uses, or only an `assert` of the debug build, leaves nothing. An unused static of the file, one of an
   unused function and one in a branch that is never taken keep their place.

Without `/Yu` all of them keep it, in every mode of optimization (measured with one table of each kind). So a gap in `.bss` of the
campaign editor to which nothing refers, and which the game does not have, is a forgotten local static. `artifact_properties` has one.
But look at the order of the known variables first: where LINK dropped the function that uses them, only their sum shows, and it follows from
the names. In `direction` a guard in front of an array of points takes 8 bytes, behind it one. The guard's name is known, so the sum says
whether the array's name comes behind it: `offsets` does, `s_offsets` does not. The campaign editors measure this twice, since those of
May and June 2002 align a class of 8 bytes or more to 4 and all others to 8.

Without `/Yu`, also with `/Yc` or `/YX`, the first group has the order of a table with 1,024 places that is sorted by a hash of
the names. A namespace has a table of its own with 256 places, which stands at the place of the namespace's own name. The hash is
that of the locals in the debug build: `h = (h >> 4) + 4 * h + c` over the characters of the bare name, then
`((h >> 16) ^ (h & 0xffff))` modulo 1,024 or 256. The name of an unnamed namespace is `?%C:\Work\game\main_menu.cpp231449081`, and
its number stands in the executable. So the place of each variable can be calculated, and all those of our two objects are right.
Of two names with the same place the one declared later comes first.
What moves the number in the name of a guard, and what the number of the scope in the name of a local static says about blocks, stands in
[counters.md](../vc6/counters.md#the-number-of-the-scope).

A variable of the editor that does not stand where the original has it is a question to its name, or to the headers in front of the unit if
it is a guard. [The page of the exact link](../todos/order-of-sections.editor.md#uninitialized-variables) lists them all by unit, and until
they are answered [the exact link](../reference/exact-link.md#uninitialized-variables) tells LINK the places.

### Names and scopes from the programs without `/Yu`

Complete has only two units without `/Yu`. But the 1.0 of March 2002, the 1.1 of July and all campaign editors were compiled
without it, so there the place of every variable tests its name, in all units. The debug build lists no `static` constant, and this
is the only witness for the names of most texts. They are regular within a unit, so the test is made for a unit as a whole: put each
text's key into one pattern and count how many of the names are in the order of the program.

| Unit | Pattern | In order | Next best pattern | Scope |
|:---|:---|---:|---:|:---|
| `high_scores` | `k_<key>` | 40 of 41 | 20 | unnamed namespace |
| `cheats` | `k_text_<key>` | 40 of 42 | 17 | unnamed namespace |
| `dialog_caravan_creation` | `k_caravan_<key>` | 29 of 33 | 14 | unnamed namespace |
| `dialog_score` | `k_<key>` | 27 of 29 | 13 | unnamed namespace, four others global |
| `dialog_caravan_view` | `k_<key>` | 14 of 14 | 9 | unnamed namespace |
| `terrain` | `k_<key>_name_str`, `k_<key>_description_str` | 45 of 48 | 12 of 24 | global |
| `dialog_combat_results` | `k_<key>` | 17 of 17 | 11 | global |
| `adventure_frame`, the caravans | `k_caravan_<key>` | 16 of 16 | 10 | global |
| `dialog_charm` | `k_text_<key>` | 11 of 11 | 8 | global |
| `battlefield`, the actions | `k_combat_action_<key>` | 10 of 10 | 8 | global |
| `adventure_frame`, the hot keys | `k_hot_key_<key>` | 25 of 26 | 16 | unnamed namespace |
| the hot keys of five more windows | `k_hot_key_<key>` | 33 of 34 | - | unnamed namespace |
| `can_cast` | `k_text_<verb>_<text>` | 39 of 47 | 24 | global |
| `town_window`, the menu | `k_text_<key>` | 14 of 14 | - | global |
| `town_window`, the mana vortex | `k_town_mana_vortex_<key>` | 8 of 8 | - | global |
| `combat_spell`, the actions | `k_combat_action_<key>` | 4 of 4 | - | unnamed namespace, two others global |
| `options_dialog`, the check boxes | `k_text_<key>` | 7 of 9 | - | unnamed namespace, four others global |
| `puzzle_window` | `k_text_<key>` | 4 of 4 | - | unnamed namespace |
| `hero`, the pronouns | `k_text_<key>` | 8 of 8 | 6 | global |
| `luck_icon_window`, `morale_icon_window` | `k_text_<key>`, `k_text_<key>_help` | 6 of 6 | 4 | global |
| `dialog_caravan_initial` | `k_caravan_initial_<key>`, `k_hot_key_<key>`, `k_bitmaps` | 9 of 9 | - | unnamed namespace |

`k_combat_action_cause_effect` of the debug build has the pattern of the last row. In `terrain` the names in order leave narrow
gaps for the others, and there `k_magic_<school>`, `k_lava_1` and `k_rock_terrain_<kind>` fit, together 66 of 70. `k_might` and
`k_road_none` fit their two gaps each, and are likely, not proven.

- **Compare with the next best pattern, not with chance alone.** Names that differ only in their ends (`_easy`, `_hard`) stay in
  order under any prefix. So a wrong pattern had 13 of 18 in `new_map_options_dialog`, where random orders have far less.
- **A single name proves nothing.** One name fits a gap of ten places by chance once in a hundred times, and a list of words
  always has some that fit. With one free word beside the parts of the key, 3,582 names fit where chance gives 3,666.
- **The scope shows itself.** The number in the name of an unnamed namespace differs from build to build, so its block moves
  among the global variables. In `dialog_score`, `k_bitmaps`, `k_text_high_score_save_problem`, the icons and `k_text_title` stand in front of
  the block in 1.0 and behind it in 1.1: they are global. In 1.x the texts of `main_menu` are global, in Complete they are not.
  Every program holds the numbers of its namespaces, so the place of the block is known in each: that of `main_menu` stands at 377,
  989 and 515 in the three 1.x, and at 29 to 888 in the later ones. `campaign.carryin_data_not_available` always stands directly in
  front of `main_menu_tutorial.misc`, wherever the block is: it is the first one in the namespace, not global.
- **No name is needed for that.** Two variables that change places between two programs cannot have the same scope, and the namespace
  is one stretch in each program. What all choices of the stretch that agree with both have in common is proven: 615 variables of 64
  units, if the scopes of 2002 are used, too. Without them the rule named 39 that 2002 knows, and was right each time. It corrected
  eight units, and there the names fit only with the scope that it gives: in `options_dialog` 7 of 9 are in order modulo 256.
  `homm4 name-guess` applies it, and finds two units that are still wrong: `summoning_spell`, and `map_header`, where no choice agrees
  with 2002. A fault to avoid: a single variable that no global place fits is not proof that it is in the namespace. Its neighbours
  may be.
- Two programs with another scope give two tests of one name: `k_text_credits` is the text `main_menu_credits.misc`, not
  `credits.main_menu`.
- **The names must stand in order among each other, too.** The gap of each one does not test that. The eight texts of the mana vortex in
  `town_window` are `k_town_mana_vortex_<key>`, and together with nine others in `k_text_<key>` they stand in one rising row.
- [`config/reviews/bss-names.tsv`](../../config/reviews/bss-names.tsv) lists the variables that no form explains, with the names that
  would fit and what was tried. [`homm4 name-guess`](#looking-for-a-name) finds them.
- **Try both tables.** The hot keys gave nothing modulo 1,024 and 25 of 26 modulo 256: that a group is in order only in the smaller
  table proves the unnamed namespace, also where our source had `static`.

The **static member of a class** has its whole decorated name as key: `?k_nobility_town_position_not_in_use@t_hero@@1U...` has the place
351, and its neighbours in `hero` leave 349 to 423. `homm4 name-guess` still takes the bare name there, and says that it does not fit.

The **static variable of a function** stands in the table of 1,024 too, but its key is the whole decorated name without the leading
underscore, with `@@YI` for a function, and with the number of the unnamed namespace in that very build. The guard `$S30` beside it
is a key of its own. So a name that contains the number is tested anew by each program, and five windows leave a chance of 1 in
10,000,000 for a wrong word. Where the function is not in the namespace, all programs give the same test, and only their common
part counts.

| Unit | Name | In order |
|:---|:---|---:|
| `terrain` | `k_<terrain>_subtype_properties_array` | 19 of 19 |
| `metatile_texture_cache` | `g_<texture>_cache`, `<terrain>_texture_ptr_array` | 79 of 79 |
| `dialog_view_world` | `k_<object>_factory` | 20 of 20 |
| `adv_object_type` | `k_major_subtype_properties_array`, `k_minor_subtype_properties_array` | 39 of 43 |
| `adv_object_type`, the decorative ones | `k_<object>_properties_array` | 15 of 15 |

The number of the namespace is `rand()` twice, seeded with the second of the compilation and the CRC-32 of the path. For a function
in the namespace it is not known beforehand: the second is that at which the group stands in order, and it has to lie between those
of the units compiled before and after. The type belongs to the key as well. If no name at
all fits, test the type before the words: for the table of `get_properties_array` of `adv_object_type` nothing fitted, until it was
no longer `const`; then `properties` did.

### Looking for a name

`homm4 name-guess` does this search. [`config/retail/bss-order.tsv`](../../config/retail/bss-order.tsv) holds the order that the variables
of 151 units have in up to ten programs. Names that stand in order with all others in every program are the fixed points, and the
two next to a variable leave it a gap.

```sh
homm4 name-guess can_cast                                  # what does not fit, and the likeliest names that would
homm4 name-guess can_cast k_text_curse --words "cursed"    # one variable, with words of its English text
homm4 name-guess can_cast k_text_curse k_text_curse_spell  # does this name fit there?
homm4 name-guess --group town_window can_cast              # one form for several variables
homm4 name-guess --control                                 # how good is the search? Some minutes, also with --group
```

The names are built from the key, the words of the functions that read the variable and the usual words of the game, and stand in the
order of their chance, which the search learns from the names of the debug build. It knows the variables of a `.cpp` with a `DATA_AT`
line. Constants of headers, variables with `= 0` and those inside functions it does not know.

**How often is the first name the right one?** Each name of the debug build is hidden in turn, and the search has to find it again in
a gap of this size. "The 38" are those whose name does not simply repeat the key, as in most open cases:

| Places left of 1,024 | All 104 names: first, among the first ten | The 38: first, among the first ten |
|---:|:---|:---|
| 1,024 | 31%, 59% | 0%, 16% |
| 256 | 40%, 68% | 9%, 23% |
| 104 | 48%, 72% | 15%, 29% |
| 28 | 55%, 77% | 17%, 43% |
| 20 | 57%, 80% | 16%, 50% |
| 12 | 59%, 83% | 22%, 56% |
| 8 | 62%, 85% | 26%, 61% |
| 6 | 63%, 88% | 27%, 69% |

So a list for a single variable is a list of candidates. In a gap of 20 places the right one is the first in one of six cases, and in
half of them it is not even among the first ten. An earlier version that also had the English texts of the game was no better: 19% and
45% of 54 such names.

**Does one form for a whole group come by chance?** The number in front of a group says how many such groups chance would give in the
whole search. As a control all places are turned by the same amount, so that no true name can fit any more:

| Expected by chance at most | Groups found | In six turned runs |
|---:|---:|:---|
| 1 | 30 | 0, 0, 0, 0, 0, 0 |
| 0.1 | 26 | 0, 0, 0, 0, 0, 0 |
| 0.01 | 23 | 0, 0, 0, 0, 0, 0 |
| 0.001 | 20 | 0, 0, 0, 0, 0, 0 |

A form with at most 0.1 is therefore a finding, not a candidate. That 24 of these 26 groups have the names of our source is no second
proof: many of those were chosen by this very test. Two mistakes gave wrong groups before:

- **Names that differ only at their end are one witness, not many.** The last characters move the place by a few steps, so
  `k_popup_length_1` to `_11` stand beside each other as the true names do, and the whole row fits as soon as one of it does. Counted
  singly, that was "once in 10,000,000", and each turned run had two to six groups with at most 0.001.
- **Turn far enough, in both tables.** 250 of 1,024 places are 6 of 256 to the left. With that, the true names of `high_scores` still
  fitted and looked like a fault of the search.

## What the section of a constant says

`homm4 data UNIT` names the variables that stand elsewhere in the executable. In `.rdata` and `.data` the cause was one of these:

- **An array in `.data` is not constant**: `char const* k_names[]`, not `char const* const k_names[]`.
- **A string of a unit in `.rdata`** is an array, `char const k_file_name[] = "entire_map.bmp"`; a literal lies in `.data`.
- **A real number behind the virtual tables** is a literal of its own: the source has `x * k_scale` with an `int const k_scale`, or
  the constant is local to the function. A `double const` of the file lies with the other variables of the unit.
- **The variables of a unit** lie in the order of their definitions, and the compiler puts an array of structures at a multiple of
  eight, but an array of `int` at a multiple of four.
- **An `int const` of the file has a place only where its address is needed**, mostly in `put(stream, k_version)`, which takes a
  reference. One that is only compared, or never used, has none. A `static int const` member of a class always has one.
- **A `static double const`, a constant table or a `char const* const` that no function names has no place.** It is enough
  that some body names it, also that of an inline function that nobody calls. So `k_pi`, which 488 units have without a reader, tells of
  the inline function of its header, and thereby which unit includes that header.
- **A number that no code names in front of a table** can be its first element: with `k_limits[mastery + 1]` the code names the
  address of the second one (`report_combat_results`). Two equal constants side by side can be that of a header and one of the
  function itself (`compute_edge_light`).
- **The strings of the tables of a file** lie in the reverse order of the source, so the table whose strings come first is the last
  one (`building_traits`).

## What is left of a function that LINK dropped

Its code goes, and with it all that has a COMDAT of its own. What lies in the common sections of the object stays (tried with the
game's options and `/OPT:REF`):

| what the function used | in the program |
|:---|:---|
| a text, a real number, a virtual table or type information, a table on its stack | gone |
| a static table or variable, of the file or of the function, and the texts that such a table names | stays |
| a static variable of an `inline` function | gone |

A `static` function that nobody calls is not even compiled to code, but its static tables stay.

What the data proves when no code reads it:

- **A constant in `.rdata`**, static and without a class, proves that some function named it. So does a static variable in `.bss`
  that starts at zero, and here the function made code.
- **A variable with a value in `.data`**, one with a constructor, an `extern` one, one of an unnamed namespace and a static member prove
  only their declaration.
- **A text or a real number that living code uses stands with the first object that has it**, also when only a dropped function used
  it there. All texts, real numbers and virtual tables stand where our objects put them. So a function that we add must not move one.

Our source has every variable that nothing reads. 46 of them belong to 25 dropped functions, which the debug build of 2002 has as well.
Three have no known purpose, two in `memory_manager` and one in `adventure_frame`. Most dropped functions leave nothing: of 857 that
the debug build proves, 60 show in the data, 18 of them by a variable or a text of their own.

## What stands between windows_game and zlib

`windows_game` is the last C++ object, and zlib the first library. The data between them belongs to objects of the C compiler of
Visual C++ 6 with a service pack (build 8966), probably seven of the nine that Complete has
([linked-objects.md](../reference/linked-objects.md)). LINK dropped all their functions, since nobody calls them, but data that is no
COMDAT stays when its object was loaded. So we have no code to match here. The initialized data is written from the program's bytes, in
`src/game/gamespy_query.c`, `gamespy_md5.c` and `gamespy_platform.c`; only `homm4 link` compiles them. Our `.bss` there is a placeholder
([levers.md](../cleanup/levers.md#placeholders-of-the-link)):

| address | bytes | what it is |
|:---|---:|:---|
| `0x00a87938` | 36 | nine `char*`: `""`, `basic`, `info`, `rules`, `players`, `status`, `packets`, `echo`, `secure`, the words of a query |
| `0x00a87960` | 240 | a structure that begins with two `INVALID_SOCKET`; the rest is zero |
| `0x00a87a50` | 4 | the pointer to it |
| `0x00a87a54` | 64 | `char[64]`, `"master.gamespy.com"` |
| `0x00a87a94` | 48 | six of the words, the last one first; `basic` and `players` are strings of the game, `""` lies at `0x00a8d738` |
| `0x00a87ac4` | 64 | `80 00 00 ...`, the padding of MD5 |
| `0x00a87b04` | 4 | an `int`, 1 |
| `0x00ad2559` | up to 2,879 | `.bss` up to `0x00ad3098`, where the next library begins |

The words, the server and the default structure with a pointer to it are those of GameSpy's Query & Reporting, a library that games
of that time got as C source. Its terms forbid a copy of it. `launch_gamespy_arcade` at `0x0076be30` is all that the game itself has of GameSpy. What these
objects needed of Windows and of the runtime still shows in the import tables and in the order of LIBCMT's objects
([linked-objects.md](../reference/linked-objects.md)).

## What the order of the runtime's objects says

LINK takes an object out of LIBCMT when it comes to the first symbol that needs it, and it goes through the symbols in the order
in which our objects brought them. So the place of a runtime object in `.text` names the unit that used it first, also for
functions that were dropped later. A name without the underscore, like `stricmp`, is found in OLDNAMES first, and its object is
loaded a round later, among those that only the runtime needs. The debug map has such a name as a second one at the same address.

- **`stricmp`, `strnicmp`, `chdir`, `getcwd` and `memicmp` were written so**: the debug map has all five. No unit of the debug
  build used `_stricmp`, `_strcmpi` or `_strnicmp`: both objects stand behind the start of the program there.
- `stricmp.obj` stands between `strtol.obj` (`get_application_guid`) and `wcslen.obj` (`network_peer`) in Complete. There
  `hero_portrait` compares names in a function that the debug build does not have, so that one was written with `_strcmpi` or
  `_stricmp`.
- `memicmp.obj` stands behind `strstr.obj` (`os_file`), so `string_insensitive_compare` has `_memicmp` and `image_sequence` has
  `memicmp`.
- `lldiv.obj` and `llmul.obj` stand between `time.obj` (`campaign_file_header`) and `ieeemisc.obj` (`combat_ai`), and nothing in
  the game calls them. `color_cube` and `color_sum` lie there, whose functions reckon with `__int64` in the debug build and were
  dropped.
- `fread.obj` and `ftell.obj` stand between `toupper.obj` (`basic_dialog`) and `chkstk.obj` (`campaign_file`), in the debug build
  too. The function that names them there is `t_bink_wrapper::write`: it opens the film with `"rb"`, and LINK dropped it. Its body
  is not known, so ours is a [placeholder](../cleanup/levers.md).

## What the imports say

LINK also loads the imports in the order in which our objects name them, those of dropped functions included. An object names what a
function needs behind the function itself, the last one first, and what several functions need behind the first of them.

- **In the executable** the hint of each import, the word in front of its name, stands in this order. `homm4 link-diff` says where ours
  first differs. The three imports of the mutex are loaded in front of `GetModuleFileName`, although `WinMain` needs all four and that
  one last: so `create_mutex` is an ordinary function in front of `WinMain`, not a static one.
- **In the map of 2002** the jumps to the imports (`_ShowCursor@4`, from `USER32.dll`) stand behind the objects in this order. It was
  linked without dropping anything, so the list is complete: an import that no function of ours names is a function we lack or have
  written wrongly. `AIL_set_redist_directory` between `AIL_startup` and `AIL_shutdown` belongs to `initialize_miles`,
  `MsgWaitForMultipleObjects` and `PeekMessage` in front of all others of `windows_game` to `t_signal::wait_for_message`.
- **How many imports were dropped** follows from the order of the table itself: LINK sorts them by the name of their DLL with a `qsort`
  that does not keep the order of equal entries, the dropped ones among them ([linked-objects.md](../reference/linked-objects.md)).

## What the choice among equal functions says

Of several equal functions LINK keeps one, and the address of that one names its unit. Nothing in the function itself decides which
it is. The rule was read from this linker in the reconstruction of Heroes III, and it gives our own fourth image exactly, 881 of 881
groups with every copy in LINK's order:

- LINK writes down all functions that can be merged: object by object as they stand on the command line, then the library members in
  the order in which they are loaded, and section by section in each object. Of an inline function only the first copy counts. The
  exception parts of a function are an entry of their own; a static initializer (`_$E`) is none.
- It sorts this list by size (as the section has it, so usually rounded up to 16) and number of relocations, and by nothing else,
  neither contents nor name. The `qsort` of MSVCRT does it, which does not keep the order of equal entries.
- The first copy in the sorted list stays.
- **LINK merges a function only with one of its kind**: ordinary, inline or static. In our link all pairs of equal functions without
  relocations came together if both are ordinary (9,523) or both inline (115,565), and none of the 57 pairs with one static function
  did. The two static `get_icons` of `luck_icon_window` and `morale_icon_window` are one in Complete and in ours. So a function whose
  address in the executable is that of an ordinary one was ordinary, too. At the 547 addresses of Complete where several functions of
  ours belong, they are of one kind.
- **What must agree**: the length, the number of relocations, the flags of the section, the kind (1 ordinary, 2 inline, and 0 for a
  static function, which is why those merge only with their like), the checksum that the compiler wrote, each relocation, the bytes.
  Two relocations agree if both name functions that are one by now. A label in the function itself agrees with nothing, so a function
  with a jump table is never merged. LINK goes through the list twice, the second time only if the first merged something: a
  function whose targets are merged behind it in the list follows then.
- **The checksum can keep equal functions apart** (LINK.EXE `0x0043427c` compares it before the bytes). It is the CheckSum of the
  section's symbol, a CRC-32 that starts at 0 and is not inverted at the end. The compiler sums up all that it writes while the
  section is open, and that can be more than the section:

      bytes of f                              the usual sum
      bytes of f, "?next_target@@UBEXXZ\0"    the function behind f mentions a name that the object did not have yet

  A name of more than 8 characters goes into the table of long names, and f is still open then. This gives 2,511 of the 2,513
  functions of ours whose sum is not that of their bytes; nearly all of them are adjustors. With all these conditions the calculation
  gives every group of our thirteenth image, 852 of 852. In the eleventh it gives 853 of 853, and 779 without kind and checksum.
- **LINK looks for the entry point last**, behind all names that the objects need. With this the order of the library members, and
  so the whole list, can be calculated without LINK's log. In our eighteenth image 648 choices can be checked by their place, and
  the calculation gives all 648.
- **A control that cannot fail proves nothing.** We counted the choices of our fourteenth to seventeenth image with the list of
  an older one. The control compared the addresses of functions that LINK had merged, which are equal whatever it chose, so it
  always said that all were right. Check such a calculation against the image itself: the copy that stayed stands between two
  functions of its own object. And let a control fail once, with one entry too many, before you believe it.
- **Functions that LINK drops are in the list, too.** Without the 1,182 that it drops from our image the same calculation gives 377
  of 881 groups, and pure chance 320. So a function that nobody calls does leave a trace in the executable: its size and its
  number of relocations have part in every choice, though not in a way that names it.

What one change does to the 889 groups of our image, 200 samples of each kind:

| change | groups with another choice, median | no effect in |
|---|---:|---:|
| one function more or less | 540 | 0% |
| a function 16 bytes longer | 63 | 10% |
| two neighbouring units swapped | 72 | 0% |
| one relocation more | 0 | 64% |
| two neighbours in one object swapped | 0 | 72% |

So one wrong entry is enough to change most groups, but the entries do not count alike. The same calculation with our eleventh image as
the truth, where 888 groups are right and a list that does not fit gives 350 to 370:

| what is known of the functions that LINK dropped | 1 of them | 20 of them | 300 of them |
|---|---:|---:|---:|
| the unit and the size, but not the place in it | 878 | 634 | 503 |
| the place, but not the size | 567 | 469 | 455 |
| the unit, but neither the place in it nor the size | 537 | 477 | 458 |
| only that they are there | 385 | 361 | 363 |

So the number of functions in each unit must be right before anything shows. A wrong size moves some groups and leaves a trace of the right
ones, a function too many or too few moves all that stands behind it. In 724 groups the original's copy can be told from the others, and
chance alone gives 254 of them. Our fifth image has 225, and the calculation 292 with the original's size and relocations for each
function that is not exact. With all else that the executable shows (the inline functions in the objects where they stand there, the
order inside the units, the functions that we lack) it gives 262. What is still wrong does not show in the code: functions that LINK
dropped and that we do not have, or have with another size, or have and the original had not. We know of 11 (`not determinable` in
`absent.tsv`), and the objects of GameSpy had some.

So no single wrong choice is worth a look, and none of them points at its cause. They come right together, as the last thing of
`.text`, when all lengths are right.

**What is needed then**, for each function that the original's LINK dropped: its size rounded up to 16, its number of relocations
(and the same two numbers of its exception part, if it has one), its object, and its place among the functions there. Its body is
not needed. The best source is the debug map: LINK dropped nothing from that build, so it lists the dead functions, too, between
the neighbours that tell their place, with a size and the calls, a lower bound of the relocations. The functions that Complete
added and nobody calls are in no list. The calculation tells within milliseconds whether a set of guesses fits. It shows when
the number in each unit is right, although sizes are still wrong; with a few functions missing it looks as wrong as with a hundred.
Until it is decided whether such functions may be filled in at all, no function is written for this.

**What is proven of them.** Our objects have 1,367 functions that LINK drops (25 December 2026). Each counted once, by the strongest
thing that shows its code:

| | functions |
|---|---:|
| a function of the game has it expanded, and what it refers to stands there (196 of them refer to nothing) | 738 |
| the same, but with other functions expanded inside, so that the references do not decide it | 61 |
| the campaign editor of Complete has its code | 129 |
| only an older game or editor has its code | 43 |
| the debug map has its size and the places of its calls, and both are ours | 381 |
| the debug map has its name, with another size | 10 |
| nothing | 5 |

Of the last five, two are in the debug map with other parameters (`add_map_renderer` and `add_renderer`, which Complete has expanded)
and two in another class: `is_river` is the counterpart of `is_land`, which is exact and has the same size and calls there, and
`calculate_purchase_options` has its size and all 15 calls with the plain numbers of artifacts that the class had in 2002. Only
`t_cross_campaign_carryover::load_carryover_file` is ours alone. The ten with another size are never called: `t_town::t_town()`,
`t_bink_wrapper::write`, `shut_down`, `write_footprint`, `set_bitmaps`, the constructor of `t_adventure_event_set_owner` for an army,
and `create`, `write`, `open` and `add` of `t_transition_mask`, `t_image_sequence_24`, `t_resource_shared_file` and `t_subtype_table`.

**The import tables tell of dropped functions, too.** LINK lists the functions of a DLL by the function of an object that uses them
first: the functions from the last to the first, and inside a function in the order of its code. A dropped function counts. So a call
of Windows, DirectX, Bink or Miles in a function that the game does not have can be disproved: the debug build's `shut_down` begins
with `SetWindowLong`, but in Complete that name stands with those of `set_resolution`, which is behind it.

A call in our unoptimized object is no proof that a function was expanded: `draw_map` calls `draw_passability` behind a condition
that is always false, and the game has nothing of it. What the function refers to has to stand in the optimized caller, too. The
campaign editor shows 66 functions that no version of the game has ([how](second-target.md#the-campaign-editor-of-complete)).

## The precompiled header

**That there was one** in the release build. The debug build had none ([its numbers](#what-the-numbers-of-_e-say)), and neither had the
[campaign editor](second-target.md#the-campaign-editor-of-complete), whose objects come from the same source.

- Uninitialized variables: with `/Yu` they have [an order](#what-bss-says) that no object without it has. 285 units of the
  original have two or more variables that an initializer fills, and 280 of them have this order. In
  `combat_area_shader_map`, `dialog_network_setup` and `transitions` one variable stands apart. `main_menu` and
  `dialog_booty` have the order of an object without `/Yu`.
- The copy constructor at `0x0063afa0` differs without it ([control-flow.md](../vc6/control-flow.md) says why).

**Units without it.** `main_menu` and `dialog_booty` were compiled without `/Yu` (`game_o2_ob2_mt_gx_gr_no_yu`). Without it
and with the same source, `main_menu` has 275 exact functions of 280 instead of 270 (`process_message` 99.98 instead of
56.02), and `dialog_booty` all 38. In `main_menu`, 46 of 59 variables stand apart from the reverse order, and the 52 constants
of its unnamed namespace stand together. In these units a variable's address tests its name ([how](#what-bss-says)). So it
showed that 12 names of 56 in `main_menu` were wrong, and `k_frame` of `dialog_booty`. They have others now, and all variables of both
units stand at the distances of the original. `k_text_default_player_name`, for the text "Player", fits all three windows that the
programs give, and `k_text_campaign_carryin_data_not_available` is the whole key. The other eleven are choices: plain names that fit,
where [others would, too](../../config/reviews/bss-names.tsv).

**What it held.** The object `0x007e7820` is its `/Yc` compile. It holds one initializer, that of `ctype<wchar_t>::id`, and
nothing else. So:

| header | in it | evidence |
|:---|:---|:---|
| `<istream>` | yes | the initializer. Of the headers tried, it comes from `<istream>` and what includes it: `<string>`, `<fstream>`, `<sstream>`, `<strstream>`, `<iomanip>`, `<bitset>`, `<complex>`. `<ostream>`, `<ios>`, `<streambuf>`, `<stdexcept>`, `<vector>`, `<list>`, `<map>` and `<windows.h>` alone leave the object empty |
| `<string>` | yes, or one of the others just named | they cannot be told apart. `<string>` is the plainest |
| `<locale>` | no | a second initializer, for `collate<char>::id` |
| `<iostream>` | no | the initializers of `ios_base::Init`, which only 43 units have |
| `tile_size.h`, `battlefield_size.h`, every header with a constant that has a constructor | no | they would leave an initializer in that object and none in the units |
| `combat_object_model.h`, `compressed_buffer.h`, `abstract_file.h`, `compressed_filter.h`, `resource_file_dir.h`, `bitmap_group.h` | not behind `<string>` | the original compiles an inline function of theirs in front of a function of the unit whose place in `ex` is lower than the end of `<string>` |
| `<algorithm>`, or `<list>` together with `<set>` | not likely | with either the [editor's functions](../vc6/counters.md#which-headers-could-be-missing) that turn with the names in front are wrong; `<map>` and `<vector>` would put two right |
| `<vector>`, `<list>`, `<map>`, `<set>`, `<deque>`, `<bitset>`, `<algorithm>`, `<memory>`, `<functional>`, `<limits>`, `<fstream>`, `<sstream>`, `<streambuf>`, `<windows.h>`, `<ddraw.h>`, `<assert.h>`, `<math.h>`, `<stdio.h>` | cannot be told | in front of `<string>` or behind it, each leaves the `/Yc` object, all functions of the units with source and their order as they are (tried on the 37 units where a function of the header or the frame before a function matters). Over all 175 units with source at that time, `<windows.h>` in front of `<string>` or behind it, and up to 15,000 more declarations, changed no exact function |
| other headers of the game | cannot be told | a header without an initializer whose functions are templates or always expanded leaves no trace |

**It did not hold the Windows headers.** Which of two calls of equal cost comes first depends on the number of symbols in front
([regalloc.md](../vc6/regalloc.md#the-order-of-operands)), and `homm4 vc6 symbols` measures for which numbers each function is the
original's ([the table](../vc6/state-oracle.md#the-witnesses-for-the-number-of-symbols)). Three larger common headers were tried on
all units:

| in the common header | exact functions that it breaks | functions that it makes exact |
|:---|:---|:---|
| `<windows.h>`, `<string>` | 15, such as `0x00555ef0`, `0x00631d80` and `0x00842f80` | none |
| the same with `<ddraw.h>` and `<dsound.h>` of DirectX 8.0 and the containers | 13 of the 15 | none |
| `<string>`, `<vector>`, `<list>`, `<map>`, `<set>`, `<algorithm>` | none | none |

With `<windows.h>` in front `network_manager` does not compile either, since `<winsock2.h>` has to come first. The containers
cannot be told. A function that seems to ask for more symbols in front lacks an include of its unit: `army.h` in
`combat_spell_single_target` and `adventure_map_window.h` in `dialog_view_world.h` were found so, each with the numbers of 2002
as the second witness.

- One witness is no evidence: first try other forms of its source, and the order of the unit's own includes.
- The standard headers at the front of `image_sequence.h` are not explained: with the headers of the game in front,
  `copy_backward` holds from 1,434 symbols on, but `fill` asks for 55,178 or more.
- `C1001` (internal compiler error) at the first `template <class ..., int N>` behind a function of the file whose last parameter is a
  `std::string` or `std::vector`. With `size_t N` the compiler takes it, so `static_vector.h` has that. An error of this kind is a
  hint, too: the original cannot have had what the compiler does not take.
- `<windows.h>` needs `NOMINMAX`, since the game uses `std::numeric_limits<>::max()`.

Our `precompiled.h` holds what is proven, three [flagged](../cleanup/levers.md) headers, `<stddef.h>` (below) and `<map>` with `<vector>` (for two functions of the
[editor](../vc6/counters.md#which-headers-could-be-missing)), and one header of ours: `va.h`, with the macros of the claims. Its guard and its macros take
memory in the compiler, which writes the type information and the thunks
[in the order of its addresses](#what-the-order-of-code-and-data-says). In the units they stood in front of most classes, where the
original had nothing. In the precompiled header they move less, but not nothing: without the two macros 91 of the 656 objects have thunks
and type information in another order, and in nine of these one byte of the attributes in `??_R3` differs. Which order is nearer
to the original the pairs of classes do not say: of the 1,900 pairs of thunks 937 stand right with `va.h` and 939 without, of the 321 of type
information 214 and 208. No other file includes it. `main_menu` and `dialog_booty` read it as text, in front of everything.

The cause was one name, `DATA`; the guard alone, or `VA` alone, does not do it. With `VA` and a macro `DATA_AT` in its place the objects of 24
of the 91 units, all that were tried, are the same as without `va.h`, so the macro is called `DATA_AT` since 26 December 2026. The compiler makes a name `DATA` itself at the first class of
a unit that needs it, and with our macro it is there already. That this is its own name of a segment is only a reading: `C1XX.DLL`
has the text beside `_DATA`, `CONST`, `_BSS` and `_TEXT`.

`<stddef.h>` in front of `<string>` is chosen, not proven. In `adventure_ai` the type information of `basic_ofstream` stands behind that of
`ios_base` in the original, and that of `basic_filebuf` behind `basic_streambuf`. The two bases are classes of `<string>`, so only their
own place in the compiler's memory decides it: `basic_ios` has to begin 13,100 to 16,072 bytes behind the start, and `<string>` alone puts it in front of
that. `<string>` reads `<stddef.h>` in any case; read first it brings no name and moves the rest by some hundred bytes. `<utility>`,
`<iosfwd>`, `<math.h>`, `<memory>`, `<limits>` and `<functional>` do the same.

That the header reads a file more is another matter, whatever the file contains: two functions have other code then. Compiled were 369 units,
with `DATA_AT` and without any `va.h`; an empty file is enough for it.

| Function | with a file more | without |
| --- | ---: | ---: |
| `leech_impact()` of `mana_leech` | exact | 99.96 |
| `create_garrison_window()` of `dialog_garrison` | 87.50 | exact |

They did not agree on how many files the original's header read, so one of them had another cause. It was `create_garrison_window()`:
`creature_array_window.h` lacked the declaration of `set_disabled()`. Since it has it, both functions are exact with the file more.

If a function resists and `homm4 vc6 flow` or `homm4 vc6 registers` names the state before it as the reason, a further header is one
possible cause: it moves the places of the header's functions.

## The folder of the headers

The original headers stood beside the sources. The debug build has the texts of asserts in inline functions, and with them the
path of the header as the compiler saw it: `C:\work\game\hero.h`, `C:\work\game\table.h` and 24 more header paths short enough for
the map to show whole, all in the folder of the sources, `C:\work\game\hero.cpp`. The executable names the same folder in its
unnamed namespaces. We keep `include/game` and `src/game` apart, but the compiler gets both as `C:\Work\game`: a folder of links
that `homm4 cc` brings up to date before each compile. The dependencies name the real files. On 44 units (3,528 functions) no code
changed by it, and the order of the type information is wrong as often as before.

## What the initializers say about the headers

A constant with a constructor in a header, such as `static t_screen_point const k_tile_size(64, 32);`, gives every unit
that includes the header an initializer of its own. So the initializers of a unit, in their order, name headers it
includes. Counted over all of heroes4.exe:

| stores | units | from |
|:---|---:|:---|
| 64, 32 | 365 | `tile_size.h` |
| 1180, 1024; 64, 32; 32, 16; 8, 8; 2, 1 | 84 | `battlefield_size.h` |
| 640, 320 | 7 | not named yet: `battlefield_window`, `draw_adventure_tile`, `draw_terrain`, `map_renderer`, `metatile_map`, `metatile_texture`, `metatile_texture_cache` |
| calls `ios_base::Init` 0x008f1321 and `_Winit` 0x008f18c3 | 43 | `<iostream>` |
| the default body of `t_copy_on_write_ptr<vector<int> >` | 180 | `adventure_tile.h`: the inline constructor of `t_adventure_tile` names it |
| that of `t_transition_info`, but not the one above | 15 | `abstract_tile.h` without `adventure_tile.h`: `map_renderer`, `draw_terrain`, `micro_map_window` and others |

Such a missing constant changes more than its own function. `read` of the adventure actors at `0x0042cfc0` stood at
97.27% until its unit had `k_tile_size`; then VC6 joined two equal ends as in the original. So when the build reports
an initializer as missing, find its header before you try other forms of a function.

The build pairs the initializers of a unit in their order. If ours are not as many as the executable's, it pairs only
those whose bytes leave no choice. So no row of `names.tsv` is needed for an `_$E`, and its number does not matter.

An inline constructor in a class that has a `t_copy_on_write_ptr` changes the initializers of every unit that includes
the class. So add or remove one only with evidence.

## Where the bodies of a template stand

The game defines the member functions of its class templates behind the class, not in it. The code of a function is the
same, but the initializers of static members of templates tell the two apart. Measured with small sources:

- At the end of a unit the compiler works in rounds. It compiles the functions of templates that the code before
  needed, and each round ends with one initializer that constructs all statics these functions named. What they
  need themselves waits for the next round.
- It is enough that a function names the member, by a call, an address or a virtual table. Nobody has to call that function:
  an inline function of a header that no unit uses and a function that LINK drops count, too (measured with small additions to
  three units). So such a place proves that a function was there, and neither its name nor its file.
- A body inside its class is compiled before the first round, with everything it needs. Its statics get an initializer
  of their own in front of all others.
- `<string>` names `ctype<wchar_t>::id` in the first round. So `ctype` comes first in an initializer only if no template
  with a static has its body in the class.

In all units of the game `ctype` comes first. The factories of the script classes follow it in the same initializer:
virtual functions of a class template name them. The default bodies of `t_copy_on_write_ptr` stand one round later, and in
`abstract_adventure_map` in three rounds, one for each class that holds another.

The place of the code tells the same, for each class template on its own. Instances of templates stand near the end of a unit,
in two rows (measured with small sources):

1. classes whose member functions are all defined in the class, in the order in which the classes are completed;
2. classes with a member function defined outside of the class, together with function templates and the members of
   `std::_Tree`, in the order in which they are asked for.

The second row is one row for all of them: a class takes its place where it is completed, a function template where it is first
asked for, whichever comes first in the text. In the editor's `editor_script_action_subtypes` the factories stand behind the actions of
the header and in front of `describe_set_variable` (0x5a3620, 0x5a3f00), because the object that completes them stands above the
function that asks for the other. A member with its body in the class stands in front of the other members of its class even there:
`get_type` of the common base of the actions (0x5a1fa0, 0x4b3430).

In a class of the second row a constructor with its body in the class still stands in the first: `t_cached_ptr` has its
copy constructor there, and its destructor in the second. A static data member defined outside does not move a class to
the second row. A `typedef`, a reference or a pointer does not complete a class; a member access, `sizeof`, a parameter
by value in a definition or an inline function that uses it does. So when `homm4 order` says `read order` for a member
of a template, first ask where its members are defined.

Two more programs show such an order where Complete's own does not, because LINK took a member from another unit there:
`homm4 debug-map UNIT` (`order`) for October 2002, and `homm4 second-target --editor --order UNIT` for the campaign editor of
Complete ([what they agree in](second-target.md#the-order-of-its-functions)).

**A member that comes too late tells of a function that we do not have.** What functions outside of templates ask for comes in the
first round, what only a function template or a member of the second row asks for comes a round later. When a member stands in the
first round of the original and in our second, something there asked for it that we lack. This need not be a function that LINK dropped.
The compiler's first pass reads the body of every function, and decides the rounds by it. So an inline or static function that
nobody calls is enough: it makes no code, but the members it names are compiled in the first round. A declaration alone is not.
No executable and no map can show such a function, not even that of a debug build.

Before you conclude this, look at two simpler reasons. LINK may have kept another copy of the same bytes (`config/retail/folds.tsv`;
the virtual tables of both classes show it). Or a copy that LINK dropped here, because an earlier unit has it, expanded less than ours.

`caravan_set.h` has one: a constructor from the base. The copy of the set of caravans in `adventure_map` (0x4e7d20) and the
destructor in `adventure_frame` (0x4af640) stand where they belong since, and `choose_next_month_creature` needs no header more in
front. The debug build chose between two forms that Complete does not tell apart: a copy constructor of the class itself would be
an inline function that is called, and stand in front of `get_caravans`.

One member stands elsewhere for this reason, and the function is not in the source, because only one thing about it is known. In
`adv_blacksmith` `bitset<188>::set` (0x4381e0) stands behind `operator&=`, so some function has `&=` between two sets of spells; `&` is
not enough. It is not `create_items_list`: that copies each set twice, as `&` does, and is not exact with `&=`. Nor can `set` be the
one that comes later: `hero.h` names it in two inline functions, as the debug build proves.

`abstract_combat_ai_spell_action.h` has another: `combat_ai` has the destructor of `t_abstract_combat_ai_spell_action` in front of
`get_caster` (0x5dfde0). An inline constructor of the class gives that order. Its parameters are chosen: battlefield and spell, as the
base class has one for a plan that nobody has weighed yet.

`abstract_adventure_map.h` has two such functions that only the debug build shows. `vector<t_object_subimage_info>::size()` stands there a
round earlier than `insert` asks for it, so an inline function of the cell asks `empty()`. And the constructor of the quad of constant
vertices stands in front of everything that `apply_height_map` names: `get_const_tile_vertex_quad`, beside four other `get_const_` functions
that the map has. With both and with `std::vector<...>::const_reverse_iterator` as the type of the iterator, which completes the vector
before the pointer to it, all 712 inline functions of the unit stand in the order of October 2002.

To find such places: count the inline functions of our debug object that stand outside of the order of `shapes.tsv`, and leave out those
whose callers Complete changed. What is left has a cause in the source or in a header.

**`no user there` can also be our copy of a dropped function.** `homm4 order` names a function in front that needs the body here. If
LINK dropped that function, no address shows whether the original had a call there or a copy, but the place of the body does.
`homm4 vc6 cb --calls UNIT FUNCTION` lists the decisions in it with what was left for each. In `adventure_ai` the only user of
`t_adventure_tile::is_blocked` is `get_point_indices`, which is dropped. Our call had 47 left and cost 45, so it became a
copy, and the function moved to its next user. In the original it is a call, so it costs 48 or more there.

**An ordinary function that LINK dropped** leaves what it alone needed first. The compiler copies a short constructor into every
caller, so nothing refers to the function itself, but the virtual table that it sets has been written behind it, and with it the
deleting destructor. So where the destructors of a class stand in front of its first method, its constructors are ordinary functions
there: 23 dialogs of `create_script_action` show it. The same holds for what a function throws or names. The copy of an
exception stands behind `OnInitDialog` and not behind the two constructors that contain the `throw` (0x4a1dd0), so both call one
function that stands there. A string stands between the type information of two classes (0x7ea2b4), so a method of the first names it
and not the class template behind them.

**The place of a member tells when its class was complete, not only where the body stands.** The second row goes by the completion of the
classes, and a class can have its turn while another one waits. In `create_script_expression` `DoDataExchange` of two dialogs stands
behind the members of the expression that their own `get_expression` makes (0x4c2220, 0x4c26e0). So the expression's class was complete
in front of the dialog's, and something that needs only its definition stands above. The copy constructor of an exception tells the same,
because a virtual function's body is read when its class is complete: 0x4c5490 and 0x4c5770 stand in front of the panes. And where a
whole class template stands a round too early, as the numeric pane does there (0x4c1ac0), an ordinary function has asked for it, which LINK
dropped. Factories that stand together by type, and not all of one kind behind each other, are one template with a table of its
arguments: an explicit specialization for each is complete where it is written.

**The first function of a unit** is compiled after none, which decides some shared exits
([the function before](../vc6/control-flow.md#the-function-before-decides)). `quote` (0x598be0) opens the interval of its unit and is
right only behind a function without a frame by EBP: `what()` of the exception, which LINK merged with others.

**A virtual function that only adjustors name** stands behind the first of its own adjustors, and that order is chance (below).
`get_owner_number` and `get_position` in `abstract_town` are out of order for this reason alone.

## What the order of code and data says

`homm4 order` and `homm4 data` compare it, once all units are compiled. What was behind the findings, in the order of their number:

- **Type information** (`??_R0` to `??_R4`) **and thunks** follow the addresses of the classes in the first pass's memory. At the end
  of a unit the compiler walks the classes with virtual functions by `(address >> 2) & 0xfff`, upwards. The thunks stand in this order.
  The symbols of the type information are created in it, too, and what one function needs is written with the last created first. This
  held for all 1,155 neighbours in the type information of 369 units and for 1,030 neighbours among the thunks.
  The first block of thunks that jumps to a function of a base brings its name into the object, and gets
  [the sums](#what-the-choice-among-equal-functions-says) that keep it apart from equal thunks elsewhere; the later blocks do not. So a
  group of merged thunks tells the order of the blocks, also of those that LINK took from an earlier object and that do not show in
  this unit. In the original `castle_gate` the block of `t_attackable_obstacle` stood in front of that of `t_castle_gate`, and in
  `adv_artifact_pile` and `placed_event_trigger` that of `t_stationary_adventure_object` in front of those of the unit's own classes.
  In `castle_gate` it does in four of seven editions. That fits our text, which makes the two classes 6 KB apart since
  `attackable_obstacle.h` begins with `abstract_combat_object.h`: so the order that is wrong with us is the place of the border of 16 KB.
  So this order is no reason to choose a header, an include line or its place. When `va.h` left the units for the precompiled header,
  no function changed, but of the 1,900 pairs of thunks 993 stood right and no longer 1,108, where chance gives about 950: the count had
  measured our choices. The reasons for a header are the numbers of the initializers and the order of the inline functions in the map of
  2002. Only pairs closer than 1 KB speak, see below. The order is a matter for the last step, when nothing else changes.
  A class gets its address where it is first named, also by a forward declaration; a base in a template's list of bases comes after the
  derived class. The classes that a deferred body of a template needs come at the end, in the order of the first uses.
  All records come from one heap that only grows. What is read in front moves them, but not evenly: ten pools of small pieces take
  blocks from the same heap, each up to the page boundary behind one full page. So a few bytes more are lost in the next block, and
  what lasts is the number of pieces in front. Every new name, declaration and inline body counts, once; so does each path that
  INCLUDE makes the compiler try in vain. The length of a name hardly counts, and comments, empty lines, a header read again and a
  macro that expands to nothing do not. With `/Yu` a unit begins with a heap of its own, so `precompiled.h` moves its classes only
  by the names that it makes known.
  The table has 16 KB, so two classes that are made more than some KB apart stand in either order, and that says nothing about the
  source. All units together are where chance puts them: in 47 of 146 every class with thunks stands right, and chance gives 46,
  4 more or less. So a name that puts a unit right when it is changed is a choice, no finding. Only small units do better.
  Pairs closer than 1 KB do speak: a wrong one says that the original named the two classes the other way round, or one of them
  much earlier. The other editions of the game decide which: seven of them are seven draws, since of the pairs far apart any two
  editions agree in half. A pair that always stands the same way is close there, and one that turns is far apart. In `abstract_town.h`
  `t_ownable_continuous_event` was named behind the timed and the triggerable event, in `campaign_file_header.h`
  `t_campaign_file_header` in front of `t_single_scenario_campaign_file_header`. In `overlay_adv_object_image.h` the 24-bit image comes
  first, and both images of `underlay_adv_object_image.h` were named long before their subimages.
  The pairs of deferred handlers turn in the seven editions as often as the calculated memory says, at every distance: 22 of 426
  signs below 1 KB, where 21 are expected, and 83 of 359 at 2 to 3 KB, where 91 are. So their templates and the order of their first
  uses are right, and what is wrong in those units is only where the memory starts.
  In a unit with many thunks the place of a class among them is its address in the table, so distances can be read, too. In 26 units
  885 distances between classes made one after the other differ from the calculated ones by 89 bytes on the average, 104 more or less.
  So the templates of the handlers take what they took in the original, to about 2%.
  Taken out of our text one after the other, 50 of 136 handler classes are missed at 1 in 100, where one is expected by chance, and the
  size of the hole is right to 1.6 KB in half of them. So it was found that `adventure_frame` needed `t_counted_ptr<t_adventure_frame>`
  too early: four pointers that keep the frame alive are `t_counted_ptr<t_window>`. The map of 2002 proves it for `end_turn_click`,
  the thunks make it likely for the other three, and with all four both open steps of that unit fit. In the nine units with such steps
  7 of 116 are off at 1 in 100 now, where one is expected.
  A deferred template stands in the order of its first use, so what is missing is used between these two lines of our text:

  | Unit | Between | The original has |
  | --- | --- | --- |
  | `army_dialog` | `update_scroll_buttons` and `enemy_attack_handler` | 12 to 14 KB more |
  | `dialog_caravan_view` | `close_clicked` and `selection_changed` | 2.5 to 7 KB more |
  | `dialog_caravan_creation` | `caravan_creature_array_changed` and `location_clicked` | 1.5 to 9 KB more |
  | `mana_leech` | the two handlers at the end of `begin_mana_leech` | 4 to 8 KB more |
  | `battlefield` | the caches of the castles and `end_animation` | 1 to 2.5 KB more |
  | `combat_creature` | inside of the handler for `show_angels` | 2 to 9.5 KB more |
  | `attack` | inside of the handler for `start_stone_gaze` | 8 to 8.5 KB more |

  All amounts are modulo 16 KB. A handler of a new kind takes 4.2 to 4.5 KB, but none is missing: the type information of 1.0,
  1.1, 2.2, both programs 3.0 and the campaign editor has no class of handlers for these units that ours lacks. Those of 1.0 and 1.1
  are the same classes with `__fastcall` functions. In the map of 2002 the same functions stand between the two ends of each step as
  with us. So what is missing there has no name in any program. In `kingdom_overview_window` Complete has our distance, and only the
  older editions and the add-ons have more: their text had more there.
  The same step in several units can be added up. From one `t_bound_handler` to the next the original has our distance to half a KB, in
  81 places of 50 units. Only the step from `t_pointer_cache<T>` to `t_abstract_cache<T>` is wrong for certain, in all units with it.
  Distances between headers cannot be used. Each of the ten pools may stand anywhere in its page, so behind 300 requests (some 10 KB)
  the calculated order of two classes is right as often as a coin, in every edition. Of the 196 pairs of classes that are named in
  headers 93 are close enough, and between only ten of these, in five units, another header is read. A header of 1 to 3 KB taken out
  there changes nothing that the editions could show, and neither does a changed order of includes.
  Rules of style for all headers at once have few witnesses: only 54 pairs in 16 units hold a class that is named first by a forward
  declaration. Refuted are the order of need, declarations directly in front of their use, and a typedef of `t_pointer_cache<T>` or
  `t_abstract_cache<T>` in every header of a T. The 24-bit twin of a class comes first. Typedefs of pointers and vectors, friends and
  the order of includes leave no trace that the editions could show.
  Three places are open. One class of each pair was named much earlier, and it is not known in which header:
  `t_abstract_cache<T>` or `t_pointer_cache<T>`, where the cache is a local variable (`adv_object_strings`, `campaign_file_header`,
  `combat_obstacle_placer`, `heroes4`), and only named: the 27 units of 2002 with members of the two have them in our order, so no
  header completes one of the classes earlier; `t_dialog_box_cache` or its base in `basic_dialog`; `t_abstract_bitmap<t_pixel_24>` or
  `t_memory_bitmap<t_pixel_24>` in `bitmap_raw`.
  The attribute of `??_R3` turns with it: where classes have `t_uncopyable` twice among their bases, at most one of a unit gets 5
  ("ambiguous") and the others get 1. Among `t_abstract_resource_cache_data<T>` and the classes derived from it that is the first one
  of the walk, whether it is written or not: 36 units have the 5 there, and in 6 no class has it, since one that is not written comes
  first (often `t_bitmap_group_cache_data`). So the 5 says of the original which class had the lowest place, also between functions,
  where the order says nothing: in `adv_actor_model_cache` and `scrollbar` all type information stands in the right order, and the 5 is
  at another class. For the windows with two such bases (`t_window` and `t_map_renderer`) this is not so: in 4 of 7 units a class that
  is not written stands lower, and the one that is written has the 5 all the same. All of them are right.
  The mark is a witness of its own, because the editions have it, too, and a random state of the compiler's memory can be calculated:
  how often would our text give what seven editions, Complete among them, show? In 20 of 23 units it is what one expects. Where our mark
  is wrong in one of those, it is chance, and nothing in the text speaks against it. Three units differ:
  - `scrollbar`: in four of the seven no class of the unit has the 5, where our text could never do that. So the original knew one more
    class of this kind, from a header that ours did not read. Any header with such a cache fits. `button_cache.h` is chosen.
  - `battlefield`: `t_ptr_cache_data<t_combat_castle>` or its base has it in six of the seven, where our text expects two (1 in 1,000).
    No other text between the headers would change that. The caches of the animations, of the bitmaps and of the castles are made
    4 MB apart, so each edition throws anew which of the three comes first. Three groups at chance places give the castles six or
    seven of seven once in 280 times, and among 23 units one such case in 12. Only fewer groups would make it likelier, and
    `battlefield.cpp` has variables of all three kinds. Seven texts with one or two more headers were tried: 1.6 to 1.9 of 7
    are expected with each. So it is chance.
  - `adv_actor_model_cache`: the base `t_abstract_resource_cache_data<T>` comes in front of `t_ptr_cache_data<T>` in two of the seven,
    where our text expects 0.2. That is 1 in 100, and among 23 units it proves little.

  Refuted is a declaration in the class `t_pointer_cache<T>` that names `t_ptr_cache_data<T>` or its base, as `t_conversion_cache` has one:
  in `adv_object_strings` and `transitions` the base would come first in half of the editions, and it does in none.
- **A piece that `homm4 data` finds no place for** is no finding if LINK drops it from our image, too; its map tells. Of 80 such pieces
  one was a mistake: a string of a debug function whose text we had guessed.
- **`_Nil` and `_Nilrefs` of a map** stand behind the first function that names them, also when LINK has dropped it. In
  `combat_actor_model_cache` they showed a constructor defined outside of its class.
- **Tables of virtual functions, strings and variables** do not turn. A wrong place there is a wrong place in the source.
- **A constructor or destructor written outside of its class** is an ordinary function. It is compiled where it stands and
  brings the table and the type information of its class there, also when it is expanded everywhere and LINK drops it.
  `homm4 order` then says `no user there`. The two creators of battlefields in `combat_window` are an example. So for a class with
  virtual functions the place of the constructor is proven where `homm4 order` and `homm4 data` agree. Tried on three constructors
  that the debug build does not have (`t_scrollbar_button`, `t_artifact_execution_context`, `t_add_creature_action_context`):
  written behind the class, each sends two destructors to a wrong place, so all three stand in the class.
- **A static function** is compiled once compiled code refers to it. So its code stands behind its first user, wherever it is
  defined, and its address does not tell where that is. **It is defined in front of its first user, without a declaration.** All 434
  static functions in the map of the debug build (106 units) stand where such a definition puts them, several of one user in the order
  of the text. Strings and real numbers tell more, since they are written while the source is read: of the 52 static
  functions that have one of their own, and a caller that has one too, 49 have it in front of the caller's, and the program agrees
  with the definition in front for the other 3 as well (`army_dialog_base`, `artifact_properties`, `adv_temple`). So write no
  declaration for a static function, unless two call each other. The one known exception is Complete's own: `can_create_army`
  in `dialog_full_army` is compiled behind functions that were put between its declaration and its definition.
- **A destructor that the class does not declare** counts as written in the function that first needs it. A static function
  whose code stands in front of it, behind the same user, is defined above that user: `~t_combat_obstacle_placer` behind
  `draw_moat`.
- **An inline function among the instances at the end of a unit**, far behind its first user, is a template: VC6 does not show the
  arguments of a function template in the name. `greatest_common_divisor` is one. A constructor there is a member template: the
  one of `t_clip_list` from two iterators, which two units use, one with pointers and one with the iterators of a list.
- **A member of a class template that stands a round or two too late with us** was asked for by ordinary code in the original, and
  with us only by other templates. Look for a class that is no template and uses it inline. In `adventure_ai` the constructor of
  `basic_ostream`, `_Init` and `setg` of `basic_streambuf` stand early because the unit includes `<strstream>`.
  The debug build has those members late, so its unit did not read `<strstream>`. Complete's could also have it from the precompiled
  header, which the debug build had not: with the line there instead of in the source all 443 functions of `adventure_ai` and their order
  stay, too, as do 17 other units but for a few thunks.
  Tried over all units, `precompiled.h` with `<strstream>`: the order of type information and adjustors is better in 33 units and worse in
  58 (962 sections to move instead of 947), and no function that had fallen comes back. So it stays in the unit.
- **The same in the debug build, where every call shows, but no function of the unit asks**: an inline function of a header asks,
  one that the unit does not call. In `adventure_ai` the conversion of an `fpos` to a number, and `basic_streambuf` and `basic_ios` in
  front of `basic_ostream`, gave the place of `tell` so: in `streambuf_operators.h`, with `std::ios::cur` and in front of `<string>`.
- **A list, map or vector of a header that comes too early with us**: a header of ours includes the other, where the original only
  declares its class and the sources include it. `creature_array.h` and `town.h` do not include the two caches of the computer
  player; the sources that use them do.
- **The classes that a source implements** stand in its own header, one behind the other: `adventure_ai.h` has five of them.
- **Members of a class template that stand a round too early** are defined outside of the class in the original. This compiler takes no
  `typename t_base::t_name` in the result of such a function; a typedef in the class itself works (`t_overlay_adv_object_image_base`).
- **Two instances with equal bodies**: LINK keeps some functions of the one and some of the other. If each of the two groups is in
  order by itself, the source is right (`t_simple_adv_object_image_base` for 24 and 16 bits).
- **An inline function behind the implicit destructor of its class** is defined behind the class, not in it (`t_combat::init`).
- **The short functions of ordinary classes stand behind the class, too**, as `inline void t_button::enable(bool enabled)`. The
  constructors, destructors and assignments that the compiler makes itself show it. In the map of 2002 they stand among the functions
  of the class, each behind or in front of the body that first needs it, as between `t_button::enable` and `set_click_handler`. With
  the bodies in the class they come after all of them. Both versions of the compiler do so. Compiled with the bodies of all headers
  moved, the 546 units that 2002 has, too, put nine more functions where 2002 has them, and none elsewhere. That is proven for
  `t_button`, `t_army_list_window`, `t_town_list_window`, `t_text_edit_window`, `t_combat_creature`, `t_creature_array_window`,
  `t_ownable_continuous_event` and, for `is_on_map` alone, `t_adventure_object`; at all other classes nothing shows the difference.
  Virtual functions and destructors stay in the class: moved, they put functions of four classes to wrong places (`t_client_dc`,
  `t_compatible_dc`, `t_abstract_combat_ai_action`, `t_shroud_remover`). Constructors show nothing.
  The release build is the same with either form, but for functions that depend on the number of names in front of them.
- **A written `~t_class() {}` in the class** puts the destructor and `??_G` at the place of the class in its header; without it they
  stand behind the first function that needs them. The base of the inflating buffer has one. The place alone does not prove it where the
  class has virtual functions: a written destructor stores the table of its class first, so read the bytes. That store was missing in
  `t_abstract_combat_ai_spell_action`; there an inline function of the class needs the destructor.
- **`N/N at MAX 100` is not the current score.** A function that falls through a header keeps its MAX. After a change of a header read
  `matched_functions` of the units in `build/objdiff/report/`, or `homm4 status functions --unit UNIT --below 100 --cur`.
- **A class template is completed where a member function is declared with it as a parameter by value**, not only where a
  member has its type. So the order of the declarations in a class shows in the debug build, too: in `t_army_list_window`
  the members of `t_handler_1<t_army*>` stood behind those of `t_handler_1<int>`, as the data members lie, and 2002 has
  them in front. With `set_double_click_handler` declared in front of `set_limit_handler`, where the alphabet puts it, they
  stand as in 2002. Not measured: a result by value, a default argument that makes an object, a function that is no member.
- **A header without initializers has no place by the numbers of 2002**, so the classes that it completes are its only
  witness. `dialog_campaign.h` stood among the includes of its source by the alphabet; 2002 completes its classes behind
  `t_sound`, so it was read behind `sound.h`.
- **The classes of templates show the order of the includes.** In the debug build the members of `std::list<X>` stand in front of those
  of `std::vector<Y>` when the list was completed first. A member of that type, a base class, `::iterator` in a declaration or an
  inline function completes it. So the first of two lists that stand the wrong way round belongs to a header that is read earlier,
  or the header of the second one is not read there at all, and a name is enough. Inside of a class the same order gives that of its
  members and nested classes (`t_adventure_map::t_town_list`, `t_metatile_map::t_tile_info`).
- **`too early` in `homm4 order`**, a function that the executable keeps in a later unit than ours: of an inline function LINK takes the
  copy of the first object. If it stands in a later one, two functions with equal code and different names were merged, so the
  earlier unit asked for another type. The Chinese edition can keep the other copy, which proves it. `should_retreat` in `combat_ai`
  asks for a random number of type `long`.
- **A constructor of its own in the debug map** proves no constructor in the source where the class derives from a `std::list` or a
  `std::set`: the compiler makes one with the same calls. Its place tells which it is (the lists of `combat_creature_list.h`).
- **A template that comes too late with us** can be asked for by a header that our unit reads too late. An inline function of an ordinary
  class or of a full specialization asks when the compiler reads it, also when nobody calls it. The constructor of
  `t_dib_section<unsigned short>` asks for that of `t_abstract_bitmap`, so its place shows that `battlefield_window.h` brings
  `dib_section.h`. Look for such a header before you move a body into its class or out of it.
- **`template class ...;`** writes the members in the order in which the class declares them, and the overloads of one name in the
  reverse order. Where they are defined does not matter (measured with a small source). `t_actor_model` is the example.
- **`std::vector<...>::iterator` in a declaration** completes the vector, a pointer to the element does not, and both have the same
  decorated name.
- **An inline function of an ordinary class** is written in the round of its first user, and only inside of one round in the order of
  the header. So compare the debug build with our debug object (`homm4 cc --debug UNIT`), not with the lines of our header: of
  110 pairs that seemed to stand the wrong way round, 58 were right already.
- **Two inline functions of a header in the reverse order** name the one that is defined behind its class.
- **`bitset::test`** in the round of its first user is a call in the source, and in the next round it comes from `operator[]`.
  In the same way `any` a round too early means that the source asks `none()` (`town`).
- **`bitset::operator&=`** stands in the round of its first user if ordinary code calls it, and a round later if only `&` does.
  `set(n, b)` stands in the first of the two whether the source writes `set(n)`, `[n] = b` or `reset(n)`. So `set` in front of
  `&=`, where the original has it behind, means that some ordinary code of the unit wrote `&=`. `adv_blacksmith` is open here:
  its one user of both has `&` by its code (`&=` at either place gives 89 to 95), and no other function shows a `&=`. The two names
  differ in one letter: `??_4` is `operator&=`, and `??4` is `operator=`.
- **`_Inc` of a `const_iterator`** of `std::set` or `std::map` a round too early means `++it` where the original has `it++`. An
  `iterator::operator++(int)` behind it, and none of ours, means that the loop has the other of the two iterators.
- **`_Tree::_Init`** stands a round behind the constructor that it belongs to. Beside it, some ordinary code or an inline function of
  a header copies such a set or map: the copy constructor is asked for a round earlier than the usual one.
- **The instances of a unit, class by class,** read like the list of its includes, since a header completes its classes in turn.
  Write down the classes of `homm4 debug-map` in their order, for 2002 and for ours: the first one that stands elsewhere names the
  header that is included too early or too late. Most of the time a header of ours includes what it only has to name:
  `adventure_map.h` did so with `player.h`, `carryover_data.h` and `global_event.h`. The inline functions of ordinary classes that
  one function needs tell the same (`dialog_caravan_creation`: window, player, the class itself, text window, frame, button).
- **A static function in front of its first user** is not static: one in an unnamed namespace is compiled where it stands.
- **The members of a constructor's initializer list** are made in the order of the class, but their template instances stand in the order in
  which the list is written (`t_quest_origin_site`).
- **Two functions with equal bytes in one unit**: LINK may keep either. If the place of the second one fits, it was that one: give
  it a row in `config/retail/folds.tsv`, and `homm4 order` takes its place (`??_G` of `num_put` and of `codecvt` in `adventure_ai`).
- **An instance of a function template** stands in the order in which the source asks for it, also when a static function asks. In
  `adventure_frame` `function_2_handler` in front of `function_3_handler` showed that the helpers of the skill cheat are defined
  above `learn_skill_cheat`, although their code stands behind it.
- **The debug build says more about the order than Complete**, because it keeps the functions that Complete expands everywhere:
  `homm4 debug-map --cause order UNIT` shows which of them stand at another place in ours, and behind which function. In
  `transition_calculator` it was the inline `get_type` of three classes that told where the others are defined. Where the two builds
  disagree, Complete is right.
- **A registration** (`_$E...`) stands where its object is defined: mostly behind the last function of its class, not at the
  end of the unit.

## A state of the compiler

The type information, the adjustors and the mark of a unit can stand in another order than in the original although all of its text is
right. Their order follows the addresses of the classes in the memory of the compiler's first pass, and an address follows from
everything that the pass has read in front of the class:

```
 every name, declaration and body in front  -->  how much memory is taken  -->  bits 2 to 13 of the address  -->  the place in the order
```

What has been taken at one point of the text is a **state**. Three things follow from it:

- **A state is not a text.** Many texts have the same order. Of the units that stand wrong today, 19 random states in 100 would do on the
  average; of the large ones, with 40 conditions and more, not one in thousands.
- **So a change that puts a unit right is a choice and no finding.** It proves that a small difference in front is enough, and not which one
  it was. It is no evidence for a name, a declaration or an include, no reason to change one that has a witness, and no note in the ledger.
  Evidence is only a pair of classes that stand close together (above).
- **It comes last.** One name more in a header moves the classes of every unit that reads the header. After one merge that touched 52
  files, 59 of 108 states were wrong again. So nobody writes a state into the source before everything else is settled: that is the last
  step of the link ([the plan](../todos/last-step.md)).

`homm4 order --states` calculates them. It records once what the compiler takes for a unit (`tools/vc6/memory.c`), and from then on it can say
in a millisecond where the classes would lie with a declaration more (`tools/vc6/heap.c`). So it finds declarations that fulfil everything at
once, and compiles them until the object itself has it all: order, marks, checksums, and the same code in every function. It knows three
kinds, and the unit's own source is the only file that they would stand in:

| Declaration | Example | The object agrees |
| --- | --- | --- |
| a class of the game that the unit reads anyway, named once more between two `#include`s | `class t_adventure_object;` | 88 of 96 times |
| a few plain names that nobody uses: `#define`, `typedef`, `extern` | `#define q_1_name` | 29 of 31 times |
| the same with a name that opens a scope, if nothing else helps: class, enum, template | `enum q_1_enum { q_1_value };` | 1 of 9 times: such a name also turns requests behind it |

What does not move a class: comments, empty lines, `VA(...)` and `DATA_AT(...)`, the length of a name (hardly), a header read again, a name
that the unit knows already, a name in `precompiled.h` that neither the unit nor the compiler itself uses, and of the options `/W3`,
`/FD`, `/Fd`, `/FR`, `/FAs` and `/Gy`. What does: a new name of any kind, also of a parameter or a local variable; a statement in an inline function; an include more, or
in another place; the folders of `INCLUDE`; `/MD` and `/Zi`; and a macro that `/D` defines, which is a name like another: one `/DCUT=0` moved the mark of
`battlefield` from one class to another.

The table is `build/order/states.tsv`, a line for each unit whose order the original shows. `needs` is `right`, `solved` with the state beside
it, `open`, or `header`: the class with the mark is none of those that the unit names, so the original read a header more. With units as
arguments the command prints the conditions that are broken, everything that it tried, and the other states that it found.

## What 995 functions of the scripts showed

All `script_*` units are exact. What decided about their code again and again:

- The factories in one initializer stand in the order of the specializations `template <> class t_script_action<...>`.
- A getter among the arguments of a call that builds an object in place stays a call. A local reference in front of the
  call lets it be copied in.
- A callee that stands earlier in the unit and is known not to throw takes exception states away from its callers.
- Overloads of a virtual function that stand side by side are laid out in reverse order.
- A static function is compiled behind its first user, but [defined in front of it](#what-the-order-of-code-and-data-says).
- Statics inside of functions lie in `.bss` as [all variables](#what-bss-says) do.
- The operands of a comparison and the declarations of locals keep the order of the source.

## What the units of heroes, armies, towns and maps showed

- `homm4 vc6 predict-inline` says "N sites more" when the original has more calls that can be copied. Nearly always that
  is a getter: `get_class()` for `m_hero_class`. The same is true when the scratch registers EAX, ECX and EDX are off by one
  from some load on.
- `sema diff --asm` masks numbers. A function at 99.9% without a difference there has a wrong constant, slot or name.
- `if (a) return x; if (b) return x; return y;` and `if (a || b) return x; return y;` lay out their blocks differently.
- `return a && b` gives `mov eax, 1`; through a `bool` variable it gives `mov al, 1`.
- `spell_points >= cost` and `cost <= spell_points` give `setge` and `setle`.
- A copy of a struct followed by a new value for one member keeps the first store; a copy member by member drops it.
- The order of the cases of a `switch` decides which copies the budget still allows, not only the order of the blocks.
- A destructor is copied without exception states if the unit compiled that destructor before.
- `for (...; true; ...)` with a `break` gives a loop that is not rotated.
- A callee can be exact and still wrong: judge an inline function by its callers. `default: __assume(0)` in one left it
  exact and cost its callers 8 to 10 points.

## What is not compared

The contents of variables. A reference to a variable is checked by its address, but not that `k_suffixes` holds the
same strings as the original. Strings and floating-point constants that the compiler names itself are compared by
content.
