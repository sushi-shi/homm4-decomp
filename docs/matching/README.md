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
	if (number > 0 || result.size() == 0)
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

With the condition written as `result.size() == 0 || number > 0`, the summary shows two different branches and
names the source line. The original tests `number` first.

## 4. Commit

Commit the source. The coordinator banks the scores with `homm4 status update`.

## References that need a reason

- **A folded function.** The linker kept one copy of inline and template functions with equal bytes. A call to such
  a function may go to an address with another name. If the bodies are equal *and* there is a reason why ours was
  folded there, add a row to `config/retail/folds.tsv`. Ordinary functions with equal bytes were not folded: the
  executable still has all of them.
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
| `NDEBUG` | open. No text of an `assert` is in the executable, so either `NDEBUG` was defined or the game used none |
| `/YX`, `/Yu` | open. No difference in this unit, with or without |

zlib 1.1.3 was compiled by build 8447 (SP3) as C with `/O2 /MT /Gr`. All of its functions that the game contains
match, which also checks the tools: they compare known source with the original.

An open lead: the debug map calls the initializers of `abbreviate_number` `_$E20` and `_$E21`. Our file gives
`_$E18` and `_$E19`, whatever the flags. The compiler counts these numbers through the whole unit, headers
included, so the original included something more. The map has such numbers for most units.

## What is not compared

The contents of variables. A reference to a variable is checked by its address, but not that `k_suffixes` holds the
same strings as the original. Strings and floating-point constants that the compiler names itself are compared by
content.
