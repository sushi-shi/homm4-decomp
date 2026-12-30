# Sounds, music and films

[File formats](README.md) | [Archives](archives.md) | [Creatures and heroes](actors.md) | [Settings](settings.md)

The game has one format of its own for everything one hears, a small header in front of the samples or of an MP3 stream.
Music is nothing else: `music.h4r` has members of the kind `sound`. Films are Bink files without anything around them.

```text
sound, samples   less than 102,400 bytes -> memory --+
                 more -> archive --------------------+--> DirectSound
sound, MP3       archive -> Miles (Mp3dec.asi) ------+        ^
                                                              |
bink             its place in the archive -> binkw32.dll -----+ sound of the film
                                                  |
                                                  +--> pixels of 16 bits
```

All numbers are little-endian.

## `sound`

[`t_sound_cache_data::do_read`](../../src/game/sound_cache.cpp) reads the first byte and
[`t_sound_header::read`](../../src/game/sound.cpp) the 14 behind it.

```text
offset  bytes
   0      1    kind: 0 samples as they are, anything else an MP3 stream
   1      2    version, 0; the game refuses any other
   3      1    bits of a sample: 8 or 16
   4      1    channels: 1 or 2
   5      4    samples in a second, of each channel
   9      4    size: bytes of all samples; of an MP3, after unpacking
  13      2    1, which nobody asks for

samples                          MP3
  15   size    samples             15      4    length of the stream
                                   19  length   MP3 stream
```

What the number at 13 means is not known. All sounds have 1 there but `sound.castle.chaos.die`, which has 3.

A sample of 8 bits goes from 0 to 255 with silence at 128, one of 16 bits from -32,768 to 32,767 with silence at 0. With
two channels the left sample stands in front of the right one. DirectSound gets the bytes in this form, so a WAV file is
made by writing its own header in front of them. Behind offset 19 of the other kind stands a plain MP3 file.

```text
sound.miscellaneous.button       3,342 bytes = 15 + 3,327
  00  00 00  08  01  22 56 00 00  FF 0C 00 00  01 00   80 80 7F 7F ...
  |     |    |   |      22,050       3,327       1     samples: 3,327 / 22,050 = 0.15 seconds
  |     |    8   1 channel
  |     version
  samples

sound.combat.lose              113,443 bytes = 19 + 113,424
  01  00 00  10  02  44 AC 00 00  00 20 13 00  01 00   10 BB 01 00   FF FB 90 44 ...
  MP3        16  2      44,100     1,253,376     1       113,424     first frame of the MP3

             1,253,376 / (44,100 * 2 channels * 2 bytes) = 7.1 seconds
```

The files have only these sorts:

| Members | Kind | Bits | Channels | Samples in a second |
| ---: | --- | ---: | ---: | ---: |
| 770 | samples | 16 | 1 | 22,050 |
| 115 | samples | 8 | 1 | 22,050 |
| 32 | samples | 16 | 2 | 44,100 |
| 144 | MP3 | 16 | 2 | 44,100 |

### How a sound is played

[`t_sound_player`](../../src/game/sound.cpp) has a buffer for four seconds. A sound that fits is copied into it at once.
For a longer one a thread fills one half of the buffer while the other half plays, and looks four times in a second how
far it has come.

```text
buffer    |<------ 2 seconds ------>|<------ 2 seconds ------>|
                 is played                 is filled             then the other way round

size      samples in a second * channels * bits / 8 * 4         22,050 * 1 * 2 * 4 = 176,400 bytes
```

- A sound of 102,400 bytes or more stays in the archive. Each time it is played, the game unpacks the member again from
  its first byte.
- An MP3 always stays there. [`t_mp3_stream`](../../src/game/mp3_stream.cpp) asks the library for a decoder of layer 3 and
  tells it the bits, the channels and the samples in a second of the header, not those of the stream.
- The end comes after `size` bytes. With a `size` that is too small the end of the sound is missing. The length at offset
  15 is read and then forgotten, so only the end of the member stops the decoder.
- Behind the last sample the rest of the half gets the byte 0. For 16 bits that is silence, for 8 bits it is the lowest
  value. Seven sounds with 8 bits are longer than four seconds.
- A sound that is repeated, as all music is, starts again behind its last sample without a gap.

### Names

| Name | What it is |
| --- | --- |
| `sound.CREATURE.ACTION` | a creature in combat, [actions](actors.md#actions) as in its model; `melee` also stands in for `melee_up`, `melee_down` |
| `sound.hero.TOWN_WEAPON_SEX.ACTION` | the same for heroes, as `hero.life_archer_male.ranged` |
| `sound.terrain.TERRAIN` | music on the map, for the nine basic terrains |
| `sound.town.TOWN` | music in a town |
| `sound.combat.music.1` to `.6` | music in combat |
| `sound.Voice_Over.*` | the voices of campaigns, which a [map](maps.md) names |

## Films

A `bink` member is a whole Bink file and stands in its archive unpacked, method 1 of [the directory](archives.md). That
must be so: the game does not read it. [`t_bink_wrapper::open_bink_stream`](../../src/game/bink_wrapper.cpp) opens the
archive, goes to the place of the member and gives the open file to `BinkOpen`.

```text
movies.h4r
+-----------+-----------------+-----------------+----
| directory | bink.3do_logo   | bink. ...       |
+-----------+-----------------+-----------------+----
            ^
            offset of the member: here the library begins to read. The header of the film says how long it is.
```

The library's own header explains the first 44 bytes. In `bink.3do_logo`:

```text
offset  bytes
   0    42 49 4B 69    "BIKi"
   4    30 CD 0A 00    707,888: size of the file, less 8
   8    51 00 00 00    81 pictures
  12    84 50 00 00    20,612: bytes of the largest picture
  16    51 00 00 00    81 again
  20    80 02 00 00    640 wide
  24    E0 01 00 00    480 high
  28    50 C3 00 00    50,000  \  50,000 / 3,333 = 15 pictures in a second:
  32    05 0D 00 00     3,333  /  the film takes 5.4 seconds
  36    00 00 00 00    flags
  40    01 00 00 00    1 sound track
```

- The library unpacks each picture into a bitmap of 16 bits a pixel, in the order of the colors that the screen has.
- Many films come in pairs, such as `win_battle_intro` and `win_battle_loop`.
  [`t_bink_window`](../../src/game/bink_window.cpp) plays the first once and then the second until the window is closed.
- A film that is played once ends two pictures early. The game counts from 0, the library from 1.
- The introduction can have several sound tracks. The text `intro movie sound track` in [the tables](tables.md#strings) is
  the number of the one to play.
- The volume is that of the music.

`lose_siege_*` and `lose_town_*` are only other names for `defend_town_*` and `capture_town_*`.
