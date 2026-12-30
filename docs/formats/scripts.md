# Scripts

[File formats](README.md) | [Maps and campaigns](maps.md) | [Saved games](saved-games.md) | [Tables and texts](tables.md)

What an event or a quest of a map does. A script is a tree: each part is a word (a text, `uint16` length and letters, whose
case does not matter), then its arguments, which can be further parts. In front of the tree stands an `uint16` version.

    02 00  03 00 "seq"  02 00            two actions follow
             0A 00 "take_creature"  ...  their arguments follow the word
             09 00 "rem_event"

The game makes an object for each part: `t_abstract_script_action::reconstruct_from_map` 0x004109A0 finds the class of an
action by its word, 0x00411800 that of a condition, 0x00411230 that of a number, and `read_from_map` of the class reads the
arguments. The words are registered at 0x0081BB00, 0x008286B0 and 0x00828000. The game crashes on a word that it does not
know. [Saved games](saved-games.md) hold the same trees in another form.

The game's files have only version 2. Before version 2 no script could name the player whose turn it is, and the numbers
of the other army's player and of the colors were one lower; before version 1 a `text` had no actions of its own.

## The tree in bytes

A continuous event of the map "Cross Island" counts the players who are out:

    if (is_eliminated(blue)) { set_num($Deaths, $Deaths + 1) rem_event }

It has 110 bytes. A part stands further to the right here than the one that it belongs to:

```text
   +0   00 00                                           version of the event
   +2   02 00                                           version of the script
   +4   03 00 "seq"   01 00                             one action follows
  +11     02 00 "if"                                    a condition and two actions follow
  +15       0D 00 "is_eliminated"   04                  blue
  +31       03 00 "seq"   02 00                         if it is true: two actions
  +38         07 00 "set_num"   06 00 "Deaths"          a number follows
  +55           01 00 "+"                               two numbers follow
  +58             03 00 "var"   06 00 "Deaths"
  +71             03 00 "lit"   01 00 00 00
  +80         09 00 "rem_event"
  +91       03 00 "seq"   00 00                         if it is false: nothing
  +98   0A 00 "blue death"                              name of the event
 +110

 seq --- if -+- is_eliminated blue
             +- seq -+- set_num "Deaths" --- + -+- var "Deaths"
             |       |                          +- lit 1
             |       +- rem_event
             +- seq (empty)
```

There are no lengths of parts and no end marks. The reader has to know the arguments of every word, so nobody can skip a word that is
not known.

### The arguments of each word

In brackets the size in bytes, `text` for an `uint16` length and letters. `action`, `condition` and `number` are further parts, and
`n(2)` says how many of them follow. The classes are in the files `script_*.cpp`, such as
[script_creature_action.cpp](../../src/game/script_creature_action.cpp).

```text
 actions
   seq                                      n(2)  n x action
   if                                       condition  action  action
   ask                                      text  action  action
   text                                     text  from version 1: n(2)  n x action
   combat                                   army(1)  stacks as in a map  action  action
   set_num, set_bool                        text  number or condition
   gosub, detonate                          text
   win, lose, disable_vc, enable_vc,        player(1)
     clear_vc_text, clear_lc_text, clear_v_msg, clear_l_msg
   set_vc_text, set_lc_text,                player(1)  text
     set_v_msg, set_l_msg
   give_material, take_material             player(1)  7 x amount(4)
   give_creature, take_creature             army(1)  creature(2)  number(2)
   give_artifact, rem_artifact              stack(1)  n(2)  n x artifact as in a map
   inc_exp                                  hero(1)  by(4)
   inc_level                                hero(1)  by(1)
   inc_mana, dec_mana                       hero(1)  by(2)
   inc_ or dec_ with damage, max_hp,        hero(1)  by(2)  lasting(1)
     max_mana, speed
   inc_skill                                hero(1)  by(1)  skill(1)
   give_skill                               hero(1)  skill(1)  mastery(1)
   give_spell                               hero(1)  spell(2)
   inc_luck, dec_luck, inc_morale, ...      stack(1)  by(1)
   inc_move                                 army(1)  by(1)
   inc_pop, dec_pop                         dwelling(1)  by(2)
   change_owner                             color(1), 6 for nobody
   build                                    building(1)
   rem_event, rem_this, no_op               nothing

 conditions
   true, false                              nothing
   var, is_dead, is_imprisoned              text
   not                                      condition
   and, or                                  condition  condition
   ==, >=, >, <, <=                         number  number
   has_hero                                 army(1)  text
   has_alignment                            army(1)  kind of town(1)
   has_artifact                             0(1) stack(1)  or  1(1) player(1),  then artifact as in a map
   give_skill?                              hero(1)  skill(1)  mastery(1)
   is_human, is_computer, is_eliminated     player(1)
   is_color                                 player(1)  color(1), 6 for nobody
   is_alignment                             player(1)  kind of town(1)
   owns_hero, owns_town                     player(1)  text

 numbers
   lit                                      value(4)
   var                                      text
   +, -, *, /, %                            number  number
   neg                                      number
   rand                                     from(4)  to(4)
   day, dow, week, wom, month               nothing
   creatures                                army(1)  creature(2)
   total_creatures, total_heroes            army(1)
   exp_level                                hero(1)
   mastery                                  hero(1)  skill(1)
   materials                                player(1)  material(1)
   player                                   player(1)
```

