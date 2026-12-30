# Messages of the network game

[File formats](README.md) | [Saved games](saved-games.md) | [Scripts](scripts.md)

What the computers of a network game send each other. The game leaves the connection itself to DirectPlay 8: finding
games, joining, passwords of games, names of players, and who the host is. This page begins at the bytes that the game
hands to it.

All numbers are little-endian and stand directly behind each other. `string16` is a `u16` length and its bytes; `flag` is
one byte, 0 or 1. Whole things of the game (heroes, armies, artifacts, creatures) have the form that they have in [a saved
game](saved-games.md). A color is the number of a player, 0 red to 5 teal. The names of the messages are ours, [the
numbers](../../include/game/network_message.h) are those of the game.

## From a message to packets

A message is an `int` with its number, and its fields. [The connection](../../src/game/network_peer.cpp) always packs it
with zlib, and sends it in one of two ways. The first byte tells which:

```text
in one piece        0:u8   unpacked size:i32   zlib data
in pieces, first    1:u8   packed size:u32   unpacked size:i32   zlib data, up to the payload
           others   1:u8   zlib data, up to the payload
```

```text
 message    | number:i32 | fields ...                          |     what the game writes and reads
                              |
                              |  zlib, its best packing
                              v
 stream     | 78 DA ...                                        |
              |                      |                   |
              v                      v                   v
 packets    | 1 | size | size | payload |   | 1 | payload |   | 1 | what is left |
             <----- 9 ------->               1                 1                      bytes in front

 "Hello" in the setup, in pieces, and in the running game, in one piece
 message     06 00 00 00   05 00 "Hello"         11 bytes       06 00 00 00   05 00 "Hello"   00       12 bytes
 packet      01   13 00 00 00   0B 00 00 00                     00   0C 00 00 00
             78 DA 63 63 60 60 60 65 F0 48                      78 DA 63 63 60 60 60 65 F0 48
             CD C9 C9 07 00 05 F7 02 00          28 bytes       CD C9 C9 67 00 00 07 F7 02 00          25 bytes
```

A map that is packed to 1,000 bytes needs three packets with a payload of 450: 9 + 450, 1 + 450 and 1 + 100 bytes.

Only the chat of the running game goes in one piece, with high priority. Everything else goes in pieces. The payload is
450 bytes in a game over TCP/IP and 65,536 in one over IPX, and 5,120 until one of the two is set. It is not sent along:
the receiver cuts by its own number, so both sides must have the same. Each sender can have one unfinished message at a
receiver.

All packets are guaranteed and arrive in order. The number 0 as the target means everybody else. If DirectPlay refuses a
packet, the sender sees "Debug : Transmission Error". The log files `net_send.log` and `net_receive.log` can be switched
on.

```text
DirectPlay's thread          list          main loop, every 20 ms
  packets -> message  ----> | | | | ---->  one message, to each listener in turn, the newest listener first,
                                           until one of them takes it
```

While a message is handled, no other one is. A window that is opened in the middle of it must therefore not wait for an
answer. [The map](../../src/game/adventure_frame.cpp) takes nearly everything and keeps it in lists, one for each sender.
It handles the messages of the computer whose turn it is, and those of the connection before them. It waits while a
playback runs or a combat goes on. [The combat](../../src/game/combat_window.cpp) keeps a list too, and takes from it what
fits its state.

## Looking for a game

The search is DirectPlay's. The answer of a host has its session name, whether it needs a password, how many players are
there and fit in, and these data of the game (`t_network_application_data`):

```text
difficulty of the map:i32   started:flag   password:flag   pad[2]   expansion:i32   name of the map\0   description\0
```

A guest can join while the host is in the setup. After that the host refuses, and marks the game as started, so that the
lists of others leave it out. If the host goes, DirectPlay makes another computer the host. That one never lets anybody
in.

## What the connection reports

These come from DirectPlay, not from another computer. They have no header and go through the same list.

