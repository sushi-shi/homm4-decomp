# What Heroes IV took from Heroes III

**Almost nothing.** Heroes IV is a new program. It has no function of Heroes II that we could find, and of Heroes III
only a few small tools: the reader and writer of compressed files, the comparison of two saved games for the network, a
timer for the developers, and one function that says "few", "several" or "legion". Together they are 22 functions and
8 KB of 3.4 MB.

What did come over is less visible. The way the code is written, the plan of the map and of the computer player, and many
rules of the game are those of people who had just made Heroes III, or its map editor. They wrote it all once more.

Heroes III was different: it was [built on the source of Heroes II][h3-page], and a quarter of its code still shows that.

[h3-page]: https://github.com/sushi-shi/homm3-decomp/blob/decomp-complete-4.0/docs/reference/heroes2-ancestry.md

## Three kinds

This page keeps three things apart.

1. **The same code.** Constants, order of the steps and even mistakes agree, so that one was made from the other.
2. **The same idea, written anew.** The plan or the rule is the same, the statements are not.
3. **Only the same name,** or only a likeness.

| | Heroes III | Heroes IV |
| :-- | --: | --: |
| Function bodies compared, the editors included | 10,626 | 12,920 |
| **The same code** | | **22 functions, 8 KB** |
| Names of functions that the original programs prove, the game | 3,302 | 6,056 |
| ... that Heroes IV has, too | 231 | |
| ... of two or more words, such as `do_best_purchase` | 182 | |
| Names of functions that the original programs prove, the editors | 2,705 | |
| ... that Heroes IV has, too | 195 | |
| ... of two or more words, such as `set_view_grid` | 151 | |

Most of the shared names are of the kind that any game of this sort has: `add_artifact`, `can_shoot`, `buy_building`. The
pairs of two or more words whose bodies are longer than a line were put side by side, and nearly all of them are
unrelated.

**How sure is this?** The names are safe on both sides. Heroes IV has a debug build that kept them; those of Heroes III
stand in its Dreamcast version, its Linux map editor and its HD edition. The bodies are our reconstructions, but they
compile to the machine code of the two games. Names of local variables and most names of members are ours in both
projects and count for nothing here.

## The same code

| Heroes IV | Heroes III | What decides it |
| :-- | :-- | :-- |
| `t_inflate_filter`, `t_deflate_filter`<br>compressed_filter.cpp, 14 functions | `TGzInflateBuf`, `TGzDeflateBuf`<br>gzinflatebuf.cpp | Same helpers by the same names, same steps, same mistake |
| `find_match`, `create_diff`, `apply_diff`<br>diff.cpp, 3 functions | `CDiffMaker`, `CDiffFile`<br>diff.cpp | Same search with the same numbers, same mistake |
| `t_profile_marker`, `t_profile_timer`, `dump_profile_markers`<br>profile.cpp, 4 functions | `type_profile_marker`, `type_profile_timer`, `dump_profile_markers`<br>profile.cpp | Same names throughout, same report |
| `get_army_size_name`<br>creature_traits.cpp, `0x00657d00` | `armyGroup::GetArmySizeName`<br>armygrp.cpp, `0x0044ade0` | Same limits, same table by grammatical form |
| `t_font::longest_word_length`<br>font.cpp, inside `t_font::wrap_text` | `font::longest_word_length`<br>font.cpp | Same name, same two loops |

### Compressed files

Heroes III reads campaigns through a small class around zlib, and its editors also write with it. Heroes IV uses the
descendant for maps, campaigns, saved games and the high scores.

```cpp
// Heroes III, TGzInflateBuf                    // Heroes IV, t_inflate_filter
unsigned long _mustGetLong()                    unsigned long must_get_long()
{                                               {
    unsigned long x = _mustGetC();                  unsigned long result = must_get_char();
    x += _mustGetC() << 8;                          result += must_get_char() << 8;
    x += _mustGetC() << 16;                         result += must_get_char() << 16;
    x += _mustGetC() << 24;                         result += must_get_char() << 24;
    return x;                                       return result;
}                                               }
```

