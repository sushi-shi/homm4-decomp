# A map for tests

`homm4-oracle test-map FILE.h4c` writes a small map, and with `--campaign` a campaign of two maps. They are ours: the code
in `tools/homm4-oracle/src/test_map.rs` describes everything in them, and they hold nothing of the game's data but the
names of a few pictures. So the files are not in the repository; the command makes them in a moment.

```sh
cd tools
target/release/homm4-oracle test-map "MAPS/A A Test.h4c"
target/release/homm4-oracle test-map --campaign "MAPS/A A Test Campaign.h4c"
target/release/homm4-oracle test-map --eight-armies "MAPS/A A Eight Armies.h4c"
```

The map itself was played. **Not played:** the campaign, the map with eight armies, and any map with `--artifact`. They only
passed our own reader.

MAPS is the folder `Maps` of an installed game. The names of the maps begin so that they are the first ones in the lists.

What can go wrong in the game stands on one screen, and everything can be reached on the first day. Nothing is random:
kinds and numbers of creatures, heroes, towns and buildings are fixed.

A cell is 64 pixels wide and 32 high. Places are given in pixels from the middle of the map, x to the right and y down;
`32 * (column - row)` and `16 * (column + row - 75)` for the middle of a cell.

| What | Where | For |
| --- | --- | --- |
| Red's strong army: heroes Summoner and Immortal, 40 crusaders, 15 griffins, 60 crossbowmen, 12 genies | 0, -112 | Every combat on land; both heroes have basic Tactics, Summoner can summon five kinds of creatures, Immortal has a Potion of Immortality |
| Town of blue on volcanic ground: castle; 30 orcs, 60 bandits, 6 medusas, 8 minotaurs | entered at 64, -176 and 96, -160 | A siege with walls, towers and somebody who shoots |
| Town of red: caravan, tavern, two dwellings | entered at -64, -176 and -96, -160 | A caravan to red's second town, entered at -640, 16 and -672, 32 |
| Nobody's army on sand: 50 peasants, 20 halflings | -128, -48 | A combat without walls |
| Red's army of 20 wolves | 96, 64 | The way below the ground, and the dwelling |
| Subterranean gate | entered at 192, 16 and 224, 32 | The second level, which is empty |
| Dwelling of halflings | entered at 160, 96 and 192, 112 | A visit without a combat: only dwellings of the first level have no guards |
| Red's ship: 40 pikemen, 40 crossbowmen, 10 monks | -192, 304 | |
| 25 mermaids in the water | 64, 304 | A combat at sea |
| Sign | -192, 48 | A text |
| Second town of blue, to the right | entered at 704, 16 and 736, 32 | Without it blue would be out of the game with its first town |

To enter something, click the thing itself and not the cell in front of it, or the army only goes there. An army enters from
the places in the table, and from no other side.

On the first day red gets 200,000 gold and 100 of every other material. At the start red sees
everything above the ground; where an army goes away, the land stays known, but what moves there is hidden.

With `--eight-armies` red has five more armies, of one peasant each, to the left of the sand. Eight is the most that a player
can have, so a town cannot make another one for creatures that leave its garrison.

With `--artifact WORD` a random minor artifact lies before the strong army, at 0, -48, and the map allows only the artifact with
this word of the game, such as `nomad_blackbow`. So the game must choose it, if it is a minor one.

In the first map of the campaign a script lets red win on the first day. In the second one the best hero of the map before
comes instead of Summoner, at 64, -80. Who wins it gets the file `Data/carryover.dat` with the heroes for other campaigns.
