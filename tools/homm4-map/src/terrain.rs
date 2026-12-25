//! The ground: tiles and the heights of their corners.
//!
//! ```text
//! tile        terrain(1) variant(1) road(1) rock(1) rock transition(1) seen(4)
//!             count(1) { terrain(1) variant(1) image(2) mask(1) }...
//!             count(1) { road(1) image(2) mask(1) }...
//! heights     one byte for each corner
//! ```

use homm4_read::{Full, Isometric, Reader, Writer};

use crate::{below, flag, write_all, Error, Items, Why};

pub use homm4_read::Row;

/// Which cells and corners of the square exist.
///
/// A map is a square that stands on its corner, and only the cells inside the rectangle exist:
///
/// ```text
///            /\            row r goes down to the left, column c down to the right
///          / .. \          a cell is 64 pixels wide and 32 high
///        +--------+
///       /|........|\       the rectangle is half as wide and half as high as the square:
///      / |........| \      32 x size pixels by 16 x size pixels
///      \ |........| /
///       \|........|/       a corner exists if one of the cells around it does
///        +--------+
///          \ .. /
///            \/
/// ```
///
/// Follows `t_isometric_tile_map_base::initialize` at `0x0074df30` and `t_isometric_vertex_map_base::initialize` at
/// `0x0074e010`.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Shape {
    cells: Isometric,
    levels: u8,
}

impl Shape {
    /// The shape of a map with this size and number of levels; nothing for a size of 0 or one that is too large.
    #[must_use]
    pub fn new(size: u16, levels: u8) -> Option<Self> {
        let size = i32::from(size);
        Some(Self { cells: Isometric::new(size, 32, 32 * size, 16 * size)?, levels })
    }

    /// Rows and columns of the square.
    #[must_use]
    pub const fn size(&self) -> i32 {
        self.cells.side
    }

    /// How many levels there are.
    #[must_use]
    pub const fn levels(&self) -> u8 {
        self.levels
    }

    /// The cells of a row.
    #[must_use]
    pub fn cells(&self, row: i32) -> Row {
        self.cells.row(row)
    }

    /// The corners in a row, from 0 to the size: all those of the cells above and below.
    ///
    /// ```text
    ///  cells   row - 1       |  .  .  .  |
    ///  corners row        +--+--+--+--+--+        first: the smaller first cell of the two rows
    ///  cells   row        |  .  .  .  |           end: one more than the larger end
    /// ```
    #[must_use]
    pub fn corners(&self, row: i32) -> Row {
        let (above, below) = (self.cells(row.max(1) - 1), self.cells(row.min(self.size() - 1)));
        Row { first: above.first.min(below.first), end: above.end.max(below.end) + 1 }
    }

    /// Reads the cells: level by level, row by row, the columns from the first to the last.
    fn each(self, mut read: impl FnMut(Row) -> Result<(), Error>) -> Result<(), Error> {
        for _ in 0..self.levels {
            for row in 0..self.size() {
                read(self.cells(row))?;
            }
        }
        Ok(())
    }
}

/// What covers a cell.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[allow(missing_docs)]
pub enum Terrain {
    Water,
    Grass,
    Rough,
    Swamp,
    Volcanic,
    Snow,
    Sand,
    Dirt,
    Subterranean,
    WaterRiver,
    LavaRiver,
    IceRiver,
    /// Magic ground for all.
    Special,
    SpecialLife,
    SpecialOrder,
    SpecialDeath,
    SpecialChaos,
    SpecialNature,
    SpecialMight,
}

impl Terrain {
    const ALL: [Self; 19] = [
        Self::Water,
        Self::Grass,
        Self::Rough,
        Self::Swamp,
        Self::Volcanic,
        Self::Snow,
        Self::Sand,
        Self::Dirt,
        Self::Subterranean,
        Self::WaterRiver,
        Self::LavaRiver,
        Self::IceRiver,
        Self::Special,
        Self::SpecialLife,
        Self::SpecialOrder,
        Self::SpecialDeath,
        Self::SpecialChaos,
        Self::SpecialNature,
        Self::SpecialMight,
    ];

    /// How many textures it has; the table at `0x00d709d8`.
    #[must_use]
    pub fn variants(self) -> u8 {
        if (self as usize) < Self::WaterRiver as usize {
            2
        } else {
            1
        }
    }

    /// The terrain and the number of its texture.
    fn read(reader: &mut Reader<'_>) -> Result<(Self, u8), Error> {
        let at = reader.at();
        let found = reader.u8()?;
        let terrain = Self::ALL.get(usize::from(found)).copied();
        let terrain = terrain.ok_or(Why::Value { at, what: "a terrain", found: found.into() })?;
        Ok((terrain, below(reader, "a texture of a terrain", terrain.variants())?))
    }

    fn write(self, variant: u8, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.put(&[self as u8, variant])
    }
}

/// A terrain or road that lies over the ground of a cell in the shape of an image.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Transition {
    /// What lies there.
    pub terrain: Terrain,
    /// The number of its texture.
    pub variant: u8,
    /// Which image of the set gives the shape.
    pub image: u16,
    /// The set of images, from 0 to 31.
    pub set: u8,
}

/// A piece of road that reaches into a cell.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Road {
    /// The kind of road, from 0 to 3.
    pub kind: u8,
    /// Which image of the set gives the shape.
    pub image: u16,
    /// The set of images, from 0 to 31.
    pub set: u8,
}

