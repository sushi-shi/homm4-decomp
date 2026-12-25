//! Armies, creatures, heroes and artifacts.
//!
//! ```text
//! army       version(2)  owner(1)  creatures  patrol  events  boat(1) importance(1) starts(1)
//! creatures  version(2)  seven stacks, in the order of the places in the window
//! stack      kind(1): -1 nothing, 0 creature, 1 hero
//! ```

use homm4_read::{Full, Reader, Writer};

use crate::event::Order;
use crate::{
    counted, flag, optional, version16, write_all, write_counted, write_optional, ArtifactKind, Colour, CreatureKind,
    Error, Events, HeroKind, Items, Mastery, Spell, SpellSet, Why,
};

/// An artifact.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Artifact {
    /// One without a spell.
    Plain(ArtifactKind),
    /// Kind 124, which teaches a spell. The game also lets 188 pass, one more than there are: then nothing.
    Parchment(Option<Spell>),
    /// Kind 166, with which a spell can be cast. The same.
    Scroll(Option<Spell>),
    /// 248, one more than there are artifacts; the game lets it pass.
    BehindTheLast,
}

impl Artifact {
    const PARCHMENT: u16 = 124;
    const SCROLL: u16 = 166;

    /// Follows `read_from_map` at `0x00664640`.
    pub(crate) fn read(reader: &mut Reader<'_>, (): ()) -> Result<Self, Error> {
        let spell = |reader: &mut Reader<'_>| match (reader.at(), reader.u16()?) {
            (_, Spell::COUNT) => Ok::<_, Error>(None),
            (at, number) => Spell::check(at, number).map(Some),
        };
        let at = reader.at();
        Ok(match reader.u16()? {
            Self::PARCHMENT => Self::Parchment(spell(reader)?),
            Self::SCROLL => Self::Scroll(spell(reader)?),
            ArtifactKind::COUNT => Self::BehindTheLast,
            number => Self::Plain(ArtifactKind::check(at, number)?),
        })
    }

    pub(crate) fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        let (kind, spell) = match *self {
            Self::Plain(kind) => return kind.write16(writer),
            Self::BehindTheLast => return writer.u16(ArtifactKind::COUNT),
            Self::Parchment(spell) => (Self::PARCHMENT, spell),
            Self::Scroll(spell) => (Self::SCROLL, spell),
        };
        writer.u16(kind)?;
        writer.u16(spell.map_or(Spell::COUNT, Spell::number))
    }
}

/// One of the seven places of an army.
#[derive(Clone, Copy, Debug)]
pub enum Stack<'a> {
    /// Nobody.
    Empty,
    /// Creatures of one kind.
    Creature(Creature<'a>),
    /// A hero.
    Hero(Hero<'a>),
}

impl<'a> Stack<'a> {
    /// Follows `reconstruct_stack_from_map` at `0x00640b50`.
    fn read(reader: &mut Reader<'a>, (): ()) -> Result<Self, Error> {
        let at = reader.at();
        Ok(match reader.u8()?.cast_signed() {
            -1 => Self::Empty,
            0 => Self::Creature(Creature::read(reader)?),
            1 => Self::Hero(Hero::read(reader)?),
            found => return Err(Why::Value { at, what: "the kind of a stack", found: found.into() }.into()),
        })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        match self {
            Self::Empty => writer.u8(0xff),
            Self::Creature(creature) => {
                writer.u8(0)?;
                creature.write(writer)
            }
            Self::Hero(hero) => {
                writer.u8(1)?;
                hero.write(writer)
            }
        }
    }
}

/// The seven stacks of an army; `t_creature_array::read_from_map` at `0x00640d00`.
pub(crate) fn stacks<'a>(reader: &mut Reader<'a>) -> Result<Items<'a, Stack<'a>>, Error> {
    version16(reader, "an army's creatures", 0)?;
    Items::read(reader, 7, (), Stack::read)
}

pub(crate) fn write_stacks<'a>(stacks: &Items<'a, Stack<'a>>, writer: &mut Writer<'_>) -> Result<(), Full> {
    writer.u16(0)?;
    write_all(writer, stacks, Stack::write)
}

