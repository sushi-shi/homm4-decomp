//! The shape that the adventure map and battlefields have in common.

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
