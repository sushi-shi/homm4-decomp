# What we took over from the Heroes III decompilation

The [Heroes III decompilation](https://github.com/sushi-shi/homm3-decomp) is older, and it has written down what it learned about
keeping such a source clean. On 25 December 2026 we went through its pages, its commands, its rules and the history of its
cleanup, and asked three things: does the rule apply here, do we keep it, and how many places are open. This page is the
list of tasks that came of it.

**Of 52 tasks, 45 are done and 7 half done; none is open.** The numbers are those of 27 December 2026 unless the row says otherwise.
The last column has the command or the page that gives the present one.

## The second round

A census of both programs on 29 December 2026 held this list against the passes of Heroes III once more and asked what each pass
had not looked at. Proven names, types and texts are left alone; the numbers are places to read, not errors.

| Pass | What it asks | Game | Editor | The list |
| --- | --- | ---: | ---: | --- |
| 1. Enumerations | Is each block one domain, used, named by its meaning, and the only one of its kind? | 236 | 64 | `homm4 enums --open`, the ledger [enums.tsv](../../config/reviews/enums.tsv) |
| 2. Ints that are enums | Which member, parameter, result or variable only ever meets one enumeration? | 157 | 57 | `homm4 debt --sites "enum kept as int"` |
| 3. Numbers and casts for values | Where does a number or a cast stand in the place of an enumerator? | 511 | 185 | `homm4 debt --sites "number for an enum"`, and `grep` for casts to the type once pass 2 has given it to the variable |
| 4. Constants | Which quantity has two names, or a name in one file and a number in another? | 2,696 | 159 | `homm4 debt --kept "bare number"` with the reasons, `--sites "same constant twice"`, and [by value](enums-constants.md#names-and-numbers-by-value) `homm4 enums --cross-file` |
| 5. Constants of the SDK | Where does Windows, MFC or DirectX have a name? | 3 | 59 | `grep` for `SetCheck`, `MAKEINTRESOURCE`, `0xffffffff` |
| 6. What names say | Does a member agree with its proven getter, a name with its writers and readers? | 180 | 12 | `homm4 name-review`, hint `get_x` |
| 7. Names of ours | A verdict for each | 10,935 | 6,764 | [name-review.tsv](../../config/reviews/name-review.tsv) and [the editor's](../../config/reviews/editor/name-review.tsv) |
| 8. Locals and parameters | Names such as `value`, `ptr` and `flag`; variables with two lives | 362 | 169 | read with the function |
| 9. Helpers | Which function of ours has no address, no name in the map and no caller that asks for it? | 1,014 | 3,779 | `homm4 inlines`, `config/inlines/game.tsv` |
| 10. Headers | Names of headers, stale remarks, declarations at the wrong owner | 885 | 238 | read with the file |
| 11. Members without a meaning | What do the readers show? | 141 | 62 | `homm4 debt --kept placeholder` |
| 12. Casts | A reason for each family | 425 | 425 | [casts.md](casts.md) |
| 13. Compiler expansions | Loops turned round, guards and whole-object copies written out | 162 | 104 | `homm4 debt --sites "compiler expansion"` |
| 14. Unions, variable arguments, functions of MFC written out | Is each one real? | 6 | 7 | few, each read |
| 15. Names of the toolkit | What does the vendor call it? | - | 0 | the editor reads the vendor's own [headers](../reference/editor-libraries.md#the-toolkits-headers) |
| 16. Second reading | Every file that changed since it was read, and every chosen form | 446 | 66 | `homm4 debt --unread`, `--sites "chosen form"` |

The two columns are the counts of the census. The commands give the present state, and not every one asks quite the same:
`homm4 debt` shows an `int` once, at its declaration, and leaves out one that meets several enumerations.

The order, because types decide which numbers are wrong, and names need all writers and readers:

1. The tools: they have to tell what is proven before anybody renames.
2. Passes 1 to 3 for the game, one enumeration at a time; 1 to 5 and 11 to 14 for the editor.
3. Pass 4 for the game over all files. The editor's names and second reading, in three parts by files.
4. Passes 6 to 14 and 16 for the game, in eight parts by files, each file read whole.
5. Names that several parts use, the tables, and the checks of both programs.

Rules for this round:

- The part that owns a declaration decides its name. It lists what other files have to change, and the last step applies these lists.
- A variable that takes memory stands in `.bss` by a number that comes from its name: ask `homm4 name-guess` before the rename.
- An `int` that becomes an enumeration can change which copy of a template `put(stream, x)` calls. Compare the unit.
- A file is done when each of its rows has a verdict, and then `homm4 debt --read FILE` notes it. That a scanner is silent says
  only that it did not ask.

## Half done

| Task | What is missing | Present number |
| --- | --- | --- |
| Every name of ours says what speaks for it | About half of all names are ours. All are listed with the best hint there is, in the editor too, and have a column for the verdict, which is empty | `homm4 name-review`, [name-review.md](name-review.md) |
| No number where the type is an enum | Nothing is open where the variable has the type. Until 29 December nobody asked for variables that lack it | `homm4 debt --sites "enum kept as int"`, [enums-constants.md](enums-constants.md) |
| Every file is read whole, line by line, and each function judged as one of its authors would: could we have written this? | all sources and all but six headers were, with the [era-review](../../.agents/skills/era-review/SKILL.md) skill. Since 29 December the table has a hash of each file as it was read, and 900 files changed since, more than half of them when `NULL` replaced `0` | `homm4 debt --unread`, [code-review.md](code-review.md) |
| Tricks that steer the compiler are flagged and listed | 4 are left, each with a row that says what was tried. 140 ordinary forms are chosen and not proven, and say so | `homm4 debt --sites flagged`, [levers.md](levers.md) |
| Classes have the size that the executable proves: `// SIZE(t_x, 0x10)` | 1,060 of 1,524 have the mark. Nothing that we know proves the others | `homm4 sizes` |
| One order of the includes | 326 files have the standard headers first, 356 those of the game. Heroes III is no better | [code-form.md](code-form.md) |
| A page for each tool | each of the 37 commands is explained somewhere, most of them on one page | [data-flow.md](../tooling/data-flow.md) |

Nobody changes the order of includes for its look alone. It can move code, and an exact function is worth more.

## Done

### Names and types

| Task | How it stands | Present number |
| --- | --- | --- |
| A proven name is used everywhere | nothing open | `homm4 debt --sites "proven name"` |
| Names of ours say what the code does, not more | read for this alone: all but 20 files, and some 190 names changed. An exact function under a wrong name is still wrong | [name-review.md](name-review.md) |
| No names without a meaning, `ELEMENTS_OF` for the length of an array | nothing open | `homm4 debt` |
| Members are named by what reads them | 144 names without a meaning are kept with a reason, because nothing reads them | [members.md](members.md) |
| Access, `virtual`, `const`, `class` or `struct`, and types as the decorated names have them | no other spelling; what Complete does otherwise has 247 rows with the reason | `homm4 debug-map` |
| `bool` by the decorated name, `true` and `false` for it | nothing open | [boolean-types.md](boolean-types.md) |
| A bare number gets the name of its quantity | nothing open; 2,477 are right as numbers, by a rule or with a reason | [enums-constants.md](enums-constants.md) |
| Two enums with equal words are one, or there is a reason for two | the debug build names both of a pair, but for three with a reason | `homm4 debt --kept "same enum twice"` |

### Code

| Task | How it stands | Present number |
| --- | --- | --- |
| A class, constant, table or function body stands in one place | nothing open; 44 stand twice, each with its reason | `homm4 debt` |
| What another file defines is declared in its header only | nothing open, 12 with a reason | `homm4 debt --kept "declared in a source"` |
| No C casts, and a reason for each unusual one | nothing open | [casts.md](casts.md) |
| `goto`, comma, assignment in a condition: only with a reason | nothing open | [control-flow.md](control-flow.md) |
| `a = b = 0` only where the original has it | 9 places; the debug build proves 7 of them, the other two are in functions that it does not have | |
| Nothing written out that the compiler writes itself | nothing open | `homm4 debt` |
| No inline pragmas, `__forceinline`, `volatile` or `register` | none | |
| An argument that nearly every call repeats is a default | 43 parameters of 36 functions; 3,280 calls became shorter | [default-arguments.md](default-arguments.md) |
| Long conditions, deep nesting and limits are read once | 116 places. None changed its form, because the debug build or the code speaks for it | |
| Each warning of clang has a verdict | each place was read, and none was a mistake of ours. The game has some, each with a remark | `homm4 debt --kept "warning of clang"`, [compiler-warnings.md](compiler-warnings.md) |
| A local that nobody reads says so | `Dead in retail (never read)`, or a word on what the statement is for | [compiler-warnings.md](compiler-warnings.md) |
| `new[]` goes with `delete[]` | one place does not, in `t_font`; it is an error of the game. Checked by the names of the pointers | |
| Headers compile alone and include what they use | 46 includes cut. What seems unused and stays is proven or needed | |
| `__LINE__` has the number of the original | 25 places, by `#line` | [code-form.md](code-form.md) |

### Comments and form

| Task | How it stands | Present number |
| --- | --- | --- |
| No constant, type or declaration that nobody uses | 69 constants of the original that nobody uses say that they are dead. Two forward declarations went out; four other names stay as chosen, since the order of the sections is farther from the original without them | [leads.md](../todos/leads.md) |
| Long functions and tables say what they do | every one of 60 lines or more has a comment since 27 December | |
| Written-out helpers become calls | 10,486 of 12,986 functions have every call of the debug build. The other 2,500 were read beside the inline functions of the game, and no call was found lost | `homm4 inlines --progress` |
| Comment, claim, definition, in this order; 100 columns; evidence in its own paragraph | nothing open | `homm4 claim-comments` |
| One spelling for errors and dead code of the original | 515 `Retail bug:`, 1,075 `Dead in retail (why):` | |
| No scores and no attempts in comments | nothing open; 2 places only look like a score | `homm4 debt --kept "score in a comment"` |
| One word for one thing | the debug build and the debug map, not ten names for them | [naming.md](../matching/naming.md) |
| No code in comments | none, but for older code of the game that explains a dead local | `homm4 debt` |
| Each file says what it holds | every header; a source only if no header says it, 81 of 643 | [code-form.md](code-form.md) |
| Names in columns, small letters in hexadecimal, `DATA_AT` above the variable | done in all files, 1,695 lines for the columns | [code-form.md](code-form.md) |

### What is known of the original

| Task | How it stands | Present number |
| --- | --- | --- |
| Each function of the debug build that we lack has a verdict | 412 rows, the log of the network among them | `config/inlines/lost.tsv`, `config/reviews/absent.tsv` |
| Each function of ours without an address has a witness or a reason | 381 of 12,924 have neither an address nor a name in the debug build, and are not marked as dead. Each has its reason: 308 in the database, 69 in the reading ledger, 4 in a comment. Most are new in Complete. Nobody calls some of ours | `config/inlines/game.tsv`, `config/inlines/read` |
| No row in a table that covers nothing any more | nothing open | `homm4 debt --stale` |
| Libraries are whole, with their own headers, and changes are patches | all of zlib 1.1.3; the headers of Bink and Miles; DirectX 8.0 from its SDK | [vendor](../../vendor/README.md) |
| Which library stands where, with the proof | all objects of the link | [linked-objects.md](../reference/linked-objects.md) |

### Pages and projects

| Task | How it stands | Present number |
| --- | --- | --- |
| What the order of the executable says | used for the whole link; what is left of it is a table of what chance decided | [exact link](../reference/exact-link.md), [the order of the sections](../todos/order-of-sections.md) |
| A page for each kind of cleanup | 13 pages | [README.md](README.md) |
| A project for Visual C++ 6 | `src/heroes4.dsw`. Its flags agree with ours; it has not been opened in the IDE yet | `homm4 projects` |
| For players: errors and cut features | read in the code; 79 of the errors measured in maps, tables and saved games, ten seen in the running game | [bugs.md](../research/bugs.md), [dead-code.md](../research/dead-code.md) |
| What comes from Heroes II | 22 functions, 8 KB of common code | [ancestry.md](../research/ancestry.md) |
| Fixed limits | sizes of lists, and what a saved game cuts | [engine-limits.md](../engine-limits.md) |
| Readers of the file formats that do not depend on the game's code | five, in Rust | [formats](../formats/README.md) |
| Commands for several branches | `homm4 ripple` as in Heroes III: `status`, `export` to the source branch, `merge engine`. No `mirror`, since no second game shares this source; `new-world` is planned | [ripple.md](../tooling/ripple.md) |
| No private paths or texts, no single-use scripts in the repository | none; before a push `homm4 ripple` searches the new commits, with a word list that stays outside | |

## The asserts

An assert leaves nothing in the retail program, so nothing tells us when one of ours is wrong. On 25 December 2026 we read
all 1,395 of them with their callers and asked two things: which witness has it, and can it fail in a normal game?

| Witness | Asserts |
| --- | --- |
| The debug build of 2002 has it at the same distance from the calls beside it | 1,319 |
| Its function changed after 2002; read by hand, the debug build has it | 36 |
| The function is not in the debug build; its sisters with the same text are | 31 |
| Only the inliner: without it `t_adventure_map::add_caravan` is not exact | 1 |
| None. They are gone, and every function stayed exact | 8 |

The text of an assert is proven only in inline functions: 210 of ours stand in the debug map, and 124 more have a text that is
proven in another function. Everywhere else the debug build proves the place and the length of the condition, not its words.

Two tours through the game with a build whose asserts write into a log asked 616 of them. Sieges, combat at sea, campaigns
and the borders of the map were not in the tours; the asserts there are only read.

These failed in the log, or would fail in a normal game by reading:

| Place | It was | When it fails | It is now | What speaks for it |
| --- | --- | --- | --- | --- |
| `t_abstract_stationary_adv_object::set_model` | `strncmp( name, prefix ) == 0` | for every object: the cache adds the prefix, the name comes without it | `!= 0` | the log, and the same length |
| `t_owned_adv_object::initialize` | `m_map == 0` | always: `place()` sets the map first | `m_map != 0` | the log, and the same length |
| `t_battlefield::start_pre_action_animation` | `m_animation_count == 0` | bad morale, which begins with a flinch; morale of two creatures at once | `m_state == k_combat_state_none` | the log; chosen, not proven |
| `t_adv_subterranean_gate::read_postplacement` | `m_exit->m_exit.get() == this` | a saved game: the other gate has only the number of its exit yet | `m_exit->m_exit_id == get_global_id()` | size and calls equal |
| `t_adv_shrine::preplacement`, `t_adv_temple::preplacement` | `assert( false )` for `k_link_random` | every random shrine or temple without a link | it stands before that case | size and calls equal |
| `t_ownable_garrisonable_adv_object::run_garrison_dialog` | the current player owns it | a player looks at a garrison in the turn of another | the local player owns it | the callers ask that; the same length |
| `t_army_dialog::setup_temp_army` | `m_main_army != 0` | not seen, but it has a call that 2002 does not have | `!m_is_closing` | calls equal; which flag is chosen |

Five inline functions had the right condition with other names than the proven text: `k_artifact_slot_hero_count`,
`k_stat_type_count`, `k_terrain_subtype_max` and `k_max_tile_vertex_height` come from there. One is still open: the text in
`get_player_color( t_script_player_target )` is 115 characters long and ours is not.

Two asserts of 2002 point at errors of the original:

- `t_town::create_building` wants that the town has no number for its academy yet. An event that builds a building which stands
  already breaks that, and Complete does it.
- `get_direction_offset` wants a valid direction. `t_adventure_enemy_marker::mark_enemy` never sets that of the enemy's own
  cell. A debug build fills the variables with `0xcc`, which makes a valid 6 here, so the authors never saw it.

## Since the game audit

The game and the campaign editor both use [`NULL` for null pointers](null-constants.md), except in the asserts that the debug
map quotes with `0`.
The [editor review](editor.md) covers MFC and the campaign editor's own code.

## Does not apply

- **`g_` and `s_` in front of variables.** The debug map proves 116 of the 122 names without a prefix.
- **Line numbers of another build.** The debug map has none, and the Mac program has no symbols.
- **`land`.** One checkout merges and pushes, so nobody has to wait for a lock.

## What the comparison found in the game

Three checks that Heroes III does not have came out of this, and each found errors of the game: divisions of whole numbers
whose fraction is lost, comparisons with NaN, and calls that reach another function than their name says. The computer
does not wear shields, does not exchange an artifact for a better one, and has no random part in what it does in combat, all
because of one of the three. [compiler-warnings.md](compiler-warnings.md) has the places.

One error of the debug build is gone in Complete: the action of a script that raises the defense of a hero raised the
attack.