/// Creatures of one kind.
///
/// Follows `t_creature::read_from_map` at `0x0063e0f0`.
#[derive(Clone, Copy, Debug)]
pub struct Creature<'a> {
    /// The kind; nothing if the file says -1.
    pub kind: Option<CreatureKind>,
    /// How many. For 0 the game takes as many as a random monster of this level has.
    pub count: i16,
    /// What they carry; from version 1.
    pub backpack: Option<Items<'a, Artifact>>,
}

impl<'a> Creature<'a> {
    fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let version = version16(reader, "creatures", 1)?;
        let at = reader.at();
        let kind = match reader.i16()? {
            -1 => None,
            number => Some(CreatureKind::check(at, number)?),
        };
        let count = reader.i16()?;
        let backpack = (version >= 1).then(|| counted(reader, (), Artifact::read)).transpose()?;
        Ok(Self { kind, count, backpack })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        let Self { kind, count, backpack } = self;
        writer.u16(backpack.is_some().into())?;
        writer.u16(kind.map_or(0xffff, CreatureKind::number))?;
        writer.i16(*count)?;
        backpack.iter().try_for_each(|backpack| write_counted(writer, backpack, Artifact::write))
    }
}

/// A hero as the map maker has changed him.
///
/// ```text
/// version(2)  portrait(2)  class(1)  gender(1)  level(1)
/// damage  hit points  speed(1)  spell points(1)            the first two of 2 bytes, from version 10 of 1 byte
/// biography  name
/// flag(1) { masteries(36) }  spells
/// 14 x { flag(1) { artifact } }  backpack
/// events  from 9: importance(1)
/// ```
///
/// Follows `t_hero::read_from_map` at `0x0072f4e0`.
#[derive(Clone, Copy, Debug)]
pub struct Hero<'a> {
    /// 8 to 10.
    pub version: u16,
    /// The hero of the game's list; nothing for any. The game refuses one whose portrait is not among its resources,
    /// which cannot be seen here.
    pub kind: Option<HeroKind>,
    /// Class, from 0 to 47; nothing for the one that follows from the skills.
    pub class: Option<u8>,
    /// Gender, 0 or 1; nothing for the one of the portrait.
    pub gender: Option<u8>,
    /// The level.
    pub level: i8,
    /// Added to the numbers every hero begins with.
    pub bonus: Bonus,
    /// The story of the hero's life; empty for the usual one.
    pub biography: &'a [u8],
    /// The name; empty for the usual one.
    pub name: &'a [u8],
    /// The mastery of each of the 36 skills; nothing if the usual ones are taken.
    pub skills: Option<Items<'a, Option<Mastery>>>,
    /// The spells the hero knows.
    pub spells: SpellSet<'a>,
    /// The artifacts at the 14 places of the body.
    pub worn: Items<'a, Option<Artifact>>,
    /// The other artifacts.
    pub backpack: Items<'a, Artifact>,
    /// The events of the hero.
    pub events: Events<'a>,
    /// How much the hero matters to the computer players, "AI Priority" in the campaign editor: 0 normal, 1 high, 2 vital. From
    /// version 9. The game keeps and saves it, but no use was found.
    pub importance: u8,
}

/// What a hero has more than others.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Bonus {
    /// Damage.
    pub damage: u16,
    /// Hit points.
    pub hit_points: u16,
    /// Speed.
    pub speed: u8,
    /// Spell points.
    pub spell_points: u8,
}

