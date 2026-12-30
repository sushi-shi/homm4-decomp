//! `layers`, and the layer that every other image is made of.

use core::cmp::Ordering;

use homm4_read::{Ends, Full, Reader, Writer};

use crate::{refuse, Error, Opacity, Point, Rect, Refusal, Rgb, Surface};

/// Colours of three bytes: blue, green, red.
#[derive(Clone, Copy, Debug)]
pub struct Palette<'a>(&'a [u8]);

impl<'a> Palette<'a> {
    /// Bytes of colours: blue, green, red. Bytes behind the last whole colour are left alone.
    #[must_use]
    pub const fn new(colors: &'a [u8]) -> Self {
        Self(colors)
    }

    /// Takes `count` colours.
    pub(crate) fn read(reader: &mut Reader<'a>, count: usize) -> Result<Self, Ends> {
        reader.take(count.saturating_mul(3)).map(Self)
    }

    pub(crate) fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.put(self.0)
    }

    /// Number of colours.
    #[must_use]
    pub const fn len(&self) -> usize {
        self.0.len() / 3
    }

    /// Whether there is no colour.
    #[must_use]
    pub const fn is_empty(&self) -> bool {
        self.0.is_empty()
    }

    /// The colour with this number. Readers refuse a picture that uses a number without a colour.
    #[must_use]
    pub fn color(&self, index: u8) -> Rgb {
        match self.0.chunks_exact(3).nth(usize::from(index)) {
            Some(&[blue, green, red]) => [red, green, blue],
            _ => [0; 3],
        }
    }
}

/// How the opacity of the pixels of a layer is stored. The game calls it the alpha depth: bits for each pixel.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Alpha<'a> {
    /// Depth 0: every pixel of a row is seen.
    Solid,
    /// Depth 1: colour 0 is not seen, every other is.
    Keyed,
    /// Depth 4: a level of 0 to 15 for each pixel.
    Levels(Levels<'a>),
    /// Any other depth. The game reads such a layer and never draws it. From 5 on it has levels, too.
    Undrawn(u8, Levels<'a>),
}

/// The opacity of each pixel, and a summary of it.
///
/// ```text
/// levels   two pixels in a byte, the first in the low half
/// blocks   32 pixels in two bits, the first in the low bits; see [`Block`]
/// ```
///
/// Both count pixels from the first of the layer, not of the row.
///
/// The bytes of the blocks are `(pixels + 131) / 128`. That is one more than needed where the pixels divided by 128
/// leave 125, 126, 127 or 0. The spare byte is not 0 in some files, and it means nothing.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Levels<'a> {
    levels: &'a [u8],
    blocks: Option<&'a [u8]>,
}

/// What the opacity of 32 pixels in a row of the data is like. The game skips, copies or mixes them as a whole.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Block {
    /// Nothing is seen.
    Clear,
    /// Every pixel covers what is below.
    Solid,
    /// Some are seen and some are not. The game then looks at the colour: colour 0 is not seen.
    Keyed,
    /// Mixed by the level of each pixel.
    Mixed,
}

impl Block {
    /// The two bits that stand for it.
    const fn bits(self) -> u8 {
        match self {
            Self::Clear => 0,
            Self::Solid => 1,
            Self::Keyed => 2,
            Self::Mixed => 3,
        }
    }
}

impl<'a> Levels<'a> {
    /// The levels as they are stored: two pixels in a byte, the first one in its lower half.
    #[must_use]
    pub const fn bytes(&self) -> &'a [u8] {
        self.levels
    }

    /// Whether the file holds the blocks.
    #[must_use]
    pub const fn has_blocks(&self) -> bool {
        self.blocks.is_some()
    }

    fn level(&self, pixel: usize) -> Opacity {
        let both = self.levels.get(pixel / 2).copied().unwrap_or(0);
        Opacity::low(if pixel % 2 == 0 { both } else { both >> 4 })
    }

    /// What the file says about the 32 pixels from `number * 32` on, if it says anything.
    ///
    /// The game computes it when the file does not hold it; see [`Layer::blocks`].
    #[must_use]
    pub fn block(&self, number: usize) -> Option<Block> {
        let four = self.blocks?.get(number / 4)?;
        Some(match four >> (number % 4 * 2) & 3 {
            0 => Block::Clear,
            1 => Block::Solid,
            2 => Block::Keyed,
            _ => Block::Mixed,
        })
    }

    /// The byte behind the blocks, where the file has one too many: see [`Levels`].
    fn spare(&self, pixels: usize) -> Option<u8> {
        let used = pixels.div_ceil(128);
        self.blocks?.get(used).copied()
    }
}

