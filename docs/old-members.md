# What the archives still remember

[Source guide](README.md) | [Archives](formats/archives.md) | [Cheats, hidden things and cut features](cut-features.md)

The game changes an archive `.h4r` without clearing the old bytes: a new version of a file in it goes where there is room, and the
old one stays until something is written over it. So four archives of Complete 3.0 still hold older texts, sounds and pictures that
no version of the game shows any more.

## The short version

- **The Catapult had a "Large Area Attack" and "No Ranged Penalties".** Now these are "Greek Fire" and "Siege Capable".
- **The Megadragon was a "mega dragon"**, in two words.
- **The Dark Champion lost its voice.** A sound for its spell was put in and taken out again before the next sounds came, and
  nothing took its place: when it casts Terror, the game finds no sound for it.
- **The Gargantuan struck twice in one sound**, for two seconds. Then it got a shorter blow, and a shot of its own.
- **Fifteen winners of a map contest** came into the credits on 8 January 2003, the last change in these archives.
  Nobody was taken out.
- **The years changed.** In December 2002 the copyright went from 2002 to 2003, in four texts.

## Texts

| Text | Older version | In Complete |
| --- | --- | --- |
| ability `large_area_effect`, name | "Large Area Attack" | "Greek Fire" |
| the same, help | "... hostile near the target." | "... hostile near the target, with deadly fire." |
| ability `no_ranged_penalties`, name | "No Ranged Penalties" | "Siege Capable" |
| Catapult, list of its abilities | "No Range Penalty, No Obstacle Penalty, Mechanical, Large Area Fire Attack" | "Ranged, Siege Capable, Mechanical, Greek Fire" |
| Megadragon, name and description | "mega dragon" | "megadragon" |
| copyright of the game, of each add-on and of the campaign editor | 2002 | 2003 |

- **Only words changed.** The numbers of the creatures are the same in the older `table.creatures`, for the Catapult and the
  Megadragon too, and so are all other rows.
- The older `strings.Text` differs from the present one only in three of these years and in one "©" that was added.
- **The film of Winds of War** had no text for its voices yet; the row "WoW Intro Movie" was empty. The present text introduces
  Mongo, Mysterio, Erutan Revol, Baron Von Tarkin and Spazz Maticus.
- **The campaign editor** could not change the help texts in the window for a player's position yet: three labels are missing,
  among them "&Customize help strings".
- **`table.Interface` of 28 August 2002** did not know maps of Winds of War. Two rows describe them now in the list of maps.

## The credits

The credits of 19 December 2002 and those of 8 January 2003 differ in one block: behind "Testing Redwood City" there are
now the "Map Contest Winners" with 15 names. All other names, and their order, are the same.

## Sounds

Three sounds of The Gathering Storm are left in `storm.h4r`. No archive of Complete has them in this form.

| Sound | Older version | In Complete |
| --- | --- | --- |
| `Evil Sorceress.Flinch` | 0.85 s, 24 bits, two channels | 0.80 s, 16 bits, one channel |
| `gargantuan.Melee` | 1.93 s, two channels, two blows | 1.33 s, one channel, one blow |
| `dark champion.Cast_Spell` | 1.55 s, 24 bits, two channels; the second half is left | none |

- The voices of four new creatures came into the archive with files of one moment, 9 September 2002, 04:32:55: Dark Champion,
  Evil Sorceress, Gargantuan and Goblin Knight. The files with the changes are of 04:57 and 05:13 on the same day.
- Two of the three had 24 bits, and no sound of the game has that now: all others have 8 or 16. It is likely that they did not
  sound right in the game and were replaced for that. That is a guess.
- **The Dark Champion** casts Terror and has a movement for it, `actor_sequence.Dark Champion.combat.spellcast`. The game asks for
  the sound `dark champion.cast_spell`, `get_sound`, and plays none if there is none. Read in the code, not
  heard in the game.
- `gargantuan.Ranged` did not exist before; it came with the shorter blow.

## Pictures

`layers.icons.map_type` of 3 September 2002 has four pictures, for maps of the first game and of The Gathering Storm, each also
with flags for several players. The two for Winds of War are missing.
