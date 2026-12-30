# HoMM4 matching guide

Recover C++ that reproduces Heroes of Might and Magic IV Complete's MSVC 6.0 object code.
Lasting rules only: no assignments, queues, dates or percentages in this file.

## Evidence

- Retail bytes are authoritative: GOG Complete 3.0 `heroes4.exe`, base `0x00400000`. Size and
  SHA-256 are in `config/project.toml`.
- `config/symbols/` holds the names from the linker map of a debug build of October 2002, carried to
  this executable by the homm4-symbols project. Tier A and B names are facts. Tier C names are
  proposals: check them against the code before you use them.
- The debug build is older than Complete. A function missing from it can be new; a function in it can
  be changed or gone.
- `homm4 sema shape` compiles our source like the debug build and compares sizes and calls: it checks statements that
  the release code cannot show, and inlined functions. It is evidence, not a score.
- The debug map keeps some header names and the text of about 120 asserts, which name members and locals. Use
  them. All other names of headers, parameters, members and locals are ours.
- The Traditional Chinese edition of 3.0 is the same source from another compiler, a second target:
  [docs/matching/second-target.md](docs/matching/second-target.md). It gives evidence, no score.
- The Mac version is a source reference: see the [mac-evidence](.agents/skills/mac-evidence/SKILL.md) skill.
- The verdict is VC6 under Wine with the flags of `config/units.toml`. What proves each flag stands in
  `docs/matching/README.md`.

## Campaign editor

Recover the editor on `decomp-complete-3.0` alongside the game. Select it with
`homm4 --image editor`, including for `init --exe FILE`, `build --fast UNIT`, `sema`, `vc6` and `status`.
Use `config/units.editor.toml` and the editor's tables in `config/retail/editor/` and `config/symbols/editor/`.
Keep shared definitions in one place. Their source claims belong to the game. The editor's addresses
come from [placements](docs/tooling/images.md). For an editor-specific definition use a plain `VA` in
`src/campaign_editor/` or `include/campaign_editor/`. Compare affected units separately in both images
when editing a shared file. Only a full build without a selection runs both images.

## The order of the work

The project's owner decides the order. Four lines of work run side by side:

1. **Matching.** Give a function that is not exact two or three informed attempts, commit the unit and take the next one.
2. **The link.** Our objects in the original order, compared with the executable by section: first the order of the functions, then
   the libraries, then `.rdata`, `.data` and `.bss`. It uses the best objects there are and does not wait for the last function.
3. **Lost helpers.** The release build expanded most inline functions. The debug map names them and the object that needed each one
   first, so every place that wrote one out by hand can be found and gets the call back.
4. **Cleanup.** As in the Heroes III project, starting with the units that nobody matches any more: names, enums, `bool`, casts,
   comments, helpers in their proper header.

While you work, build only the units you change. Whoever merges the branches runs the checks, once for each upload and not after
each change, because they take minutes of a shared machine:

    homm4 build                   game and editor, each with its own report
    homm4 status check            no function lost its best score without a change of its text
    homm4 vc6 check               our model of the compiler still says what the compiler does
    homm4 parity DATA MAPS        the game's readers against those in Rust; after a change to a reader or a format crate

## Matching loop

    homm4 sema read 0x00401000 0x00401450       short form of the machine code; `c` gives Ghidra's C, `find` looks up names
    homm4 build --fast abbreviate_number        what is still open in the unit
    homm4 sema diff 0x00401000 --summary
    homm4 sema diff 0x00401000 --source

1. Read the function's name, its unit, its callers and the functions it calls.
2. Write the C++ a developer of 2002 would have written, with calls to the helpers the map names.
3. Build the unit, compare, and start at the first difference.
4. Commit the source.

- The goal is CUR 100% for every function. CUR is what the tree compiles to now, MAX the best score of
  this source text. CUR <= MAX.
- If an edit elsewhere moved the state of the compiler and a function fell, its MAX stays, and the fall is work: name what
  changed for the compiler, then look for the natural source.
- A lower score does not refute a proven helper, type or declaration.
- `unnamed`, `handler` and `constant` lines of a build say why a reference does not match. Settle
  them by a claim or a row with a reason. Never settle them by guessing.
