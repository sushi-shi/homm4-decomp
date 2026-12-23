# Matching one function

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
[build]   unnamed: _k_suffixes has no address; it may be 0x970358 (5 uses)
```

The proposal comes from the place where the original has its reference. Check that the address holds what you
think (`homm4 sema rva`), then write `DATA(0x00970358)` above the variable. Vendor data and what the compiler
makes on its own get a row in `config/retail/names.tsv` instead.

Then look at the first difference:

```sh
homm4 sema diff insert_commas --summary      # all views in one table, and what to look at next
homm4 sema diff insert_commas --structure    # blocks side by side
homm4 sema diff insert_commas --source       # the same with our source lines
homm4 sema diff insert_commas --why-bytes    # the first byte that differs, and its kind
```

With the condition written as `result.empty() || number > 0`, the summary shows two different branches and
names the source line. The original tests `number` first.

## 4. Commit

Commit the source. The coordinator banks the scores with `homm4 status update`.

## References that need a reason

- **A folded function.** The linker kept one copy of functions with equal bytes and equal references, but it never
  mixed the two kinds: ordinary functions were folded with ordinary ones, inline and template functions with their
  like. 49 bodies stand in the executable exactly twice, once of each kind, for example `xor eax, eax; ret`. Of the
  6,000 ordinary functions only five equal pairs are left. So the copy that a vftable or a call names also says
  whether the function was ordinary or inline. A call to a folded function may go to an address with another name. If
  the bodies are equal *and* there is a reason why ours was folded there, add a row to `config/retail/folds.tsv`.
- **A tier C name** in `config/symbols/functions.tsv` may be wrong. A claim in the source replaces it.
- **`missing`** in one unit and **`extra`** in its neighbour can mean that the border between the two units in
  `config/retail/link-order.tsv` is wrong. Units without ordinary functions have uncertain borders.

## The flags

`/nologo /c /O2 /Ob2 /GX /GR /MT`, compiler build 8966 (SP5), default calling convention. Each was tested on the
16 functions of `abbreviate_number` unless the table says otherwise.

| Flag | Result |
|---|---|
| `/O2` | needed; with `/O1` nearly every function differs |
| `/Ob2` | needed: the initializer at `0x004024b0` contains the function it would otherwise jump to |
| `/GX`, `/GR` | needed: exception handlers; type records in front of the vftables |
| `/MT` | the static runtime is in the executable; `/MD` gives other code. `/ML` gives the same code here |
| `/Oi` (part of `/O2`) | needed: `strlen` is expanded |
| `/Oy-` | no: every function differs |
| `/Op` | no: `ai_bonus_for_luck` at `0x00519230` multiplies right after `fild`; with `/Op` a store and a load stand between |
| `/G6`, `/Oa`, `/Ow` | no: other code. `/G5` gives the same code as the default |
| `/Gr`, `/Gz` | no: the decorated names say `__cdecl` |
| `/GF` | no: string literals stand in `.data`; `/GF` puts them in `.rdata` |
| `/DNDEBUG` | needed. The game's source has asserts: the debug map lists the text of about 120, such as `m_cache != 0` in `C:\work\game\cached_ptr.h`. The executable holds none of these texts |
| `/YX` | no. The initializer of a constant that a header defines (`static const t_point k_origin(3, 4);`) stands in front of all functions of its unit in all 363 units that have one, for example at `0x0042d410` in `adv_altar`. With `/YX`, whether the header file is new or read again, this compiler writes it behind the last function, together with the deleting destructors of the header's classes |
| `/Yu` | probably used, and of no effect: the objects are the same as with a plain include. See `include/game/precompiled.h` |

zlib 1.1.3 was compiled by build 8447 (SP3) as C with `/O2 /MT /Gr`. All of its functions that the game contains
match, which also checks the tools: they compare known source with the original.

## What the numbers of `_$E` say

The debug map gives most initializers as `_$E` and a number. The compiler draws these numbers from one counter for
the whole unit, headers included. Measured with one-line sources:

- A static data member declared in a class takes one number. A class template with static members takes them again for
  each instance: `std::map<int, int>` takes two, `_Nil` and `_Nilrefs`.
- A variable with a dynamic initializer takes three or more.
- `<string>` alone takes 18, so a unit that includes nothing else of this kind has `_$E18` and `_$E19`. 49 units do.

So `_$E20` and `_$E21` in `abbreviate_number` mean that one of its headers declares two more static members, or uses
one `map` or `set`. The number checks our headers against the original ones, unit by unit. It says nothing about the
code: all functions of `abbreviate_number` match without them.

## What is not compared

The contents of variables. A reference to a variable is checked by its address, but not that `k_suffixes` holds the
same strings as the original. Strings and floating-point constants that the compiler names itself are compared by
content.
