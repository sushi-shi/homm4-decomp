//! A small map of our own for tests of the game. It holds nothing of the game's data, only names of its pictures.
//!
//! What a test needs stands on one screen around the middle, with free cells between, and every way is short. Rows go
//! down to the left, columns down to the right; `//` and `\\` are the sides where an object is entered:
//!
//! ```text
//!              /\                  /\
//!           /      \            /      \   volcanic ground
//!        / red  town \        / blue town \
//!        \    one   //        \\   one    /
//!           \     //    army    \\     /
//!              \/      heroes      \/           /\
//!                  sand                       / gate \
//!                nobody's                     \\     /
//!                                    wolves     \\/    /\
//!               sign                                 / halflings \
//!                                                    \\        /
//!      ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
//!            ~~~~ ship ~~~~~~~~~~~~ mermaids ~~~~~~~~~~~~~~~~
//! ```
//!
//! The second towns stand outside of this screen: that of red to the left, that of blue to the right. The level below is
//! empty but for the other end of the gate.

use homm4_map::words::{self, Words};
use homm4_map::{Shape, Terrain};
use homm4_read::{Full, Writer};

use crate::archive::Failure;
use crate::{rebuild, repack};

pub mod errors;

/// Rows and columns, as the smallest maps of the game have them.
const SIZE: u16 = 76;

/// Version of the newest maps.
const VERSION: u16 = 29;

/// Version of the newest scripts.
const SCRIPTS: u16 = 2;

/// Room for a map before it is packed.
const ROOM: usize = 1 << 20;

/// More than anybody has on a first day.
const RICHES: [i32; 7] = [200_000, 100, 100, 100, 100, 100, 100];

const RED: u8 = 0;
const BLUE: u8 = 1;
const NOBODY: u8 = 6;

type Done = Result<(), Full>;

/// What the map is for.
#[derive(Clone, Copy, PartialEq, Eq)]
enum Part {
    /// To be played alone.
    Alone,
    /// The same with eight armies of red, the most that a player can have.
    EightArmies,
    /// The same with a random minor artifact, and only the one with this number allowed.
    Artifact(u8),
    /// The first map of a campaign: red wins on the first day.
    First,
    /// The second one: the best hero of the map before comes instead of the one who summons.
    Second,
}

/// The file with the map alone.
pub fn alone() -> Result<Vec<u8>, Failure> {
    file(&[Part::Alone])
}

/// The file with the map in which red has eight armies.
pub fn eight_armies() -> Result<Vec<u8>, Failure> {
    file(&[Part::EightArmies])
}

/// The file with the map in which a random minor artifact lies. Only the one with this word of the game is allowed.
pub fn artifact(word: &str) -> Result<Vec<u8>, Failure> {
    let number = words::ARTIFACTS.number(word).ok_or_else(|| format!("{word}: no artifact"))?;
    file(&[Part::Artifact(number)])
}

/// The file with a campaign of two maps.
pub fn campaign() -> Result<Vec<u8>, Failure> {
    file(&[Part::First, Part::Second])
}

fn file(parts: &[Part]) -> Result<Vec<u8>, Failure> {
    let mut packer = repack::packer();
    let maps = parts.iter().map(|&part| {
        let map = written(|writer| map(writer, part))?;
        Ok(repack::pack(&mut packer, &map))
    });
    let maps: Vec<Vec<u8>> = maps.collect::<Result<_, Full>>().map_err(|full| full.to_string())?;
    let file = written(|writer| {
        writer.put(b"H4CAMPAIGN")?;
        writer.u32(22)?;
        writer.u8((maps.len() > 1).into())?;
        if maps.len() > 1 {
            writer.u16(3)?;
            writer.string16(b"A A Test Campaign")?;
            writer.string16(b"Two small maps for tests.")?;
            // No campaign has to be won before, others may take the heroes over, and there is no choice of a hero.
            writer.put(&[0, 1])?;
            writer.u16(1)?;
            writer.u8(0)?;
            writer.count16(maps.len())?;
            maps.iter().try_for_each(|map| writer.count32(map.len()))?;
        }
        maps.iter().try_for_each(|map| writer.put(map))
    });
    let file = file.map_err(|full| full.to_string())?;
    // The reader must take it, and understand every byte.
    rebuild::rebuild("h4c", &file).ok_or("no reader for campaigns")??;
    Ok(file)
}

