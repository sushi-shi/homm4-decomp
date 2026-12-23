//! `battlefield_preset_map`: a battlefield that comes as one picture, such as the deck of a ship.
//!
//! ```text
//! version(4)  passability  layers
//!
//! passability  unused(4) rows(4) cell height(4) width(4) height(4)  then the cells of each row, the last row first
//! layers       count(2)  layer...
//! ```

use homm4_read::Reader;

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
}

/// Shape of a map that is seen from a corner and cut to a rectangle.
///
/// The map is a square of `side` rows and columns standing on its corner. Only the cells that touch the picture of
/// `width` by `height` pixels exist; the picture lies in the middle of the square.
///
/// ```text
///              /\                 row r goes down to the left, column c down to the right
///            /    \               a cell is 2h pixels wide and h pixels high
///          +--------+
///        / |        | \           each row has the cells from its first to its last column that touch
///        \ |        | /           the rectangle
///          +--------+
///            \    /
///              \/
/// ```
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Isometric {
    /// Rows and columns of the square.
    pub side: i32,
    first_down: i32,
    first_up: i32,
    last_up: i32,
    last_down: i32,
}

/// The cells of a row that exist: from `first` up to, but without, `end`.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Row {
    /// First column.
    pub first: i32,
    /// Column behind the last one; not below `first`.
    pub end: i32,
}

impl Row {
    /// Number of cells.
    #[must_use]
    pub fn len(self) -> usize {
        usize::try_from(self.end - self.first).unwrap_or(0)
    }

    /// Whether no cell of the row exists.
    #[must_use]
    pub fn is_empty(self) -> bool {
        self.len() == 0
    }
}

impl Isometric {
    /// Works out the shape as `t_isometric_map_base_base::base_initialize` at `0x0074dcf0` does; nothing when a number
    /// is not positive or so large that the game would overflow.
    ///
    /// ```text
    ///  column
    ///    ^   first_down - r  \    /  first_up + r         r = row
    ///    |                    \  /
    ///    |     last_up + r  /  \/  \  last_down - r       the cells lie between the two lower and the two upper lines
    ///    +------------------------------> row
    /// ```
    #[must_use]
    pub fn new(side: i32, cell_height: i32, width: i32, height: i32) -> Option<Self> {
        const LARGEST: i32 = 1 << 14;
        let fits = |number| (1..=LARGEST).contains(&number);
        if !fits(side) || !fits(cell_height) || !fits(width) || !fits(height) {
            return None;
        }
        let cell_width = 2 * cell_height;
        // Where the picture starts in the square, down from its upper corner and right from its middle.
        let top = (side.checked_mul(cell_height)? - height) / 2;
        let all = side.checked_mul(cell_width)?;
        let left = (all - width) / 2 - all / 2;
        Some(Self {
            side,
            first_down: 2 * top / cell_height - 1,
            last_down: (cell_height + 2 * (height + top) - 1) / cell_height,
            first_up: (2 * left - cell_width + 1) / cell_width,
            last_up: (cell_width + 2 * (width + left) - 1) / cell_width + 1,
        })
    }

    /// The cells of a row.
    #[must_use]
    pub fn row(&self, row: i32) -> Row {
        let first = [self.first_down - row, self.first_up + row].into_iter().find(|&first| first >= 0).unwrap_or(0);
        let end = [self.last_up + row, self.last_down - row].into_iter().find(|&end| end <= self.side);
        Row { first, end: end.unwrap_or(self.side) }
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
        Ok(Self { unused, shape, cells: &start.rest()[..reader.at() - start.at()] })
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
