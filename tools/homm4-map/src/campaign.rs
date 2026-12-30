//! The file of a campaign, `.h4c`, and the buffer in which the archives keep one.
//!
//! ```text
//! buffer   unused(4)  parts(4) size of a part(4)  { length(4) bytes }...     only in archives
//!
//! file     H4CAMPAIGN  version(4)  several(1)
//!          several = 0   one packed map up to the end of the file
//!          several = 1   story, then the packed maps one behind the other
//!
//! story    version(2)  name  description  { flag(1) required campaigns }  saved(1)  position choice
//!          maps(2)  packed length of each map(4)...
//! ```
//!
//! Every packed map is one stream of gzip; [`Map`](crate::Map) reads what is inside.

use homm4_read::{Full, Reader, Writer};

use crate::{
    counted, optional, string16, version16, write_all, write_counted, write_optional, write_string16, Error, Items, Why,
};

/// The content of a member `game_maps`: a buffer of the game, written out whole.
///
/// Follows `t_campaign_file::read` at `0x005a85a0` and `t_memory_buffer::read` at `0x00793960`.
#[derive(Clone, Copy, Debug)]
pub struct Memory<'a> {
    /// The first number; the game reads it and never looks at it.
    pub unused: u32,
    /// The size that the game takes for new parts when it writes into the buffer.
    pub part_size: u32,
    /// The parts; together they are the file of a [`Campaign`].
    pub parts: Items<'a, &'a [u8]>,
}

impl<'a> Memory<'a> {
    /// Reads the buffer.
    ///
    /// # Errors
    /// When the data ends early.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let unused = reader.u32()?;
        let at = reader.at();
        let count = reader.u32()?;
        let part_size = reader.u32()?;
        let count = size(at, "a number of parts", count)?;
        let parts = Items::read(reader, count, (), |reader, ()| {
            let at = reader.at();
            let length = reader.u32()?;
            Ok(reader.take(size(at, "the length of a part", length)?)?)
        })?;
        Ok(Self { unused, part_size, parts })
    }

    /// Writes the buffer.
    ///
    /// # Errors
    /// When there is not enough room.
    pub fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u32(self.unused)?;
        writer.count32(self.parts.len())?;
        writer.u32(self.part_size)?;
        write_all(writer, &self.parts, |part, writer| {
            writer.count32(part.len())?;
            writer.put(part)
        })
    }
}

fn size(at: usize, what: &'static str, found: u32) -> Result<usize, Error> {
    usize::try_from(found).map_err(|_| Why::Value { at, what, found: found.into() }.into())
}

/// A file with one map or several.
#[derive(Clone, Copy, Debug)]
pub struct Campaign<'a> {
    /// Version of the file, 21 or 22; nothing in the file depends on it.
    pub version: u32,
    /// What it holds.
    pub scenarios: Scenarios<'a>,
}

/// The maps of a file.
#[derive(Clone, Copy, Debug)]
pub enum Scenarios<'a> {
    /// A single map. The bytes are all that is left of the file; the game stops where the gzip stream ends.
    One(&'a [u8]),
    /// A campaign.
    Story {
        /// 0 to 3; the campaigns of the first game have 1, those of the expansions 2 and 3.
        version: u16,
        /// Its name; the file `carryover.dat` keeps under this name that it was won.
        name: &'a [u8],
        /// The text on the screen where a campaign is chosen; from version 1.
        description: &'a [u8],
        /// Names of the campaigns that must have been won before this one can be chosen, if there is such a list.
        requires: Option<Items<'a, &'a [u8]>>,
        /// Whether the heroes of the last map are saved for the campaigns that require this one.
        saves_heroes: bool,
        /// Which hero the player leads; from version 3.
        choice: Option<PositionChoice<'a>>,
        /// The maps in the order in which they are played; never none.
        maps: Packed<'a>,
    },
}

/// Packed maps that lie one behind the other.
#[derive(Clone, Copy, Debug)]
pub struct Packed<'a> {
    lengths: Items<'a, u32>,
    bytes: &'a [u8],
}

impl<'a> Packed<'a> {
    fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let at = reader.at();
        let count = reader.u16()?;
        if count == 0 {
            return Err(Why::Value { at, what: "the number of maps", found: 0 }.into());
        }
        let lengths = Items::read(reader, count.into(), (), |reader, ()| Ok(reader.u32()?))?;
        let start = *reader;
        for length in lengths.iter() {
            reader.take(size(at, "the length of a map", length)?)?;
        }
        Ok(Self { lengths, bytes: &start.rest()[..reader.at() - start.at()] })
    }

    /// The gzip stream of each map.
    pub fn iter(&self) -> impl Iterator<Item = &'a [u8]> {
        let mut bytes = self.bytes;
        self.lengths.iter().map(move |length| {
            let (map, rest) = bytes.split_at(usize::try_from(length).unwrap_or(bytes.len()));
            bytes = rest;
            map
        })
    }
}