fn written(write: impl FnOnce(&mut Writer<'_>) -> Done) -> Result<Vec<u8>, Full> {
    let mut room = vec![0; ROOM];
    let mut writer = Writer::new(&mut room);
    write(&mut writer)?;
    let size = writer.at();
    room.truncate(size);
    Ok(room)
}

fn map(writer: &mut Writer<'_>, part: Part) -> Done {
    header(writer, part)?;
    events(writer, part)?;
    for _obelisk in 0..12 {
        writer.u16(0)?;
        writer.u8(0)?;
        writer.u16(u16::MAX)?;
    }
    for colour in [RED, BLUE] {
        // No highest level for heroes, and the usual importance.
        writer.put(&[colour, 0, 0])?;
    }
    if let Part::Artifact(only) = part {
        writer.u8(1)?;
        writer.u16(0)?;
        writer.u16(232)?;
        set(writer, 232, |artifact| artifact == u16::from(only))?;
    } else {
        // The usual artifacts.
        writer.u8(0)?;
    }
    // The usual heroes, skills and spells.
    writer.put(&[0; 3])?;
    for _direction in ["from the map before", "to the next one"] {
        writer.u16(0)?;
        writer.u16(232)?;
        set(writer, 232, |_| true)?;
    }
    for _importance in ["of artifacts", "of parchments", "of scrolls"] {
        writer.u16(0)?;
        writer.u16(0)?;
    }
    objects(writer, part)?;
    ground(writer, 2, terrain)
}

fn header(writer: &mut Writer<'_>, part: Part) -> Done {
    writer.u16(VERSION)?;
    // It needs none of the additions to the game.
    writer.u16(0)?;
    writer.u16(SIZE)?;
    writer.u8(2)?;
    writer.u32(1)?;
    writer.u8(2)?;
    writer.put(&[RED, 1, 0, 0, 1 << number(words::TOWN_KINDS, "life")])?;
    writer.put(&[BLUE, 0, 0, 0, 1 << number(words::TOWN_KINDS, "chaos")])?;
    let name = match part {
        Part::Alone => "A A Test",
        Part::EightArmies => "A A Eight Armies",
        Part::Artifact(only) => &format!("A A {}", words::ARTIFACTS.word(only)),
        Part::First => "Test 1",
        Part::Second => "Test 2",
    };
    writer.string16(name.as_bytes())?;
    writer.u8(0)?;
    writer.string16(b"A small map for tests: a siege, a combat at sea, a caravan, and a way below the ground.")?;
    writer.u16(0)?;
    writer.put(&[2, 1 << RED, 1 << BLUE])?;
    // The usual words for defeat and victory, the standard victory condition, and no scenes.
    writer.put(&[0, 0, 1, 0, 0])?;
    writer.string16(b"")?;
    writer.u8(0)
}

/// On the first day red gets rich, and in the first map of the campaign it wins.
fn events(writer: &mut Writer<'_>, part: Part) -> Done {
    writer.u16(1)?;
    writer.u16(0)?;
    writer.u16(SCRIPTS)?;
    if part == Part::First {
        writer.string16(b"win")?;
        // The owner of the event, the current player and the other one come before the colours.
        writer.u8(3 + RED)?;
    } else {
        nothing(writer)?;
    }
    writer.string16(b"")?;
    RICHES.iter().try_for_each(|&amount| writer.i32(amount))?;
    writer.string16(b"First day")?;
    writer.u16(1)?;
    writer.u16(0)?;
    writer.put(&[1 << RED, 3])?;
    // None that are called, tried again and again, or placed.
    writer.put(&[0; 6])
}

fn objects(writer: &mut Writer<'_>, part: Part) -> Done {
    writer.count32(match part {
        Part::Alone | Part::First => 13,
        Part::EightArmies => 18,
        Part::Artifact(_) | Part::Second => 14,
    })?;

    let built = ["village hall", "town hall", "fort", "caravan", "tavern", "dwelling 1", "dwelling 2"];
    let garrison = [("squire", 10), ("crossbowman", 10)];
    town(writer, 31, 25, &Town { owner: RED, name: b"Red One", built: &built, garrison: &garrison })?;
    town(writer, 46, 22, &Town { owner: RED, name: b"Red Two", built: &built, garrison: &garrison })?;
    // Walls, somebody who shoots from the towers, and enough of them for some turns.
    let built = ["village hall", "fort", "citadel", "castle", "dwelling 1"];
    let garrison = [("orc", 30), ("bandit", 60), ("medusa", 6), ("minotaur", 8)];
    town(writer, 25, 31, &Town { owner: BLUE, name: b"Blue One", built: &built, garrison: &garrison })?;
    // Without a second town blue would be out of the game with its first one.
    let built = ["village hall", "fort"];
    town(writer, 21, 47, &Town { owner: BLUE, name: b"Blue Two", built: &built, garrison: &[("orc", 5)] })?;

    // The heroes have the same skill that helps the others, and nothing else that changes attack or defense.
    let summoner = Hero {
        face: 100,
        name: b"Summoner",
        skills: &[
            ("tactics", "basic"),
            ("nature", "grandmaster"),
            ("herbalism", "grandmaster"),
            ("meditation", "grandmaster"),
            ("summoning", "grandmaster"),
        ],
        spells: &["summon wolf", "summon sprite", "summon elf", "summon tiger", "summon griffin"],
        backpack: &[],
    };
    // The game shows this artifact as Potion of Immortality.
    let immortal = Hero {
        face: 104,
        name: b"Immortal",
        skills: &[("tactics", "basic"), ("scouting", "basic")],
        spells: &[],
        backpack: &["potion_of_precognition"],
    };
    let heroes: &[Hero<'_>] = if part == Part::Second { &[immortal] } else { &[summoner, immortal] };
    // Flyers, somebody who shoots, and with the genies somebody who casts.
    let strong = [("crusader", 40), ("griffin", 15), ("crossbowman", 60), ("genie", 12)];
    army(writer, 34, 34, RED, Place::Land, heroes, &strong)?;
    if part == Part::Second {
        thing(writer, [34, 36, 0], "miscellaneous.Carryover_Hero", [(13, "carryover_hero"), (0, ""), (0, "")])?;
        writer.u16(1)?;
        writer.u8(RED)?;
        // Not one with a certain name, but the most powerful.
        writer.string16(b"")?;
    }
    army(writer, 38, 41, RED, Place::Land, &[], &[("wolf", 20)])?;
    army(writer, 50, 44, RED, Place::Ship, &[], &[("pikeman", 40), ("crossbowman", 40), ("monk", 10)])?;
    if part == Part::EightArmies {
        // Five more than the three of the other maps, on both sides of a free way.
        for (row, column) in [(39, 28), (41, 28), (43, 28), (39, 30), (41, 30)] {
            army(writer, row, column, RED, Place::Land, &[], &[("peasant", 1)])?;
        }
    }
    army(writer, 46, 48, NOBODY, Place::Sea, &[], &[("mermaid", 25)])?;
    army(writer, 38, 34, NOBODY, Place::Land, &[], &[("peasant", 50), ("halfling", 20)])?;

    // The game pairs the gates of the two levels that are nearest to each other.
    thing(writer, [33, 41, 0], "movement modifiers.Tunnel_Down", [(86, "subterranean_gate"), (0, "down"), (0, "")])?;
    writer.u16(0)?;
    thing(writer, [33, 41, 1], "movement modifiers.Tunnel_Up", [(86, "subterranean_gate"), (1, "up"), (0, "")])?;
    writer.u16(0)?;

    if let Part::Artifact(_) = part {
        thing(
            writer,
            [36, 36, 0],
            "artifacts.random artifact.Minor",
            [(60, "random_artifact"), (2, "minor"), (0, "")],
        )?;
        writer.u16(0)?;
    }

    // Only dwellings of the first level have no guards.
    let halflings = [(21, "creature_dwelling"), (29, "halfling_dwelling"), (0, "")];
    thing(writer, [36, 43, 0], "creature generators.Halfling Burrow", halflings)?;
    writer.u16(2)?;
    writer.u8(NOBODY)?;
    writer.u16(0)?;

    thing(writer, [42, 36, 0], "miscellaneous.Sign", [(83, "sign"), (0, ""), (0, "")])?;
    writer.u16(1)?;
    writer.string16(b"This is a test.")
}

fn terrain(level: u8, row: i32, column: i32) -> Terrain {
    match (level, row, column) {
        (1.., ..) => Terrain::Subterranean,
        _ if row + column >= 88 => Terrain::Water,
        _ if row + column < 70 && (0..=14).contains(&(column - row)) => Terrain::Volcanic,
        // Another ground for the combat with nobody's army.
        (_, 37..=39, 33..=35) => Terrain::Sand,
        _ => Terrain::Grass,
    }
}

/// Terrain without the soft borders between the kinds, all of it flat.
fn ground(writer: &mut Writer<'_>, levels: u8, terrain: impl Fn(u8, i32, i32) -> Terrain) -> Done {
    let shape = Shape::new(SIZE, levels).ok_or(Full)?;
    for level in 0..shape.levels() {
        for row in 0..shape.size() {
            let cells = shape.cells(row);
            for column in cells.first..cells.end {
                let terrain = terrain(level, row, column);
                // Its first texture; no road, no rock, and no rock beside it.
                writer.put(&[terrain as u8, 0, 0, 0, 0])?;
                // At the start red sees everything above the ground.
                let red = if level == 0 { 2 << (3 * RED) } else { 0 };
                writer.u32(2 << 18 | red)?;
                writer.put(&[0, 0])?;
            }
        }
    }
    for _level in 0..shape.levels() {
        for row in 0..=shape.size() {
            writer.put(&vec![0; shape.corners(row).len()])?;
        }
    }
    Ok(())
}

struct Town<'a> {
    owner: u8,
    name: &'a [u8],
    built: &'a [&'a str],
    garrison: &'a [(&'a str, i16)],
}

