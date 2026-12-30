# Campaign editor cleanup

Start with exact units that nobody is matching. Read the editor as C++ of 2000–2002, including functions that already
match. The [game audit](audit.md) and [H3 cleanup](https://github.com/sushi-shi/homm3-decomp/blob/decomp-complete-4.0/docs/cleanup/README.md)
explain how the earlier passes worked. Their verdicts cover other sources. Commit IDs below refer to H4 unless marked H3.

## What counts as evidence

Use `homm4 --image editor sema read VA` and `xref VA`. Follow producers and consumers through calls, virtual slots,
RTTI, serialized bytes, message maps, dialog controls and strings. Inspect the MFC 6 declaration or macro expansion.
Only original symbols can prove a spelling or signature. A generated label describes our declaration. The October 2002
game map can settle a shared definition. No such map is known for the editor.

Three things say more about our names in the editor than their sound does:

- **The proven getter of the game's class for the same thing.** The scripts, quests, events and obelisks of the editor write what
  the game reads: `t_script_sequence::get_subaction` and `t_script_change_owner::get_owner_color` of the debug map named the
  editor's functions, and the asserts named `m_condition_ptr` and `m_left_subexpression_ptr`.
- **The labels of the dialogs.** `campaign_editor.rc` has a keyword such as `%potential_spells_label` beside each control, and
  `resource.h` ties the control to a member. The English text can be younger than its key: `damage_label` reads "Attack Bonus".
- **The address of a function.** In the 29 classes of the `editor_*.cpp` files that have six or more functions with an address,
  361 of 401 neighbours stand in the alphabet of the names. So `get_given_name` of a town begins with a word between
  `garrison` and `object`. A function that a later version added can stand behind the others.

Before each batch save the output of the following commands under `build/`. Repeat after the change with the same units.

```sh
homm4 --image editor build --fast editor_patroller patrol_info_pane
homm4 --image editor status functions --unit editor_patroller --unit patrol_info_pane --json
```

For a header take **every consumer** from the compiler dependencies. Compare addresses, CUR and MAX individually, including
untouched functions. Check missing bodies, call targets, constants and exception handlers too. For a shared change repeat
with `--image game` on its consumers. Keep one definition under `game` with its game claim. Check any change to the editor's
[placements](../tooling/images.md) separately. H3 `a3f379ea2a` undid a change that kept the game exact and lost editor matches.
Keep the last exact source when a conjecture costs a match. Record the failed case. If stronger evidence contradicts the
source, resolve the affected functions before integrating. Leave whole builds and score updates to integration.

## Order of review

Work through these steps for one related group at a time. Take an interface change and its callers together. Commit each
independently verified change. Recheck earlier steps when a new fact changes a declaration.

1. **Establish coverage.** At `b91228740`, `src/campaign_editor` and `include/campaign_editor` have 192 C++ files and
   229 headers including `resource.h`. Count each once, including sources used by several units. Compare the inventory with
   the manifest and investigate any file without an owner or with a parse error. Check `campaign_editor.rc` by hand against
   resource IDs, DDX, handlers and command ranges. Finish with all files accounted for and a list of open findings by kind.
2. **Recover meanings and ownership.** Trace every placeholder, offset name and ambiguous local through all reads and
   writes. Check strings before naming what the player sees. H3 `c566107f4b` used Help.txt, H4 `f7139edb8` used editor
   keywords for expressions and `8e173e989` corrected two difficulty labels. Apply [names](../matching/naming.md) throughout.
   Put declarations in the owner's header (`1eede770d`). Check direct includes, PCH order, duplicate classes, tables,
   globals and functions. Leave a neutral name with the missing evidence where a meaning remains open.
3. **Prove types and lifetimes.** Check parameter and return types, ownership, access, qualifiers, calling convention,
   base order, virtual slots, field offsets, packing and size. Distinguish alignment from saved bytes (H3 `36adc50760`,
   `817db25a11`), single objects from arrays (H3 `5b02e60729`), and message payloads from fields. Follow construction,
   copies, failure paths and destruction. Remove casts at the declaration where possible (`47d9112c3`). Explain every
   surviving cast across an API, stream or layout boundary. Verify both the layout and its users.
4. **Recover enums, constants and defaults.** Trace the domain from storage to use. Check signed sentinels, counts,
   endpoints, flags, table bounds, resource IDs, file versions and coordinates separately. Use the actual enum in loops
   where `enum_incr` belongs (`b55ed347d`). H3 `4c7076d4fe` restricted its direction count to eight neighbors. H4
   `7c13a2360` named the outpost version and `0fb12100f` moved two constants back out of broad headers. Check default
   arguments against declarations and all calls before omitting a matching suffix (`8e8d1a0a9`, `f94810bf3`).
   Finish with each repeated value assigned to a proven owner or explained locally.
5. **Classify zeros and ones by destination.** First prove the contract, then change literals (H3 `31c7257489`,
   `274a4f3709`, H4 `8836d0d42`). Use `true` and `false` for `bool`, preserve Win32 `BOOL`, byte widths and integer
   return codes. Use `NULL` for null pointers in both H4 images, superseding `c69cea4f6`. Include arguments, defaults,
   returns, comparisons, initializers and assertions (H3 `3f7be95ee4`, `023ff3db23`). Verify overload resolution and
   recheck every ambiguous macro or template manually. Keep a reason for explicit Boolean comparisons (`e2ed7398e`).
6. **Revisit matching devices.** Try the ordinary helper, getter or framework call first (H3 `2691585758` recovered
   `CWnd::GetMenu`). Inspect bare scopes, short lifetimes, hand expansions, jumps, duplicate tests, trailing returns,
   dummy names, inlining switches and synthetic assertions. Compare the natural form with VC6. H4 replaced twelve unused
   names (`a027a914a`, `95606ff79`), removed unsupported declarations (`e70f10253`) and documented three with evidence
   for their order (`a9bab78ec`). Revisit every chosen form as evidence improves (`b94f14ebf`). Pair each necessary
   [flagged lever](levers.md) with its exact function, trial and reason.
7. **Finish the whole file.** Judge every warning and assertion (`d2bec369d`, `694add0b5`). Preserve witnessed bugs and
   dead code with the [required headings](../../AGENTS.md#claims-and-comments). Check order, formatting and claims.
   Separate evidence from behavior and remove score narration (`58631d416`, H3 `d9182f7876`). Read source and header in
   order with [era-review](../../.agents/skills/era-review/SKILL.md), including inline and unclaimed bodies. Close a file
   only when every function has a verdict and each unresolved finding has a reason and a next test.

## Queue and progress

- **Patrol pane and reader.** `d39139155` kept the DDX radio value as an integer, including its unselected value, and
  used the enum where only patrol types reach the control. `fbad0c618` shared bounds and the unlimited radius. The
  version 4 guard default also marks an absent patrol. All 13 consumers and `edit_adventure_map` kept their comparisons.
  Removing the two single-statement braces in `update_controls` also kept all 15 comparisons. The patrol pane and reader,
  including both headers, have been read in full.
- **Ownable object events.** All six callers of `t_state` at `0x581750` pass an integer version. The constructor compares
  it with 1 before reading events. Random dwellings gained them in version 3, the other dwellings, lighthouse, shipyard,
  windmill and weekly generator in version 2. Only the lighthouse catches the state's read failure. Keep the six
  `state_version` locals marked as inferred. Passing the expression directly changes register allocation at `set_owner`
  in both dwellings and loses all six read matches. Using `t_player_color` for the owner kept all 256 comparisons.
- **Armies and stacks.** The army, carryover hero and random monster each use the default guard radius. Their patrol
  flags start in versions 5, 2 and 3 respectively. Only the army also reads version 4 without a presence flag. In
  `fc9387ef0` creature type zero is an air elemental. The old summary flag stays an integer since only 0 and 1 are valid.
  Loading an empty ship can leave the old highlight. Keep the order of the flag update and troop swap. The constructors
  that pass `this` only store it until the army exists (C4355). Sharing `load_model` costs an unwind state in the
  constructors at `0x55fe80` and `0x560180`. A common `create_model` loses one at `0x5603e0`. Revisit that split if
  another version retains either call. The visitor overloads in `eb180a880` only add const. All 6,720 comparisons across
  the 52 consumers were unchanged.
- **Events.** `a9df9f4b9` shared the army, garrison and town enums in the same way as hero events. All 1,917 editor
  comparisons in 17 units and 9,655 game comparisons in 146 units held. `e000ea7e5` finished the outpost and garrison
  owner bytes. The event lists still have local readers. Army and hero call three distinct functions each. Moving the
  template to an unnamed namespace in the list header makes the six names ambiguous and changes names in the map.
  Keep each owner's local copy until a shared reader can preserve the six targets. All 888 comparisons held after
  restoring them. The generic vector writer loses `0x5bb380`, the short writer, and changes both garrison writers.
  Keep the member loops. The generic import loop also adds a call in the exception path of `0x5b8c80`. Check retention
  of that call before substituting the template. The reviewed town and garrison units kept all 217 comparisons.
- **Hero properties.** The level test at `0x57b070` accepts zero before testing for a negative level. Keep both tests.
  `6fc6e89b2` shared the bonus limit of 99 with dialog 272. Its damage and hit point labels refer to attack and defense.
  `985c14ee9` restored the slot type and enum loops. The reader accepts a global portrait index. The dialog searches its
  class and gender list without a bound (`0x5216c0`). Keep this bug and the expired class name at `0x522d70`. Retest the
  in-loop portrait test and end-first skill writer if another version retains those loops. The 753 reader and property
  page comparisons held, including the 121 for the dialog.
- **Views and controls.** `5abe20a49` shared the 255-pixel height allowance. Aligning the fallback drag center with
  the other calculation in `map_window` recovered the first load from `rect.left` at `0x5e4ac0`. All 404 game and 695
  editor comparisons held. `75a8e9833` distinguished the checklist's disabled state from its two ordinary settings.
  Keep the raw MFC check value until the switch. Check icon order before changing the helper's argument.
- **Schools and spells.** `8a066195d` shared the eight subtypes with the game. All 185 game and 119 editor comparisons
  held. `74ecad4bf` named the skill limits and corrected the failure paths. A short spell set throws. An unsupported
  skill set version returns false and leaves unread bytes. Keep the version 2 switch at `0x5730e0` until another build
  clarifies the branch. All 220 comparisons in the four changed units held.
- **Quests.** `06a0979b7` kept the guard and hut base separate. Their unwind handlers call `0x585390`, while the
  gate calls `0x585090`. A type alias loses `0x585390`. Keep the script comparison operator in `0x52d840`.
  Calling `equals` there directly changes evaluation order. All 199 comparisons held.
- **Army and town dialogs.** The page constructors in `48d5e64a4` only store the owner's address. An empty boat
  starts with OK disabled. Selecting a boat can enable it. `808106ef6` restored `CTreeCtrl::GetItem` and `SetItem`
  with the state enum. Retain the handle and state masks at `0x5349b0`. All 159 town comparisons held. Retest the
  town name helper boundary if another build shows which side owns the custom-name check. `dc5096d4a` kept the
  creature and spell enums. In `0x518b10` both check flags use stack bytes. Keep the inferred const references until
  another declaration is available.
- **Event dialogs and lists.** `6bf40d430` kept six colors on the global page and a seventh choice for nobody
  on the ownable page. Use the material type for the range and an integer for the control index in `0x4daaf0`.
  An enum step changes the string cleanup. In `85478966d` all seven trials of generated event copy constructors
  changed a copy or sort. The triggerable, discrete and named copies each affect `0x503230`. An absent script in
  an old town record succeeds at `0x5a7af0`. Keep the two list bugs in `0x4fa560` and `0x4fb250`. A changed key
  participates in its own search. All 4,397 comparisons in 73 units held.
- **Object controls and dialog templates.** `48b3efdd2` shared the creature creation handler and kept the owner
  conversion local. A direct return stores zero too early at `0x615ac0`. `2abc78a5d` paired `malloc` with `free`.
  LINK folded `free` and `operator delete` at `0x652870`. All 4,498 comparisons in 63 consumers held. Removing any one
  of the five remaining pairs of braces in `0x4d7880` introduces a call to `t_impl::get_item_count`. Revisit these
  when a second build shows the count accessor and the surrounding operation sizes.
- **Script visitors and text.** `4d5443256` restored four hero attributes in eight actions. `519285d6b` shared the
  variable action types and restored all inherited visits. The 108, 42 and 48 slots agree with the action, numeric and
  Boolean enums. `6bee02969` removed the inferred line writer at `0x637bd0`. VC6 `STRING` returns the original stream.
  Keep the empty string assignment at `0x5bf7a0` until another build shows what the branch was meant to do.
- **Object streams and the clipboard.** `6993c2e69` shared object version 3 across seven writers and the expansion
  test across nine clipboard checks. All 2,039 comparisons held. Keep the failed write that still returns success at
  `0x53eba0`, the old palette's second load at `0x426730` and the expired clipboard reference at `0x571e00`.
- **Obstacle brushes.** `4b5028f7f` kept the two jumps to the brush setter at `0x60e5e0`. Using the selected brush
  getter removes one. Check the no-selection path before sharing that lookup. `1f269a794` kept both default weights
  on the entry constructors. A new constant in the header changes `0x5e4ac0`. `b8a1ac216` restored the Weight
  command for an individual entry. The layer has a separate fill percentage. All 4,873 comparisons in the 67
  consumers of the command ID held.
- **Map sizes, town choices and slots.** `182c15787` used the game's three size limits and kept 304 for an extra-large
  map at `0x747758`. Keep the six distinct building rows at `0x741268`. The random town can have a guild even though
  a Might town cannot. The stack description now includes the bow slot. All 1,307 comparisons held.
- **Object visitors and palette lists.** `507187f01` recorded the 50 pairs of mutable and const visits at `0x7234e4`.
  Keep the named result in the artifact clone for the copy call at `0x53e520`. `82f82a221` recovered the ten flags in
  the palette list style from keyboard, drag, tooltip, drawing and button handlers. All 4,677 comparisons in 88 units
  held. `f858c2d31` restored the hidden base visits and the script exceptions' `what()` overrides. When their parent
  functions change, check the placements of the inlined and folded functions too.
- **Script actions.** `f13d314e7` shared eight limits between controls and readers. A dwelling number of eight
  fails at `0x5a1610` but passes in the game at `0x81f720`. Keep the building enum range. Including `town.h` just for
  its dwelling count changes nine functions. Both first-target loops retain ordinary enum steps. The action loop
  breaks on success to keep the exception path at `0x4aae20`. Retest the device context and adjustment references with any
  further evidence for the factory declarations. All 1,124 comparisons held.
- **Script expressions.** `ebe00c15d` shared the four operand operations across arithmetic, logical and relational
  expressions. The dialogs take five digits through `SHRT_MAX`. Their map fields are 32-bit. Keep the long writers
  at `0x5ac990` and `0x5acb40` and direct name table lookups in the factory constructors. Calling the traits getter
  changes 17 functions. Preserve the missing parentheses after a minus at `0x5a8f20`. All 2,638 comparisons held.
- **Selections and default armies.** `83d528b84` used enum ranges in the skill, spell, altar and artifact lists and
  restored the existing change handlers when opening two dialogs. Keep the count guarded in `0x499630` and the
  campaign portrait choice as the control's male flag. A direct `hero.h` include adds a global initializer.
  Check the ship lookup against the next available town loop. All 159 comparisons held.
- **Controls, markers and teams.** `32156af83` kept the one-argument callback with its caller. `3b6f0ac0a` checked the
  three 40-byte allocations and the marker, team and scene records. The version fields are unsigned words, but the
  signed comparison and the integer version constant still matter to the readers and writers. At `0x5b6050` direct
  calls to `get_bitset` change construction of the set. Keep the stream extraction operator. All 1,017 comparisons held.
- **Object factory and terrain.** `6d69e9eed` removed the empty factory map subclass and refreshed the destructor
  placement at `0x540eb0`. All 63 comparisons held. `c3bac4703` shared the largest brush index and the unlimited
  distance index with the map window. All 1,112 comparisons held. `d76bdf40a` recovered the road, rock and terrain
  ranges. Keep separate storage for the two empty messages next to the MFC message maps. `5766e620e` derived 256
  wall masks from four sides with two ends each. Aliasing the model vector changes `0x61ea20`. Aliasing the wall
  map removes a call to `0x61d980`. The dialogs and walls kept 59 and 63 comparisons respectively.
- **Palette windows.** `e15a9be9a` traced the vertical and scroll flags through layout and bar selection. Keep the
  expansion number as an integer. The reader accepts every byte and the writer emits it unchanged. Keep the
  first-window result pending a caller that uses it. Returning void expands the insert at `0x433c00`. All 315
  comparisons held.
- **Documents, frames and views.** `80616ee5f` kept the integer radio index inside the dialog and a `t_map_size` in
  the options. Both creation commands and the frame units kept all 351 available comparisons. `7a98f0a75` shared
  the campaign version and named the additions in versions 1 to 3. Keep the compressor lifetime inside the map
  loop at `0x570050`. The view clears two words at +0x50 and +0x54 whose roles remain unknown. All 182 comparisons held.
- **Startup and texts.** `329c322bc` shared the MFC error handler, named the RGB555 masks and checked all 417 unique
  text keys. Compiler order supports 396 names. The header lists the remaining 21. All 1,316 comparisons held.
  `2151ab243` distinguished the script exception owners and the owner pane offsets +0x70, +0x9c and +0xa0.

- **Mechanical passes, 29 December.** The toolkit's names and signatures are the vendor's: the editor reads its
  [headers](../reference/editor-libraries.md#the-toolkits-headers) since 30 December. Steps through an enumeration use `enum_incr` and its type
  where the functions stay exact. They do not in
  `t_discrete_event_properties_effects_page::OnInitDialog` (`0x4daaf0`, 81.23) and in the edges of `0x5e5260` (94.54).
  Every enumeration has a verdict in [enums.tsv](../../config/reviews/editor/enums.tsv). The versions of objects go by the names of
  `map_version.h`, those of an object's record stand in `editor_adv_object_io.h`. Check boxes are `BST_CHECKED` and
  `BST_UNCHECKED`. The bit from a `bool` is written with `?:`, since the five pages that set a box from the map make 0 or 1 with
  `setne` (90.84 to 96.32 without). Compiled and worse: a `for` loop in `create_default_army` (`0x497d20`, 79.85), a `while` with
  the test in the search for a portrait (`0x5216c0`, 95.83), a typed step in the page of the obelisks (`0x4eea10`, 89.50), one search in front of the toolbar loops (`0x5cc480`, 92.26).

## Match-only forms

The 395 files in these groups cover 4,513 authored bodies, with 493 changed. Of 37 provisional choices, five
concern headers, text or helper placement. Another 31 are ordinary C++ with multiple possible spellings. Keep those
visible under `chosen form`, including the dialog braces, the six state versions and the bit set operator. Recheck
the remaining questions in [files.tsv](../../config/reviews/editor/files.tsv) when another build supplies evidence.

The [flagged levers](levers.editor.md) are what is left of a review of all devices of the editor's sources on 29 December. A flag that is
gone, a check in the constructors of the cut-scene names that could not
fail, stood for a common template that asked a trait for its suffix. Two templates with their own suffix have one inline
call fewer in each constructor and give the copies of the original.

## Tracking the remaining review

Choose the next group from the inventory. A unit selects its source and same-named header from a scan across all files,
so duplicates in other units remain visible.

```sh
homm4 --image editor debt --unread
homm4 --image editor debt --errors
homm4 --image editor debt --files
homm4 --image editor debt edit_army --sites "warning of clang"
homm4 --image editor debt --stale
homm4 --image editor null-constants --errors
```

Record one row per completed file in [files.tsv](../../config/reviews/editor/files.tsv) with counts, remaining questions and the
`sha256sum` of the reviewed file, which `debt --read FILE` puts there. `--unread` reopens a file whose contents changed. Record exceptions by site and reason
in [debt.tsv](../../config/reviews/editor/debt.tsv), removing spent rows. A reason begins with `Score only:` if nothing but the
comparison speaks for the place: a plainer form was compiled and costs a function its score, and no witness says what the original
had. `grep "Score only:" config/reviews/editor/debt.tsv` lists these, and `debt --kept KIND` shows them at their lines. Try them again when a
header or another unit changes. Pair each flag with [its row](levers.editor.md) in the
[game table's format](levers.md). Keep this queue for active families and decisions. Finish when no files are unread,
all findings are fixed or justified, all lever records pair, and every affected comparison has been verified.
