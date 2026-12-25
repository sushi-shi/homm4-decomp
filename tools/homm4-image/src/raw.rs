//! `bitmap_raw`: a picture of 24-bit pixels, for backgrounds.

use homm4_read::{Full, Reader, Writer};

use crate::{refuse, Error, Point, Refusal, Surface};

/// A picture without a palette.
///
/// ```text
/// 0    4   not used by the reader
/// 4    4   height
/// 8    4   width
/// 12   4   bytes of pixels
/// 16       rows from the top, each width * 3 bytes: blue, green, red
/// ```
///
/// Follows `t_bitmap_raw_24::read` at `0x00599710`.
#[derive(Clone, Copy, Debug)]
pub struct RawBitmap<'a> {
    /// The first number of the file. The game reads it and forgets it; its meaning is unknown.
    pub unused: u32,
    /// Pixels in a row.
    pub width: u32,
    /// Rows.
    pub height: u32,
    pixels: &'a [u8],
}

impl<'a> RawBitmap<'a> {
    /// Reads the picture.
    ///
    /// The game makes room for width * height * 3 bytes and then reads as many as the fourth number says. More would
    /// write behind that room and fewer would show what was there before, so the two must agree here.
    ///
    /// # Errors
    /// When the bytes end too early, or are more or fewer than the pixels.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let unused = reader.u32()?;
        let height = reader.u32()?;
        let width = reader.u32()?;
        let size = reader.u32()?;
        let needed = u64::from(width).checked_mul(u64::from(height)).and_then(|pixels| pixels.checked_mul(3));
        if needed != Some(u64::from(size)) {
            return refuse(reader, Refusal::OutsidePixels);
        }
        Ok(Self { unused, width, height, pixels: reader.take(size as usize)? })
    }

    /// Writes the picture as it was read.
    ///
    /// # Errors
    /// When there is no room for the bytes.
    pub fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u32(self.unused)?;
        writer.u32(self.height)?;
        writer.u32(self.width)?;
        writer.count32(self.pixels.len())?;
        writer.put(self.pixels)
    }

    /// The rows from the top; blue, green and red of each pixel.
    pub fn rows(&self) -> impl Iterator<Item = &'a [u8]> + 'a {
        self.pixels.chunks_exact((self.width as usize * 3).max(1))
    }

    /// Copies the picture onto a surface, its top left corner at the point `at`.
    pub fn draw(&self, surface: &mut Surface<'_>, at: Point) {
        let width = self.width as usize;
        for (y, row) in (i64::from(at.y)..).zip(self.rows()) {
            let (hidden, under) = surface.visible(i64::from(at.x), y, width);
            for (under, pixel) in under.iter_mut().zip(row.chunks_exact(3).skip(hidden)) {
                if let &[blue, green, red] = pixel {
                    *under = [red, green, blue];
                }
            }
        }
    }
}
