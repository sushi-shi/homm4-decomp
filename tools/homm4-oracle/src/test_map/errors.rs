//! Small maps in which errors of the game show themselves within a few clicks, listed in `docs/tooling/error-maps.md`.
//!
//! All of them have the same ground plan. The first army of red stands at row 34, column 34, in the middle of the
//! picture when the game begins, and what it needs lies a few steps away. Towns that only keep a player in the game
//! stand far from there:
//!
//! ```text
//!                   /\                              blue has its town
//!               /        \                          behind this side
//!            / a town of    \
//!            \ red, where    //   .   .
//!               \ needed   //  .   army   .
//!                   \  /    .   .   .   .  things to visit
//!   red has its town          .   .   .   .
//!   behind this side            .   .
//! ```

use homm4_map::words;
use homm4_map::Terrain;
use homm4_read::{Full, Writer};

use super::{army, army_end, army_start, ground, nothing, number, set, thing, written};
use super::{Done, Hero, Place, Town, BLUE, NOBODY, RED, SCRIPTS, SIZE, VERSION};
use crate::archive::Failure;
use crate::{rebuild, repack, scripts};

const GREEN: u8 = 2;

/// Row and column.
type Cell = (i32, i32);

/// Name of a picture, and number and word of its kind and of the two sorts within it.
type Picture = (&'static str, [(u16, &'static str); 3]);

const NONE: (u16, &str) = (0, "");
const HAVEN: Picture = ("castle.Haven.Fort R", [(95, "town"), (0, "life"), (1, "right")]);
const ASYLUM: Picture = ("castle.Asylum.Fort", [(95, "town"), (3, "chaos"), (0, "left")]);
const NECROPOLIS: Picture = ("castle.Necropolis.fort r", [(95, "town"), (2, "death"), (1, "right")]);
const BOX: Picture = ("Resources.Pandoras Box", [(52, "pandoras_box"), NONE, NONE]);
/// It covers 3 rows of one column, and the way leads through the middle one.
const GATE: Picture = ("miscellaneous.Toll Gate R", [(57, "quest_gate"), NONE, NONE]);
/// Entered from the row before and from the row behind.
const GUARD: Picture = ("miscellaneous.Quest Guard", [(58, "quest_guard"), NONE, NONE]);
/// The Sea Sanctuary; 3 x 3 cells, see [`canal`].
const PORT: Picture = ("water objects.port", [(55, "port"), NONE, NONE]);
/// 2 x 2 cells, entered from the row behind.
const BANK: Picture = ("creature bank.Bandit Camp", [(20, "creature_bank"), (11, "bandit_camp"), NONE]);
const SPRING: Picture = ("Mana Rechargers.magic spring", [(40, "mana_recharger"), (4, "magic_spring"), NONE]);
/// Entered from the row behind.
const PORTAL: Picture = ("movement modifiers.Teleporters.In.Green", [(90, "teleporter_entrance"), (0, "1"), NONE]);
const EXIT: Picture = ("movement modifiers.Teleporters.Out.Green", [(91, "teleporter_exit"), (0, "1"), NONE]);
const FOUNTAIN: Picture = ("power ups.Fountain of Strength", [(31, "fountain"), (0, "fountain_of_strength"), NONE]);
const TRIGGER: Picture = ("Editor.Event Trigger", [(25, "event_trigger"), NONE, NONE]);
/// 2 x 2 cells, of which those of the second column are free.
const WINDMILL: Picture = ("mine.Weekly.windmill", [(103, "windmill"), NONE, NONE]);
const MINE: Picture = ("mine.Gold", [(44, "mine"), (0, "gold_mine"), (0, "left")]);

