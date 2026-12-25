//! What stands in the seven places of an army or a garrison.
//!
//! ```text
//! stacks     version(2)  7 x { 0 nothing, 1 creatures, 2 hero (1) }  first place  patrol  formation  importance
//! creatures  version(2)  shared part  kind(4)  number(4)  fraction(2)
//! hero       version(2)  shared part  and what hero.rs has
//! ```

use homm4_map::{CreatureKind, Spell};
use homm4_read::{Full, Reader, Writer};

use crate::names::keys;
use crate::part::{choice, record};
use crate::{Artifact, As, Each, Error, Fixed, Hero, Listed, Nothing, Part, Place, Set, Text, Versioned, View, Why};

keys! {
    /// What a bonus can change.
    Stat, "a number of a stack", &[
        "luck", "morale", "attack", "unknown_3", "defense", "adventure_movement", "speed", "maximum_spell_points",
        "grass_mastery", "rough_mastery", "swamp_mastery", "volcanic_mastery", "snow_mastery", "sand_mastery",
        "dirt_mastery", "unknown_15",
    ];
    /// What an army that no person leads does while it waits.
    Patrol, "a way to patrol", &["none", "guard", "wander"];
    /// How an army stands when a fight begins. The last three belong to the place of the fight.
    Formation, "a formation", &["loose", "tight", "square", "fort", "castle", "bridge"];
    /// How much something matters to the computer players.
    Importance, "an importance", &["normal", "high", "vital"];
}

record! {
    /// The kind of an adventure object: three numbers, each with its word; `read` at `0x00465e50`, `write` at
    /// `0x00466260`. When they do not agree, the game takes the word.
    pub struct ObjectKind<'a>: "a kind of object", 0 {
        kind: u16,
        word: Text<'a>,
        subtype: u16,
        subtype_word: Text<'a>,
        second_subtype: u16,
        second_subtype_word: Text<'a>,
    }
}

record! {
    /// Something that changes a stack until it is used up.
    pub struct TemporaryBonus<'a> {
        amount: i32,
        stat: As<i32, Stat>,
        /// The kind of the object that gave it. No object gives the same stack a second one.
        source: Versioned<ObjectKind<'a>>,
    }
}

record! {
    /// Something that changes a stack for some days.
    pub struct TimedBonus<'a> {
        amount: i32,
        stat: As<u8, Stat>,
        source: Versioned<ObjectKind<'a>>,
        days: u16,
    }
}

record! {
    /// What creatures and heroes share; `t_stack_with_backpack::read_header` at `0x00652f90`, `write_header` at
    /// `0x00653410`. The version in front of it is that of the whole.
    pub struct SharedPart<'a> {
        old_bonuses: Fixed<'a, i32, 8> [..7],
        /// What lasts and changes the numbers of the stack.
        bonuses: Each<'a, Stat, i32> [7..],
        old_movement: i32 [..18],
        /// The movement that is left on the map, without the bonuses of the army.
        movement: f32 [18..],
        temporary_bonuses: Listed<'a, u16, TemporaryBonus<'a>>,
        timed_bonuses: Listed<'a, u16, TimedBonus<'a>> [6..],
        backpack: Listed<'a, u16, Artifact<'a>>,
        /// The spells that work on the stack.
        active_spells: SpellSet<'a> [13..],
    }
}

/// A set of spells with a version in one byte in front; `read` at `0x00865be0`.
///
/// Older sets have fewer spells, and the oldest has them in another order. They are refused: there is none to try it
/// with.
#[derive(Clone, Copy, Debug)]
pub struct SpellSet<'a>(pub Set<'a, Spell>);

const SPELL_SET_VERSION: u8 = 2;

impl<'a> Part<'a> for SpellSet<'a> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        let at = reader.at();
        match reader.u8()? {
            SPELL_SET_VERSION => Ok(Self(Set::read(reader, place)?)),
            found => Err(Why::Version { at, what: "a set of spells", found: found.into() }.into()),
        }
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u8(SPELL_SET_VERSION)?;
        self.0.write(writer)
    }

    fn show(&self, view: &mut dyn View) {
        self.0.show(view);
    }
}

record! {
    /// Creatures of one kind; `t_creature::read` at `0x0063e000`, `write` at `0x0063df50`.
    pub struct CreatureStack<'a>: "creatures", 23 {
        shared: SharedPart<'a>,
        kind: As<i32, CreatureKind>,
        number: i32,
        /// What has grown beyond the number, in parts of 256 of a creature.
        fraction: u16 [2..],
    }
}

choice! {
    /// One of the seven places.
    pub enum Stack<'a> by u8, "a stack" {
        0 "nothing" => Empty(Nothing),
        1 "creatures" => Creatures(Versioned<CreatureStack<'a>>),
        2 "hero" => Hero(Versioned<Hero<'a>>),
    }
}

record! {
    /// A place of the map in ten bytes.
    pub struct ShortPoint {
        row: i32,
        column: i32,
        level: i8,
        on_bridge: bool,
    }
}

record! {
    /// An army or a garrison; `t_creature_array::read_version` at `0x00640680`, `write` at `0x006403b0`.
    pub struct CreatureArray<'a>: "the stacks of an army", 3 {
        stacks: Fixed<'a, Stack<'a>, 7>,
        /// Where the army stood first; all three numbers are -1 if it was not on the map.
        first_place: ShortPoint [1..],
        patrol: As<u8, Patrol> [1..],
        /// How far it goes, -1 without a limit.
        patrol_radius: i8 [1..],
        formation: As<i8, Formation> [2..],
        importance: As<i32, Importance> [3..],
    }
}