/// A town covers 6 x 6 cells from its place on. That of red is entered at its lower right side, that of blue at its lower
/// left one, always in the middle:
///
/// ```text
///       red  /\                  /\  blue
///          /    \              /    \
///        /        \          /        \
///        \        //         \\        /
///          \    //  .      .  \\    /
///            \/  .              . \/
/// ```
fn town(writer: &mut Writer<'_>, row: i32, column: i32, town: &Town<'_>) -> Done {
    // The game takes another picture of the same kind if that fits the buildings.
    let (picture, kind, side) = match town.owner {
        RED => ("castle.Haven.Fort R", "life", (1, "right")),
        _ => ("castle.Asylum.Fort", "chaos", (0, "left")),
    };
    let kind = (number(words::TOWN_KINDS, kind).into(), kind);
    thing(writer, [row, column, 0], picture, [(95, "town"), kind, side])?;
    town.write(writer)
}

impl Town<'_> {
    /// What follows the picture of the town and its place.
    fn write(&self, writer: &mut Writer<'_>) -> Done {
        writer.u16(4)?;
        // Two sets of spells for the guild, as nearly all maps of the game have them.
        spells(writer, |_| false)?;
        spells(writer, |_| true)?;

        writer.u16(8)?;
        writer.u8(self.owner)?;
        writer.string16(self.name)?;
        writer.u8(1)?;
        stacks(writer, &[], self.garrison)?;
        writer.u8(1)?;
        let built: Vec<u16> = self.built.iter().map(|word| number(words::BUILDINGS, word).into()).collect();
        set(writer, 43, |building| built.contains(&building))?;
        set(writer, 43, |_| true)?;
        no_events(writer, 4)?;
        // The usual skills in its school, and the usual importance.
        writer.put(&[0, 0])
    }
}