| | Message | Fields | What the game does |
|---:|---|---|---|
| 0 | connected | result:i32 | the main menu opens the setup, or says why not |
| 1 | disconnected | reason:i32 | menu and setup close their windows; the map puts it into a list, see below |
| 2 | player joined | player:u32 | the host sends the setup (13) to that player |
| 3 | player left | player:u32, reason:u32 | each listener that waits for that player stops waiting; nobody reads the reason |
| 4 | host found | | the list of games is renewed |
| 5 | search finished | | nobody reads it |

`player` is DirectPlay's number of a computer (DPNID), not a color.

## The setup

`line` is a line of [the window](../../src/game/dialog_network_setup.cpp), counted from 0. The host decides who sits
where: a guest asks (19), and all learn the result (15). Everything else is told by the one who changes it.

```text
guest                       host                       other guests
  |---- joins ---------------->|                            |
  |<--- 13 setup --------------|                            |
  |---- 19 position request -->|                            |
  |<--- 15 position -----------|--- 15 position ----------->|
  |---- 17 alignment, 16 ready, 23 name, 6 chat ---- to all |
  |<--- 14, 18, 20, 21 --------|--- 14, 18, 20, 21 -------->|
  |<--- 22 begin game ---------|--- 22 begin game --------->|
  |<--- 24 to 29, passwords -->|                            |
  |<--- 7 map -----------------|--- 7 map ----------------->|
```

| | Message | From, to | Fields |
|---:|---|---|---|
| 6 | chat | anybody, all | text:string16; in the running game a flag for a whisper behind it, and the target can be one player |
| 13 | setup | host, the new one | see below |
| 14 | turn limit | host, all | place in the list of limits:i32 |
| 15 | position | host, all | line:i32, taken:flag, and only if taken player:u32 |
| | | anybody, all | the same with taken = 0, to leave one's line |
| 16 | ready | anybody, all | line:i32, ready:flag |
| 17 | alignment | anybody, all | line:i32, place in the list of alignments:i32 |
| 18 | difficulty | host, all | difficulty:i32 |
| 19 | position request | guest, host | line:i32, flag (always 1) |
| 20 | guards move | host, all | flag |
| 21 | password | host, all | whether saved games are protected:flag |
| 22 | begin game | host, all | |
| 23 | player name | anybody, all | name:string16 |

```text
13 setup
   name of the map:string16   conditions:string16   difficulty:i32   number of the host:u32   guards move:flag
   turn limit:i32   protected:flag   saved game:flag   number of lines:i32
   for each line
       player:u32   a human may play it:flag   taken:flag   ready:flag   name:string16   color:i32   team:i32
       number of alignments:i32   alignments:i32[]   which one is chosen:i32
```

If a guest goes, its line is free again. If the host goes, the others read "The host has disconnected" and are back in the
menu. Who is not ready when the host begins is thrown out first.

## Passwords of the players

If saved games are protected, each human player of a new game chooses a password, and gives it when the game is loaded.

| | Message | From, to | Fields |
|---:|---|---|---|
| 24 | choose password | host, player | color:u8 |
| 25 | password chosen | player, host | color:u8, given:flag, and only if given password:string16 |
| 26 | enter password | host, player | color:u8 |
| 27 | password entered | player, host | color:u8, password:string16 |
| 28 | wrong password | host, player | color:u8 |
| 29 | password cancelled | either, all | color:u8 |

The host waits in [a list of all it has asked](../../src/game/password_challenge_listener.cpp). It ends when the last
answer is there, when somebody cancels, or when one of them goes. The text is not encrypted.

## The map and the turns

The game on the map runs on one computer at a time. The others show what it tells them, and get the whole map, or what has
changed in it, at the end of the turn.

```text
A plays                                                  B, C
  |-- 30 event, 30 event ... ---------------------------->|   played back at once
  |-- 9 map changed, next player is B ------------------->|   B plays on, C goes on watching
```