/// A picture with a palette, placed somewhere in a larger one.
///
/// ```text
/// 2          number of colours
/// 2          version; except in 0 the blocks of the alpha are stored
/// 3 * n      colours
/// 2 + n      name
/// 1          alpha depth
/// 16         rectangle: left, top, right, bottom
/// 8 * h      rows                                                only if h > 0
/// size       palette index of each pixel                         only if h > 0
/// size / 2   alpha of each pixel, rounded up                     only if h > 0 and depth >= 4
/// size / 128 + 1 or 2   blocks, (size + 131) / 128               only if h > 0, depth >= 4 and stored
/// ```
///
/// A row is one run of pixels; what lies left and right of it is not seen. `size` is where the last row ends.
///
/// ```text
///   rect.left   row.left        row.right         rect.right
///       +-----------+################+--------------+        left   2 bytes
///       +------+#########################+----------+        right  2 bytes
///       +----------------+######+-------------------+        start  4 bytes: number of its first pixel
/// ```
///
/// Follows `t_bitmap_layer_24::read` at `0x00595880`.
#[derive(Clone, Copy, Debug)]
pub struct Layer<'a> {
    /// The number of its version.
    pub version: u16,
    /// What the image that holds the layer finds it by.
    pub name: &'a [u8],
    /// Where the layer lies in its image.
    pub rect: Rect,
    /// The colours.
    pub palette: Palette<'a>,
    /// The opacity.
    pub alpha: Alpha<'a>,
    rows: &'a [u8],
    indices: &'a [u8],
}

/// Bytes of a row record.
const ROW: usize = 8;

