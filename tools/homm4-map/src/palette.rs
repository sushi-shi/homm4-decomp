//! What the campaign editor offers to put on a map: `*.aop`, and the brushes of `default.pbg`.
//!
//! The game itself does not read these files; addresses are those of `campaign_editor.exe` of GOG Complete 3.0.
//!
//! ```text
//! .aop     version(2)  from 1: level(1)  pages(2)  page...
//! page     version(2)  name  groups(2)  group...
//! group    version(2)  name  entries(2)  { length(2) entry }...
//! entry    0(1) model kind data  |  1(1) army                      as on a map, without a place
//!
//! .pbg     versions of file(2) brush(2) layer(2) item(2) entry(4)  brushes(4)  brush...
//! brush    name  description  layers(2)  layer...
//! layer    distance(1)  width(2)  density(1)  items(4)  { entry weight(4) }...
//! ```

use homm4_read::{Full, Reader, Writer};

use crate::{counted, records, version16, write_all, write_counted, Army, Body, Error, Items, Why};

/// The first entry version that says what kind its object is. Older ones leave it to the picture.
const WITH_KIND: u16 = 3;

/// The windows with objects of the editor, `*.aop`.
///
/// Follows `0x0042d5e0`.
#[derive(Clone, Copy, Debug)]
pub struct Palette<'a> {
    /// 0, or the last expansion whose objects are in it: 1 or 2. The editor adds the pages of `storm.aop` and
    /// `winds.aop` to a file that does not have them yet.
    pub level: u8,
    /// The pages.
    pub pages: Items<'a, Page<'a>>,
}

impl<'a> Palette<'a> {
    /// Reads the file.
    ///
    /// # Errors
    /// When the data ends early or the editor refuses them, and for groups older than version 3.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let version = version16(reader, "a palette", 1)?;
        let level = if version >= 1 { reader.u8()? } else { 0 };
        let count = reader.u16()?;
        Ok(Self { level, pages: records(reader, "page", count.into(), (), Page::read)? })
    }

    /// Writes the file, with the version that has the level.
    ///
    /// # Errors
    /// When there is not enough room.
    pub fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(1)?;
        writer.u8(self.level)?;
        write_counted(writer, &self.pages, Page::write)
    }
}

/// A page with several groups; `0x0042a220`.
#[derive(Clone, Copy, Debug)]
pub struct Page<'a> {
    /// Its name.
    pub name: &'a [u8],
    /// Its groups.
    pub groups: Items<'a, Group<'a>>,
}

impl<'a> Page<'a> {
    fn read(reader: &mut Reader<'a>, (): ()) -> Result<Self, Error> {
        version16(reader, "a page", 0)?;
        Ok(Self { name: reader.string16()?, groups: counted(reader, (), Group::read)? })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(0)?;
        writer.string16(self.name)?;
        write_counted(writer, &self.groups, Group::write)
    }
}

/// A group of objects; `0x00426f30`.
#[derive(Clone, Copy, Debug)]
pub struct Group<'a> {
    /// Its name.
    pub name: &'a [u8],
    /// What is in it.
    pub entries: Items<'a, Boxed<'a>>,
}

impl<'a> Group<'a> {
    fn read(reader: &mut Reader<'a>, (): ()) -> Result<Self, Error> {
        let at = reader.at();
        let version = version16(reader, "a group", WITH_KIND)?;
        if version != WITH_KIND {
            let what = "a group whose objects do not say their kind";
            return Err(Why::Version { at, what, found: version.into() }.into());
        }
        Ok(Self { name: reader.string16()?, entries: counted(reader, (), Boxed::read)? })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(WITH_KIND)?;
        writer.string16(self.name)?;
        write_counted(writer, &self.entries, Boxed::write)
    }
}

/// An entry with its length in front.
#[derive(Clone, Copy, Debug)]
pub struct Boxed<'a> {
    /// The army or object. The editor reads it when it is shown for the first time, `0x00426500`, and leaves a gap
    /// for one that it cannot read; this reader refuses the file.
    pub body: Body<'a>,
    /// Bytes behind it, which the editor does not look at. There are none in the files of the game.
    pub unread: &'a [u8],
}

impl<'a> Boxed<'a> {
    fn read(reader: &mut Reader<'a>, (): ()) -> Result<Self, Error> {
        let length = reader.u16()?;
        let mut inside = reader.part(length.into())?;
        Ok(Self { body: entry(&mut inside)?, unread: inside.rest() })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        let at = writer.at();
        writer.u16(0)?;
        self.body.write(writer)?;
        writer.put(self.unread)?;
        writer.count16_at(at, writer.at() - at - 2)
    }
}