| | Message | Written by | Fields | When |
|---:|---|---|---|---|
| 7 | map replaced | `net_send_full_update` 0x004C2C40 | size:i32, a saved game, unpacked | at the beginning, and when a turn is handed over and no copy to compare with exists |
| 8 | begin turn | 0x004C2A90 | color:i32, day:i32 | the next player is at the same computer |
| 9 | map changed | `net_send_delta_update` 0x004C2F30 | computer of the next player:u32, color:i32, day:i32, difference | end of a turn |
| 10 | game over | 0x004C5DF0 | finished:flag, team:i32 (-1: only computer players are left); if not finished also whole:flag and size:i32 with the map, or the difference | a team has won |
| 11 | player retired | 0x004C3460 | color:u8 | a player gives up |
| 12 | player eliminated | 0x004C4A50 | color:u8 | a player has lost |
| 30 | adventure event | `t_adventure_map::send_event` 0x004E31D0 | number of events:u32 (always 1), type:u32, the event | whatever the others can see |
| 31 | hold updates | 0x004C6E00 | flag | 1 before a new day is worked out, 0 behind it |

All go to everybody. The events are those that a saved game keeps for the replay. 11 and 12 are followed by 9 if the turn
goes on with another player.

[The difference](../../src/game/diff.cpp) turns the last map that all have into the new one. It is made of the unpacked
saved games:

```text
0:u8   count:i32                             the next `count` bytes of the old map
1:u8   new:i32   old:i32   bytes[new]        these bytes in place of the next `old` ones
2:u8                                         end
```

A difference ends as soon as 16 bytes are equal again, searched for within 64 bytes on both sides. The end of the map
always comes as a last piece of kind 1 with `old` = 0.

```text
 old map   | 40 bytes, the same  | A | 59 bytes, the same            |     100 bytes
 new map   | 40 bytes, the same  | B | 59 bytes, the same            |     100 bytes

 00   28 00 00 00                          40 bytes of the old map
 01   01 00 00 00   01 00 00 00   B        one byte in place of one
 00   3B 00 00 00                          59 bytes of the old map
 01   00 00 00 00   00 00 00 00            the end: nothing in place of nothing
 02                                        5 + 10 + 5 + 9 + 1 = 30 bytes
```

If a name grows by two letters, `new` is larger than `old` by two, and the place in the old map falls behind that in the new one.

### Who plays for the computer

The players of the computer run at one of the computers, and the map says for each player at which one.

| | Runs at |
|---|---|
| computer players of a new game | the last human player of the list |
| computer players of a loaded game | the human before them in the list, or the first one if none stands before |
| who goes in the turn of another | the next human |
| who goes in its own turn | the human before, who takes the last map again and plays the turn as a computer player |
| who retires, or is eliminated in its own turn | the next human |
| who is eliminated in the turn of another | the human before |

## Questions in the turn of another

These come from the computer whose turn it is. Where an answer is needed, that computer waits, with a message on the
screen, and the last column says what happens if the other one goes meanwhile.

| | Message | Fields | Answer, or if that player is gone |
|---:|---|---|---|
| 32 | choose skill | hero | 33; the game chooses |
| 33 | skill chosen | skill | |
| 34 | max level reached | hero | only shown |
| 35 | new class | hero | only shown |
| 36 | learned spells | hero, skill, number:u16, spells:i16[] | only shown |
| 37 | full army | can make a new army:flag, army, creatures | 38; a new army is made |
| 38 | army reduced | army, creatures | |
| 39 | town lost | name:string16 | only shown |
| 40 | caravans killed | town:string16, creatures too:flag, number:u16, heroes | only shown |
| 41 | player funds | amounts of the seven materials:i32[7] | the treasury at the top is renewed |
| 42 | enemy charm result | by charm, else by diplomacy:flag, hero, creatures | only shown |
| 47 | combat report | twice (color:i8, army, losses, army with its leader), result:i8, in a town:flag, ways out | only shown, after a quick combat |
| 48 | necromancy results | twice (there is one:flag, hero, creatures): healer, then necromancer | only shown |
| 49 | booty | army, number:u16, artifacts | 50; the artifacts are given out by themselves |
| 50 | booty distributed | army | |
| 51 | prisoners | heroes:string16, town:string16 | only shown |
| 52 | gateway battle | type of the object, name:string16, place as it lies in memory | only shown |