impl<'a> Layer<'a> {
    /// Reads a layer.
    ///
    /// # Errors
    /// When the bytes end too early, or a pixel that is seen has no index or no colour.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let layer = Self::split(reader)?;
        for run in layer.runs() {
            if run.range().is_some_and(|run| layer.indices.get(run).is_none()) {
                return refuse(reader, Refusal::OutsidePixels);
            }
        }
        let highest = layer.rows().filter_map(|row| row.indices.iter().max()).max();
        if highest.is_some_and(|index| usize::from(*index) >= layer.palette.len()) {
            return refuse(reader, Refusal::OutsidePalette);
        }
        Ok(layer)
    }

    /// Finds the parts of a layer without a look at its pixels.
    fn split(reader: &mut Reader<'a>) -> Result<Self, Ends> {
        let colors = reader.u16()?;
        let version = reader.u16()?;
        let palette = Palette::read(reader, usize::from(colors))?;
        let name = reader.string16()?;
        let depth = reader.u8()?;
        let rect = Rect::read(reader)?;

        let height = usize::try_from(rect.bottom.wrapping_sub(rect.top)).unwrap_or(0);
        let rows = reader.take(height.saturating_mul(ROW))?;
        let indices = match rows.last_chunk().map(Run::parse) {
            Some(last) => {
                let size = last.start.wrapping_add(u32::from(last.right)).wrapping_sub(u32::from(last.left));
                reader.take(usize::try_from(size).unwrap_or(usize::MAX))?
            }
            None => &[],
        };
        let mut levels = Levels { levels: &[], blocks: None };
        if depth >= 4 && !rows.is_empty() {
            levels.levels = reader.take(indices.len().div_ceil(2))?;
            if version != 0 {
                levels.blocks = Some(reader.take((indices.len() + 131) / 128)?);
            }
        }
        let alpha = match depth {
            0 => Alpha::Solid,
            1 => Alpha::Keyed,
            4 => Alpha::Levels(levels),
            other => Alpha::Undrawn(other, levels),
        };
        Ok(Self { version, name, rect, palette, alpha, rows, indices })
    }

    /// Writes the layer as it was read. The rows lie one behind the other, so where they start is counted anew, and so
    /// are the blocks.
    ///
    /// # Errors
    /// When there is no room for the bytes.
    pub fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.count16(self.palette.len())?;
        writer.u16(self.version)?;
        self.palette.write(writer)?;
        writer.string16(self.name)?;
        let (depth, levels) = match self.alpha {
            Alpha::Solid => (0, None),
            Alpha::Keyed => (1, None),
            Alpha::Levels(levels) => (4, Some(levels)),
            Alpha::Undrawn(depth, levels) => (depth, (depth >= 4).then_some(levels)),
        };
        writer.u8(depth)?;
        self.rect.write(writer)?;
        let mut start = 0;
        for row in self.rows() {
            writer.count16(row.left as usize)?;
            writer.count16(row.left as usize + row.indices.len())?;
            writer.count32(start)?;
            start += row.indices.len();
        }
        self.rows().try_for_each(|row| writer.put(row.indices))?;
        let Some(levels) = levels.filter(|_| !self.rows.is_empty()) else { return Ok(()) };
        for byte in 0..start.div_ceil(2) {
            let second = if byte * 2 + 1 < start { levels.level(byte * 2 + 1) } else { Opacity::NONE };
            writer.u8(levels.level(byte * 2).level() | second.level() << 4)?;
        }
        if self.version == 0 {
            return Ok(());
        }
        for first in (0..self.block_count()).step_by(4) {
            let four = first..self.block_count().min(first + 4);
            writer.u8(four.fold(0, |byte, block| byte | self.sum_up(levels, block).bits() << (block % 4 * 2)))?;
        }
        levels.spare(start).map_or(Ok(()), |spare| writer.u8(spare))
    }

    fn runs(&self) -> impl Iterator<Item = Run> + 'a {
        self.rows.chunks_exact(ROW).filter_map(|row| row.first_chunk().map(Run::parse))
    }

    /// The rows from the top.
    pub fn rows(&self) -> impl Iterator<Item = Row<'a>> + 'a {
        let Self { palette, alpha, indices, .. } = *self;
        self.runs().map(move |run| {
            let range = run.range().unwrap_or(0..0);
            let indices = indices.get(range.clone()).unwrap_or_default();
            Row { left: u32::from(run.left), first: range.start, indices, palette, alpha }
        })
    }

    /// Draws the pixels of the image that lie in `source`, with its top left corner at the point `at`.
    ///
    /// Follows `t_bitmap_layer_24::draw` at `0x00595d10` and `0x00596170`.
    pub fn draw(&self, surface: &mut Surface<'_>, source: Rect, at: Point, opacity: Opacity) {
        let [left, top] = [self.rect.left, self.rect.top].map(i64::from);
        let (first, last) = (i64::from(source.left).max(left), i64::from(source.right.min(self.rect.right)));
        for (y, row) in (top..).zip(self.rows()) {
            if y < i64::from(source.top) || y >= i64::from(source.bottom) {
                continue;
            }
            // Places in the image until the last step moves them to the surface.
            let row_left = left + i64::from(row.left);
            let row_right = i64::from(row.left) + left + row.indices.len() as i64;
            let (start, end) = (row_left.max(first), row_right.min(last));
            let Ok(length) = usize::try_from(end - start) else { continue };
            let x = start - i64::from(source.left) + i64::from(at.x);
            let y = y - i64::from(source.top) + i64::from(at.y);
            let (hidden, under) = surface.visible(x, y, length);
            let skip = usize::try_from(start - row_left).unwrap_or(0) + hidden;
            for (under, pixel) in under.iter_mut().zip(row.pixels().skip(skip)) {
                *under = pixel.opacity.within(opacity).mix(*under, pixel.color);
            }
        }
    }

    /// The records of the rows as they are stored: left, right and start of each, also for rows without a pixel.
    #[must_use]
    pub const fn records(&self) -> &'a [u8] {
        self.rows
    }

    /// The palette index of each pixel, one row behind the other, as they are stored.
    #[must_use]
    pub const fn indices(&self) -> &'a [u8] {
        self.indices
    }

    /// The summary that the game draws by: that of the file, or else what the alpha says. Nothing without levels.
    pub fn blocks(&self) -> impl Iterator<Item = Block> + 'a {
        let layer = *self;
        let levels = if let Alpha::Levels(levels) = self.alpha { Some(levels) } else { None };
        let blocks = levels.into_iter().flat_map(move |levels| (0..layer.block_count()).map(move |n| (levels, n)));
        blocks.map(move |(levels, number)| levels.block(number).unwrap_or_else(|| layer.sum_up(levels, number)))
    }

    const fn block_count(&self) -> usize {
        self.indices.len().div_ceil(32)
    }

    /// The pixels that a block stands for.
    fn block_pixels(&self, number: usize) -> core::ops::Range<usize> {
        number * 32..self.indices.len().min(number * 32 + 32)
    }

    /// Follows `t_bitmap_layer::set_block_alpha` at `0x00590740`.
    fn sum_up(&self, levels: Levels<'_>, number: usize) -> Block {
        let mut pixels = self.block_pixels(number).map(|pixel| levels.level(pixel));
        match pixels.next() {
            Some(first @ (Opacity::NONE | Opacity::FULL)) => {
                pixels.fold(if first == Opacity::NONE { Block::Clear } else { Block::Solid }, |block, level| {
                    match (block, level) {
                        (Block::Clear, Opacity::NONE) | (Block::Solid, Opacity::FULL) => block,
                        (Block::Clear | Block::Solid | Block::Keyed, Opacity::NONE | Opacity::FULL) => Block::Keyed,
                        _ => Block::Mixed,
                    }
                })
            }
            _ => Block::Mixed,
        }
    }

    /// Whether the blocks of the file say what the alpha says, and colour 0 is what is not seen in a keyed block. The
    /// game trusts both.
    #[must_use]
    pub fn blocks_are_right(&self) -> bool {
        let Alpha::Levels(levels) = self.alpha else { return true };
        self.blocks().enumerate().all(|(number, block)| {
            let keyed = |pixel| (levels.level(pixel) == Opacity::NONE) == (self.indices[pixel] == 0);
            block == self.sum_up(levels, number) && (block != Block::Keyed || self.block_pixels(number).all(keyed))
        })
    }
}

