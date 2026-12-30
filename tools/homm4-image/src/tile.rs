//! `terrain` and `transition`: the ground of the maps.
//!
//! A tile is a rhombus of 64 columns and 31 rows, stored column by column from the left, each from its top.
//!
//! ```text
//!  row  0                 #### ####                   columns 30 to 33 have 31 pixels
//!       1             ######## ########
//!       2         ############ ############
//!      ...
//!      15     ################ ################       columns 0, 1, 62 and 63 have one pixel
//!      ...
//!      30                 #### ####
//!  column     0             31 32            63
//! ```

use homm4_read::{Ends, Full, Reader, Writer};

use crate::{refuse, Error, Opacity, Palette, Point, Refusal, Surface};

/// Columns of a tile.
pub const WIDTH: u8 = 64;

/// Rows of a tile.
pub const HEIGHT: u8 = 31;

/// Tiles of a metatile in each direction.
pub const SIDE: u8 = 10;

/// First row and number of rows of a column. Columns come in pairs; the game has the first rows at `0x009979d0`.
#[must_use]
pub const fn column(x: u8) -> (u8, u8) {
    let from_side = if x < WIDTH / 2 { x } else { (WIDTH - 1).saturating_sub(x) };
    (15 - from_side / 2, from_side / 2 * 2 + 1)
}

/// A tile with its colours.
///
/// ```text
/// 4        bytes of the columns
/// n        columns
/// 4 * 64   where each column starts
/// ```
///
/// A column is made of runs until it is full: first how many pixels are left out, then how many are drawn with their
/// palette indices behind that number, and again. The game cuts off what is too much in the last run.
///
/// ```text
///   0  5 a b c d e        a column of 5 pixels
///   2  3 a b c  4         a column of 9 with 2 free above and 4 below
/// ```
///
/// Follows `t_adventure_tile_texture::read` at `0x00797050` and the drawing at `0x00709f10`.
#[derive(Clone, Copy, Debug)]
pub struct Tile<'a> {
    columns: &'a [u8],
    starts: &'a [u8],
}

/// Pixels in a column, one below the other.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Run<'a> {
    /// Row of the first.
    pub top: u8,
    /// Their palette indices.
    pub indices: &'a [u8],
}

impl<'a> Tile<'a> {
    fn split(reader: &mut Reader<'a>) -> Result<Self, Ends> {
        let size = usize::try_from(reader.u32()?).unwrap_or(usize::MAX);
        Ok(Self { columns: reader.take(size)?, starts: reader.take(usize::from(WIDTH) * 4)? })
    }

    /// Writes the columns one behind the other, each with the fewest runs.
    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        let size = writer.at();
        writer.u32(0)?;
        let first = writer.at();
        let mut starts = [0; WIDTH as usize];
        for (x, start) in (0..WIDTH).zip(&mut starts) {
            *start = writer.at() - first;
            let (top, rows) = column(x);
            let mut row = top;
            for run in self.column(x) {
                writer.u8(run.top - row)?;
                writer.u8(run.indices.len() as u8)?;
                writer.put(run.indices)?;
                row = run.top + run.indices.len() as u8;
            }
            if row < top + rows {
                writer.u8(top + rows - row)?;
            }
        }
        writer.count32_at(size, writer.at() - first)?;
        starts.into_iter().try_for_each(|start| writer.count32(start))
    }

    /// The runs of a column that are drawn.
    ///
    /// Each is an error if it does not lie in the data; [`Terrain::read`] has seen that there is none.
    fn runs(&self, x: u8) -> impl Iterator<Item = Result<Run<'a>, Ends>> + 'a {
        let (mut top, mut left) = column(x);
        let start = self.starts.get(usize::from(x) * 4..).and_then(<[u8]>::first_chunk);
        let start = start.map_or(usize::MAX, |start| usize::try_from(u32::from_le_bytes(*start)).unwrap_or(usize::MAX));
        let mut reader = Reader::new(self.columns);
        let mut found = reader.take(start).map(drop);
        let mut is_drawn = true;
        core::iter::from_fn(move || {
            while left > 0 {
                is_drawn = !is_drawn;
                if let Err(ends) = core::mem::replace(&mut found, Ok(())) {
                    left = 0;
                    return Some(Err(ends));
                }
                let run = reader.u8().and_then(|length| {
                    let length = length.min(left);
                    let indices = if is_drawn { reader.take(usize::from(length))? } else { &[] };
                    Ok((length, Run { top, indices }))
                });
                match run {
                    Ok((length, run)) => {
                        (top, left) = (top + length, left - length);
                        if is_drawn {
                            return Some(Ok(run));
                        }
                    }
                    Err(ends) => {
                        left = 0;
                        return Some(Err(ends));
                    }
                }
            }
            None
        })
    }

    /// The bytes of all columns, as they lie in the file.
    #[must_use]
    pub const fn bytes(&self) -> &'a [u8] {
        self.columns
    }

    /// Where each column starts in [`Self::bytes`].
    pub fn starts(&self) -> impl Iterator<Item = u32> + 'a {
        self.starts.chunks_exact(4).filter_map(|start| Some(u32::from_le_bytes(*start.first_chunk()?)))
    }

    /// The runs of a column that are drawn, from the top.
    pub fn column(&self, x: u8) -> impl Iterator<Item = Run<'a>> + 'a {
        self.runs(x).map_while(Result::ok)
    }
}