/// Where an army is.
#[derive(Clone, Copy)]
enum Place {
    Land,
    /// In a ship.
    Ship,
    /// In the water itself, as mermaids and sea monsters can be.
    Sea,
}

fn army(
    writer: &mut Writer<'_>,
    row: i32,
    column: i32,
    owner: u8,
    place: Place,
    heroes: &[Hero<'_>],
    creatures: &[(&str, i16)],
) -> Done {
    army_start(writer, row, column, owner, heroes, creatures)?;
    // Nobody's army stays near its place, the others are free.
    writer.u8(0)?;
    army_end(writer, place)
}

/// The first part of an army, up to how far it goes by itself.
fn army_start(
    writer: &mut Writer<'_>,
    row: i32,
    column: i32,
    owner: u8,
    heroes: &[Hero<'_>],
    creatures: &[(&str, i16)],
) -> Done {
    [row, column, 0].iter().try_for_each(|&number| writer.i32(number))?;
    writer.u8(1)?;
    writer.u16(9)?;
    writer.u8(owner)?;
    stacks(writer, heroes, creatures)
}

fn army_end(writer: &mut Writer<'_>, place: Place) -> Done {
    no_events(writer, 3)?;
    writer.u8(match place {
        Place::Ship => number(words::TOWN_KINDS, "life"),
        Place::Land | Place::Sea => 0xff,
    })?;
    // The usual importance, and no more creatures than these.
    writer.put(&[0, 0])
}

/// The seven places of an army, the heroes first.
fn stacks(writer: &mut Writer<'_>, heroes: &[Hero<'_>], creatures: &[(&str, i16)]) -> Done {
    writer.u16(0)?;
    for hero in heroes {
        writer.u8(1)?;
        hero.write(writer)?;
    }
    for &(word, count) in creatures {
        writer.u8(0)?;
        writer.u16(1)?;
        writer.u16(number(words::CREATURES, word).into())?;
        writer.i16(count)?;
        writer.u16(0)?;
    }
    (heroes.len() + creatures.len()..7).try_for_each(|_| writer.u8(0xff))
}

#[derive(Clone, Copy)]
struct Hero<'a> {
    /// Number in the game's list of heroes, for the picture. Name, skills and spells are ours.
    face: u16,
    name: &'a [u8],
    skills: &'a [(&'a str, &'a str)],
    spells: &'a [&'a str],
    backpack: &'a [&'a str],
}