Whom an argument means, [script_target_type.h](../../include/game/script_target_type.h):

```text
 army     0 this army       1 garrison                        2 the opposing army
 stack    0 this hero       1 this army                       2 garrison          3 the opposing army
 hero     0 this hero       1 this army, any hero             2 garrison, any     3 the opposing army, any
                            4 this army, the strongest hero   5 garrison          6 the opposing army
                            7 this army, the weakest hero     8 garrison          9 the opposing army
 player   0 owner           1 current     2 opposing     3 red   4 blue   5 green   6 orange   7 purple   8 teal
          before version 2:
          0 owner                         1 opposing     2 red   3 blue   4 green   5 orange   6 purple   7 teal
```

### The same tree in a saved game

A saved game has the words, too, but not the order and the sizes of the map: whatever names something has 4 bytes, an artifact is
written with all that it does, and where there are two actions they come first.

```text
                    in a map                                    in a saved game
 if                 condition  action  action                   action  action  condition
 ask                text  action  action                        action  action  text
 combat             army(1)  stacks  action  action             action  action  army(4)  stacks
 text               text  n(2)  n x action                      n(2)  n x action  text
 give_creature      army(1)  creature(2)  number(2)             army(4)  creature(4)  number(2)
 inc_damage         hero(1)  by(2)  lasting(1)                  hero(4)  by(2)  by(1)  lasting(1)
```

The version in front of the scripts of an object is 6 there, and it holds for all of them. It has nothing to do with the 2 of the maps.

## The text form

[map-scripts](../../map-scripts/README.md) has the scripts of the game's own maps as text, one folder for each map. Where a
player reads something, it has only the length: `<text, 312 letters>`.

A text has one block for each event or quest. `at` says where its bytes lie: in which map of the campaign, and at which
offset of the unpacked map. The other lines are the event:

    # object 1862, seers_hut, row 86, column 79, level 0

    at 0 0x0002276a
    quest "Name"
        log "The line in the list of quests."
        proposal "Shown at the first visit."
        progress "Shown until it is fulfilled."
        triggered {}
        condition creatures(this_army, peasant) >= 10 and not $done
        question "Hand them over?"
        completion {
            take_creature(this_army, peasant, 10)
            if (day > 28) give_material(owner, gold 500) else {
                give_artifact(this_army, potion_of_healing)
                gosub("Late reward")
            }
        }
        completed "Shown after that."

    at 0 0x00000425
    timed "Name" day 8 every 7 for red blue humans
        message "Shown with the gifts."
        gives gold 500 wood 5
    rem_event

- An event begins with its sort: `timed`, `triggerable`, `continuous`, `placed`, or for the ones that every army, town, mine and
  garrison has, `begin_combat`, `lose_combat`, `win_combat` and `entered`.
- Words of actions, conditions and numbers are those of the file. So are the names of creatures, artifacts, skills, spells,
  colors, materials and kinds of towns, which come from the tables of the game with `_` for blanks. Targets have the names that
  the campaign editor gives to its texts. The words for buildings are those of the game but for dwellings and libraries.
- `seq` is `{ ... }`; `lit` is the number; `var` is `$name`. Operators bind from the weakest to the strongest: `or`, `and`,
  comparisons, `+ -`, `* / %`. Chains of `and` and `or` nest to the right, those of numbers to the left.
- What is usual is left out: an empty `else`, version 2, amounts of 0, an empty message.
- `#` begins a comment. A `?` stands for something that no map of the game has and the text cannot say.