`_getC`, `_putBackC`, `_mustGetC`, `_mustGetLong` and `TDataError` became `get_char`, `put_back_char`, `must_get_char`,
`must_get_long` and `t_data_error`; both lists of names are original. The constructors find out in the same peculiar way
whether a file is compressed at all: two nested `try` blocks, `throw false` for "it is not", and an inner `catch (bool)`
that puts a byte back and throws once more. Then they skip the same optional fields in the same order.

Heroes IV made the two halves of the buffer larger, from 512 to 8,192 bytes, and added a level of compression, none at
all among them, and a `close`.

### The difference of two saved games

In a network game both programs send the changes of a turn as the difference between two saved games. The search for the
next place where old and new agree again is the same to the last number: 16 equal bytes are a match, both sides are
searched 64 bytes ahead, and if nothing is found both windows move on by 64 together.

```cpp
// Heroes III, CDiffMaker::FindNextSame, 0x00491050    // Heroes IV, find_match, 0x00704cd0
for (newDelta = 0; newDelta < 64; ++newDelta)          for (i = 0; i < 64; i++)
  for (oldDelta = 0; oldDelta < 64; ++oldDelta) {        for (j = 0; j < 64; j++) {
    if (oldOffset + oldDelta + 16 >= m_oldSize)            if (old_position + j + 16 >= old_size)
        return false;                                          return false;
    if (newOffset + newDelta + 16 >= m_newSize)            if (new_position + i + 16 >= new_size)
        return false;                                          return false;
    if (memcmp(new + newDelta,                             if (memcmp(new + i,
               old + oldDelta, 16) == 0) {                            old + j, 16) == 0) {
```

The three function names of Heroes IV are ours here. The debug build of October 2002 has a class `t_diff` in this file
with an `apply` that is 20 bytes long, too short to do anything. So this code seems to have come into Heroes IV late,
after that build.

Heroes IV writes to a stream. Heroes III wrote into a buffer that has room for 5,000 bytes more than the larger game and
can be too small, so this mistake is gone. A part begins with one byte for its kind instead of a header of 12 bytes.

### A few, several, a horde

This is the one piece that goes back to Heroes II, by way of Heroes III: `advManager::GetArmySizeName` there has the
limits 5, 10, 20, 50, 100, 250, 500 and 1,000, and a table with a column for each grammatical form. Heroes IV added a
limit of 2,500 and chose new words.

| Fewer than | Heroes II and III | Heroes IV |
| --: | :-- | :-- |
| 5 | few | few |
| 10 | several | several |
| 20 | pack | band |
| 50 | lots | dozens |
| 100 | horde | scores |
| 250 | throng | company |
| 500 | swarm | hundreds |
| 1,000 | zounds | host |
| 2,500 | legion | legion |
| more | legion | thousands |

### Shared mistakes

- **Damaged files are not noticed.** At the end of a compressed file stand a checksum and the length. Both games compute
  the checksum of what they read, read the stored one, and never compare the two. Heroes III `0x004d6920`, Heroes IV
  `0x0063b320`.
- **One byte too far.** When the two saved games are compared, both read a byte before they ask whether the end has been
  reached. In Heroes III `CDiffMaker::CountSameBytes`, in Heroes IV inside `create_diff`, `0x00704dd0`. It has no effect
  that a player could see.

One mistake was found and corrected: after the end of a compressed part Heroes III can run in a circle forever when
more bytes follow. Heroes IV marks the end.

## The same idea, written anew

### The map comes from the editor

The map of Heroes IV is not that of the Heroes III game. Its plan is that of the Heroes III *map editor*, class
`TGameMap`: objects lie in a list of numbered slots that are chained both ways, an object is stamped into the cells below
it and taken out again, and one can be lifted off for a moment ("floated"), while the mouse carries it there and while it changes here.