/// A `terrain`: 10 by 10 tiles that fit together, and one palette for all.
///
/// ```text
/// 100 tiles     number x + y * 10
/// 4             number of colours
/// 3 * n         colours
/// ```
///
/// A step in x goes down to the left by 32 columns and 16 rows, a step in y down to the right.
///
/// ```text
///                 (0,0)
///             (1,0)   (0,1)
///         (2,0)   (1,1)   (0,2)
///     x                           y
/// ```
///
/// Follows `t_metatile_texture_24::read` at `0x00797260`.
#[derive(Clone, Copy, Debug)]
pub struct Terrain<'a> {
    /// The colours.
    pub palette: Palette<'a>,
    tiles: Reader<'a>,
}

impl<'a> Terrain<'a> {
    /// Reads the tiles.
    ///
    /// # Errors
    /// When the bytes end too early, a column leaves its tile, or a pixel has no colour.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let tiles = *reader;
        let mut highest = 0;
        for _ in 0..u32::from(SIDE) * u32::from(SIDE) {
            let tile = Tile::split(reader)?;
            for run in (0..WIDTH).flat_map(|x| tile.runs(x)) {
                let Ok(run) = run else { return refuse(reader, Refusal::OutsidePixels) };
                highest = run.indices.iter().copied().fold(highest, u8::max);
            }
        }
        let count = usize::try_from(reader.u32()?).unwrap_or(usize::MAX);
        let palette = Palette::read(reader, count)?;
        if usize::from(highest) >= palette.len() {
            return refuse(reader, Refusal::OutsidePalette);
        }
        Ok(Self { palette, tiles })
    }

    /// Writes the tiles as they were read.
    ///
    /// # Errors
    /// When there is no room for the bytes.
    pub fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.tiles().try_for_each(|(_, tile)| tile.write(writer))?;
        writer.count32(self.palette.len())?;
        self.palette.write(writer)
    }

    /// The tiles, each with its x and y.
    pub fn tiles(&self) -> impl Iterator<Item = ((u8, u8), Tile<'a>)> + 'a {
        let mut reader = self.tiles;
        let places = (0..SIDE).flat_map(|y| (0..SIDE).map(move |x| (x, y)));
        places.map_while(move |place| Some((place, Tile::split(&mut reader).ok()?)))
    }

    /// Draws a tile with the top left corner of its 64 by 31 pixels at the point `at`.
    ///
    /// With a mask it is mixed over what is there, as `draw_adventure_tile` at `0x0070a070` does.
    pub fn draw(&self, tile: &Tile<'_>, mask: Option<&Mask<'_>>, surface: &mut Surface<'_>, at: Point) {
        for x in 0..WIDTH {
            for run in tile.column(x) {
                for (y, index) in (run.top..).zip(run.indices) {
                    let place = Point { x: at.x.wrapping_add(x.into()), y: at.y.wrapping_add(y.into()) };
                    let opacity = mask.map_or(Opacity::FULL, |mask| mask.opacity(x, y));
                    if let Some(under) = surface.pixel(place) {
                        *under = opacity.mix(*under, self.palette.color(*index));
                    }
                }
            }
        }
    }
}

/// How much is seen of each pixel of a tile that goes over into its neighbour.
///
/// ```text
/// 4            code
/// 1            bits for each pixel
/// 160 or 544   columns, each from a new byte on, the first pixel in the lowest bits
/// ```
///
/// Follows `t_transition_mask::read` at `0x008c4e70`.
#[derive(Clone, Copy, Debug)]
pub struct Mask<'a> {
    /// The number that `t_transition_mask::get_code` returns: four decimal digits, one for each corner of the tile.
    /// Going clockwise, the other ground comes from the tile before the corner (1), from that after it (2), from both
    /// (3) or only from the one across the corner (4). The game uses it for one question: whether a tile of water
    /// counts as land.
    pub code: u32,
    pixels: MaskPixels<'a>,
}