impl<'a> Campaign<'a> {
    /// Reads the file around the maps. The reader ends behind the last map.
    ///
    /// Follows `create_campaign_file_header` at `0x005ab3e0`.
    ///
    /// # Errors
    /// When the data ends early or the game refuses it.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        if reader.array()? != *b"H4CAMPAIGN" {
            return Err(Why::Word { at: 0, what: "campaign" }.into());
        }
        let at = reader.at();
        let version = reader.u32()?;
        if !(21..=22).contains(&version) {
            return Err(Why::Version { at, what: "a campaign", found: version }.into());
        }
        let scenarios =
            if crate::flag(reader)? { Self::story(reader)? } else { Scenarios::One(reader.take(reader.rest().len())?) };
        Ok(Self { version, scenarios })
    }

    /// Writes the file with these packed maps in the place of its own.
    ///
    /// # Errors
    /// When there is not enough room.
    pub fn write(&self, maps: &[&[u8]], writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.put(b"H4CAMPAIGN")?;
        writer.u32(self.version)?;
        match &self.scenarios {
            Scenarios::One(_) => writer.u8(0)?,
            Scenarios::Story { version, name, description, requires, saves_heroes, choice, .. } => {
                writer.u8(1)?;
                writer.u16(*version)?;
                writer.string16(name)?;
                if *version >= 1 {
                    writer.string16(description)?;
                }
                if *version >= 2 {
                    write_optional(writer, requires.as_ref(), |names, writer| {
                        write_counted(writer, names, write_string16)
                    })?;
                    writer.u8((*saves_heroes).into())?;
                }
                if *version >= 3 {
                    // Version 1 of the choice, the only one in the files of the game.
                    writer.u16(1)?;
                    write_optional(writer, choice.as_ref(), PositionChoice::write)?;
                }
                writer.count16(maps.len())?;
                maps.iter().try_for_each(|map| writer.count32(map.len()))?;
            }
        }
        maps.iter().try_for_each(|map| writer.put(map))
    }

    /// Follows `t_multi_scenario_campaign_file_header::read` at `0x005a9c30`.
    fn story(reader: &mut Reader<'a>) -> Result<Scenarios<'a>, Error> {
        let version = version16(reader, "a story", 3)?;
        let name = reader.string16()?;
        let description = if version >= 1 { reader.string16()? } else { b"" };
        let (requires, saves_heroes) = if version >= 2 {
            (optional(reader, |reader| counted(reader, (), string16))?, crate::flag(reader)?)
        } else {
            (None, false)
        };
        let choice = if version >= 3 { PositionChoice::read(reader)? } else { None };
        let maps = Packed::read(reader)?;
        Ok(Scenarios::Story { version, name, description, requires, saves_heroes, choice, maps })
    }
}

/// The question which heroes the player leads through a campaign.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct PositionChoice<'a> {
    /// The text above the portraits.
    pub text: &'a [u8],
    /// How many of them can be chosen.
    pub most: u8,
    /// For each colour, the hero that stands for it; nothing for a colour that cannot be chosen.
    pub positions: [Option<Position<'a>>; 6],
}

/// A colour that can be chosen.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Position<'a> {
    /// Number of the portrait on its button. The game does not check it.
    pub portrait: i32,
    /// The words that the button shows.
    pub portrait_text: Portrait<'a>,
}

/// The two texts of a button with a portrait.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Portrait<'a> {
    /// The name of the hero whose portrait it is, for both.
    Usual,
    /// Written for this campaign; from version 1.
    Own {
        /// The text for the mouse over the button.
        name: &'a [u8],
        /// The text for a right click.
        biography: &'a [u8],
    },
}

impl<'a> PositionChoice<'a> {
    /// Follows `t_campaign_position_choice::read` at `0x005ad6f0`; nothing when the choice is switched off.
    fn read(reader: &mut Reader<'a>) -> Result<Option<Self>, Error> {
        let version = version16(reader, "a position choice", 1)?;
        optional(reader, |reader| {
            let text = reader.string16()?;
            let most = reader.u8()?;
            let mut positions = [None; 6];
            for position in &mut positions {
                *position = optional(reader, |reader| {
                    let portrait = reader.i32()?;
                    let own = version >= 1 && crate::flag(reader)?;
                    let portrait_text = if own {
                        Portrait::Own { name: reader.string16()?, biography: reader.string16()? }
                    } else {
                        Portrait::Usual
                    };
                    Ok(Position { portrait, portrait_text })
                })?;
            }
            Ok(Self { text, most, positions })
        })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.string16(self.text)?;
        writer.u8(self.most)?;
        self.positions.iter().try_for_each(|position| {
            write_optional(writer, position.as_ref(), |Position { portrait, portrait_text }, writer| {
                writer.i32(*portrait)?;
                match portrait_text {
                    Portrait::Usual => writer.u8(0),
                    Portrait::Own { name, biography } => {
                        writer.u8(1)?;
                        writer.string16(name)?;
                        writer.string16(biography)
                    }
                }
            })
        })
    }
}