/// What stands on a map.
enum Thing {
    Army {
        at: Cell,
        owner: u8,
        place: Place,
        heroes: &'static [Hero<'static>],
        creatures: &'static [(&'static str, i16)],
    },
    Town {
        at: Cell,
        picture: Picture,
        town: Town<'static>,
    },
    /// An army of nobody that goes about by itself and attacks at the end of the day.
    Wanderer {
        at: Cell,
        creatures: &'static [(&'static str, i16)],
    },
    /// It has nothing of its own.
    Plain {
        at: Cell,
        picture: Picture,
    },
    /// It belongs to the event with this name.
    Named {
        at: Cell,
        picture: Picture,
        name: &'static str,
    },
    /// The quest in the text form of scripts.
    Quest {
        at: Cell,
        picture: Picture,
        quest: &'static str,
    },
    /// It belongs to somebody or nobody.
    Owned {
        picture: Picture,
        at: Cell,
        owner: u8,
    },
}

/// Who plays, by the numbers of the colours, and with whom.
enum Players {
    /// Red is the human.
    Two,
    /// Both can be humans, for two people at one computer.
    Humans,
    /// Red is the human and stands in this place among three teams. Nobody wins by being the last one or by having all towns.
    Teams([u8; 3]),
}

/// One map.
struct Scene {
    /// Behind `A A` and its number.
    name: &'static str,
    /// What to do, shown in the list of maps.
    about: &'static str,
    players: Players,
    /// The only skills that heroes can learn anew; empty for all.
    skills: &'static [&'static str],
    /// The event of the calendar in the text form of scripts, if there is one.
    timed: Option<&'static str>,
    /// The placed events in the same form.
    events: &'static [&'static str],
    terrain: fn(u8, i32, i32) -> Terrain,
    things: &'static [Thing],
}

impl Scene {
    /// A map without a rule of its own.
    const PLAIN: Self = Self {
        name: "",
        about: "",
        players: Players::Two,
        skills: &[],
        timed: None,
        events: &[],
        terrain: |_, _, _| Terrain::Grass,
        things: &[],
    };
}

/// The files with all maps, by their names.
pub fn all() -> impl Iterator<Item = Result<(String, Vec<u8>), Failure>> {
    (1..).zip(&SCENES).map(|(number, scene)| {
        let name = format!("A A {number:02} {}", scene.name);
        let file = file(scene, &name).map_err(|failure| format!("{name}: {failure}"))?;
        Ok((format!("{name}.h4c"), file))
    })
}

fn file(scene: &Scene, name: &str) -> Result<Vec<u8>, Failure> {
    let map = written(|writer| map(writer, scene, name)).map_err(|full| full.to_string())?;
    let quests = scene.things.iter().filter_map(|thing| match thing {
        Thing::Quest { quest, .. } => Some(*quest),
        _ => None,
    });
    let map = scripts::fill(&map, scene.timed.into_iter().chain(scene.events.iter().copied()).chain(quests))?;
    let map = repack::pack(&mut repack::packer(), &map);
    let file = written(|writer| {
        writer.put(b"H4CAMPAIGN")?;
        writer.u32(22)?;
        writer.u8(0)?;
        writer.put(&map)
    });
    let file = file.map_err(|full| full.to_string())?;
    // The reader must take it, and understand every byte.
    rebuild::rebuild("h4c", &file).ok_or("no reader for campaigns")??;
    Ok(file)
}

