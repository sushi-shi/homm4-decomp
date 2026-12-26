# Versions of the game

The versions that this project has looked at, and what each of them is good for. The English Complete 3.0 of GOG stays the
only target; everything else is evidence. The repository contains none of these programs. The three that the tools
read are pinned in [config/project.toml](../../config/project.toml).

"Compiler" is the build number that most of the game's objects have in the Rich header. 8168 is Visual C++ 6.0 as it was
released, 8799 the back end of Service Pack 4, 8966 that of Service Pack 5. The dates are those of the link, in UTC.

## Windows

| Version | Size | SHA-256 | Linked | Compiler |
| --- | ---: | --- | --- | --- |
| **Complete 3.0, English, GOG** | 6,885,376 | `b7c2f6caeeba640b1c5f1d812b172938bb4dd4ec62e34ec93ad827bd1ffaec87` | 2002-12-24 | 8966 |
| Complete 3.0, English, another copy of the same link | 7,877,205 | `2eb82f32ab744ad7c272e32a950adcef3f20d8ab27572023f1084fd6519f61f2` | 2002-12-24 | 8966 |
| 3.0, Traditional Chinese | 6,942,720 | `22fcfd29774a3d307a29b7f591d75e6fb2868106902d5e0c41a322d8619d2c75` | 2003-12-21 | 8168 |
| 3.0, Polish | | `c0c6bb46...` | 2003-03-19 | 8799 |
| 2.2, English | 6,819,840 | `1deb844ce08a40373bf35a68cf03ac434062bd4dc5f083326bbdbf8a740370dd` | 2002-10-09 | 8966 |
| 2.2, Simplified Chinese | | `18e65904...` | 2002-12-16 | 8799 |
| 2.2, Traditional Chinese | 11,182,080 | `0c3e214e7d8a7098ece65145e352c96c1df325872b86dcb524c9f5679d439c9f` | 2003-09-24 | 8168 |
| 2.0, The Gathering Storm, English | 7,807,573 | `4dfa884d87cb8e618e8b98ac1858d6290ff6b67815ce2f45e8976a921292bbf1` | 2002-09-09 | 8966 |
| 2.0, English | 7,811,669 | `e23c3f6590c63c831d4fef20bb3104d44c09048f817b5260e5833e9684a160fc` | 2002-09-09 | 8966 |
| 1.3, Russian | 1,056,768 | `ff9339ff7b9e1275c58b2f4a2c95b3ef6356c71cf72e934b8e53dd0aceb00249` | 2002-06-17 | 9044 |
| 1.3, English | 7,205,473 | `8491abcce365206a23dcd2c69dcc75509e84fb2572c22d4559eac10db4da656e` | 2002-05-13 | 8966 |
| 1.x, Traditional Chinese | 6,078,464 | `e8c0ad0fac9e62bde8764761ec48bce387d0a92f1747eca9c6b79479b1f8d53f` | 2003-01-07 | 9044 |
| 1.1, Simplified Chinese | 6,168,576 | `749411d9854988cbdf6e4a6d3d9b67fe9bb517cf95c32840e6eb6957bb7f3c18` | 2002-07-04 | 8966 |
| 1.0, Russian | 6,144,000 | `fc3446f3abdb0f9f79e86440e462f5476c9e8d68b9891348f5316d093d182712` | 2002-03-07 | 8966 |

What they are good for:

- **Complete 3.0, GOG** is what we rebuild. Some of its bytes were changed after the link; `config/retail/post-link-edits.tsv`
  has them, and `homm4 link-view` takes them back.
- **The other copy** has the same code and data. The names of homm4-symbols were made for it and fit the GOG copy
  address by address.
- **Traditional Chinese 3.0** is the [second target](../matching/second-target.md): Complete's source with small changes of
  the localizer, compiled by them with another compiler. Of our exact functions, nearly all are exact there too.
- **Polish 3.0** is a third compile of the same source. A form that gives all three programs is more likely the
  original one. It also shows that nothing in the code is chance: a function that we cannot match has the same code
  there, although it came from another machine.
- **English 2.2**, the last one before Complete, has almost all of its classes and shows which code came with
  The Winds of War. It has no trace of SafeDisc: its import tables are as LINK wrote them, so they show what SafeDisc
  changed in Complete's.
