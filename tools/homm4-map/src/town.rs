//! Towns.

use homm4_read::{Full, Reader, Writer};

use crate::event::Order;
use crate::{army, flag, optional, write_optional, Bits, Colour, Error, Events, Items, Stack, Why};

/// A town.
///
/// ```text
/// version(2)  owner(1)  name
/// flag(1) { creatures }
/// flag(1)  set: built(6) allowed(6)   not set: has a fort(1)
/// events
/// from 7: flag(1) { two skill sets }
/// from 8: importance(1)
/// ```
///
/// Follows `t_abstract_town::read_map_data` at `0x00417990`.
#[derive(Clone, Copy, Debug)]
pub struct Town<'a> {
    /// 6 to 8.
    pub version: u16,
    /// The owner.
    pub owner: Option<Colour>,
    /// The name; empty for one that the game chooses.
    pub name: &'a [u8],
    /// The garrison, unless the game chooses it.
    pub garrison: Option<Items<'a, Stack<'a>>>,
    /// The buildings.
    pub buildings: Buildings<'a>,
    /// The events.
    pub events: Events<'a>,
    /// Two sets of skills for the town's own school, from version 7: see [`Data::Skills`](crate::Data::Skills).
    pub skills: Option<[Bits<'a>; 2]>,
    /// How much the town matters to the computer players, "AI Priority" in the campaign editor: 0 normal, 1 high, 2 vital. From
    /// version 8.
    pub importance: u8,
}

/// What stands in a town.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Buildings<'a> {
    /// The usual ones.
    Usual {
        /// Whether there is a fort.
        fort: bool,
    },
    /// As the map maker wants it: sets of the 43 buildings.
    Own {
        /// Those that stand.
        built: Bits<'a>,
        /// Those that can be built.
        allowed: Bits<'a>,
    },
}

impl<'a> Town<'a> {
    pub(crate) fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let at = reader.at();
        let version = reader.u16()?;
        if !(6..=8).contains(&version) {
            return Err(Why::Version { at, what: "a town", found: version.into() }.into());
        }
        Self::body(reader, version)
    }

    /// What follows the version.
    pub(crate) fn body(reader: &mut Reader<'a>, version: u16) -> Result<Self, Error> {
        let owner = Colour::owner(reader)?;
        let name = reader.string16()?;
        let garrison = optional(reader, army::stacks)?;
        let buildings = if flag(reader)? {
            Buildings::Own { built: Bits::read(reader, 43)?, allowed: Bits::read(reader, 43)? }
        } else {
            Buildings::Usual { fort: flag(reader)? }
        };
        let events = Events::read(reader, Order::Town)?;
        let skills = if version >= 7 {
            optional(reader, |reader| Ok([Bits::skills(reader)?, Bits::skills(reader)?]))?
        } else {
            None
        };
        let importance = if version >= 8 { reader.u8()? } else { 0 };
        Ok(Self { version, owner, name, garrison, buildings, events, skills, importance })
    }

    pub(crate) fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(self.version)?;
        self.write_body(writer)
    }

    /// What follows the version.
    pub(crate) fn write_body(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        Colour::write_owner(self.owner, writer)?;
        writer.string16(self.name)?;
        write_optional(writer, self.garrison.as_ref(), army::write_stacks)?;
        match self.buildings {
            Buildings::Own { built, allowed } => {
                writer.u8(1)?;
                built.write(writer)?;
                allowed.write(writer)?;
            }
            Buildings::Usual { fort } => writer.put(&[0, fort.into()])?,
        }
        self.events.write(writer, Order::Town)?;
        if self.version >= 7 {
            write_optional(writer, self.skills.as_ref(), |skills, writer| {
                skills.iter().try_for_each(|skills| skills.write_skills(writer))
            })?;
        }
        if self.version >= 8 {
            writer.u8(self.importance)?;
        }
        Ok(())
    }
}
