# The form of the code

How `src/game` and `include/game` are laid out. Nothing proves the layout of the original: the only lines of it that survive are
the conditions of its asserts, and those show at least two hands, `id < m_players.size()` and `m_impl.is_valid( point )`. So this is
the form of ours, and a new file takes it. None of it is a matter of matching, with one exception: the order of the includes and
of the declarations can change what the compiler makes, so a file is only put in order together with a build.

## Lines

- One tab for each step, four columns wide. A line that goes on takes blanks behind the tabs: under the first parameter, or
  four blanks for a condition. No blank at the end, line feeds only, one empty line between functions.
- Code has no strict limit; most of it stays below 120 columns, and 140 is the end.
- A long condition breaks in front of `&&` and `||`, a long list of initializers behind the comma.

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

- Every brace has a line of its own. One statement takes no braces, and never stands on the line of its `if` or `for`.
- `if (`, `for (`, `while (` and `switch (` with a blank, a call without one, no blanks inside of parentheses.
- `case` stands under its `switch`, `public:` under its `class`.
- Pointers and references belong to the type, and `const` stands behind it: `t_town const& town`, `t_army* army`.
- `template <class t_type>` with a blank. The initializers of a constructor begin on a new line with `: `, two blanks further in.
- The names of variables and members that follow each other stand in one column. An empty line ends the group, and so does a line
  that would get too long.
- Hexadecimal digits are small letters.

## Files

- A source begins with `#include "precompiled.h"`, then its own header, then the others. A header begins with a sentence that says what
  the class is for, then its guard: `MINE_H` for `mine.h`, with a bare `#endif` at the end.
- A header with one declaration has the sentence there and not at the top. A source has one above its first line only if no header
  says what stands in it: `panic.cpp` has none of its own. Nobody writes a sentence that repeats the name of the file.
- Headers of the library in `<>` stand in a group, ours in `""` in another, each in the order of the alphabet. In a source ours come
  first or second, both occur; a header has the library first. An order that the alphabet does not give says why, as in
  `attackable_object.cpp`.
- Names that only one file uses stand in a namespace without a name. A long one ends with `} // namespace`.

## Definitions

Comment, claims, definition, each on lines of its own; [the build](../matching/README.md) refuses another order.

```cpp
// Shortens the number until its text has at most max_length characters.
VA(0x00401000, 0x446)
std::string abbreviate_number(int number, int max_length)
```

`DATA(address)` stands above its variable. Only in a list of three or more variables of one kind, one to a line, it stands in
the line, and then in the whole list.

Some texts of the program have the line of the source in them, the names of the timers above all. `#line N` gives it, directly
above the statement that asks for it. Nothing stands between the two, no comment and no assert, or the number is another one:

```cpp
#line 501
	PROFILE_BLOCK("mark enemies");
```

`homm4 claim-comments` looks at that too.

## Comments

- `//` only, and at most 100 columns. `homm4 claim-comments` counts what is wider and `--fix` wraps it; drawings and tables keep
  their lines.
- A comment says what the game does and why, in sentences. What proves it goes into a paragraph of its own behind an empty
  comment line: `// Evidence: ...`.
- Two headings have a fixed wording, so that a search finds them all: `Retail bug: ...` for a mistake of the game that we
  keep, and `Dead in retail (never called): ...` for code that the game has and never runs. In place of `never called` it can
  be `never read`, `never used`, `never reached`, `redundant` or `debug build only`.
- Behind a line of code stands a short remark at most: `bool get_result() const // false if the combat goes on`.
- No scores, no tries, no names of people, and no code that is switched off.

## Where it is not so yet

Counted on 25 December 2026, in 646 sources and 788 headers. The rows with a star are from the morning of that day:

| | |
| --- | ---: |
| lines of code wider than 140 | 107 |
| `switch` whose `case` stands one step further in | 72 of 243 |
| `DATA` in the line of a variable that is in no list | 4, all in `draw_adventure_tile` |
| sources with library headers and ours mixed * | 24 |
| groups of declarations whose names do not stand in a column * | 108 of 533 |

At zero now: comments wider than 100 columns (but for a condition that is written out), headers without a sentence, capital
hexadecimal digits, two empty lines.
