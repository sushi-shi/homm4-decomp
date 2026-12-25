//! `battlefield_preset_map`: a battlefield that comes as one picture, such as the deck of a ship.
//!
//! ```text
//! version(4)  passability  layers
//!
//! passability  unused(4) rows(4) cell height(4) width(4) height(4)  then the cells of each row, the last row first
//! layers       count(2)  layer...
//! ```

use homm4_read::{Full, Isometric, Reader, Writer};

use crate::Error;

/// A battlefield.
///
/// Follows `t_battlefield_preset_map::read` at `0x00584930`.
#[derive(Clone, Copy, Debug)]
pub struct Battlefield<'a> {
    /// The first number of the file; the game hands it on but never looks at it.
    pub version: i32,
    /// Which cells can be entered.
    pub passability: Passability<'a>,
    /// The layers of the picture: the same bytes as a member of the kind `layers`.
    pub layers: &'a [u8],
}

impl<'a> Battlefield<'a> {
    /// Reads a battlefield.
    ///
    /// # Errors
    /// When the data ends early or the shape is impossible.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let version = reader.i32()?;
        let passability = Passability::read(reader)?;
        let start = *reader;
        let count = reader.u16()?;
        for _ in 0..count {
            skip_layer(reader)?;
        }
        let layers = &start.rest()[..reader.at() - start.at()];
        Ok(Self { version, passability, layers })
    }

    /// Writes the battlefield as it was read.
    ///
    /// # Errors
    /// When there is no room for the bytes.
    pub fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.i32(self.version)?;
        self.passability.write(writer)?;
        writer.put(self.layers)
    }
}

/// Which cells of a battlefield can be entered.
///
/// A cell is one signed byte: -1 closes it, 0 opens it, 1 makes it open water and 2 closed water. Other values change
/// nothing. Follows `t_battlefield_passablity_map::read` at `0x00584400`; the values are used by
/// `t_battlefield::set_preset_passability_maps` at `0x00562c80`.
#[derive(Clone, Copy, Debug)]
pub struct Passability<'a> {
    /// The first number; the game reads it and throws it away.
    pub unused: i32,
    /// Height of a cell in pixels; it is twice as wide.
    pub cell_height: i32,
    /// Width and height in pixels of the picture that cuts the shape.
    pub picture: [i32; 2],
    /// The shape of the battlefield.
    pub shape: Isometric,
    cells: &'a [u8],
}

impl<'a> Passability<'a> {
    fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let unused = reader.i32()?;
        let at = reader.at();
        let [side, cell_height, width, height] = [reader.i32()?, reader.i32()?, reader.i32()?, reader.i32()?];
        let what = "the number of rows with cells and a picture of this size";
        let shape = Isometric::new(side, cell_height, width, height).ok_or(Error::Value { at, what, found: side })?;
        let start = *reader;
        for row in 0..side {
            reader.take(shape.row(row).len())?;
        }
        let picture = [width, height];
        Ok(Self { unused, cell_height, picture, shape, cells: &start.rest()[..reader.at() - start.at()] })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        let [width, height] = self.picture;
        let numbers = [self.unused, self.shape.side, self.cell_height, width, height];
        numbers.into_iter().try_for_each(|number| writer.i32(number))?;
        self.rows().try_for_each(|(_, cells)| writer.put(cells))
    }

    /// The rows as they are stored, the last one first, each with its number and its cells.
    pub fn rows(&self) -> impl Iterator<Item = (i32, &'a [u8])> {
        let Self { shape, mut cells, .. } = *self;
        (0..shape.side).rev().map(move |row| {
            let (taken, rest) = cells.split_at(shape.row(row).len());
            cells = rest;
            (row, taken)
        })
    }
}

/// Goes over a layer of the picture, so that its end is known. Its pixels belong to the reader of `layers`.
///
/// ```text
/// colours(2) blocks(2)  colour(3)... name depth(1) left(4) top(4) right(4) bottom(4)
///
/// and only when bottom is below top:
///
/// row(8)...               row = first column(2)  end column(2)  offset of its pixels(4)
/// pixel(1)...             up to the end of the last row
/// alpha(half a byte)...   from depth 4
/// bit...                  one for 16 pixels, from depth 4 and when `blocks` is not 0; else the game works them out
/// ```
fn skip_layer(reader: &mut Reader<'_>) -> Result<(), Error> {
    let colours = reader.u16()?;
    let has_blocks = reader.u16()? != 0;
    reader.take(usize::from(colours) * 3)?;
    reader.string16()?;
    let depth = reader.u8()?;
    let at = reader.at();
    let [_, top, _, bottom] = [reader.i32()?, reader.i32()?, reader.i32()?, reader.i32()?];
    let what = "the height of a layer";
    let height = bottom.checked_sub(top).ok_or(Error::Value { at, what, found: bottom })?;
    let Ok(height @ 1..) = usize::try_from(height) else {
        return Ok(());
    };
    let rows = reader.take(height.checked_mul(8).ok_or(Error::Value { at, what, found: bottom })?)?;
    let mut last = Reader::new(&rows[rows.len() - 8..]);
    let [first, end] = [last.u16()?, last.u16()?];
    let offset = last.i32()?;
    let pixels = i64::from(offset) + i64::from(end) - i64::from(first);
    let at = reader.at() - 4;
    let pixels = usize::try_from(pixels).map_err(|_| Error::Value { at, what: "the last row", found: offset })?;
    reader.take(pixels)?;
    if depth >= 4 {
        reader.take(pixels.div_ceil(2))?;
        if has_blocks {
            reader.take((pixels + 0x83) >> 7)?;
        }
    }
    Ok(())
}