A hero, a skill or an army comes back as a whole, and takes the place of the old one.

## Combat

If the defender is a human at another computer, the attacker's computer asks whether both want quick combat (43). Nobody
is asked: the answer (44) is the option of that computer. A computer player always asks, a human only with the own option
switched on. Otherwise both computers run the same combat. They have the same random numbers, and send each other only
what the players do.

| | Message | From | Fields |
|---:|---|---|---|
| 43 | quick combat question | attacker | |
| 44 | quick combat response | defender | flag |
| 45 | combat start | attacker | see below |
| 46 | combat results | defender | twice (army, losses), result:i8, number:u32, artifacts |
| 53 | action started | both | number of the action:u32; if it is not 1 and the acting creature is the sender's, also the random seed:i32 |
| 54 | first action received | both | |
| 55 | begin move | who acts | place |
| 56 | begin ranged attack | who acts | target |
| 57 | move to attack | who acts | target, place, comes back:flag |
| 58 | cast spell | who acts | spell:u16, by an artifact:flag, if so slot:i8 and place in the backpack:i32, number:u16, targets |
| 59, 60 | wait, defend | who acts | |
| 61, 62 | auto combat on, off | both | |
| 63 | retreat | who acts | |
| 64 | request surrender | who acts | |
| 65 | surrender answer | the other | accepted:flag |
| 66 | skip creature id | who acts | |
| 67 | no retreat | who was asked | |

```text
45 combat start
   place:point   the winner keeps the artifacts:flag   ways out for both
   twice, attacker and defender
       color:i8   army   protection against magic, 0 to 100:u8   bonuses by the grail   type of the boat:u16
   random seed:i32
   0:u8   castle:u8   type of the town:u8    in a town
   1:u8   castle:u8                          in another building with a garrison
   2:u8                                      anywhere else
   saved combat:flag, and the combat if there is one

target    0:u8   place      type:u8 says which      a place, the number of a creature:u32, or that of an object:u32
```

46 comes only if a computer player attacks a human elsewhere. Then the combat runs at the defender alone, and the attacker
waits. If the defender goes, or the message cannot be read, the defender loses everything.

If the attacker goes, the window of the defender closes with a message, and the turn is played again from the last map. If
the defender goes, the computer plays on for that side. A surrender counts as accepted by somebody who is gone.

A saved combat can go on in a network game only if the attacker is at the host. The game says so, and ends for all.

## Where both sides differ

Writer and reader of each message were compared field by field. They agree in order and size, with the exceptions here:

- **1, disconnected,** has no sender, and the number of the sender is never set (0x007AA370). The map puts it into the
  list of a sender that does not exist, and does not see it again.
- **3, player left,** is handled before what the same player sent earlier and what still waits for a playback to end. The
  turn of a player who ends it and goes at once can be lost.
- **6, chat,** has one flag less in the setup. A line that reaches the host when its game has begun is too short.
- **10, game over,** has the difference twice; the reader takes the first.
- **37, 38, 49, 50:** an army that comes back has lost which town its heroes govern. The reader looks for the town by its
  number only when a whole map is read.
- **48, necromancy results,** also has the one who had no result, and shows it with 0 creatures.
- **52, gateway battle,** has 3 bytes that nothing sets, behind the flag for a bridge in the place.
- **66, skip creature id,** is not let through by the reader.

What a player sees of it stands with [the errors](../research/bugs.md#network-games).