/// The image and its set; the game keeps nine bits of the one and five of the other.
fn image(reader: &mut Reader<'_>) -> Result<(u16, u8), Error> {
    Ok((reader.u16()? & 0x1ff, reader.u8()? & 0x1f))
}

fn write_image(image: u16, set: u8, writer: &mut Writer<'_>) -> Result<(), Full> {
    writer.u16(image)?;
    writer.u8(set)
}

/// A cell of the map.
///
/// Follows `t_abstract_tile::read` at `0x00413b30`.
#[derive(Clone, Copy, Debug)]
pub struct Tile<'a> {
    /// What covers it.
    pub terrain: Terrain,
    /// The number of its texture.
    pub variant: u8,
    /// The kind of road on it, from 1 to 3; 0 for none.
    pub road: u8,
    /// The kind of rock on it, 1 or 2; 0 for none.
    pub rock: u8,
    /// Whether rock of the neighbours reaches into it. The game keeps and saves this, but no use was found.
    pub rock_transition: bool,
    /// What each player sees at the start: three bits for each, the first player lowest, and three more for the rest.
    /// 0 is dark, 1 seen before, from 2 seen now, until somebody who sees the cell goes away and nobody else is near. The
    /// bits above them are lost.
    pub seen: u32,
    /// The ground of the neighbours that reaches into the cell.
    pub transitions: Items<'a, Transition>,
    /// The roads of the neighbours that reach into the cell.
    pub roads: Items<'a, Road>,
}

impl<'a> Tile<'a> {
    fn read(reader: &mut Reader<'a>, version: u16) -> Result<Self, Error> {
        let (terrain, variant) = Terrain::read(reader)?;
        let road = below(reader, "a road", 4)?;
        let rock = below(reader, "a rock", 3)?;
        let rock_transition = flag(reader)?;
        // From version 26 of maps there are three bits for each player, before that two.
        let seen = if version >= 26 {
            reader.u32()?
        } else {
            let old = u32::from(reader.u16()?);
            (0..6).fold(2 << 18, |seen, player| seen | (old >> (2 * player) & 3) << (3 * player))
        };
        let count = reader.u8()?;
        let transitions = Items::read(reader, count.into(), (), |reader, ()| {
            let (terrain, variant) = Terrain::read(reader)?;
            let (image, set) = image(reader)?;
            Ok(Transition { terrain, variant, image, set })
        })?;
        let count = reader.u8()?;
        let roads = Items::read(reader, count.into(), (), |reader, ()| {
            let kind = below(reader, "a road", 4)?;
            let (image, set) = image(reader)?;
            Ok(Road { kind, image, set })
        })?;
        Ok(Self { terrain, variant, road, rock, rock_transition, seen, transitions, roads })
    }

    fn write(&self, writer: &mut Writer<'_>, version: u16) -> Result<(), Full> {
        let Self { terrain, variant, road, rock, rock_transition, seen, transitions, roads } = self;
        terrain.write(*variant, writer)?;
        writer.put(&[*road, *rock, (*rock_transition).into()])?;
        if version >= 26 {
            writer.u32(*seen)?;
        } else {
            let player = |player: usize| (seen >> (3 * player) & 3) << (2 * player);
            writer.count16((0..6).map(|number| player(number) as usize).sum())?;
        }
        writer.count8(transitions.len())?;
        write_all(writer, transitions, |&Transition { terrain, variant, image, set }, writer| {
            terrain.write(variant, writer)?;
            write_image(image, set, writer)
        })?;
        writer.count8(roads.len())?;
        write_all(writer, roads, |&Road { kind, image, set }, writer| {
            writer.u8(kind)?;
            write_image(image, set, writer)
        })
    }
}

/// The cells of a map: level by level, row by row, the columns from the first to the last.
#[derive(Clone, Copy, Debug)]
pub struct Tiles<'a> {
    /// Which cells there are.
    pub shape: Shape,
    /// The cells.
    pub cells: Items<'a, Tile<'a>, u16>,
}

impl<'a> Tiles<'a> {
    pub(crate) fn read(reader: &mut Reader<'a>, shape: Shape, version: u16) -> Result<Self, Error> {
        let mut count = 0;
        shape.each(|row| {
            count += row.len();
            Ok(())
        })?;
        Ok(Self { shape, cells: crate::records(reader, "cell", count, version, Tile::read)? })
    }

    pub(crate) fn write(&self, writer: &mut Writer<'_>, version: u16) -> Result<(), Full> {
        write_all(writer, &self.cells, |tile, writer| tile.write(writer, version))
    }
}

/// The heights of the corners.
///
/// Follows `t_adventure_map::read_heights` at `0x004cf1c0`.
#[derive(Clone, Copy, Debug)]
pub struct Heights<'a> {
    /// Which corners there are.
    pub shape: Shape,
    heights: &'a [u8],
}

impl<'a> Heights<'a> {
    pub(crate) fn read(reader: &mut Reader<'a>, shape: Shape) -> Result<Self, Error> {
        let level: usize = (0..=shape.size()).map(|row| shape.corners(row).len()).sum();
        Ok(Self { shape, heights: reader.take(level * usize::from(shape.levels))? })
    }

    /// The heights: level by level, row by row, the columns from the first to the last.
    #[must_use]
    pub const fn corners(&self) -> &'a [u8] {
        self.heights
    }
}