impl<'a> Hero<'a> {
    pub(crate) fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let at = reader.at();
        let version = reader.u16()?;
        if !(8..=10).contains(&version) {
            return Err(Why::Version { at, what: "a hero", found: version.into() }.into());
        }
        let at = reader.at();
        let kind = match reader.i16()? {
            -1 => None,
            number => Some(HeroKind::check(at, number)?),
        };
        let class = choice(reader, "a class", 48)?;
        let gender = choice(reader, "a gender", 2)?;
        let level = reader.u8()?.cast_signed();
        let number = |reader: &mut Reader<'a>| match version {
            10.. => reader.u8().map(u16::from),
            _ => reader.u16(),
        };
        let bonus = Bonus {
            damage: number(reader)?,
            hit_points: number(reader)?,
            speed: reader.u8()?,
            spell_points: reader.u8()?,
        };
        let (biography, name) = (reader.string16()?, reader.string16()?);
        let skills = optional(reader, |reader| {
            Items::read(reader, 36, (), |reader, ()| match reader.rest().first() {
                Some(0xff) => reader.u8().map(|_| None).map_err(Error::from),
                _ => Mastery::read(reader, ()).map(Some),
            })
        })?;
        let spells = SpellSet::read(reader)?;
        let worn = Items::read(reader, 14, (), |reader, ()| optional(reader, |reader| Artifact::read(reader, ())))?;
        let backpack = counted(reader, (), Artifact::read)?;
        let events = Events::read(reader, Order::Army)?;
        let importance = if version >= 9 { reader.u8()? } else { 0 };
        Ok(Self {
            version,
            kind,
            class,
            gender,
            level,
            bonus,
            biography,
            name,
            skills,
            spells,
            worn,
            backpack,
            events,
            importance,
        })
    }

    pub(crate) fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        let Bonus { damage, hit_points, speed, spell_points } = self.bonus;
        writer.u16(self.version)?;
        writer.u16(self.kind.map_or(0xffff, HeroKind::number))?;
        writer.u8(self.class.unwrap_or(0xff))?;
        writer.u8(self.gender.unwrap_or(0xff))?;
        writer.u8(self.level.cast_unsigned())?;
        for number in [damage, hit_points] {
            match self.version {
                10.. => writer.count8(number.into())?,
                _ => writer.u16(number)?,
            }
        }
        writer.put(&[speed, spell_points])?;
        writer.string16(self.biography)?;
        writer.string16(self.name)?;
        write_optional(writer, self.skills.as_ref(), |skills, writer| {
            write_all(writer, skills, |mastery, writer| match mastery {
                None => writer.u8(0xff),
                Some(mastery) => mastery.write8(writer),
            })
        })?;
        self.spells.write(writer)?;
        write_all(writer, &self.worn, |artifact, writer| write_optional(writer, artifact.as_ref(), Artifact::write))?;
        write_counted(writer, &self.backpack, Artifact::write)?;
        self.events.write(writer, Order::Army)?;
        if self.version >= 9 {
            writer.u8(self.importance)?;
        }
        Ok(())
    }
}

/// A byte below `end`, or -1 for nothing.
fn choice(reader: &mut Reader<'_>, what: &'static str, end: u8) -> Result<Option<u8>, Error> {
    if reader.rest().first() == Some(&0xff) {
        reader.u8()?;
        return Ok(None);
    }
    crate::below(reader, what, end).map(Some)
}

/// How far an army goes by itself.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Patrol {
    /// The file says nothing: an army of nobody stays near its place, the others are free.
    Usual,
    /// It is free, because the radius is below 0.
    Free {
        /// Kept only for the file: 1 in all maps of the game.
        stance: i8,
        /// The same: -1 in all of them.
        radius: i8,
    },
    /// As the file has it.
    Within {
        /// How it behaves. 0: it stays near its place, within 3 cells whatever the radius says, attacks what comes near and
        /// goes back. 1: it wanders inside the radius.
        stance: i8,
        /// How many cells it goes away from its place.
        radius: u8,
    },
}

impl Patrol {
    fn read(reader: &mut Reader<'_>) -> Result<Self, Error> {
        let (stance, radius) = (reader.u8()?.cast_signed(), reader.u8()?.cast_signed());
        Ok(match u8::try_from(radius) {
            Ok(radius) => Self::Within { stance, radius },
            Err(_) => Self::Free { stance, radius },
        })
    }

