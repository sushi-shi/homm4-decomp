//! Towns.

use homm4_map::{CreatureKind, Skill, Spell};
use homm4_read::{Full, Reader, Writer};

use crate::part::record;
use crate::view::inside;
use crate::{
    As, Building, CreatureArray, Error, Fixed, Hero, Importance, Key, Known, Label, Listed, Name, Of, OldTownEvents,
    Part, Place, Set, Terrain, Text, TownEvents, TownKind, Unset, Versioned, View,
};

record! {
    /// What a town has in every form of it; `t_abstract_town::read` at `0x004167e0`, `write` at `0x00416600`.
    pub struct TownHead<'a> {
        /// The number of the player in the list of the players, -1 for nobody.
        owner: i8,
        buildings: Set<'a, Building>,
        allowed_buildings: Set<'a, Building>,
        oldest_garrison: Of<0, CreatureArray<'a>> [..14],
        old_garrison: Of<1, CreatureArray<'a>> [14..19],
        garrison: Versioned<CreatureArray<'a>> [19..],
        name: Text<'a>,
        /// If not, the game has chosen the name.
        named_by_the_map: bool [10..],
        kind: As<i32, TownKind>,
        oldest_events: Of<0, OldTownEvents<'a>> [5..6],
        old_events: Versioned<OldTownEvents<'a>> [6..9],
        events: Versioned<TownEvents<'a>> [9..],
        importance: As<u8, Importance> [16..],
    }
}

record! {
    /// A spell of the mage guild, as it lies in the memory of the game.
    pub struct GuildSpell {
        spell: As<i32, Spell>,
        /// Whether the guild has the level for it.
        available: bool,
        filler: Unset<3>,
    }
}

record! {
    /// What a town on the map has more, up to its schools.
    pub struct TownBody<'a> {
        /// The creatures that wait in each dwelling, in parts of 256 of a creature; before 17 in smaller parts.
        population: Fixed<'a, i32, 8>,
        terrain: As<i32, Terrain>,
        spells: Listed<'a, u8, GuildSpell>,
        portal_creature: As<i16, CreatureKind> [1..],
        /// How much the creatures of the portal cost, in experience.
        portal_experience: i32 [1..],
        /// Days until the tavern has somebody again.
        tavern_delay: u8 [2..],
        abbey_skills: Listed<'a, u8, As<u8, Skill>> [3..11],
        seminary_skills: Listed<'a, u8, As<u8, Skill>> [4..11],
        school_skills: Listed<'a, u8, As<u8, Skill>> [11..],
    }
}

/// Numbers with which heroes remember that they have been in a building of the town. The file has them only for the
/// buildings that stand.
///
/// ```text
/// from 7: { number(4) } if there is a grove, an arena or an academy  { number(4) } if there are training grounds
/// ```
#[derive(Clone, Copy, Debug)]
pub struct VisitNumbers {
    /// Of the grove, the arena or the academy.
    pub school: Option<i32>,
    /// Of the training grounds.
    pub training_grounds: Option<i32>,
}

record! {
    /// A hero of another player in the prison.
    pub struct Prisoner<'a>[hero] {
        /// The number of the player in the list of the players.
        player: i32,
        hero: Versioned<Hero<'a>>,
    }
}

record! {
    /// The last part of a town.
    pub struct TownTail<'a> {
        nobody_reads_it: bool [8..10],
        prisoners: Listed<'a, u8, Prisoner<'a>> [12..],
        /// What the treasury has paid on the last day, in parts of 256 of a gold piece.
        treasury_income: u32 [13..],
        mana_vortex_delay: u8 [14..],
        /// Days until the town can build again.
        building_delay: u8 [18..],
    }
}

/// A town; `t_town::read` at `0x0089bf40`, `write` at `0x0089bb60`.
#[derive(Clone, Copy, Debug)]
pub struct Town<'a> {
    /// What every form of a town has.
    pub head: TownHead<'a>,
    /// What waits in it.
    pub body: TownBody<'a>,
    /// For which buildings there is a number.
    pub visits: VisitNumbers,
    /// Prisoners and what works only on some days.
    pub tail: TownTail<'a>,
}

impl Known for Town<'_> {
    const WHAT: &'static str = "a town";
    const LAST: u16 = 19;
}

/// The numbers of the buildings with a [`VisitNumbers::school`].
const ACADEMY: u16 = 34;
const GROVE: u16 = 39;
const ARENA: u16 = 42;
/// The number of the training grounds.
const TRAINING_GROUNDS: u16 = 35;

impl<'a> Part<'a> for Town<'a> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        let head = TownHead::read(reader, place)?;
        let body = TownBody::read(reader, place)?;
        let mut number = |buildings: &[u16]| {
            let stands = head.buildings.iter().any(|building| buildings.contains(&building.number()));
            (place.version >= 7 && stands).then(|| i32::read(reader, place)).transpose()
        };
        let visits =
            VisitNumbers { school: number(&[ACADEMY, GROVE, ARENA])?, training_grounds: number(&[TRAINING_GROUNDS])? };
        Ok(Self { head, body, visits, tail: TownTail::read(reader, place)? })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.head.write(writer)?;
        self.body.write(writer)?;
        let VisitNumbers { school, training_grounds } = self.visits;
        [school, training_grounds].iter().flatten().try_for_each(|&number| writer.i32(number))?;
        self.tail.write(writer)
    }

    fn show(&self, view: &mut dyn View) {
        self.head.show(view);
        self.body.show(view);
        let VisitNumbers { school, training_grounds } = &self.visits;
        for (name, number) in [("school_number", school), ("training_grounds_number", training_grounds)] {
            if let Some(number) = number {
                inside(view, Name::Field(name), |view| number.show(view));
            }
        }
        self.tail.show(view);
    }

    fn label(&self) -> Option<Label<'a>> {
        self.head.name.label()
    }
}
