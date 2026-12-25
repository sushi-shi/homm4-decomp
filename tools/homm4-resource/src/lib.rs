#![no_std]
#![forbid(unsafe_code)]
//! The small resources of Heroes IV.
//!
//! Each reader takes a [`Reader`] at the first byte of the member and leaves it behind the last
//! byte the game reads. Everything is checked once, when it is read; the types borrow the bytes. `write` puts the same
//! bytes together again from what was read; lengths and numbers of things are counted anew.

mod actor;
mod battlefield;
mod castle;
mod obstacle;
mod score;
mod sound;
mod table;

use core::fmt;

use homm4_read::{Ends, Full, List, Reader, Writer};

pub use actor::{Action, AdvAction, AdvActor, CombatAction, CombatActor, MapPoint, Steps, DIRECTIONS};
pub use battlefield::{Battlefield, Passability};
pub use castle::{Castle, CastleItem};
pub use obstacle::{Behaviour, Dates, Model, Obstacle, ObstacleTable};
pub use score::{HighScores, Score, SCORES};
pub use sound::{Encoding, Sound};
pub use table::{Cells, StringTable, Table};

/// Why a resource cannot be read.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Error {
    /// The data ends too early.
    Ends(Ends),
    /// The game refuses this version.
    Version {
        /// Offset of the version.
        at: usize,
        /// The version found.
        found: u32,
    },
    /// The game cannot work with this value.
    Value {
        /// Offset of the value.
        at: usize,
        /// What it is.
        what: &'static str,
        /// The value found.
        found: i32,
    },
}

impl From<Ends> for Error {
    fn from(ends: Ends) -> Self {
        Self::Ends(ends)
    }
}

impl fmt::Display for Error {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match *self {
            Self::Ends(ends) => ends.fmt(f),
            Self::Version { at, found } => write!(f, "version {found} at {at:#x} is unknown"),
            Self::Value { at, what, found } => write!(f, "{what} at {at:#x} cannot be {found}"),
        }
    }
}

impl core::error::Error for Error {}

/// A sequence inside a resource.
pub type Items<'a, T, C = ()> = List<'a, T, Error, C>;

/// Two numbers of four bytes: a place on the screen, x to the right and y down.
#[derive(Clone, Copy, Debug, PartialEq, Eq, Default)]
pub struct ScreenPoint {
    /// To the right.
    pub x: i32,
    /// Down.
    pub y: i32,
}

impl ScreenPoint {
    fn read(reader: &mut Reader<'_>) -> Result<Self, Error> {
        Ok(Self { x: reader.i32()?, y: reader.i32()? })
    }

    fn write(self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.i32(self.x)?;
        writer.i32(self.y)
    }
}

fn string16<'a>(reader: &mut Reader<'a>, (): ()) -> Result<&'a [u8], Error> {
    Ok(reader.string16()?)
}

/// Checks a two-byte version against the last one the game knows.
fn version16(reader: &mut Reader<'_>, last: u16) -> Result<u16, Error> {
    let at = reader.at();
    let found = reader.u16()?;
    if found > last {
        return Err(Error::Version { at, found: found.into() });
    }
    Ok(found)
}
