#![no_std]
#![forbid(unsafe_code)]
//! Campaigns and maps of Heroes IV.
//!
//! ```text
//! file .h4c               Campaign: one map, or a story with several; each map is packed with gzip
//! member game_maps        Memory: the same bytes inside a buffer of the game
//! a map, unpacked         Map: header, events, rules, objects, tiles, heights
//! file .aop               Palette: the objects that the editor offers
//! default.pbg, unpacked   Brushes: the brushes with which the editor scatters objects
//! ```
//!
//! The scripts of a map also have a text form: [`Map::sources`] shows the events and quests with their bytes, `Display`
//! writes a [`Source`] as text, and [`Source::compile`] turns the text into bytes again.
//!
//! This crate does not unpack or pack. [`Campaign`] says where the packed maps lie, and [`Map`] reads and writes one that
//! is unpacked.
//! Each reader takes a [`Reader`] at its first byte and leaves it behind the last byte the game
//! reads. Everything is checked once, when it is read; the types borrow the bytes.

mod army;
mod campaign;
mod compile;
mod event;
mod header;
mod map;
mod number;
mod object;
mod palette;
mod print;
mod script;
mod source;
mod terrain;
mod town;
pub mod words;

use core::fmt;

use homm4_read::{Ends, Full, List, Reader, Writer};

pub use army::{Army, Artifact, Bonus, Creature, Hero, Patrol, Stack};
pub use campaign::{Campaign, Memory, Packed, Portrait, Position, PositionChoice, Scenarios};
pub use compile::Mistake;
pub use event::{
    Continuous, Discrete, Events, ForOwners, ForPlayers, GlobalPlaced, OwnedContinuous, Players, Script, Timed,
    Triggerable,
};
pub use header::{CutScene, MapHeader, Player, Team, TownKinds};
pub use map::{Importance, Importances, Map, Obelisk, PlayerLimit, Reward, Rules};
pub use number::{ArtifactKind, Bits, Colour, CreatureKind, HeroKind, Mastery, Skill, Spell, SpellSet};
pub use object::{Body, Data, Kind, Linkage, Model, Object, Quest, RandomMonster};
pub use palette::{Boxed, Brush, Brushes, Group, Item, Layer, Page, Palette};
pub use print::Quoted;
pub use script::{
    Action, ArtifactTarget, Boolean, Condition, HeroAttribute, HeroTarget, Numeric, Pick, PlayerTarget, Side,
};
pub use source::{BuiltIn, Holder, Owned, Source};
pub use terrain::{Heights, Road, Row, Shape, Terrain, Tile, Tiles, Transition};
pub use town::{Buildings, Town};

/// Why a map cannot be read.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Error {
    /// The reason.
    pub why: Why,
    /// The record it happened in, if the map has more than one of its sort.
    pub within: Option<Within>,
}

/// The reason why a map cannot be read.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Why {
    /// The data ends too early.
    Ends(Ends),
    /// The game refuses this version.
    Version {
        /// Offset of the version.
        at: usize,
        /// What has the version.
        what: &'static str,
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
        found: i64,
    },
    /// A word the game does not know.
    Word {
        /// Offset of the word.
        at: usize,
        /// What it should name.
        what: &'static str,
    },
    /// A script with more than [`DEPTH`] parts inside each other. The game has no such limit but its stack.
    Deep {
        /// Offset of the part.
        at: usize,
    },
}

/// A numbered record of a map.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Within {
    /// Its sort.
    pub what: &'static str,
    /// Its number, from 0.
    pub number: usize,
}

/// How many parts of a script may lie inside each other.
pub const DEPTH: u8 = 100;

impl From<Ends> for Error {
    fn from(ends: Ends) -> Self {
        Why::Ends(ends).into()
    }
}

impl From<Why> for Error {
    fn from(why: Why) -> Self {
        Self { why, within: None }
    }
}