## From a map to a text and back

`homm4-oracle` writes scripts as text and turns the text into the same bytes again:

    homm4-oracle scripts maps/Name.h4c > name.txt                a campaign outside the archives
    homm4-oracle scripts DATA/x2.h4r NAME > name.txt              a member `game_maps`
    homm4-oracle compile name.txt New.h4c maps/Name.h4c           the campaign with the scripts of the text
    homm4-oracle scripts --check DATA maps                        every script there and back

`scripts --without-texts` leaves only the lengths of what the player reads, as in `map-scripts/`.

The first lines of `tools/homm4-map/src/print.rs` have the whole form. A text for some of the events is enough to build a
campaign; the others stay as they are.

Checked on 25 December 2026: 130 campaigns with 208 maps, 83,810 events and quests with 84,135 scripts. All of them give the
same bytes. A campaign built from its own text is the same file again, byte for byte, in all 130: `compile` packs the maps
[as the game does](archives.md).

## Words

The numbers are how often a word is used and in how many maps. They leave out the six campaigns of `heroes4.h4r` that
`updates.h4r` replaces: 176 maps with 70,853 scripts, of which 1,710 in 145 maps do something.

*player*: the owner, the one whose turn it is, the one of the other army, or a color. *hero*, *stack* and *army*: the hero
with the event, this army, the garrison or the other army; a hero of an army can be any, the strongest or the weakest.