fn map(writer: &mut Writer<'_>, scene: &Scene, name: &str) -> Done {
    let colours = scene.players.colours();
    header(writer, scene, name, colours)?;
    writer.count16(scene.timed.iter().len())?;
    if scene.timed.is_some() {
        writer.u16(0)?;
        empty_event(writer)?;
        writer.string16(b"")?;
        writer.put(&[1, 0, 0, 0])?;
        writer.put(&[0x7f, 3])?;
    }
    // None that are called or tried again and again.
    writer.put(&[0; 4])?;
    writer.count16(scene.events.len())?;
    for _event in scene.events {
        writer.u16(1)?;
        empty_event(writer)?;
        writer.put(&[0x7f, 3])?;
        writer.string16(b"")?;
    }
    for _obelisk in 0..12 {
        writer.u16(0)?;
        writer.u8(0)?;
        writer.u16(u16::MAX)?;
    }
    for &colour in colours {
        writer.put(&[colour, 0, 0])?;
    }
    // The usual artifacts and heroes.
    writer.put(&[0, 0])?;
    if scene.skills.is_empty() {
        writer.u8(0)?;
    } else {
        writer.put(&[1, 0])?;
        let skills: Vec<u16> = scene.skills.iter().map(|word| number(words::SKILLS, word).into()).collect();
        set(writer, 36, |skill| skills.contains(&skill))?;
    }
    // The usual spells.
    writer.u8(0)?;
    for _direction in ["from the map before", "to the next one"] {
        writer.u16(0)?;
        writer.u16(232)?;
        set(writer, 232, |_| true)?;
    }
    for _importance in ["of artifacts", "of parchments", "of scrolls"] {
        writer.u16(0)?;
        writer.u16(0)?;
    }
    writer.count32(scene.things.len())?;
    scene.things.iter().try_for_each(|thing| thing.write(writer))?;
    ground(writer, 1, scene.terrain)
}

fn header(writer: &mut Writer<'_>, scene: &Scene, name: &str, colours: &[u8]) -> Done {
    writer.u16(VERSION)?;
    // It needs none of the additions to the game.
    writer.u16(0)?;
    writer.u16(SIZE)?;
    writer.u8(1)?;
    writer.u32(1)?;
    writer.count8(colours.len())?;
    for &colour in colours {
        let human = colour == RED || matches!(scene.players, Players::Humans);
        // Every kind of town.
        writer.put(&[colour, human.into(), 0, 0, 0x3f])?;
    }
    writer.string16(name.as_bytes())?;
    writer.u8(0)?;
    writer.string16(scene.about.as_bytes())?;
    writer.u16(0)?;
    let teams = scene.players.teams();
    writer.count8(teams.len())?;
    teams.iter().try_for_each(|colour| writer.u8(1 << colour))?;
    // The usual words for defeat and victory, and no scenes.
    writer.put(&[0, 0, (!matches!(scene.players, Players::Teams(_))).into(), 0, 0])?;
    writer.string16(b"")?;
    writer.u8(matches!(scene.players, Players::Humans).into())
}

impl Players {
    const fn colours(&self) -> &'static [u8] {
        match self {
            Self::Two | Self::Humans => &[RED, BLUE],
            Self::Teams(_) => &[RED, BLUE, GREEN],
        }
    }

    const fn teams(&self) -> &[u8] {
        match self {
            Self::Two | Self::Humans => &[RED, BLUE],
            Self::Teams(teams) => teams,
        }
    }
}

impl Thing {
    fn write(&self, writer: &mut Writer<'_>) -> Done {
        match self {
            Self::Army { at: (row, column), owner, place, heroes, creatures } => {
                army(writer, *row, *column, *owner, *place, heroes, creatures)
            }
            Self::Town { at, picture, town } => {
                put(writer, *at, *picture)?;
                town.write(writer)
            }
            Self::Wanderer { at: (row, column), creatures } => {
                army_start(writer, *row, *column, NOBODY, &[], creatures)?;
                // It wanders within 6 cells.
                writer.put(&[1, 1, 6])?;
                army_end(writer, Place::Land)
            }
            Self::Plain { at, picture } => {
                put(writer, *at, *picture)?;
                writer.u16(0)
            }
            Self::Named { at, picture, name } => {
                put(writer, *at, *picture)?;
                writer.u16(1)?;
                writer.string16(name.as_bytes())
            }
            Self::Quest { at, picture, .. } => {
                put(writer, *at, *picture)?;
                let guard = *picture == GUARD;
                writer.u16(if guard { 2 } else { 1 })?;
                // Without a name and without texts, until the quest takes this place.
                writer.put(&[0; 8])?;
                script(writer)?;
                writer.u16(SCRIPTS)?;
                writer.string16(b"true")?;
                if guard {
                    writer.string16(b"")?;
                    script(writer)?;
                }
                Ok(())
            }
            // An old version, which has nothing but the owner.
            Self::Owned { at, picture, owner } => {
                put(writer, *at, *picture)?;
                writer.u16(1)?;
                writer.u8(*owner)
            }
        }
    }
}

