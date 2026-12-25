//! `castle`: what stands on the battlefield when a town is attacked.
//!
//! ```text
//! version(1)  count(2)  item...          item = string16  row(4)  column(4)
//! ```

use homm4_read::{Full, Reader, Writer};

use crate::{Error, Items};

/// The parts of a castle.
///
/// Follows `t_combat_castle::read` at `0x005e8b30`, which accepts versions 0 and 1.
#[derive(Clone, Copy, Debug)]
pub struct Castle<'a> {
    /// Version of the layout.
    pub version: u8,
    /// The parts in the order of the file.
    pub items: Items<'a, CastleItem<'a>, u8>,
}

/// A part of a castle.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct CastleItem<'a> {
    /// Name of a combat object, such as `castle.life.castle.gate`, without its kind and ending.
    pub object: &'a [u8],
    /// Its place on the battlefield, row and column in sixteenths of a cell.
    pub place: [i32; 2],
}

impl<'a> Castle<'a> {
    /// Reads a castle.
    ///
    /// # Errors
    /// When the version is unknown or the data ends early.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let at = reader.at();
        let version = reader.u8()?;
        if version > 1 {
            return Err(Error::Version { at, found: version.into() });
        }
        let count = reader.u16()?;
        Ok(Self { version, items: Items::read(reader, count.into(), version, item)? })
    }

    /// Writes the castle as it was read.
    ///
    /// # Errors
    /// When there is no room for the bytes.
    pub fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u8(self.version)?;
        writer.count16(self.items.len())?;
        self.items.iter().try_for_each(|CastleItem { object, place }| {
            writer.string16(object)?;
            place.into_iter().try_for_each(|number| writer.i32(number))
        })
    }
}

fn item<'a>(reader: &mut Reader<'a>, version: u8) -> Result<CastleItem<'a>, Error> {
    let name = reader.string16()?;
    // Version 0 has the full name of the resource: combat_object.NAME.h4d
    let object = if version == 0 { strip_type_and_extension(name) } else { name };
    Ok(CastleItem { object, place: [reader.i32()?, reader.i32()?] })
}

/// Cuts the name behind its last full stop, then up to its first, as the function of this name at `0x0087a0e0` does.
fn strip_type_and_extension(name: &[u8]) -> &[u8] {
    let name = name.iter().rposition(|&c| c == b'.').map_or(name, |last| &name[..last]);
    name.iter().position(|&c| c == b'.').map_or(name, |first| &name[first + 1..])
}