/// The record of a row.
struct Run {
    left: u16,
    right: u16,
    start: u32,
}

impl Run {
    fn parse(bytes: &[u8; ROW]) -> Self {
        let &[a, b, c, d, e, f, g, h] = bytes;
        Self {
            left: u16::from_le_bytes([a, b]),
            right: u16::from_le_bytes([c, d]),
            start: u32::from_le_bytes([e, f, g, h]),
        }
    }

    /// Numbers of its pixels, or nothing for an empty row.
    fn range(&self) -> Option<core::ops::Range<usize>> {
        let length = self.right.checked_sub(self.left).filter(|length| *length > 0)?;
        let start = usize::try_from(self.start).ok()?;
        Some(start..start.checked_add(usize::from(length))?)
    }
}

/// The run of pixels of one row.
#[derive(Clone, Copy, Debug)]
pub struct Row<'a> {
    /// Column of the first pixel, counted from the left side of the layer.
    pub left: u32,
    /// Palette index of each pixel.
    pub indices: &'a [u8],
    first: usize,
    palette: Palette<'a>,
    alpha: Alpha<'a>,
}

/// One pixel of a row.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Pixel {
    /// Its colour, also when it is not seen.
    pub color: Rgb,
    /// How much of it is seen.
    pub opacity: Opacity,
}

impl<'a> Row<'a> {
    /// The pixels from the left.
    pub fn pixels(&self) -> impl Iterator<Item = Pixel> + 'a {
        let Self { first, palette, alpha, .. } = *self;
        self.indices.iter().enumerate().map(move |(number, index)| {
            let opacity = match alpha {
                Alpha::Solid => Opacity::FULL,
                Alpha::Keyed if *index != 0 => Opacity::FULL,
                Alpha::Keyed | Alpha::Undrawn(..) => Opacity::NONE,
                Alpha::Levels(levels) => levels.level(first + number),
            };
            Pixel { color: palette.color(*index), opacity }
        })
    }
}

/// The layers of an image: their number in two bytes, then one behind the other.
///
/// Follows `t_bitmap_group_24::read` at `0x0058e2e0`. The game then sorts them by name; see [`sort`].
#[derive(Clone, Copy, Debug)]
pub struct Layers<'a> {
    left: u16,
    reader: Reader<'a>,
}