| Heroes III map editor | Heroes IV |
| :-- | :-- |
| `placeObject`, `removeObject` | `place_object`, `remove_object` |
| `_stampObject`, `_unstampObject` | `stamp_object`, `unstamp_object` |
| `floatObject`, `unfloatObject` | `float_object`, `sink_object` |
| `getFirstObjectID`, `getNextObjectID`, `getPrevObjectID`, `getLastObjectID` | `get_first_object_id`, `get_next_object_id`, `get_prev_object_id`, `get_last_object_id` |
| `_onRemovingObject` | `on_removing_object` |
| `setViewGrid`, `setViewPassability` | `set_view_grid`, `set_view_passability` |

The bodies differ: the ground of Heroes IV has heights, objects are drawn as layers, and events are recorded. The editor
also gave two habits. Classes hide their contents in an inner class, `_TImpl` there and `t_impl` here. And values are
shared until one owner changes them: `TRefCountingPtr` with `_split` became `t_copy_on_write_ptr` with `split`. These two
are close to being the same code, but every textbook writes such a class this way.

### The computer player

Both think in the same terms, and here most of the longer names agree.

- **What a battle is worth.** `AI_value_of_combat` and `t_simulated_combat::query_combat_value` fight the battle in
  numbers and then add the same parts: the worth of the experience, less the loss of the own army, plus something for the
  owner of the beaten one. A defeat is a large negative number, 1,000,000,000 in Heroes III and 500,000 in Heroes IV.
- **How long until an attack.** `get_attack_time` is `(distance + speed - 1) / speed`, and at least one turn. Heroes III
  adds a turn for the moat.
- **Buying.** `type_AI_creature_purchaser` and `t_creature_purchaser` each look for the best single purchase
  (`do_best_purchase`) and repeat. The measures of what is best are different.
- **The way over the map.** Both add to the length of a path a second number, the "barrier", for what stands in the way.
  Heroes III compares the barrier first and the length second. Heroes IV adds ten times the barrier to the length.
- **Ships.** `mark_shipyards` and `clear_shipyards` note before and after a turn where a ship could be built.
- `get_cancel_value`, `get_poison_value`, `get_enchantment_value`, `get_summoning_value` and `get_spell_damage` answer the
  same questions with other formulas.

### Watching the turns of others

Heroes III records what a player did (`type_event_record` with `replay` and `undo`) and shows it to the others. Heroes IV
has the same with `execute_event` and `undo_event`: an army that moves, an object that appears, disappears or changes its
owner, a piece of the map that is uncovered.

### Rules

| Rule | Heroes III | Heroes IV |
| :-- | :-- | :-- |
| Experience for level 2 to 7 | 1,000, 2,000, 3,200, 4,600, 6,200, 8,000 | 1,000, 2,000, 3,200, 4,600, 6,200, 8,100 |
| ... and after that | each step a fifth larger from level 13 | each step a fifth larger from level 4, cut to hundreds |
| Damage of a large stack | 10 creatures roll, the sum is scaled up | the same |
| Attack and defense | 5% for each point of attack above the defense, 2.5% less for each below | attack divided by defense, from 1/20 to 20 |
| Luck and morale | -3 to 3, good ones a roll of 24 | -10 to 10, a roll of 10 |
| Luck helps | the attacker, who does double damage | the target, who takes a third less |
| Rough ground, sand | 125, 150 | 125, 150 |
| Snow, swamp | 150, 175 | 175, 200 |
| Dirt road, best road | 75, 50 | 100, 75 |
| A diagonal step | 1.41 times as much | 1.5 times as much |
| Time for a turn in minutes | 1, 2, 4, 6, 8, 10, 15, 20, 25, 30, none | the same |

- Heroes II lets every creature roll its damage. The ten rolls are a rule of Heroes III.
- The experience in Heroes II begins with 1,000, 2,000 and 3,200, too, and goes on with 4,500.
- **The list of minutes is the only table of the game that is the same in both programs.** Everything else of 20 bytes or
  more that their data have in common belongs to the C library and zlib, or is plain counting.
- The random numbers of Heroes III are those of the C library, `rand() % (max - min + 1) + min`. Heroes IV has the same
  formula and the same generator, 214013 and 2531011, in a class of its own, so that each part can have its own numbers.
  In combat a number belongs to the two creatures and the purpose of the roll.