/// An army or object of version 3; `0x0053f480`.
fn entry<'a>(reader: &mut Reader<'a>) -> Result<Body<'a>, Error> {
    let at = reader.at();
    match reader.u8()? {
        0 => Body::thing(reader),
        1 => Army::read(reader).map(Body::Army),
        found => Err(Why::Value { at, what: "the kind of an entry", found: found.into() }.into()),
    }
}

/// The brushes with which the editor scatters objects, `default.pbg`.
///
/// Follows `0x0060d8d0`.
#[derive(Clone, Copy, Debug)]
pub struct Brushes<'a> {
    /// The brushes.
    pub brushes: Items<'a, Brush<'a>>,
}

impl<'a> Brushes<'a> {
    /// Reads the unpacked file.
    ///
    /// # Errors
    /// When the data ends early or the editor refuses them, and for entries older than version 3.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        for what in ["the brushes", "a brush", "a layer of a brush", "an item of a brush"] {
            version16(reader, what, 0)?;
        }
        let at = reader.at();
        let version = reader.u32()?;
        if version != u32::from(WITH_KIND) {
            return Err(Why::Version { at, what: "the objects of a brush", found: version }.into());
        }
        let count = usize::try_from(reader.u32()?).unwrap_or(usize::MAX);
        Ok(Self { brushes: records(reader, "brush", count, (), Brush::read)? })
    }

    /// Writes the file.
    ///
    /// # Errors
    /// When there is not enough room.
    pub fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.put(&[0; 8])?;
        writer.u32(WITH_KIND.into())?;
        writer.count32(self.brushes.len())?;
        write_all(writer, &self.brushes, Brush::write)
    }
}

/// A brush; `0x0060a710`.
#[derive(Clone, Copy, Debug)]
pub struct Brush<'a> {
    /// Its name.
    pub name: &'a [u8],
    /// The text beside it.
    pub description: &'a [u8],
    /// The layers, from the edge of the painted area inwards. The last one seems to take all that is left in the
    /// middle, since the brush "Placed Event Outline" ends with an empty one; the code that paints was not followed so far.
    ///
    /// ```text
    /// . . . . . . .
    /// . 1 1 1 1 1 .      layer 1 with width 1, layer 2 with width 2
    /// . 1 2 2 2 1 .
    /// . 1 2 2 2 1 .
    /// . 1 1 1 1 1 .
    /// . . . . . . .
    /// ```
    pub layers: Items<'a, Layer<'a>>,
}

impl<'a> Brush<'a> {
    fn read(reader: &mut Reader<'a>, (): ()) -> Result<Self, Error> {
        let (name, description) = (reader.string16()?, reader.string16()?);
        Ok(Self { name, description, layers: counted(reader, (), Layer::read)? })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.string16(self.name)?;
        writer.string16(self.description)?;
        write_counted(writer, &self.layers, Layer::write)
    }
}

/// A ring of the painted area; `0x0060cc50`. It is painted at `0x0060b7a0`.
#[derive(Clone, Copy, Debug)]
pub struct Layer<'a> {
    /// So many cells around cells that are taken stay free.
    pub distance: u8,
    /// How many cells it is wide.
    pub width: u16,
    /// How many of its cells are filled, in percent.
    pub density: u8,
    /// The objects the editor chooses from.
    pub items: Items<'a, Item<'a>>,
}

impl<'a> Layer<'a> {
    fn read(reader: &mut Reader<'a>, (): ()) -> Result<Self, Error> {
        let (distance, width, density) = (reader.u8()?, reader.u16()?, reader.u8()?);
        let count = usize::try_from(reader.u32()?).unwrap_or(usize::MAX);
        Ok(Self { distance, width, density, items: Items::read(reader, count, (), Item::read)? })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u8(self.distance)?;
        writer.u16(self.width)?;
        writer.u8(self.density)?;
        writer.count32(self.items.len())?;
        write_all(writer, &self.items, |Item { body, weight }, writer| {
            body.write(writer)?;
            writer.u32(*weight)
        })
    }
}

/// An object of a brush; `0x0060d540`.
#[derive(Clone, Copy, Debug)]
pub struct Item<'a> {
    /// The object.
    pub body: Body<'a>,
    /// How often it is chosen, compared with the others of its layer.
    pub weight: u32,
}

impl<'a> Item<'a> {
    fn read(reader: &mut Reader<'a>, (): ()) -> Result<Self, Error> {
        Ok(Self { body: entry(reader)?, weight: reader.u32()? })
    }
}