impl<'a> Layers<'a> {
    /// Reads all layers once.
    ///
    /// # Errors
    /// When a layer cannot be read.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let left = reader.u16()?;
        let layers = Self { left, reader: *reader };
        for _ in 0..left {
            Layer::read(reader)?;
        }
        Ok(layers)
    }

    /// Number of layers.
    #[must_use]
    pub const fn len(&self) -> usize {
        self.left as usize
    }

    /// Whether there is no layer.
    #[must_use]
    pub const fn is_empty(&self) -> bool {
        self.left == 0
    }

    /// Writes the layers as they were read.
    ///
    /// # Errors
    /// When there is no room for the bytes.
    pub fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(self.left)?;
        self.iter().try_for_each(|layer| layer.write(writer))
    }

    /// The layers in the order of the file.
    pub fn iter(&self) -> impl Iterator<Item = Layer<'a>> + 'a {
        let Self { left, mut reader } = *self;
        (0..left).map_while(move |_| Layer::split(&mut reader).ok())
    }

    /// The layer at a place in the order of the names, where the numbers of the game count.
    ///
    /// Of two layers with one name the first in the file comes first here. In the game that is so up to 16 layers;
    /// [`sort`] has its order for more.
    #[must_use]
    pub fn by_name(&self, place: usize) -> Option<Layer<'a>> {
        self.iter().enumerate().find_map(|(number, layer)| {
            let before = |(other, name): (usize, &[u8])| (compare(name, layer.name), other) < (Ordering::Equal, number);
            let names = self.iter().map(|layer| layer.name).enumerate();
            (names.filter(|name| before(*name)).count() == place).then_some(layer)
        })
    }
}

/// Puts all layers of an image in the order that they have in the game: that of their names.
///
/// This is the `std::sort` of Visual C++ 6. It matters when two layers have one name, as in
/// `layers.icons.artifacts.armor`: above 16 layers their order is not that of the file.
///
/// ```text
///   while there are more than 16
///       +---------------+---------------+
///       | not above     | not below     |     the middle one of the first, the middle and the last
///       +---------------+---------------+     and each part again
///   then each layer goes left to its place, but not past one with the same name
/// ```
///
/// Follows the end of `t_bitmap_group_24::read` at `0x0058e2e0`, `std::_Sort` at `0x0058ed70`, `std::_Median` at
/// `0x0058f3b0` and `std::_Unguarded_partition` at `0x0058f6d0`.
pub fn sort(layers: &mut [Layer<'_>]) {
    let is_below = |a: &Layer<'_>, b: &Layer<'_>| compare(a.name, b.name).is_lt();
    divide(layers);
    for from in 1..layers.len() {
        let mut to = from;
        while to > 0 && is_below(&layers[from], &layers[to - 1]) {
            to -= 1;
        }
        layers[to..=from].rotate_right(1);
    }
}

/// Divides until no part has more than 16 layers.
fn divide(mut layers: &mut [Layer<'_>]) {
    while layers.len() > 16 {
        let is_below = |a: &[u8], b: &[u8]| compare(a, b).is_lt();
        let [first, middle, last] = [0, layers.len() / 2, layers.len() - 1].map(|place| layers[place].name);
        let pivot = match (is_below(first, middle), is_below(middle, last), is_below(first, last)) {
            (true, true, _) | (false, false, false) => middle,
            (true, false, true) | (false, true, false) => last,
            (true, false, false) | (false, _, true) => first,
        };
        let (mut low, mut high) = (0, layers.len());
        loop {
            while is_below(layers[low].name, pivot) {
                low += 1;
            }
            high -= 1;
            while is_below(pivot, layers[high].name) {
                high -= 1;
            }
            if high <= low {
                break;
            }
            layers.swap(low, high);
            low += 1;
        }
        // The larger part stays in this loop, so that the calls are never deep.
        let (left, right) = layers.split_at_mut(low);
        let (small, large) = if left.len() < right.len() { (left, right) } else { (right, left) };
        divide(small);
        layers = large;
    }
}

/// Order of two names without a difference between capital and small letters, as `strcmpi` has it.
pub(crate) fn compare(a: &[u8], b: &[u8]) -> Ordering {
    text(a).iter().map(u8::to_ascii_lowercase).cmp(text(b).iter().map(u8::to_ascii_lowercase))
}

/// A string up to its first zero, where it ends for the game.
pub(crate) fn text(name: &[u8]) -> &[u8] {
    name.split(|letter| *letter == 0).next().unwrap_or_default()
}