- Build only the units you change. When the other checks run is in [the order of the work](#the-order-of-the-work).
- If the logic of a body is unproven, compare its behaviour with the retail code before you blame the
  compiler.
- The [match](.agents/skills/match/SKILL.md) skill goes through the loop step by step, and
  [Matching one function](docs/matching/README.md) through an example. For a function that is stuck
  there is [holista](.agents/skills/holista/SKILL.md): a second reader who has not heard the conclusions.

## Experiment lifetime

- No unit tests for the tools: they slowed the work down. The checks above are the test, on the real programs.
- A mismatch disappears only when its cause is known.
- Record a failed attempt beside the function only if it saves the next person work.
- One-off searches, scripts and their results stay in `build/`. Commit recovered C++, short evidence and tools
  that somebody will use again.

## Helper boundaries and inlining

Use the [helper-placement](.agents/skills/helper-placement/SKILL.md) skill when the first user in the debug map, the order
of the addresses or a copy in another unit can tell where a helper stood.

- One body for each helper, in the header or source file where its callers could see it. The map shows
  which object emitted it.
- When a block looks like a helper that exists, call the helper. Never paste its body or replace the
  call with field access for a better score.
- A helper that the release build expanded everywhere still belongs in the source.
- Write `inline` only where the map or the emission order shows it. Do not add it to force an expansion.
- What a developer could simply have written is source, no trick: braces round a single statement, a closing `return;`,
  parentheses in a `return`. If the code asks for such a form and nothing proven speaks against it, it goes in, with a word
  beside it that it is chosen and not proven.
- A name or an include that belongs in the source goes in, also when a function falls for it. If only the number of the names in front
  decides, `homm4 names-in-front --write` tells the compiler the right one: [the page](docs/reference/names-in-front.md). Never leave a
  name out, and never put one in, for that number.
- Find the natural source first: no inline pragmas, dummy statements, unused declarations, invented blocks or helpers,
  `volatile` or self-assignments to steer the compiler. When none is found, such a lever is accepted only if it makes the
  function exactly 100%, and then it is flagged: `// FLAGGED FOR CLEANUP (accepted for 100%): ...` above the function, plus a row in
  [docs/cleanup/levers.md](docs/cleanup/levers.md). A lever never replaces something proven, and no other function may fall
  for it. The search for the real source goes on once the whole executable matches.
- Do not split, reorder or rename headers only to change a score.
- Do not invent a helper unless the code shows it and the map is silent.

## Matching data ownership

Each fact is stored once, and each step reads only the steps before it: `docs/tooling/data-flow.md`.
`config/README.md` says who writes each table.

- Never edit `config/symbols/`. Correct homm4-symbols and import again.
- `homm4 parity DATA` compares the game's readers with those in `tools/` over all files of the game; see
  [docs/formats](docs/formats/README.md).
- `homm4 status update` alone writes `config/match_baseline.tsv` and the block of scores in `docs/scores.md`. No other step
  reads them to make a target or a comparison.
- Everything else goes to `build/`, which can be deleted at any time.
- `config/units.toml` holds the units with source. The game's units were linked in alphabetical order.
- `src/game/` and `include/game/` mirror the original folders. Source files have the original object
  names.
- Ordinary functions stand in address order. Static, inline and template functions are emitted after
  their first user, so their address does not give their place.
- `vendor/` holds original library sources, unchanged.

### Names and types

- A proven name always wins, with its spelling and case. Otherwise use the style of the original:
  `snake_case`, classes `t_`, members `m_`, globals `g_`, constants `k_`.
- A name of ours is a claim about the game, and 100% does not prove it. Look at every writer and reader before you choose one, and
  never take a name over from a function that looks alike: in Heroes II a label `computerMonstersFlee`, copied from the human
  player's function, stood above the branch in which the computer's hero gets experience and Necromancy raises skeletons. If the meaning is
  not proven, choose a neutral name. A comment about what the player sees needs the code, a text or a table as its proof, not a name.
- A type is `bool` where the decorated name says so, and receives `true` or `false`.
- Use `NULL` for null pointers in the game and the editor, including defaults and assertions, unless the original text is
  proven: an assert that the debug map quotes keeps its words, `assert(m_cache != 0)`. Keep numeric zeros, character
  terminators and file sentinels in their own types. See [null pointer constants](docs/cleanup/null-constants.md) and
  `homm4 null-constants`.
- No C-style casts. Use an enum type where the decorated name proves one.
- [Naming conventions](docs/matching/naming.md) says what proves a name and in which order the witnesses count.

### Claims and comments

    // Shortens the number until its text has at most max_length characters.
    VA(0x00401000, 0x446)
    std::string abbreviate_number(int number, int max_length)

- `VA(address, size)` stands above a function we wrote, `DATA_AT(address)` above a variable. Both macros come
  with `precompiled.h`. The claim owns the name from then on. What no source line can claim (vendor data,
  compiler-made functions) gets a row in `config/retail/names.tsv`.
- Order: comment, claims, definition. `homm4 claim-comments --fix` repairs it; a build refuses otherwise.
- Start the comment on a reproduced error with `Retail bug:`.
- Head code that the original had and the game never runs with `Dead in retail (<why>):`.
- Put addresses, scores and probes in a paragraph that starts with `Evidence:`. Describe behaviour as
  what "the game" does.

## Tooling

- `scripts/homm4/layers.py` holds the order of the packages. Do not work around it with an import
  inside a function or a new process.
- One parser for each format, in `core`. If it lacks something, extend it.
- Parse input once, at the boundary, into types that carry the guarantee. Later code does not check again.
- Represent a state as a type or an enum, not as several flags that must agree.
- No abstraction without two real users.
- A stage fails loudly on missing input, and reports counts, not only an exit code.

## Rust code

These rules apply to every change in `tools/`, the readers of the game's files.

- `docs/formats/README.md` lists the formats, their readers in the game and what is done. Each format gets the
  game's C++ under `src/` and an independent Rust reader under `tools/`. Do not translate one from the other.
- A format crate is `no_std`, without allocation, dependencies or unsafe code. Read numbers and strings with
  `homm4-read`. Files, unpacking, PNG and reports belong to `homm4-oracle`.
- Parse, do not validate: turn bytes into types that carry the guarantee, once. No `bool` fields that must agree
  with other fields; use enums with data.
- Where code works on something visual (rows, footprints, frames, tiles), draw the shape in a comment, in 7-bit ASCII.
- No trait, generic parameter or layer without two real users.
- The check is the census over all files of the game, then the comparison with the C++. Add a unit test only for a
  case that no file of the game contains.

## Working together

### Where a change starts

Choose the first branch that owns the change.

- `decomp-complete-3.0` owns the reconstruction, the facts about the original source, the matching tools and the exporter. Keep
  the game byte-exact. Bring a reconstruction fix found downstream back here first.
- `source-complete-3.0` is a read-only export and the default branch. Its clean checkout must reproduce the original game link.
  Never target it with a hand edit.
- `engine-complete-3.0` takes small, hand-written C++ improvements, fixed compiler warnings and steps toward C++17. Machine code
  may change. Preserve Complete behavior, including bugs, and compatibility with maps, saves, campaigns and network peers. Keep
  any targeted bug fix behind an opt-in compile-time switch and build both settings.
- `new-world` is the game and the campaign editor for Linux, the Mac and the browser, with one modern build. Keep the feel and
  the rules of the original, and its maps and saves readable.

Follow [config/branches.toml](config/branches.toml) with [`homm4 ripple`](docs/tooling/ripple.md) and the
[ripple skill](.agents/skills/ripple/SKILL.md). Run `export`, `merge engine`, then `merge new-world`. Publish each step before the next. Preserve
the edits of both branches when resolving a merge.

A page links to files of its own branch only. Link another branch as a whole, and only where the text is about that branch;
name a file there in words.

### In one repository

- One worktree for each branch that somebody works on: `homm4 worktree new PATH -b BRANCH`, on a fast disk and beside this checkout.
- Never `git stash`: all worktrees of a repository share one list, and `pop` takes the change of another one. To build without a
  change: `git diff > FILE`, `git checkout -- FILES`, build, `git apply FILE`.
- A branch commits source, not the tables of scores. Who merges the branches banks the scores with `homm4 status update`.
- Name the files you add to a commit. Scratch files belong in `build/`.
- Run long jobs with `nice` and at most six compile processes. The machine is shared.
- Only the project's owner decides what is pushed, and one checkout pushes it. Never commit executables, original game files,
  SDK binaries or the headers of Objective Toolkit, which `homm4 --image editor init` fetches.
- The [lane-integration](.agents/skills/lane-integration/SKILL.md) skill says what to look at when branches are merged.