    /// Before version 5 there is no flag for the usual one.
    fn write(self, writer: &mut Writer<'_>, version: u16) -> Result<(), Full> {
        let numbers = match self {
            Self::Usual => None,
            Self::Free { stance, radius } => Some([stance, radius].map(i8::cast_unsigned)),
            Self::Within { stance, radius } => Some([stance.cast_unsigned(), radius]),
        };
        if version >= 5 {
            writer.u8(numbers.is_some().into())?;
        }
        writer.put(numbers.as_ref().map_or(&[], |numbers| &numbers[..]))
    }
}

/// An army on the map.
///
/// ```text
/// version(2)  0: nothing more
/// from 2: owner(1)
/// before 3: flag(1), 0: creatures, else version(2) and one stack; from 3: creatures
/// from 5: flag(1), 0: no patrol; from 4: { stance(1) radius(1) }
/// from 6: events
/// from 7: boat(1)
/// from 8: importance(1)
/// from 9: start creatures(1)
/// ```
///
/// Follows `t_army::read_from_map` at `0x00523a30`.
#[derive(Clone, Copy, Debug)]
pub struct Army<'a> {
    /// 0 to 9.
    pub version: u16,
    /// Who leads it; from version 2.
    pub owner: Option<Colour>,
    /// Its creatures and heroes; from version 1. Before version 3 there can be one stack only.
    pub stacks: Option<Items<'a, Stack<'a>>>,
    /// How far it goes.
    pub patrol: Patrol,
    /// Its events; from version 6.
    pub events: Option<Events<'a>>,
    /// The boat it is in, one of six that look like the kinds of town; from version 7. An army with nobody in it is an
    /// empty boat; `is_boat` at `0x00525b60`.
    pub boat: Option<u8>,
    /// How much it matters to the computer players, "AI Priority" in the campaign editor: 0 normal, 1 high, 2 vital.
    /// From version 8. The army keeps it, and hands it on to the army that comes back in its place.
    pub importance: u8,
    /// Whether it gets the first two creatures of a kind of town at the start of the game: the kind of its owner's
    /// towns, for an army of nobody that of its leader, and for an empty boat that of the boat. From version 9.
    pub start_creatures: bool,
}

impl<'a> Army<'a> {
    pub(crate) fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let version = version16(reader, "an army", 9)?;
        let mut army = Self {
            version,
            owner: None,
            stacks: None,
            patrol: Patrol::Usual,
            events: None,
            boat: None,
            importance: 0,
            start_creatures: false,
        };
        if version == 0 {
            return Ok(army);
        }
        if version >= 2 {
            army.owner = Colour::owner(reader)?;
        }
        army.stacks = Some(if version < 3 && flag(reader)? {
            version16(reader, "a single stack", 0)?;
            Items::read(reader, 1, (), Stack::read)?
        } else {
            stacks(reader)?
        });
        if version >= 4 && (version < 5 || flag(reader)?) {
            army.patrol = Patrol::read(reader)?;
        }
        if version >= 6 {
            army.events = Some(Events::read(reader, Order::Army)?);
        }
        if version >= 7 {
            army.boat = choice(reader, "a boat", 6)?;
        }
        if version >= 8 {
            army.importance = reader.u8()?;
        }
        army.start_creatures = version >= 9 && flag(reader)?;
        Ok(army)
    }

    pub(crate) fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        let Self { version, owner, stacks, patrol, events, boat, importance, start_creatures } = self;
        writer.u16(*version)?;
        if *version >= 2 {
            Colour::write_owner(*owner, writer)?;
        }
        if let Some(stacks) = stacks {
            if *version < 3 {
                writer.u8((stacks.len() == 1).into())?;
            }
            write_stacks(stacks, writer)?;
        }
        if *version >= 4 {
            patrol.write(writer, *version)?;
        }
        if let Some(events) = events {
            events.write(writer, Order::Army)?;
        }
        if *version >= 7 {
            writer.u8(boat.unwrap_or(0xff))?;
        }
        if *version >= 8 {
            writer.u8(*importance)?;
        }
        if *version >= 9 {
            writer.u8((*start_creatures).into())?;
        }
        Ok(())
    }
}