impl Hero<'_> {
    fn write(&self, writer: &mut Writer<'_>) -> Done {
        writer.u16(10)?;
        writer.u16(self.face)?;
        // The class that follows from the skills, and the gender of the face.
        writer.put(&[0xff, 0xff])?;
        // The level that follows from the skills. A hero of a higher one gets more skills, which the game chooses.
        writer.u8(0)?;
        writer.put(&[0; 4])?;
        writer.string16(b"")?;
        writer.string16(self.name)?;

        let mut masteries = [0xff; 36];
        for (skill, mastery) in self.skills {
            masteries[usize::from(number(words::SKILLS, skill))] = number(words::MASTERIES, mastery);
        }
        writer.u8(1)?;
        writer.put(&masteries)?;
        let known: Vec<u16> = self.spells.iter().map(|word| number(words::SPELLS, word).into()).collect();
        spells(writer, |spell| known.contains(&spell))?;

        // Nothing at the 14 places of the body.
        writer.put(&[0; 14])?;
        writer.count16(self.backpack.len())?;
        self.backpack.iter().try_for_each(|word| writer.u16(number(words::ARTIFACTS, word).into()))?;
        no_events(writer, 3)?;
        writer.u8(0)
    }
}

/// An object that is no army, up to the version of its data.
fn thing(writer: &mut Writer<'_>, place: [i32; 3], picture: &str, kind: [(u16, &str); 3]) -> Done {
    place.iter().try_for_each(|&number| writer.i32(number))?;
    writer.u8(0)?;
    writer.string16(picture.as_bytes())?;
    writer.u16(0)?;
    kind.iter().try_for_each(|(number, word)| {
        writer.u16(*number)?;
        writer.string16(word.as_bytes())
    })
}

/// The lists of an object's events, in which nothing happens.
fn no_events(writer: &mut Writer<'_>, built_in: usize) -> Done {
    for _event in 0..built_in {
        writer.u16(0)?;
        writer.u16(SCRIPTS)?;
        nothing(writer)?;
        writer.string16(b"")?;
        writer.put(&[0; 28])?;
        // For everybody.
        writer.put(&[0x7f, 3])?;
    }
    // Of the calendar, called ones, and those that are tried again and again.
    writer.put(&[0; 6])
}

/// The script without an action.
fn nothing(writer: &mut Writer<'_>) -> Done {
    writer.string16(b"seq")?;
    writer.u16(0)
}

fn spells(writer: &mut Writer<'_>, has: impl Fn(u16) -> bool) -> Done {
    writer.u8(2)?;
    set(writer, 188, has)
}

/// One bit for each number, the lowest bit of the first byte for 0.
fn set(writer: &mut Writer<'_>, count: u16, has: impl Fn(u16) -> bool) -> Done {
    (0..count.div_ceil(8)).try_for_each(|byte| {
        let bits = (0..8).filter(|bit| 8 * byte + bit < count && has(8 * byte + bit));
        writer.u8(bits.map(|bit| 1 << bit).sum())
    })
}

/// The number of a word of the game.
///
/// # Panics
/// If the game does not know the word: then the map above is wrong.
fn number(list: Words, word: &str) -> u8 {
    list.number(&word.replace(' ', "_")).unwrap_or_else(|| panic!("{}: {word}", list.what))
}
