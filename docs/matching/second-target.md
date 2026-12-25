# The second target

Many texts give the same machine code. A function at 100% is one of them, not necessarily the one that the authors wrote. The Traditional
Chinese edition of 3.0 can tell some of them apart: the localizer linked Complete's source with another compiler, Visual C++ 6.0 as it
was released (RTM, build 8168). Complete was made with Service Pack 5 (build 8966).

```
                    SP5                            RTM
 our source ----------------> object    our source ----------------> object
                                |                                      |
                        equal?  |                              equal?  |
                                |                                      |
 the original's  -----------> Complete  the original's  -----------> the Chinese program
```

A source that gives both programs is much more likely to be the original one.

## Once in a checkout

```sh
homm4 init --cht-exe FILE                                       # the Chinese heroes4.exe, 6,942,720 bytes
nix build .#second-toolchain -o build/second-target/toolchain   # three files of the compiler, laid over the headers of SP3
```

The first run pairs the functions of both programs, which takes about two minutes. 24,440 of 24,672 have a pair, 22,398 with the
same code. What the programs do not tell by themselves stands in `config/retail/second-pairs.tsv`; the first lines of that table
say how a pair gets there. Equal bytes are not enough: 12,412 exact functions have code that the Chinese edition holds more than
once.

## Reading it

```sh
homm4 second-target town_window                    # at most 12 units
homm4 sema diff 0x008b2b60 --second-target --asm   # one function; every view of `sema diff` works
```

```
[second-target] town_window: 370 of 373 functions are the same, 2 only with Complete's own compiler
  address      here   there  code   function: what
  0x8b2b60  100.00   99.93  0.999  ?town_menu@t_town_window@@...: code
```

`here` is our score against Complete, `there` against the Chinese edition. A function with 100.00 in the first column and less in
the second one is worth a look. `code` says how alike the two programs are at this place: at `same` the difference is ours, far
below 0.5 the pair may be wrong. Where the program has exactly our code at another address, the line says `ours stands at`: then
it is wrong.

**Is it the localizer's change?** Then no text can be equal in both. The signs:

| What differs | Example |
|---|---|
| a constant (`number at +0x192: 0x10, there 0x12`) | a font size of 18 for 16 |
| the same number in several functions of a class | `t_font` has 0x1c bytes there, 0x18 in Complete |
| the line number of an assert, one less | five functions of `army_mover` |
| a call that neither Complete nor the debug build has | `get_direction_offset` in `check_water` |

The rest of such a function can still be judged. Write the change into a copy that is thrown away and compare again. In
`t_game::initialize` 0x73ce40 the localizer loads one more file, `data/x2t.h4r`, when `data/storm.h4r` is missing. With these lines
our text is exact there, so every statement around them is right, and what Complete still lacks is only cost.

**What the two compilers show.** Both have the same back end, but RTM keeps more of the text:

| Text | With SP5 | With RTM |
|---|---|---|
| a copy constructor written by hand, or the compiler's own | the same code | other code |
| `T x = T(a, b);`, `T x(a, b);` | the same code | a member stays in the frame |
| `T list[] = { a, b };`, `{ T(a), T(b) }` | the same code | a temporary for each element |
| `x += y`, `x = x + y` in an inline function | other cost, often without effect | the other cost decides otherwise |

**What it does not prove.** Both compilers take nearly the same prices for an inline call. A statement with the right cost suits
both, whether the original had it or not. Two examples: an assert in `t_abstract_adventure_map::get_screen_point`, and `layer`
directly in front of `first_layer` in `create_animation_window`, were each exact with both compilers, and the debug build
contradicts them: it has no assert there, and it constructs the unused `offset` between the two. So look at `homm4 sema shape` as
well. What it leaves open the two compilers may decide: `layer`, `offset`, `first_layer` has the distances of the debug build too,
and is exact with both. An assert that the debug build does not have is a dummy statement and stays out.

The command does not compare the exception tables, and it passes over a field where nothing says what its place there is.
