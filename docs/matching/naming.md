# Naming conventions

## Proven original spellings win

This project shows how the original code was, so a proven spelling overrides every convention below, also where it is
inconsistent or misspelled. What proves a name, in the order in which the witnesses count:

1. **Complete's own executable.** The type information names the classes with virtual functions, their bases, the type
   arguments of templates and the file of an unnamed namespace (`?A0x...` and `%C:\Work\game\draw_adventure_tile.cpp...`).
   Where it and an older build disagree, Complete wins: we rebuild Complete.
2. **The linker map of the debug build of October 2002.** It has the decorated names of functions, static members and
   global variables: class, access, `const`, `static`, virtual or not, and the types of all parameters and of the result.
   Not in it: names of parameters, locals and members, and most headers.
3. **The texts of its asserts.** They quote expressions of the source, so they name members, locals and parameters.
   `homm4 debug-map --text TEXT` proves the end of a text that the map cuts off.
4. **Texts of the game's data**, for the values of an enum: the keywords of its tables.

The names come to this repository through `config/symbols/`, with a tier for each: A and B are facts, C is a proposal
that needs a look at the code. Never edit these tables; see [config/README.md](../../config/README.md).

Two names of the debug build do not win: that of a function which Complete replaced, and that of a class which
Complete's type information names otherwise. `config/reviews/debug_map.tsv` and `config/reviews/absent.tsv` have the
reasons.

**A rename can change bytes.** The compiler numbers its symbols, and the order of two operands can depend on the numbers
([The order of operands](../vc6/regalloc.md#the-order-of-operands)). No case is known here in which the spelling alone
counted, but one declaration more or less does. After a rename build the unit and look at every function that fell.

## What we call the witnesses

Comments and documents use one name for each, so that a search finds every place. [Versions of the
game](../reference/retail-versions.md) has the programs themselves.

| Name | What it is |
| --- | --- |
| the game, retail | Complete 3.0, the English program of GOG. "Complete" where a sentence compares it with an older version |
| the debug map | the linker map of October 2002: names, addresses, the texts of asserts |
| the debug build | what that map describes: which functions there were, how long they are and where they call another one. The program itself has not survived |
| the Chinese edition | Complete 3.0 in Traditional Chinese, the same source from another compiler |
| the Mac version | 2.2.2 for the Macintosh, compiled with CodeWarrior |

`2002` alone is no name: Complete is of that year, too. "Our debug build" is what `homm4 cc --debug` makes. A document may say
"the debug build of October 2002" where it speaks of it first.

## Conventions where no original spelling is proven

Most names of parameters, locals, members and headers are ours. They follow the style of the original:

| Thing | Style | Example |
| --- | --- | --- |
| class, struct, enum, typedef | `t_`, `snake_case` | `t_adventure_map` |
| member | `m_` | `m_current_player` |
| enumerator, constant | `k_` | `k_max_players` |
| global variable | `g_` | `g_interface_800` |
| function, parameter, local | no prefix | `get_file`, `town` |
| source file | the name of the original object | `adventure_map.cpp` |
| header | the name of its class or of the source beside it | `adventure_map.h` |

- A name is a claim about the game. Look at every writer and every reader before you choose one. That a function is
  exact proves its code and not its name.
- Say what the thing is and not how it is stored. No type prefixes, no numbers that repeat a value.
- If the meaning is not proven, use a neutral name. `m_unknown_` with the offset is for a member that nothing reads; its
  comment says what was looked at. [Unresolved data fields](../todos/unresolved-data-fields.md) has them.
- A name taken over from a function that looks alike needs the same proof as a new one.

## Lookup and compatibility

Names of Windows, DirectX, Miles, Bink and SmartHeap keep the spelling of their documentation, also in the headers of
`include/` that we wrote. zlib and the standard library stay as they are.

A function that the linker folded with others has one address and several names. The source has each of them;
`config/retail/folds.tsv` says why a further name belongs to an address. `homm4 sema find` finds all of them.
