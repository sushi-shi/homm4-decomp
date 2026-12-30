//! `combat_header_table_cache`: what the game must know of every battlefield object before it loads one.
//!
//! ```text
//! dates(20)  count(4)  entry...        entry = length(4) name  model
//!
//! model   version(2)  rows(1) columns(1)     version 0 and 1: side(1) for both
//!         height(1)  rate(1)  underlay(1)
//!         five flags(5)  type(2)  string16   from version 1
//! ```

use homm4_read::{Flag, Full, Reader, Writer};

use crate::{version16, Error, Items};

/// The table of all battlefield objects.
///
/// Follows `t_combat_header_table::read` at `0x005ff650`.
#[derive(Clone, Copy, Debug)]
pub struct ObstacleTable<'a> {
    /// When the table was made.
    pub made: Dates,
    /// The objects in the order of the file.
    pub obstacles: Items<'a, Obstacle<'a>>,
}

/// A moment in local time.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Dates {
    /// Month, from 1.
    pub month: i32,
    /// Day of the month, from 1.
    pub day: i32,
    /// Year.
    pub year: i32,
    /// Hour.
    pub hour: i32,
    /// Minute.
    pub minute: i32,
}

/// What a battlefield object is like.
///
/// Follows `t_combat_object_model_base::read` at `0x00606aa0`, which accepts versions 0 to 2.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Obstacle<'a> {
    /// Name of the object, such as `trees.Autumn.17`.
    pub name: &'a [u8],
    /// The object itself.
    pub model: Model<'a>,
}

/// The part of a battlefield object that rules its placement.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Model<'a> {
    /// Version of the layout.
    pub version: u16,
    /// Rows of the footprint.
    pub rows: u8,
    /// Columns of the footprint.
    pub columns: u8,
    /// Height above the ground.
    pub height: u8,
    /// Frames shown in a second; not 0.
    pub frames_per_second: u8,
    /// Whether it lies on the ground, below everything that stands there.
    pub underlay: bool,
    /// How it behaves; before version 1 the game takes `false` everywhere and type 37.
    pub behaviour: Option<Behaviour<'a>>,
}

/// How a battlefield object behaves.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Behaviour<'a> {
    /// Nobody can walk through it.
    pub blocks_movement: Flag,
    /// Something can break it. The game keeps it, and only an assert of the debug build asks.
    pub can_be_destroyed: Flag,
    /// A spell can place it.
    pub can_be_summoned: Flag,
    /// It slows down who walks through it.
    pub hinders_movement: Flag,
    /// A shot across it does half the damage. The wall and the closed gate of a castle, which can stop a shot, are
    /// known by their type.
    pub obscures_vision: Flag,
    /// Number of the obstacle type. The game first tries this number, when it is 0 to 37, else 37; if the keyword of
    /// that type is not `keyword`, it looks for the keyword and takes its type, if there is one.
    pub kind: i16,
    /// Keyword of the obstacle type, such as `autumn_tree`.
    pub keyword: &'a [u8],
}

impl<'a> ObstacleTable<'a> {
    /// Reads the table.
    ///
    /// # Errors
    /// When an object cannot be read. The game does not stop there: it leaves the object as it is and goes on at the
    /// place reached.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let made = Dates {
            month: reader.i32()?,
            day: reader.i32()?,
            year: reader.i32()?,
            hour: reader.i32()?,
            minute: reader.i32()?,
        };
        let count = reader.u32()?;
        Ok(Self { made, obstacles: Items::read(reader, count as usize, (), obstacle)? })
    }

    /// Writes the table as it was read.
    ///
    /// # Errors
    /// When there is no room for the bytes.
    pub fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        let Dates { month, day, year, hour, minute } = self.made;
        [month, day, year, hour, minute].into_iter().try_for_each(|number| writer.i32(number))?;
        writer.count32(self.obstacles.len())?;
        self.obstacles.iter().try_for_each(|Obstacle { name, model }| {
            writer.count32(name.len())?;
            writer.put(name)?;
            model.write(writer)
        })
    }
}

fn obstacle<'a>(reader: &mut Reader<'a>, (): ()) -> Result<Obstacle<'a>, Error> {
    let length = reader.u32()?;
    Ok(Obstacle { name: reader.take(length as usize)?, model: Model::read(reader)? })
}

impl<'a> Model<'a> {
    /// Reads a model.
    ///
    /// # Errors
    /// When the version is unknown, the data ends early, or there are no frames in a second: the game divides by them.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let version = version16(reader, 2)?;
        let rows = reader.u8()?;
        let columns = if version >= 2 { reader.u8()? } else { rows };
        let height = reader.u8()?;
        let at = reader.at();
        let frames_per_second = reader.u8()?;
        if frames_per_second == 0 {
            return Err(Error::Value { at, what: "the frames per second", found: 0 });
        }
        let underlay = reader.u8()? != 0;
        let behaviour = if version >= 1 { Some(Behaviour::read(reader)?) } else { None };
        Ok(Self { version, rows, columns, height, frames_per_second, underlay, behaviour })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(self.version)?;
        writer.u8(self.rows)?;
        if self.version >= 2 {
            writer.u8(self.columns)?;
        }
        writer.put(&[self.height, self.frames_per_second, self.underlay.into()])?;
        self.behaviour.map_or(Ok(()), |behaviour| behaviour.write(writer))
    }
}

impl<'a> Behaviour<'a> {
    fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        Ok(Self {
            blocks_movement: Flag(reader.u8()?),
            can_be_destroyed: Flag(reader.u8()?),
            can_be_summoned: Flag(reader.u8()?),
            hinders_movement: Flag(reader.u8()?),
            obscures_vision: Flag(reader.u8()?),
            kind: reader.i16()?,
            keyword: reader.string16()?,
        })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        let flags = [
            self.blocks_movement,
            self.can_be_destroyed,
            self.can_be_summoned,
            self.hinders_movement,
            self.obscures_vision,
        ];
        writer.put(&flags.map(|Flag(answer)| answer))?;
        writer.i16(self.kind)?;
        writer.string16(self.keyword)
    }
}
