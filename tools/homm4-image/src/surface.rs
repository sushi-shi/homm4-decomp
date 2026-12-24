//! What the game draws on, with 8 bits for each colour instead of its 5 or 6.

use crate::{Point, Rect};

/// Red, green, blue. The files hold them in the opposite order.
pub type Rgb = [u8; 3];

/// How much of a pixel is seen, from 0 to 15.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Opacity(u8);

/// A colour as the game's screen of 16 bits has it: red and blue of 0 to 31, green of 0 to 63.
///
/// The game mixes such colours. Everything here mixes each part by itself, so that a surface and a palette of them give
/// what the game draws, bit by bit.
#[must_use]
pub const fn on_screen(color: Rgb) -> Rgb {
    let [red, green, blue] = color;
    [red >> 3, green >> 2, blue >> 3]
}

impl Opacity {
    /// Nothing.
    pub const NONE: Self = Self(0);
    /// Nothing of what is below.
    pub const FULL: Self = Self(15);

    /// The low four bits of a byte.
    pub(crate) const fn low(byte: u8) -> Self {
        Self(byte & 15)
    }

    /// Nothing for a level above 15.
    #[must_use]
    pub const fn new(level: u8) -> Option<Self> {
        if level <= 15 {
            Some(Self(level))
        } else {
            None
        }
    }

    /// 0 to 15.
    #[must_use]
    pub const fn level(self) -> u8 {
        self.0
    }

    /// The opacity of a pixel in a picture that is drawn with an opacity of its own.
    #[must_use]
    pub const fn within(self, picture: Self) -> Self {
        Self(self.0 * picture.0 / 15)
    }

    /// Mixes a colour over another. The 0 to 15 become 0 to 16 sixteenths: from 8 on they count one more.
    #[must_use]
    pub fn mix(self, under: Rgb, over: Rgb) -> Rgb {
        let weight = i32::from(self.0 + (self.0 >> 3));
        let mut mixed = under;
        for (mixed, over) in mixed.iter_mut().zip(over) {
            let under = i32::from(*mixed);
            let sum = (under << 4) + (i32::from(over) - under) * weight;
            *mixed = u8::try_from(sum >> 4).unwrap_or(u8::MAX);
        }
        mixed
    }
}

/// A picture of the caller, row by row from the top.
#[derive(Debug)]
pub struct Surface<'a> {
    pixels: &'a mut [Rgb],
    width: usize,
}

impl<'a> Surface<'a> {
    /// Rows of `width` pixels. Pixels behind the last whole row are left alone.
    #[must_use]
    pub fn new(pixels: &'a mut [Rgb], width: usize) -> Self {
        Self { pixels, width }
    }

    /// Everything that can be drawn on.
    #[must_use]
    pub fn rect(&self) -> Rect {
        let side = |length: usize| i32::try_from(length).unwrap_or(i32::MAX);
        let height = self.pixels.len().checked_div(self.width).unwrap_or(0);
        Rect { left: 0, top: 0, right: side(self.width), bottom: side(height) }
    }

    /// The pixel at a point, if the point is on the surface.
    pub fn pixel(&mut self, at: Point) -> Option<&mut Rgb> {
        self.visible(at.x.into(), at.y.into(), 1).1.first_mut()
    }

    /// The part of a row of pixels that lies on the surface, and how many pixels of the row lie to the left of it.
    ///
    /// ```text
    ///        +---------------+
    ///     x  |               |
    ///     ######ppppppp      |      6 pixels cut off, 7 returned
    ///        |               |
    /// ```
    pub(crate) fn visible(&mut self, x: i64, y: i64, length: usize) -> (usize, &mut [Rgb]) {
        let (Ok(y), Ok(length)) = (usize::try_from(y), i64::try_from(length)) else {
            return (0, &mut []);
        };
        let start = y.saturating_mul(self.width);
        let row = self.pixels.get_mut(start..start.saturating_add(self.width)).unwrap_or_default();
        let within = |x: i64| usize::try_from(x).unwrap_or(0).min(row.len());
        let (first, last) = (within(x), within(x.saturating_add(length)));
        (usize::try_from(x.saturating_neg()).unwrap_or(0), &mut row[first..last])
    }
}
