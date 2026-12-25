#![no_std]
#![forbid(unsafe_code)]
//! Reads and draws the images of Heroes IV.
//!
//! Every reader borrows the bytes of an unpacked member and reads it once, from the first byte to the last it uses.
//! What it returns can be drawn without another check, and `write` puts the same bytes together again from it: numbers of
//! things, starts of rows and columns, the runs of a tile and the summary of the alpha are worked out anew. The building block is the [`Layer`]: a palette, a rectangle
//! and rows of palette indices.
//!
//! ```text
//! bitmap_raw       RawBitmap                                    24-bit pixels
//! layers           Layers = count, Layer...
//! animation        Layers, then the order in which to show them
//! actor_sequence   ImageSequence, names
//! adv_object       footprint, type, ImageSequence, depths
//! combat_object    footprint, type, ImageSequence
//! font             Glyph...                                     two alphas for each pixel
//! terrain          10 x 10 tiles, palette
//! transition       masks for tiles
//! ```

mod animation;
mod font;
mod layer;
mod object;
mod raw;
mod sequence;
mod surface;
pub mod tile;

use core::fmt;

use homm4_read::{Ends, Full, Reader, Writer};

pub use animation::{Animation, Coordinate};
pub use font::{Font, Glyph};
pub use layer::{sort, Alpha, Block, Layer, Layers, Levels, Palette, Pixel, Row};
pub use object::{AdvObject, CombatObject, Depths, Edge, Flatness, Footprint, Layering, Named, Obstacle};
pub use raw::RawBitmap;
pub use sequence::{ActorSequence, ImageSequence, Part};
pub use surface::{on_screen, Opacity, Rgb, Surface};
pub use tile::{Terrain, Transitions};

/// Why a member cannot be read.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Error {
    /// The bytes end too early.
    Ends(Ends),
    /// The bytes at this offset are not what the game can use.
    Refused {
        /// Offset behind the value that decided it.
        at: usize,
        /// What is wrong.
        why: Refusal,
    },
}

/// What is wrong with a value.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Refusal {
    /// The game would read or write outside the pixels of a layer, a bitmap or a tile.
    OutsidePixels,
    /// A pixel has a colour that its palette does not have.
    OutsidePalette,
    /// A frame of an animation is a layer that does not exist.
    OutsideLayers,
    /// Two layers are the picture, or the shadow, of the frame with this number.
    FrameTwice(u32),
    /// No layer is a frame.
    NoFrame,
    /// An owner of a sequence has no name, or a number of uses that is not above 0.
    OwnerWithoutUse,
    /// The game has no meaning for this number.
    Unknown(&'static str),
}

impl From<Ends> for Error {
    fn from(ends: Ends) -> Self {
        Self::Ends(ends)
    }
}

impl fmt::Display for Error {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::Ends(ends) => ends.fmt(f),
            Self::Refused { at, why } => write!(f, "{why} before {at:#x}"),
        }
    }
}

impl fmt::Display for Refusal {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::OutsidePixels => write!(f, "a row lies outside the pixels"),
            Self::OutsidePalette => write!(f, "a pixel has no colour in the palette"),
            Self::OutsideLayers => write!(f, "a frame has no layer"),
            Self::FrameTwice(number) => write!(f, "frame {number} is there twice"),
            Self::NoFrame => write!(f, "there is no frame"),
            Self::OwnerWithoutUse => write!(f, "an owner has no name or no use"),
            Self::Unknown(what) => write!(f, "unknown {what}"),
        }
    }
}

impl core::error::Error for Error {}

fn refuse<T>(reader: &Reader<'_>, why: Refusal) -> Result<T, Error> {
    Err(Error::Refused { at: reader.at(), why })
}

/// A place in pixels, x to the right and y down.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Point {
    /// To the right.
    pub x: i32,
    /// Down.
    pub y: i32,
}

/// The pixels from `left` and `top` up to, but without, `right` and `bottom`.
///
/// Its sides can be in any order; such a rectangle has no pixels.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Rect {
    /// First column.
    pub left: i32,
    /// First row.
    pub top: i32,
    /// Column behind the last.
    pub right: i32,
    /// Row behind the last.
    pub bottom: i32,
}

impl Point {
    /// Two numbers of four bytes.
    pub(crate) fn read(reader: &mut Reader<'_>) -> Result<Self, Ends> {
        Ok(Self { x: reader.i32()?, y: reader.i32()? })
    }

    pub(crate) fn write(self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.i32(self.x)?;
        writer.i32(self.y)
    }
}

impl Rect {
    /// Four numbers of four bytes: left, top, right, bottom.
    pub(crate) fn read(reader: &mut Reader<'_>) -> Result<Self, Ends> {
        Ok(Self { left: reader.i32()?, top: reader.i32()?, right: reader.i32()?, bottom: reader.i32()? })
    }

    pub(crate) fn write(self, writer: &mut Writer<'_>) -> Result<(), Full> {
        [self.left, self.top, self.right, self.bottom].into_iter().try_for_each(|side| writer.i32(side))
    }

    /// Number of columns.
    #[must_use]
    pub const fn width(&self) -> u32 {
        if self.right > self.left {
            self.right.abs_diff(self.left)
        } else {
            0
        }
    }

    /// Number of rows.
    #[must_use]
    pub const fn height(&self) -> u32 {
        if self.bottom > self.top {
            self.bottom.abs_diff(self.top)
        } else {
            0
        }
    }

    /// The rectangle moved by a distance.
    #[must_use]
    pub const fn moved(&self, by: Point) -> Self {
        Self {
            left: self.left.wrapping_add(by.x),
            top: self.top.wrapping_add(by.y),
            right: self.right.wrapping_add(by.x),
            bottom: self.bottom.wrapping_add(by.y),
        }
    }

    /// The smallest rectangle around both, as the game's `get_extent` computes it: an empty rectangle counts too.
    #[must_use]
    pub fn around(&self, other: &Self) -> Self {
        Self {
            left: self.left.min(other.left),
            top: self.top.min(other.top),
            right: self.right.max(other.right),
            bottom: self.bottom.max(other.bottom),
        }
    }
}
