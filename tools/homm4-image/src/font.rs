//! `font`: letters with a shadow.

use homm4_read::{Full, Reader, Writer};

use crate::{Error, Opacity, Point, Refusal, Rgb, Surface};

/// The letters of a font, for the characters from the first one on.
///
/// ```text
/// 2    version; from 0x100 on it is a font of version 0, whose next two bytes are these two
/// 1    first character                                     not if the version is from 0x100 on
/// 1    height of a line                                    not if the version is from 0x100 on
/// 1    width of the widest letter or up to 5 more; the game keeps it and does not use it
/// 1    rows above the line on which the letters stand; the game keeps it and does not use it
/// 1    number of letters
///      letters
/// ```
///
/// Follows `t_font::read` at `0x0071bee0`.
#[derive(Clone, Copy, Debug)]
pub struct Font<'a> {
    /// The number of its version.
    pub version: u16,
    /// Character of the first letter.
    pub first: u8,
    /// Height of a line.
    pub height: u8,
    /// Width of the widest letter in the small fonts, up to 5 more in the others. The game keeps it and never uses it.
    pub unknown: u8,
    /// Rows above the line on which the letters stand, or one less. The game keeps it and never uses it.
    pub base_line: u8,
    count: u8,
    glyphs: Reader<'a>,
}

/// A letter.
///
/// ```text
/// 4    width
/// 4    height
/// 4    pixels left free before it, not at the start of a text
/// 4    pixels left free behind it
/// w*h  rows from the top, a byte for each pixel
/// ```
///
/// A pixel has two levels of 0 to 15: in the high half how much of the letter is seen, in the low half how much of its
/// shadow, which is drawn first. Version 0 has only 1 for shadow and 2 for letter.
///
/// ```text
///   . . . . . .
///   . F F . . .      F  letter     0xf0
///   . F F s . .      s  shadow     0x0f
///   . F F s . .
///   . . s s . .
/// ```
///
/// Follows `t_font_bitmap::read` at `0x0071baa0`.
#[derive(Clone, Copy, Debug)]
pub struct Glyph<'a> {
    /// Pixels in a row.
    pub width: u32,
    /// Rows.
    pub height: u32,
    /// Free pixels before it. Can be below 0.
    pub leading: i32,
    /// Free pixels behind it. Can be below 0.
    pub trailing: i32,
    pixels: &'a [u8],
    is_packed: bool,
}

impl<'a> Glyph<'a> {
    fn read(reader: &mut Reader<'a>, version: u16) -> Result<Self, Error> {
        let start = *reader;
        let (width, height) = (reader.u32()?, reader.u32()?);
        let (leading, trailing) = (reader.i32()?, reader.i32()?);
        let Some(size) = usize::try_from(u64::from(width) * u64::from(height)).ok().filter(|size| *size >> 31 == 0)
        else {
            return Err(Error::Refused { at: start.at() + 8, why: Refusal::OutsidePixels });
        };
        Ok(Self { width, height, leading, trailing, pixels: reader.take(size)?, is_packed: version != 0 })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u32(self.width)?;
        writer.u32(self.height)?;
        writer.i32(self.leading)?;
        writer.i32(self.trailing)?;
        writer.put(self.pixels)
    }

    /// The rows from the top; for each pixel how much is seen of the letter and of its shadow.
    pub fn rows(&self) -> impl Iterator<Item = impl Iterator<Item = (Opacity, Opacity)> + 'a> + 'a {
        let is_packed = self.is_packed;
        self.pixels.chunks_exact((self.width as usize).max(1)).map(move |row| {
            row.iter().map(move |pixel| {
                let both = match *pixel {
                    1 if !is_packed => 0x0f,
                    2 if !is_packed => 0xf0,
                    both => both,
                };
                (Opacity::low(both >> 4), Opacity::low(both))
            })
        })
    }
}

impl<'a> Font<'a> {
    /// Reads the font.
    ///
    /// # Errors
    /// When the bytes end too early.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let version = reader.u16()?;
        let (version, first, height) = match version.to_le_bytes() {
            [_, 0] => (version, reader.u8()?, reader.u8()?),
            [first, height] => (0, first, height),
        };
        let [unknown, base_line] = reader.array()?;
        let count = reader.u8()?;
        let glyphs = *reader;
        for _ in 0..count {
            Glyph::read(reader, version)?;
        }
        Ok(Self { version, first, height, unknown, base_line, count, glyphs })
    }

    /// Writes the font as it was read, but one of version 0 always in the short form, without the number of its version.
    ///
    /// # Errors
    /// When there is no room for the bytes.
    pub fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        if self.version != 0 || self.height == 0 {
            writer.u16(self.version)?;
        }
        writer.put(&[self.first, self.height, self.unknown, self.base_line, self.count])?;
        self.glyphs().try_for_each(|glyph| glyph.write(writer))
    }

    /// The letters in the order of their characters.
    pub fn glyphs(&self) -> impl Iterator<Item = Glyph<'a>> + 'a {
        let Self { version, count, mut glyphs, .. } = *self;
        (0..count).map_while(move |_| Glyph::read(&mut glyphs, version).ok())
    }

    /// The letter of a character. Characters that the font does not have look like its first one.
    #[must_use]
    pub fn glyph(&self, character: u8) -> Option<Glyph<'a>> {
        let number = character.checked_sub(self.first).filter(|number| *number < self.count).unwrap_or(0);
        self.glyphs().nth(usize::from(number))
    }

    /// Draws one line of text with its top left corner at the point `at`, and says where the next letter would start.
    ///
    /// Follows `t_font::draw_to` at `0x0071bd50` and `t_font_bitmap::draw_to` at `0x0071b820`.
    pub fn draw(&self, text: &[u8], surface: &mut Surface<'_>, at: Point, color: Rgb, shadow: Option<Rgb>) -> i32 {
        let mut x = at.x;
        for (place, glyph) in text.iter().filter_map(|character| self.glyph(*character)).enumerate() {
            if place > 0 {
                x = x.wrapping_add(glyph.leading);
            }
            for (y, row) in (i64::from(at.y)..).zip(glyph.rows()) {
                let (hidden, under) = surface.visible(i64::from(x), y, glyph.width as usize);
                for (under, (letter, shade)) in under.iter_mut().zip(row.skip(hidden)) {
                    if let Some(shadow) = shadow {
                        *under = shade.mix(*under, shadow);
                    }
                    *under = letter.mix(*under, color);
                }
            }
            x = x.wrapping_add_unsigned(glyph.width).wrapping_add(glyph.trailing);
        }
        x
    }
}