#[derive(Clone, Copy, Debug)]
enum MaskPixels<'a> {
    /// One bit: seen or not.
    Sharp(&'a [u8]),
    /// Four bits: a level of 0 to 15.
    Soft(&'a [u8]),
}

impl<'a> Mask<'a> {
    /// Every other number of bits than 4 is taken for 1. For 0 the game would write to a buffer that it does not have.
    fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let code = reader.u32()?;
        let pixels = match reader.u8()? {
            0 => return refuse(reader, Refusal::Unknown("number of bits")),
            4 => MaskPixels::Soft(reader.take(544)?),
            _ => MaskPixels::Sharp(reader.take(160)?),
        };
        Ok(Self { code, pixels })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        let bits = if self.is_soft() { 4 } else { 1 };
        writer.u32(self.code)?;
        writer.u8(bits)?;
        for x in 0..WIDTH {
            let (top, rows) = column(x);
            let mut first = top;
            while first < top + rows {
                let end = (first + 8 / bits).min(top + rows);
                writer.u8((first..end).fold(0, |byte, y| {
                    let level = self.opacity(x, y).level() & ((1 << bits) - 1);
                    byte | level << ((y - first) * bits)
                }))?;
                first = end;
            }
        }
        Ok(())
    }

    /// Whether its pixels have levels, and are not only seen or not.
    #[must_use]
    pub const fn is_soft(&self) -> bool {
        matches!(self.pixels, MaskPixels::Soft(_))
    }

    /// How much is seen of a pixel of the tile; nothing outside the rhombus.
    #[must_use]
    pub fn opacity(&self, x: u8, y: u8) -> Opacity {
        let (top, rows) = column(x);
        let Some(row) = y.checked_sub(top).filter(|row| x < WIDTH && *row < rows).map(usize::from) else {
            return Opacity::NONE;
        };
        let bytes = |bits: usize| (0..x).map(|x| (usize::from(column(x).1) * bits).div_ceil(8)).sum::<usize>();
        match self.pixels {
            MaskPixels::Sharp(columns) if columns[bytes(1) + row / 8] >> (row % 8) & 1 != 0 => Opacity::FULL,
            MaskPixels::Sharp(_) => Opacity::NONE,
            MaskPixels::Soft(columns) => Opacity::low(columns[bytes(4) + row / 2] >> (row % 2 * 4)),
        }
    }
}

/// The masks for going over from one kind of ground to another.
///
/// ```text
/// 2+n   name, such as water_to_land 1
/// 4     number of masks, 0 to 1000
///       masks
/// ```
#[derive(Clone, Copy, Debug)]
pub struct MaskSet<'a> {
    /// What the masks are for.
    pub name: &'a [u8],
    count: u32,
    masks: Reader<'a>,
}

impl<'a> MaskSet<'a> {
    fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let name = reader.string16()?;
        let count = reader.u32()?;
        if count > 1000 {
            return refuse(reader, Refusal::Unknown("number of masks"));
        }
        let masks = *reader;
        for _ in 0..count {
            Mask::read(reader)?;
        }
        Ok(Self { name, count, masks })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.string16(self.name)?;
        writer.u32(self.count)?;
        self.masks().try_for_each(|mask| mask.write(writer))
    }

    /// Its masks.
    pub fn masks(&self) -> impl Iterator<Item = Mask<'a>> + 'a {
        let Self { count, mut masks, .. } = *self;
        (0..count).map_while(move |_| Mask::read(&mut masks).ok())
    }
}

/// A `transition`: the number of mask sets in one byte, then the sets.
///
/// Follows `read(streambuf &, t_transition_set_array &)` at `0x008c4f20`.
#[derive(Clone, Copy, Debug)]
pub struct Transitions<'a> {
    count: u8,
    sets: Reader<'a>,
}

impl<'a> Transitions<'a> {
    /// Reads all sets.
    ///
    /// # Errors
    /// When the bytes end too early, a set has more than 1000 masks, or a mask has no bits.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let count = reader.u8()?;
        let sets = *reader;
        for _ in 0..count {
            MaskSet::read(reader)?;
        }
        Ok(Self { count, sets })
    }

    /// Writes the sets as they were read.
    ///
    /// # Errors
    /// When there is no room for the bytes.
    pub fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u8(self.count)?;
        self.sets().try_for_each(|set| set.write(writer))
    }

    /// The sets in the order of the file.
    pub fn sets(&self) -> impl Iterator<Item = MaskSet<'a>> + 'a {
        let Self { count, mut sets } = *self;
        (0..count).map_while(move |_| MaskSet::read(&mut sets).ok())
    }
}