fn put(writer: &mut Writer<'_>, (row, column): Cell, (picture, kind): Picture) -> Done {
    thing(writer, [row, column, 0], picture, kind)
}

/// An event that does nothing, says nothing and gives nothing.
fn empty_event(writer: &mut Writer<'_>) -> Done {
    script(writer)?;
    writer.string16(b"")?;
    writer.put(&[0; 28])
}

/// A script without an action, with its version.
fn script(writer: &mut Writer<'_>) -> Result<(), Full> {
    writer.u16(SCRIPTS)?;
    nothing(writer)
}

/// Land with one narrow way for ships to a Sea Sanctuary at row 32, column 31.
///
/// An army comes out at `a` or `b`; the other cells beside the entrances are land. A ship does not cut corners.
///
/// ```text
///   columns  31  32  33  34  35  36  37  38
///   row 32    #   #   #
///   row 33    #   #  |#
///   row 34    #   #  |a   b   ~   ~   ~   ~
/// ```
fn canal(_level: u8, row: i32, column: i32) -> Terrain {
    match (row, column) {
        (32..=34, 31..=33) | (34, 34..=38) => Terrain::Water,
        _ => Terrain::Grass,
    }
}

const RED_BUILT: &[&str] = &["village hall", "fort", "tavern", "dwelling 1"];

/// A town of red beside its first army, entered at rows 33 and 34 of column 31.
const NEAR: Thing = Thing::Town {
    at: (31, 25),
    picture: HAVEN,
    town: Town { owner: RED, name: b"Red Town", built: RED_BUILT, garrison: &[("squire", 10)] },
};

/// The same out of the way.
const AWAY: Thing = Thing::Town {
    at: (46, 22),
    picture: HAVEN,
    town: Town { owner: RED, name: b"Red Town", built: RED_BUILT, garrison: &[("squire", 10)] },
};

/// A town of blue too far away to disturb.
const FAR: Thing = Thing::Town {
    at: (21, 47),
    picture: ASYLUM,
    town: Town { owner: BLUE, name: b"Blue Town", built: &["village hall"], garrison: &[("orc", 5)] },
};

/// An army on land.
const fn troop(
    at: Cell,
    owner: u8,
    heroes: &'static [Hero<'static>],
    creatures: &'static [(&'static str, i16)],
) -> Thing {
    Thing::Army { at, owner, place: Place::Land, heroes, creatures }
}

const fn hero(
    name: &'static str,
    skills: &'static [(&'static str, &'static str)],
    spells: &'static [&'static str],
) -> Hero<'static> {
    Hero { face: 100, name: name.as_bytes(), skills, spells, backpack: &[] }
}

/// Enough for spells of the third level, and few blows of worth.
const PRIEST: &[(&str, &str)] = &[("life", "expert"), ("healing", "expert"), ("spirit", "expert")];
const OCCULTIST: &[(&str, &str)] = &[("death", "expert"), ("black", "expert"), ("demonology", "expert")];

/// The game takes spells against all only when more groups of the enemy are hit than own ones.
const FIVE: &[(&str, i16)] = &[("squire", 24); 5];