Which of these somebody is depends on the event: see [What an event knows](#what-an-event-knows).

### Actions

| word | arguments | used / maps | what happens |
|---|---|---:|---|
| `seq` | actions | 70,866 / 176 | one after the other |
| `rem_event` | | 631 / 94 | the event does not happen again |
| `if` | condition, action, action | 609 / 97 | the first or the second action |
| `text` | text, actions | 583 / 103 | shows a text, with the gifts of the actions |
| `give_creature`, `take_creature` | army, creature, number | 468 / 74, 39 / 20 | |
| `inc_exp`, `inc_level` | hero, number | 184 / 6, 106 / 19 | experience, levels |
| `win`, `lose` | player | 150 / 94, 138 / 60 | |
| `set_num`, `set_bool` | variable, number or condition | 144 / 27, 77 / 31 | a variable that was never set is 0 or false |
| `gosub` | text | 120 / 36 | the triggerable events of this name happen |
| `detonate` | text | 107 / 43 | removes the objects under the markers of this name |
| `give_material`, `take_material` | player, amounts | 79 / 30, 57 / 34 | |
| `give_artifact`, `rem_artifact` | stack, artifacts | 70 / 45, 35 / 28 | |
| `change_owner` | color or nobody | 55 / 21 | of the army or place with the event; [not everywhere](#what-an-event-knows) |
| `no_op` | | 50 / 22 | nothing |
| `rem_this` | | 33 / 14 | the place that an army visits goes away |
| `set_vc_text`, `set_lc_text`, `set_v_msg`, `set_l_msg` | player, text | 29 / 14, 16 / 14, 6 / 6, 5 / 5 | words for how to win or lose, and those shown then |
| `clear_vc_text`, `clear_lc_text`, `clear_v_msg`, `clear_l_msg` | player | 3 / 3, 3 / 3, 0, 0 | take them back |
| `combat` | army, creatures, action, action | 27 / 17 | the creatures attack the army |
| `disable_vc`, `enable_vc` | player | 24 / 18, 18 / 8 | whether the last player left, or the owner of all towns, wins; for all players, whoever is named |
| `build` | building | 16 / 8 | in the town with the event |
| `inc_morale`, `dec_morale`, `inc_luck`, `dec_luck` | stack, number | 13 / 3, 11 / 3, 1 / 1, 0 | |
| `give_skill` | hero, skill, mastery | 8 / 5 | |
| `inc_skill` | hero, number, skill | 2 / 2 | |
| `inc_damage`, `inc_max_hp`, `inc_max_mana`, `inc_speed` | hero, number, lasting | 7 / 2, 5 / 2, 1 / 1, 0 | the editor calls the first two attack and defense |
| `dec_damage`, `dec_max_hp`, `dec_max_mana`, `dec_speed` | hero, number, lasting | 0, 0, 0, 1 / 1 | |
| `ask` | text, action, action | 2 / 2 | the action for yes or the one for no |
| `inc_mana`, `dec_mana`, `inc_move`, `inc_pop`, `dec_pop`, `give_spell` | | 0 | spell points, movement, creatures to hire, a spell |

### Conditions

| word | arguments | used / maps |
|---|---|---:|
| `and`, `or`, `not` | conditions | 369 / 78, 72 / 18, 27 / 17 |
| `==`, `>=`, `>`, `<`, `<=` | numbers | 157 / 32, 152 / 50, 165 / 5, 18 / 4, 8 / 5 |
| `var`, also a number | variable | 290 / 47 |
| `true`, `false` | | 66 / 31, 39 / 18 |
| `has_hero` | army, name | 192 / 53 |
| `is_dead`, `is_imprisoned` | name of a hero | 40 / 16, 48 / 15 |
| `has_artifact` | player or stack, artifact | 120 / 49 |
| `is_color` | player, color | 149 / 38 |
| `is_eliminated`, `is_human`, `is_computer` | player | 119 / 33, 53 / 15, 11 / 9 |
| `owns_town`, `owns_hero` | player, name | 76 / 27, 18 / 14 |
| `is_alignment` | player, kind of town | 2 / 1 |
| `has_alignment` | army, kind of town | 0 |
| `give_skill?` | hero, skill, mastery | 0 |

### Numbers

| word | arguments | used / maps |
|---|---|---:|
| `lit` | `int32` | 581 / 66 |
| `materials` | player, material | 96 / 34 |
| `exp_level`, `mastery` | hero; hero, skill | 79 / 6, 7 / 2 |
| `+`, `-`, `%`, `*`, `/`, `neg` | numbers | 64 / 20, 18 / 4, 1 / 1, 0, 0, 0 |
| `rand` | two numbers | 58 / 3 |
| `creatures`, `total_creatures`, `total_heroes` | army, creature; army; army | 57 / 25, 10 / 7, 7 / 7 |
| `day`, `dow`, `week`, `wom`, `month` | | 47 / 12, 41 / 3, 17 / 1, 0, 6 / 3 |
| `player` | player | 12 / 6 |

## What an event knows

A script can speak of the *owner*, the *opposing* player, *this army*, the *garrison* and the *opposing army*. The campaign
editor offers for each event those that it takes to be known there. The game does not look at that list. It hands every
script what it has, and somebody whom it has not is nobody: an action for nobody does nothing, a condition about nobody
is false, and a number is 0. Only `is_color(..., gray)` is true. What a maker of maps would not expect stands in **bold**.

| event | *owner* | *opposing* | *this army* | *garrison* | `change_owner` |
|---|---|---|---|---|---|
| map: timed, triggerable, continuous | not offered | not offered | not offered | not offered | not offered |
| map: placed; quests: all scripts | not offered | not offered | the visitor | not offered | not offered |
| army: Begin, Defeated, Victorious | of the army | of the other army | the army | not offered | the army |
| army: timed, triggerable, continuous | of the army | not offered | the army | not offered | the army |
| hero: Begin, Defeated, Victorious | of the army | of the other army | the hero's army | not offered | not offered |
| hero: timed, triggerable, continuous | of the army | not offered | the hero's army | not offered | not offered |
| town: Attacked, Victorious | of the town | of the attacker | not offered | yes | the town |
| town: Captured | **the new owner** | the new owner, too | not offered | yes, beaten | the town |
| town: Entered | of the town | not offered | the visitor | yes | the town |
| town: timed, triggerable, continuous | of the town | not offered | not offered | yes | the town |
| mine, garrison: Attacked, Victorious | of the place | of the attacker | not offered | yes | **does nothing** |
| mine, garrison: Captured | **the old owner** | the new owner | not offered | yes, beaten | **does nothing** |
| mine, garrison: Entered | **before the change** | not offered | the visitor | yes | **does nothing** |
| mine, garrison: timed, triggerable, continuous | of the place | not offered | not offered | yes | the place |
| abandoned mine: all | **nobody** | as for a mine | as for a mine | yes | **does nothing** |
| dwelling, windmill, shipyard, lighthouse, the places with materials each week: triggerable | **nobody** | not offered | not offered | not offered | the place |

The player whose turn it is (*current*) is offered in placed events, in quests, in the events of the map, and for dwellings
and the like; the game knows that one everywhere, and the colors, too. A side that nobody plays, such as monsters, is nobody.
The *opposing army* is offered and known where the *opposing* player is.

What follows from that, and what else the editor does not say:

- **Captured is not the same for a town and for a mine.** A town changes hands first and then runs the event; a mine or a
  garrison runs it first (0x00896830, 0x0079CDF0, 0x00442710). So *owner* and the filter "Only run if owner is" mean the new
  owner in a town and the old one elsewhere. `win(owner)` in Captured is right in a town; for a mine it has to be
  `win(opposing)`. The one who has lost a town cannot be named in its script, except by a color.
- **Entered** runs in a town only for an army of the owner or an ally, and not for the one that has just taken it. A mine
  and a garrison run it for everybody who comes in, also for the one who is about to take the place, and then with the old
  owner. A garrison that was beaten in a combat does not run it. A mine wants a living hero in the army.
- **The owner of a dwelling** is nobody for the script: `give_material(owner, ...)` gives nothing, and `is_color(owner, gray)` is always
  true (0x0082FF50, 0x00830ED0, 0x00831220). The filter of the event does know the owner, so an event of the same name for each
  color does it.
- **An abandoned mine has no owner** before it is taken. Then it is another object, a mine, which gets the events.
- **Timed events** of a place, an army or a hero run at the beginning of the owner's turn. So they never run for nobody,
  though the filter offers that (0x007D5750, 0x00426FB0, 0x0089CE10, 0x00524AC0). Triggerable and continuous events do.
- **The message and the materials of an event** go to the player whose turn it is, not to the owner. So the message of
  "Attacked" of a town is read by the attacker, and a computer player gets the materials but reads nothing. `text` is shown to
  the player at the screen, if it is that one's turn. `ask` shows its question also in the turn of a computer player, and the
  person at the screen answers it.
- **The events of an army belong to the army, not to its heroes.** When a hero changes to another army, they stay behind. They
  are gone when the army is empty, or goes into a town, a mine, a garrison or a sanctuary. What concerns a hero, "Defeated" above
  all, has to be an event of the hero. Two maps of the Life campaign have this error, see
  [Errors that one can meet](../research/bugs.md#maps-and-campaigns).
- **The events of a hero sleep in a mine, a garrison and a sanctuary**: the timed, triggerable and continuous ones run only for a hero
  in an army or a town. The ones about combats always run.

The editor has 16 lists of what it offers, and the game still has them, too, though it never asks: `t_script_context` in
`include/game/script_context_type.h`, with the tables in `script_target_type.cpp`, `script_action_type.cpp` and
`script_expression_type.cpp`. They are the same in both programs. What the game hands over is written in `script_context.h` and in the
functions that run the events.

## What the game does otherwise than the words say

- `combat` goes on with its second action, "if defeated" in the editor, whoever wins: `t_script_combat::do_action` 0x00824330 always returns false. 17 of
  the 27 have something in the first one. For two Pandora's boxes, one in the Chaos campaign and one in "The Ultimate Mug of
  Ale", that is the treasure, which nobody ever gets. Three maps have the victory in the second one, as if their
  makers had known.
- `player` is 0 for everybody (0x00826190). Quests that want the player who killed a monster take anyone after that: their
  variable is -1 from the first day on, and 0 when the monster is dead.
- `disable_vc` and `enable_vc` write one switch of the map, whichever player they name (0x00837A70, 0x00837A80).
- `/` and `%` give the number behind them, or 1 where the true result is 0; `neg` gives 1 for 0 and 0 for all others
  (0x0081FBE0, 0x0081FC00, 0x0081FC20). The only use, `dow % 2 == 0`, is therefore never true.

All of these are the same in the first release, in 2.2 and in Complete 3.0, by the instructions of the three programs. What
players notice of them is in [Errors that one can meet](../research/bugs.md#maps-and-campaigns).

## What can never run

Found by comparing names, over the same 176 maps:

- 12 placed events whose name no place on the map has, and 7 names of places without an event. Nine of the events are
  pages of the story: four in three maps of the Order campaign, one in the last map of Nature, and two each in
  "Thunderflash Mountains" and "Final Showdown" of The Gathering Storm.
- 46 triggerable events that no `gosub` calls: 24 in the two contest maps "Black Jack" and "Who First", and ten texts for
  winning and losing in "Last Man Standing" of Winds of War.
- 9 `gosub` to a name that no event has, 8 of them in "The Middle"; 2 `detonate` without a marker.
- 7 variables that are set and never read; one, `Phoenix` in "Internal Conflict", that is read and never set, so its staff is
  never given.
- 27 quests whose condition is `false`: 18 do nothing, some of them empty houses; the other 9 use only the script of the visit.