impl fmt::Display for Error {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self.why {
            Why::Ends(ends) => ends.fmt(f)?,
            Why::Version { at, what, found } => write!(f, "version {found} of {what} at {at:#x} is unknown")?,
            Why::Value { at, what, found } => write!(f, "{what} at {at:#x} cannot be {found}")?,
            Why::Word { at, what } => write!(f, "the word at {at:#x} names no {what}")?,
            Why::Deep { at } => write!(f, "the script at {at:#x} is nested too deeply")?,
        }
        match self.within {
            Some(Within { what, number }) => write!(f, ", in {what} {number}"),
            None => Ok(()),
        }
    }
}

impl core::error::Error for Error {}

/// A sequence inside a map.
pub type Items<'a, T, C = ()> = List<'a, T, Error, C>;

/// Reads `count` records of a sort; an error says which of them is wrong.
fn records<'a, T, C: Copy>(
    reader: &mut Reader<'a>,
    what: &'static str,
    count: usize,
    context: C,
    read: fn(&mut Reader<'a>, C) -> Result<T, Error>,
) -> Result<Items<'a, T, C>, Error> {
    Items::numbered(reader, count, context, read, |number, Error { why, .. }| Error {
        why,
        within: Some(Within { what, number }),
    })
}

/// Reads records with their number, in two bytes, in front.
fn counted<'a, T, C: Copy>(
    reader: &mut Reader<'a>,
    context: C,
    read: fn(&mut Reader<'a>, C) -> Result<T, Error>,
) -> Result<Items<'a, T, C>, Error> {
    let count = reader.u16()?;
    List::read(reader, count.into(), context, read)
}

/// Reads something that is there only if the byte in front of it is not 0.
fn optional<'a, T>(
    reader: &mut Reader<'a>,
    read: impl FnOnce(&mut Reader<'a>) -> Result<T, Error>,
) -> Result<Option<T>, Error> {
    flag(reader)?.then(|| read(reader)).transpose()
}

/// Writes every item of a sequence.
fn write_all<'a, T: 'a, C: Copy + 'a>(
    writer: &mut Writer<'_>,
    items: &Items<'a, T, C>,
    write: impl Fn(&T, &mut Writer<'_>) -> Result<(), Full>,
) -> Result<(), Full> {
    items.iter().try_for_each(|item| write(&item, writer))
}

/// Writes records with their number, in two bytes, in front.
fn write_counted<'a, T: 'a, C: Copy + 'a>(
    writer: &mut Writer<'_>,
    items: &Items<'a, T, C>,
    write: impl Fn(&T, &mut Writer<'_>) -> Result<(), Full>,
) -> Result<(), Full> {
    writer.count16(items.len())?;
    write_all(writer, items, write)
}

/// Writes a byte that says whether there is something, and then the thing.
fn write_optional<T>(
    writer: &mut Writer<'_>,
    item: Option<&T>,
    write: impl FnOnce(&T, &mut Writer<'_>) -> Result<(), Full>,
) -> Result<(), Full> {
    writer.u8(item.is_some().into())?;
    item.map_or(Ok(()), |item| write(item, writer))
}

fn write_string16(string: &&[u8], writer: &mut Writer<'_>) -> Result<(), Full> {
    writer.string16(string)
}

/// A byte that says yes unless it is 0.
fn flag(reader: &mut Reader<'_>) -> Result<bool, Error> {
    Ok(reader.u8()? != 0)
}

fn string16<'a>(reader: &mut Reader<'a>, (): ()) -> Result<&'a [u8], Error> {
    Ok(reader.string16()?)
}

/// Checks a two-byte version against the last one the game knows.
fn version16(reader: &mut Reader<'_>, what: &'static str, last: u16) -> Result<u16, Error> {
    let at = reader.at();
    let found = reader.u16()?;
    if found > last {
        return Err(Why::Version { at, what, found: found.into() }.into());
    }
    Ok(found)
}

/// A byte below `end`.
fn below(reader: &mut Reader<'_>, what: &'static str, end: u8) -> Result<u8, Error> {
    let at = reader.at();
    let found = reader.u8()?;
    if found >= end {
        return Err(Why::Value { at, what, found: found.into() }.into());
    }
    Ok(found)
}
