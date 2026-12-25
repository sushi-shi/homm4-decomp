//! Numbers that name a row of one of the game's tables, and sets of them.

use homm4_read::{Full, Reader, Writer};

use crate::{Error, Why};

macro_rules! numbers {
    ($($(#[$doc:meta])* $name:ident, $what:literal, below $end:literal;)*) => {$(
        $(#[$doc])*
        #[derive(Clone, Copy, Debug, PartialEq, Eq, PartialOrd, Ord)]
        pub struct $name(u16);

        impl $name {
            /// How many there are.
            pub const COUNT: u16 = $end;

            /// The number, if there is one like this.
            #[must_use]
            pub const fn new(number: u16) -> Option<Self> {
                if number < Self::COUNT { Some(Self(number)) } else { None }
            }

            /// The number.
            #[must_use]
            pub const fn number(self) -> u16 {
                self.0
            }

            /// Writes it as one byte.
            #[allow(dead_code)]
            pub(crate) fn write8(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
                writer.count8(self.0.into())
            }

            /// Writes it as two bytes.
            #[allow(dead_code)]
            pub(crate) fn write16(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
                writer.u16(self.0)
            }

            /// Checks a number that was stored at `at`.
            #[allow(dead_code)]
            pub(crate) fn check(at: usize, found: impl Into<i64>) -> Result<Self, Error> {
                let found = found.into();
                u16::try_from(found)
                    .ok()
                    .and_then(Self::new)
                    .ok_or_else(|| Why::Value { at, what: $what, found }.into())
            }
        }
    )*};
}

numbers! {
    /// Colour of a player.
    Colour, "a colour", below 6;
    /// An artifact.
    ArtifactKind, "an artifact", below 248;
    /// A creature.
    CreatureKind, "a creature", below 74;
    /// A hero of the game's list; its row gives the portrait.
    HeroKind, "a hero", below 312;
    /// A skill of heroes.
    Skill, "a skill", below 36;
    /// How well a skill is known: basic, advanced, expert, master, grandmaster.
    Mastery, "a mastery", below 5;
    /// A spell.
    Spell, "a spell", below 188;
}

impl Colour {
    pub(crate) fn read(reader: &mut Reader<'_>, (): ()) -> Result<Self, Error> {
        let at = reader.at();
        Self::check(at, reader.u8()?)
    }

    /// The owner of an object: a colour, or 6 for nobody.
    pub(crate) fn owner(reader: &mut Reader<'_>) -> Result<Option<Self>, Error> {
        crate::below(reader, "an owner", 7).map(|number| Self::new(number.into()))
    }

    pub(crate) fn write_owner(owner: Option<Self>, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.count8(owner.map_or(Self::COUNT, Self::number).into())
    }
}

impl Skill {
    pub(crate) fn read(reader: &mut Reader<'_>, (): ()) -> Result<Self, Error> {
        let at = reader.at();
        Self::check(at, reader.u8()?)
    }
}

impl Mastery {
    pub(crate) fn read(reader: &mut Reader<'_>, (): ()) -> Result<Self, Error> {
        let at = reader.at();
        Self::check(at, reader.u8()?)
    }
}

/// A set of numbers, one bit for each, the lowest bit of the first byte for 0.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Bits<'a> {
    count: u16,
    bytes: &'a [u8],
}

impl<'a> Bits<'a> {
    /// Reads `count` bits; those left over in the last byte say nothing.
    pub(crate) fn read(reader: &mut Reader<'a>, count: u16) -> Result<Self, Error> {
        Ok(Self { count, bytes: reader.take(usize::from(count).div_ceil(8))? })
    }

    /// The bits alone.
    pub(crate) fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.put(self.bytes)
    }

    /// How many numbers the set can hold.
    #[must_use]
    pub const fn capacity(&self) -> u16 {
        self.count
    }

    /// The numbers in the set.
    pub fn iter(&self) -> impl Iterator<Item = u16> + 'a {
        let Self { count, bytes } = *self;
        (0..count).filter(move |&number| bytes[usize::from(number / 8)] >> (number % 8) & 1 != 0)
    }

    /// 36 skills with a version in front that must be 0; `t_skill_set::read` at `0x00857ec0`.
    pub(crate) fn skills(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let at = reader.at();
        match reader.u8()? {
            0 => Self::read(reader, Skill::COUNT),
            found => Err(Why::Version { at, what: "a skill set", found: found.into() }.into()),
        }
    }

    pub(crate) fn write_skills(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u8(0)?;
        self.write(writer)
    }

    /// Artifacts: a version that the game reads and never looks at, the number of bits, and the bits.
    ///
    /// Follows `t_artifact_set::read` at `0x005515c0`.
    pub(crate) fn artifacts(reader: &mut Reader<'a>) -> Result<Self, Error> {
        reader.u16()?;
        Self::sized(reader, "the size of an artifact set", ArtifactKind::COUNT)
    }

    pub(crate) fn write_artifacts(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(0)?;
        self.write_sized(writer)
    }

    /// A set with its size in front; numbers behind its end are not in it.
    pub(crate) fn sized(reader: &mut Reader<'a>, what: &'static str, most: u16) -> Result<Self, Error> {
        let at = reader.at();
        let count = reader.u16()?;
        if count > most {
            return Err(Why::Value { at, what, found: count.into() }.into());
        }
        Self::read(reader, count)
    }

    pub(crate) fn write_sized(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(self.count)?;
        self.write(writer)
    }
}

/// A set of spells as heroes and shrines have it.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum SpellSet<'a> {
    /// 184 spells in the order of an older game; the table at `0x00e83268` gives their numbers of today.
    Old(Bits<'a>),
    /// The first 186 spells, from version 1.
    First(Bits<'a>),
    /// All spells, from version 2.
    All(Bits<'a>),
}

impl<'a> SpellSet<'a> {
    /// A set without a version, as the first shrines have it.
    pub(crate) fn old(reader: &mut Reader<'a>) -> Result<Self, Error> {
        Bits::read(reader, 184).map(Self::Old)
    }

    /// Follows `read` at `0x00865be0`. The game takes every version from 2 for the same.
    pub(crate) fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        match reader.u8()? {
            0 => Self::old(reader),
            1 => Bits::read(reader, 186).map(Self::First),
            2.. => Bits::read(reader, Spell::COUNT).map(Self::All),
        }
    }

    /// The set without a version.
    pub(crate) fn write_old(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        let (Self::Old(spells) | Self::First(spells) | Self::All(spells)) = self;
        spells.write(writer)
    }

    pub(crate) fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u8(match self {
            Self::Old(_) => 0,
            Self::First(_) => 1,
            Self::All(_) => 2,
        })?;
        self.write_old(writer)
    }
}