### Creatures, spells, artifacts

| | In Heroes III | Also in Heroes IV, by name |
| :-- | --: | --: |
| Creatures and war machines | 150 | 47 |
| Spells, those of creatures included | 83 | 45 |
| Artifacts | 144 | 17 |
| Secondary skills | 28 | 10 |

- **No creature kept all its numbers,** and attack and defense never agree. The nearest is the Gold Golem with 50 hit
  points, 8 to 10 damage and 500 gold, now 50, 8 to 12 and 240. A trace is left in two columns: speed is the same for
  15 of the 47, where chance would give 6, and the lowest damage for 9, where chance would give 3.
- **About half of the spells kept their level:** 19 of 39 that have one in both. Most cost a third to a half of what they did.
- The artifacts are the four pieces and the whole of the Statue of Legion, two pieces of the Dragon Father, the Boots of
  Speed and of Levitation, and some medals. The Grail is still the Grail.
- **Everything was numbered anew,** most of it by the alphabet, so no number of an artifact, spell, creature or terrain
  means the same. Only the players kept their order: red, blue, green, orange, purple, teal, now without tan and pink.

### Texts

None of the descriptions came over. Of 5,800 lines of 16 or more letters in Heroes III, about 45 stand in Heroes IV, too, and
all are names or buttons.

## Only the same name

- `modify_spell_damage` looks for elementals and golems in Heroes III, and for resistance in Heroes IV.
- `t_quad` is a group of four corners. `_TQuad` in the editor of Heroes III packs four cells into a byte.
- `t_abstract_file` works like a file of the C library. `TAbstractFile` can only read and write.
- `t_magic_university` is an object on the map. In Heroes III it is a list of four skills.
- `get_terrain_cost`, `add_army`, `add_item`, `get_visibility`, `mark_enemy`, `place_obstacle`, `draw_road`.
- Windows with the same task: the castle, blacksmith, mage guild, thieves' guild, puzzle map, quest log and spell book.
  The windows of Heroes IV rest on classes of its own.
- `format_string` does the same in both, but the text may be twice as long and is cut where Heroes III wrote past the end.

## What is new

| | Heroes III | Heroes IV |
| :-- | :-- | :-- |
| Archives | LOD: a table at the front, names of 16 letters | H4R: a table at the end, long names with folder and date |
| Pictures | DEF, PCX, FNT | layers in H4D files, one format for each use |
| Maps, campaigns | H3M, H3C | H4C for both |
| Compression | zlib 1.1.3 | the same library |

The names in the code show where the new program began. In the game of Heroes III three hands can be seen: old names in the
style of Heroes II (`GetArmySizeName`), a `T` in front of a class, and the style `type_AI_player` with `do_best_purchase`.
The third is found in the computer player, the random map generator and the events. Heroes IV is written in that
third style from one end to the other, with `t_` in place of `type_`. The credits fit: Gus Smedstad, lead programmer of
Armageddon's Blade, was lead programmer of Heroes IV, and David Richey, lead programmer of The Shadow of Death, was one of
its programmers. Who wrote which file is not known.

## Not settled

- **Whether the five pieces were copied or typed anew with the old text at hand.** The result is the same.
- **`t_diff`.** Whether the class of the debug build got its contents later, or was replaced, cannot be seen.
- **Combat.** The two ways of finding a path, and the drawing of combat, were compared by name and by likeness, not read
  as a whole.
- **Small functions.** A getter of one line looks the same in any two games. None is counted here.

## How it was compared

1. All names that the original programs prove were compared, whatever their spelling: `GetArmySizeName` and
   `get_army_size_name` count as one.
2. Every body was compared with every other by its calls, numbers, texts and runs of six tokens, the rare ones counting
   more: Heroes IV with the game and the editors of Heroes III, and with Heroes II. The best matches were read. Against
   Heroes II only patterns came out that any program has. This measure is no proof of absence: it missed diff.cpp, which
   only the common name of the file showed.
3. The data of the two programs were searched for equal runs of bytes, their texts and tables for equal lines.