- **1.0 and 1.1** show the game before the expansions. 1.0 comes from Complete's own compiler, with `/Gr`:
  [how to use it](../matching/second-target.md#the-10-of-march-2002). They are close to the branch of the debug build of October 2002, so
  they tell apart what Complete changed and what we have wrong. `homm4 init --ru-exe` and `--chs-exe` stage them for `homm4 debug-map --versions`, which writes down which functions have the
  code of our text there.
  What a player meets of the changes stands in [a page of its own](../versions/first-release-to-complete.md).
- **The other localized versions** answer single questions, mostly whether a constant is the localizer's.
- **1.3 and 2.0** are only partly open. Both English ones have SafeDisc, which encrypts code and data. The Rich
  header, the constants, the virtual tables and the exception tables are open, and the tables point into the code, so they show where a
  function lies and how long a stretch is, but not its code. The Russian 1.3 has no code in its file, but open data. Together they
  show when [GameSpy's library](linked-objects.md) came in: with 1.3, before the network game of 2.0.
- **2.0 is nearly 2.2:** its code is 1,184 bytes shorter, and about 280 places have another length. No 2.1 of the game in
  English was found: the official patch of that number is one for the campaign editor.
- **The Russian 1.3 was compiled without `/Gr`**, unlike 1.0, 1.1 and January 2003; the types in its class names say so. The Simplified
  Chinese 1.1 is younger and has none of the new texts and classes of 1.3, so it comes from an older state of the source.
- The file of the **Traditional Chinese 2.2** has a second program behind its sections: the campaign editor of that edition, linked on
  23 July 2003. The game itself is no larger than the others. Its text is that of the English 2.2, its compiler that of the Chinese 3.0.
- The **1.x of January 2003** was compiled with `/Gr`, as 1.0 and 1.1. Its compiler has the C2 of the Processor Pack for Service Pack 5 (9044).

## The debug build of October 2002

There is no program, only its linker map: linked on 28 October 2002, 07:42:37 UTC, without optimization, with asserts. It
belongs to the 1.x branch. 38 classes of the English 2.2 are not in it, among them the network code, the Coliseum and the
passwords, so a function that it lacks is not always new in Complete. Its names, sizes, calls and texts are
`config/symbols/`, and `homm4 sema shape` and `homm4 debug-map` compare our source with it.

### Classes that got another base

The names of the virtual tables tell the bases of a class, and the type information in the executables lists them all. 2,156
classes have tables in the debug build and in ours, and 51 of them have others here. Each time 1.1 agrees with the debug
build, and 2.2 with Complete. So these bases came with the add-on, and no class of ours has a wrong one:

| New base | Classes |
| --- | --- |
| `t_adventure_frame_listener` | 46 windows and dialogs of the adventure map and of the towns |
| `t_network_message_processor` | `t_adventure_frame`, `t_combat_window`, `t_main_menu`, `t_town_window` (which has both) |
| `t_counted_object` | `t_player`, `t_turn_duration_timer` |

A window with the first of them has a destructor that is one call and about 47 bytes longer than in 2002. The members of
`t_adv_blacksmith` and `t_adventure_event_playback` moved to a new base, so their destructors are shorter. The other
destructors that differ from 2002 have other members or statements in Complete's code, too.

### What the map kept in 2002

Before a player's turn the game shows what the others did, on the map as this player saw it last. 1.0 and the debug
build keep one such picture for the whole map: two memory buffers in `t_adventure_map`, one of the terrain and one of the
shroud. Saved games of version 26 to 53 have them in the part of the map. Complete keeps two buffers for every player, in
`t_player`; saved games have them there since version 54. `record_replay_shroud` and `use_replay_shroud` do the same in both.

The debug build has more in the map that Complete moved or gave up:

- One object plays the recorded events, `t_adventure_event_playback`. It is a member, made from the map's list of events, and
  `attach` tells it its map. Complete makes one when it needs it, and the class shares a base with the playback of a network
  game.
- The map owns the combat that was saved with it. Complete counts who uses it.
- The texts of the victory and the loss condition exist for each colour of a player only. Complete has a pair for the
  whole map as well.
- There is no network manager. A game counts as a network game if one of its players is not local.

The constructors, the destructor and both functions of the replay, compiled so, have the size and the calls of the debug
build. The names of these members are ours.

## Mac

Version 2.2.2 of January 2003, one PowerPC program without symbols (PEF, 8,789,817 bytes, SHA-256
`767959110bb5e3cc79c4fb97194a26fbdafe4174eae4ab581c7d4d8d6700a575`), compiled with CodeWarrior. It keeps the order of statements
and other things that Visual C++ folds away; the [mac-evidence skill](../../.agents/skills/mac-evidence/SKILL.md) says which.
It is no target. `homm4 mac` lists the small functions that it still calls and our source does not.
