//! What the computer player keeps.

use homm4_read::{Full, Reader, Writer};

use crate::part::record;
use crate::{Error, Part, Place, View, Why};

record! {
    /// The part behind the version.
    pub struct MapValues {
        /// Which part of the map is land. The computer values ships and the skill for them by it.
        land_coverage: f32,
        /// Together the levels of the spells that the computer counts for an immunity.
        spell_immunity_levels: i32 [1..],
    }
}

/// What the computer player has found out about the map, with a version in one byte in front; `t_adventure_ai::read` at
/// `0x00480cc0`, `write` at `0x00480da0`. A saved game has it from version 15; everything else it computes anew.
#[derive(Clone, Copy, Debug)]
pub struct AdventureAi {
    /// 0 or 1.
    pub version: u8,
    /// The rest.
    pub values: MapValues,
}

impl<'a> Part<'a> for AdventureAi {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        let at = reader.at();
        match reader.u8()? {
            version @ 0..=1 => Ok(Self { version, values: MapValues::read(reader, place.at_version(version.into()))? }),
            found => Err(Why::Version { at, what: "the computer player", found: found.into() }.into()),
        }
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u8(self.version)?;
        self.values.write(writer)
    }

    fn show(&self, view: &mut dyn View) {
        self.values.show(view);
    }
}