static SCENES: [Scene; 23] = [
    Scene {
        name: "Life Magic",
        about: "Visit the box beside the first army, then the other box with the second army.",
        // Without the primary skill of another kind and without Resurrection three choices are left at most.
        skills: &["life", "healing", "spirit"],
        events: &[
            "placed \"Master\" for red blue humans {
                if (give_skill?(this_army_most_powerful, life, grandmaster)) give_material(current, crystal 500)
                else give_material(current, sulfur 500)
                inc_level(this_army_most_powerful, 1)
                rem_this
            }",
            "placed \"Grandmaster\" for red blue humans {
                if (give_skill?(this_army_most_powerful, life, grandmaster)) give_material(current, mercury 500)
                else give_material(current, gems 500)
                inc_level(this_army_most_powerful, 1)
                rem_this
            }",
        ],
        things: &[
            NEAR,
            FAR,
            troop((34, 34), RED, &[hero("Master", &[("life", "master"), ("healing", "master"), ("spirit", "master")], &[])], &[]),
            troop(
                (38, 32),
                RED,
                &[hero("Grandmaster", &[("life", "master"), ("healing", "grandmaster"), ("spirit", "grandmaster")], &[])],
                &[],
            ),
            Thing::Named { at: (34, 36), picture: BOX, name: "Master" },
            Thing::Named { at: (38, 34), picture: BOX, name: "Grandmaster" },
        ],
        ..Scene::PLAIN
    },
    Scene {
        name: "Endurance",
        about: "Endurance twice, Visions twice, tired dwarves that get fresh, and the key D on the hero.",
        things: &[
            NEAR,
            FAR,
            troop(
                (34, 34),
                RED,
                &[hero("Walker", &[("nature", "basic"), ("order", "basic")], &["endurance", "visions"])],
                &[("dwarf", 10)],
            ),
            troop((38, 32), RED, &[], &[("dwarf", 10)]),
            troop((40, 32), RED, &[], &[("dwarf", 1)]),
        ],
        ..Scene::PLAIN
    },
    Scene {
        name: "Hot Seat",
        about: "Two people. Red chooses the town and ends the turn; then the arrow keys of blue move the army of red.",
        players: Players::Humans,
        things: &[NEAR, FAR, troop((34, 34), RED, &[], &[("squire", 10)])],
        ..Scene::PLAIN
    },
    Scene {
        name: "Quest Log",
        about: "Visit the gate and the guard with the peasants, then with the hero, and look at the list of quests.",
        things: &[
            NEAR,
            FAR,
            troop((34, 34), RED, &[], &[("peasant", 10)]),
            troop((38, 34), RED, &[hero("Answer", &[("tactics", "basic")], &[])], &[]),
            Thing::Quest {
                at: (33, 36),
                picture: GATE,
                quest: "quest \"Gate\"
                    log \"The gate wants to see a hero.\"
                    proposal \"The gate opens for a hero.\"
                    progress \"The gate still waits for a hero.\"
                    triggered {}
                    condition total_heroes(this_army) >= 1",
            },
            Thing::Quest {
                at: (38, 36),
                picture: GUARD,
                quest: "quest \"Guard\"
                    log \"The guard wants to see a hero.\"
                    proposal \"The guard waits for a hero.\"
                    progress \"The guard still waits for a hero.\"
                    triggered {}
                    condition total_heroes(this_army) >= 1
                    question \"\"
                    completion {}",
            },
        ],
        ..Scene::PLAIN
    },
    Scene {
        name: "Victory",
        about: "The box beside the army brings a fight: 500 wood for a victory, 500 ore for a defeat.",
        events: &["placed \"Fight\" for red blue humans {
            combat(this_army, peasant 5) give_material(current, wood 500) else give_material(current, ore 500)
            rem_this
        }"],
        things: &[
            NEAR,
            FAR,
            troop((34, 34), RED, &[], &[("crusader", 50)]),
            Thing::Named { at: (34, 36), picture: BOX, name: "Fight" },
        ],
        ..Scene::PLAIN
    },
    Scene {
        name: "Sea Sanctuary",
        about: "Enter the Sanctuary with the first ship, fill the canal with the two others, and leave the Sanctuary.",
        terrain: canal,
        things: &[
            AWAY,
            FAR,
            Thing::Army {
                at: (34, 34),
                owner: RED,
                place: Place::Ship,
                heroes: &[hero("Jonah", &[("tactics", "basic")], &[])],
                creatures: &[("squire", 10)],
            },
            Thing::Army { at: (34, 35), owner: RED, place: Place::Ship, heroes: &[], creatures: &[("squire", 1)] },
            Thing::Army { at: (34, 36), owner: RED, place: Place::Ship, heroes: &[], creatures: &[("squire", 1)] },
            Thing::Plain { at: (32, 31), picture: PORT },
        ],
        ..Scene::PLAIN
    },
    Scene {
        name: "Portal",
        about: "Go into the portal, move the bar of its dialog down, and close it with the X.",
        things: &[
            NEAR,
            FAR,
            troop((34, 34), RED, &[], &[("squire", 10)]),
            Thing::Named { at: (33, 36), picture: PORTAL, name: "" },
            Thing::Named { at: (28, 38), picture: EXIT, name: "" },
            Thing::Named { at: (30, 42), picture: EXIT, name: "" },
            Thing::Named { at: (38, 38), picture: EXIT, name: "" },
            Thing::Named { at: (42, 34), picture: EXIT, name: "" },
            Thing::Named { at: (44, 38), picture: EXIT, name: "" },
        ],
        ..Scene::PLAIN
    },
    Scene {
        name: "Score",
        about: "Visit the guard, save, load, and then the box, which wins the map. The last window counts the quests.",
        events: &["placed \"Victory\" for red blue humans win(current)"],
        things: &[
            NEAR,
            FAR,
            troop((34, 34), RED, &[], &[("squire", 10)]),
            Thing::Quest {
                at: (36, 35),
                picture: GUARD,
                quest: "quest \"Guard\"
                    log \"Nothing to do.\"
                    proposal \"This quest is done.\"
                    progress \"\"
                    triggered {}
                    condition true
                    question \"\"
                    completion {}",
            },
            Thing::Named { at: (34, 37), picture: BOX, name: "Victory" },
        ],
        ..Scene::PLAIN
    },
    Scene {
        name: "Transformer",
        about: "Walk until the army has no movement left beside the town, enter it, and transform all four groups.",
        things: &[
            Thing::Town {
                at: (31, 25),
                picture: NECROPOLIS,
                town: Town {
                    owner: RED,
                    name: b"Red Town",
                    built: &["village hall", "fort", "tavern", "dwelling 1", "skeleton transformer"],
                    garrison: &[("skeleton", 10)],
                },
            },
            FAR,
            troop((34, 34), RED, &[], &[("squire", 40), ("crusader", 20), ("champion", 10), ("black dragon", 2)]),
        ],
        ..Scene::PLAIN
    },
    Scene {
        name: "Governor",
        about: "Make Little the governor of the first town and Great that of the second, then try Little in the second.",
        things: &[
            NEAR,
            Thing::Town {
                at: (38, 25),
                picture: HAVEN,
                town: Town { owner: RED, name: b"Second Town", built: RED_BUILT, garrison: &[("squire", 10)] },
            },
            FAR,
            troop((34, 34), RED, &[hero("Little", &[("nobility", "basic")], &[])], &[]),
            troop((40, 33), RED, &[hero("Great", &[("nobility", "grandmaster")], &[])], &[]),
        ],
        ..Scene::PLAIN
    },
    Scene {
        name: "Combat Spells",
        about: "Fight yourself. Armageddon, then Resurrection over the dead, then Sacrifice.",
        things: &[
            NEAR,
            FAR,
            troop(
                (34, 34),
                RED,
                &[hero(
                    "Caster",
                    &[
                        ("life", "grandmaster"),
                        ("healing", "grandmaster"),
                        ("spirit", "grandmaster"),
                        ("resurrection", "grandmaster"),
                        ("death", "grandmaster"),
                        ("black", "grandmaster"),
                        ("demonology", "grandmaster"),
                        ("chaos", "grandmaster"),
                        ("conjuration", "grandmaster"),
                        ("pyromancy", "grandmaster"),
                    ],
                    &["armageddon", "resurrection", "sacrifice"],
                )],
                &[("squire", 200), ("pikeman", 100), ("crusader", 40)],
            ),
            troop((34, 37), NOBODY, &[], &[("zombie", 400)]),
        ],
        ..Scene::PLAIN
    },
    Scene {
        name: "Walls",
        about: "Quick combat. Two equal armies attack two equal garrisons, one behind the walls of a castle.",
        things: &[
            AWAY,
            Thing::Town {
                at: (25, 31),
                picture: ASYLUM,
                town: Town {
                    owner: BLUE,
                    name: b"Castle",
                    built: &["village hall", "fort", "citadel", "castle", "dwelling 1"],
                    garrison: &[("bandit", 300)],
                },
            },
            Thing::Town {
                at: (21, 40),
                picture: ASYLUM,
                town: Town {
                    owner: BLUE,
                    name: b"Village",
                    built: &["village hall", "dwelling 1"],
                    garrison: &[("bandit", 300)],
                },
            },
            troop((34, 34), RED, &[], &[("crusader", 100)]),
            troop((30, 42), RED, &[], &[("crusader", 100)]),
        ],
        ..Scene::PLAIN
    },
    Scene {
        name: "Quick Spells",
        about: "Quick combat, each army against the group beside it. The four heroes know Mass Bless, Bless, Plague and nothing.",
        things: &[
            AWAY,
            FAR,
            troop((34, 34), RED, &[hero("Mass Bless", PRIEST, &["mass bless"])], &[("squire", 200)]),
            troop((38, 34), RED, &[hero("Bless", PRIEST, &["bless"])], &[("squire", 200)]),
            troop((42, 34), RED, &[hero("Plague", OCCULTIST, &["plague"])], &[("squire", 200)]),
            troop((46, 34), RED, &[hero("Nothing", OCCULTIST, &[])], &[("squire", 200)]),
            troop((34, 37), NOBODY, &[], &[("squire", 120)]),
            troop((38, 37), NOBODY, &[], &[("squire", 120)]),
            troop((42, 37), NOBODY, &[], FIVE),
            troop((46, 37), NOBODY, &[], FIVE),
        ],
        ..Scene::PLAIN
    },
    Scene {
        name: "Bank",
        about: "On Champion. End three turns: one army of blue has 40 bandits in a camp beside it, the other 40 of nobody's.",
        things: &[
            AWAY,
            FAR,
            troop((44, 32), RED, &[], &[("crusader", 50)]),
            troop((24, 38), BLUE, &[hero("Camp", &[("chaos", "basic")], &["magic arrow"])], &[("bandit", 50)]),
            Thing::Plain { at: (21, 38), picture: BANK },
            troop((30, 46), BLUE, &[hero("Open", &[("chaos", "basic")], &["magic arrow"])], &[("bandit", 50)]),
            troop((32, 48), NOBODY, &[], &[("bandit", 40)]),
            Thing::Plain { at: (31, 42), picture: SPRING },
        ],
        ..Scene::PLAIN
    },
    Scene {
        name: "Income Wrong",
        about: "On Champion. Red is in the third team. Blue and green have a gold mine each and should get 2000 a day.",
        players: Players::Teams([BLUE, GREEN, RED]),
        things: INCOME,
        ..Scene::PLAIN
    },
    Scene {
        name: "Income Right",
        about: "The same map with red in the first team.",
        players: Players::Teams([RED, BLUE, GREEN]),
        things: INCOME,
        ..Scene::PLAIN
    },
    Scene {
        name: "Windmill",
        about: "Save, load that game, save again at once: the five windmills have something else.",
        things: &[
            NEAR,
            FAR,
            troop((34, 34), RED, &[], &[("squire", 10)]),
            Thing::Owned { at: (33, 36), picture: WINDMILL, owner: NOBODY },
            Thing::Owned { at: (30, 38), picture: WINDMILL, owner: NOBODY },
            Thing::Owned { at: (36, 38), picture: WINDMILL, owner: NOBODY },
            Thing::Owned { at: (38, 35), picture: WINDMILL, owner: NOBODY },
            Thing::Owned { at: (41, 33), picture: WINDMILL, owner: NOBODY },
        ],
        ..Scene::PLAIN
    },
    Scene {
        name: "Event Again",
        about: "Go two cells to the lower right: 100 crystal. Save, load, open the window of the army and close it.",
        events: &["placed \"Gift\" for red blue humans gives crystal 100 {}"],
        things: &[
            NEAR,
            FAR,
            troop((34, 34), RED, &[], &[("squire", 10)]),
            Thing::Named { at: (34, 36), picture: TRIGGER, name: "Gift" },
        ],
        ..Scene::PLAIN
    },
    Scene {
        name: "Next Day",
        about: "End the turn. The crusaders attack: save in the combat, load, win. The 500 crystal of day 2 do not come.",
        timed: Some("timed \"Second day\" day 2 for red blue humans message \"This is day 2.\" gives crystal 500 {}"),
        things: &[
            NEAR,
            FAR,
            troop((34, 34), RED, &[], &[("crusader", 40)]),
            Thing::Wanderer { at: (34, 38), creatures: &[("crusader", 25)] },
        ],
        ..Scene::PLAIN
    },
    Scene {
        name: "Open Gate",
        about: "Two people. Red ends the turn, blue attacks the castle, and red moves a group into the gate.",
        players: Players::Humans,
        things: &[
            Thing::Town {
                at: (31, 25),
                picture: HAVEN,
                town: Town {
                    owner: RED,
                    name: b"Castle",
                    built: &["village hall", "fort", "citadel", "castle", "dwelling 1"],
                    garrison: &[("pikeman", 40), ("squire", 40), ("crusader", 10)],
                },
            },
            FAR,
            troop((34, 34), BLUE, &[], &[("orc", 60), ("bandit", 60)]),
        ],
        ..Scene::PLAIN
    },
    Scene {
        name: "Fountain",
        about: "Quick combat. Visit the fountain, win against both groups, and look at the damage of the hero.",
        things: &[
            NEAR,
            FAR,
            troop(
                (34, 34),
                RED,
                &[hero("Fighter", &[("toughness", "advanced"), ("combat", "advanced")], &[])],
                &[("crusader", 40)],
            ),
            Thing::Plain { at: (33, 36), picture: FOUNTAIN },
            troop((37, 36), NOBODY, &[], &[("peasant", 10)]),
            troop((37, 41), NOBODY, &[], &[("peasant", 10)]),
        ],
        ..Scene::PLAIN
    },
    Scene {
        name: "Retribution",
        about: "Quick combat. A hero alone, who knows only Retribution, against three groups of 100 peasants.",
        things: &[
            NEAR,
            FAR,
            troop(
                (34, 34),
                RED,
                &[hero(
                    "Avenger",
                    &[("life", "grandmaster"), ("healing", "grandmaster"), ("spirit", "grandmaster")],
                    &["holy retribution"],
                )],
                &[],
            ),
            troop((34, 37), NOBODY, &[], &[("peasant", 100); 3]),
        ],
        ..Scene::PLAIN
    },
    Scene {
        name: "Immortality",
        about: "Quick combat. Drink the potion on the map, then lose against the crusaders.",
        things: &[
            NEAR,
            FAR,
            troop(
                (34, 34),
                RED,
                // The game shows this artifact as Potion of Immortality.
                &[Hero { backpack: &["potion_of_precognition"], ..hero("Immortal", &[("tactics", "basic")], &[]) }],
                &[("squire", 1)],
            ),
            troop((34, 37), NOBODY, &[], &[("crusader", 100)]),
        ],
        ..Scene::PLAIN
    },
];

/// Red has the only town, and the two others can spend nothing.
const INCOME: &[Thing] = &[
    NEAR,
    troop((34, 34), RED, &[], &[("squire", 10)]),
    Thing::Owned { picture: MINE, at: (22, 44), owner: BLUE },
    troop((26, 46), BLUE, &[], &[("zombie", 10)]),
    Thing::Owned { picture: MINE, at: (50, 44), owner: GREEN },
    troop((50, 48), GREEN, &[], &[("zombie", 10)]),
];
