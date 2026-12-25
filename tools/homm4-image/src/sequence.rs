//! Frames with shadows: the pictures of actors and objects.

use homm4_read::{Full, Reader, Writer};

use crate::layer::{compare, text};
use crate::{refuse, Error, Layer, Layers, Opacity, Point, Rect, Refusal, Surface};

/// Pictures that follow one another, each with a shadow.
///
/// ```text
/// 2     version
/// 6     not used by the reader            only from version 3
///       layers
/// 8     offset: x, y
/// 2+n   name of the owner                 only in version 1
/// ```
///
/// The names of the layers say what they are for. Capital letters count as small ones.
///
/// ```text
/// frame 1 2 7      the picture of the frames 1, 2 and 7
/// shadow 1         the shadow of frame 1
/// base_frame       drawn below the picture of every frame
/// base_shadow      drawn below the shadow of every frame
/// anything else    not used
/// ```
///
/// The unused six bytes are the kind of the sequence and the numbers of the two base layers; the game computes them
/// again from the names.
///
/// Follows `t_image_sequence_24::read` at `0x00749b20`, `read_version` at `0x00749c80` and `set_frames` at `0x007492b0`.
#[derive(Clone, Copy, Debug)]
pub struct ImageSequence<'a> {
    /// All layers, also those that no frame uses.
    pub layers: Layers<'a>,
    /// How far the layers are moved when they are drawn.
    pub offset: Point,
    /// Version 1 has the name of an owner here. Only actors keep it.
    pub owner: &'a [u8],
    /// The number of its version.
    pub version: u16,
    frames: u32,
}

/// The two pictures of a frame.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Part {
    /// What is seen of the object itself.
    Image,
    /// Its shadow.
    Shadow,
}

/// What a layer is for.
enum Role<'a> {
    Frames(Part, &'a [u8]),
    Base(Part),
    Unused,
}

impl<'a> Role<'a> {
    fn of(name: &'a [u8]) -> Self {
        let name = text(name);
        let after = |start: &[u8]| {
            let (head, rest) = name.split_at_checked(start.len())?;
            head.eq_ignore_ascii_case(start).then_some(rest)
        };
        for (start, part) in [(b"frame ".as_slice(), Part::Image), (b"shadow ", Part::Shadow)] {
            if let Some(words) = after(start).filter(|words| numbers(words).next().is_some()) {
                return Self::Frames(part, words);
            }
        }
        if after(b"base_shadow").is_some() {
            return Self::Base(Part::Shadow);
        }
        if after(b"base_frame").is_some() {
            return Self::Base(Part::Image);
        }
        Self::Unused
    }
}

/// The frames in the name of a layer, counted from 0. Words that are not a number above 0 are passed over.
fn numbers(words: &[u8]) -> impl Iterator<Item = u32> + '_ {
    words.split(|letter| matches!(letter, b'\t'..=b'\r' | b' ')).filter_map(|word| {
        let digits = word.strip_prefix(b"+").unwrap_or(word).iter().take_while(|letter| letter.is_ascii_digit());
        let number = digits.fold(0_i32, |sum, digit| sum.wrapping_mul(10).wrapping_add(i32::from(digit - b'0')));
        u32::try_from(number).ok()?.checked_sub(1)
    })
}

impl<'a> ImageSequence<'a> {
    /// Reads a sequence that starts with its version.
    ///
    /// # Errors
    /// When the bytes end too early, a layer cannot be read, a frame has two pictures or two shadows, or there is no
    /// frame.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let version = reader.u16()?;
        if version >= 3 {
            reader.array::<6>()?;
        }
        Self::read_version(reader, version)
    }

    /// Reads what follows the version.
    pub(crate) fn read_version(reader: &mut Reader<'a>, version: u16) -> Result<Self, Error> {
        let layers = Layers::read(reader)?;
        let offset = Point::read(reader)?;
        let owner = if version == 1 { reader.string16()? } else { &[] };
        let mut sequence = Self { layers, offset, owner, version, frames: 0 };
        for part in [Part::Image, Part::Shadow] {
            for (place, number) in sequence.numbers(part).enumerate() {
                if sequence.numbers(part).take(place).any(|other| other == number) {
                    return refuse(reader, Refusal::FrameTwice(number + 1));
                }
                sequence.frames = sequence.frames.max(number + 1);
            }
        }
        if sequence.frames == 0 {
            return refuse(reader, Refusal::NoFrame);
        }
        Ok(sequence)
    }

    /// Writes the sequence with its version, as it was read.
    pub(crate) fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(self.version)?;
        if self.version >= 3 {
            let [image, shadow] = [Part::Image, Part::Shadow].map(|part| self.base_number(part));
            writer.u16(if image.is_some() || shadow.is_some() { 2 } else { 1 })?;
            for number in [image, shadow] {
                writer.count16(number.unwrap_or(0xFFFF))?;
            }
        }
        self.write_version(writer)
    }

    /// Writes what follows the version.
    pub(crate) fn write_version(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.layers.write(writer)?;
        self.offset.write(writer)?;
        if self.version == 1 {
            writer.string16(self.owner)?;
        }
        Ok(())
    }

    /// Number of the last base layer among the layers that are used, in the order of the file.
    fn base_number(&self, part: Part) -> Option<usize> {
        let used = self.layers.iter().map(|layer| Role::of(layer.name)).filter(|role| !matches!(role, Role::Unused));
        used.enumerate()
            .filter(|(_, role)| matches!(role, Role::Base(of) if *of == part))
            .last()
            .map(|(number, _)| number)
    }

    fn numbers(&self, wanted: Part) -> impl Iterator<Item = u32> + 'a {
        let words = self.layers.iter().filter_map(move |layer| match Role::of(layer.name) {
            Role::Frames(part, words) if part == wanted => Some(words),
            _ => None,
        });
        words.flat_map(numbers)
    }

    /// Number of frames, at least 1: the highest number in a name.
    #[must_use]
    pub const fn frame_count(&self) -> u32 {
        self.frames
    }

    /// The picture or shadow of a frame, counted from 0. A frame can be without either.
    #[must_use]
    pub fn frame(&self, part: Part, number: u32) -> Option<Layer<'a>> {
        self.layers.iter().find(|layer| match Role::of(layer.name) {
            Role::Frames(of, words) => of == part && numbers(words).any(|other| other == number),
            _ => false,
        })
    }

    /// The layer below the picture or shadow of every frame. Of several the game takes the last in the order of names.
    #[must_use]
    pub fn base(&self, part: Part) -> Option<Layer<'a>> {
        let base = self.layers.iter().filter(|layer| matches!(Role::of(layer.name), Role::Base(of) if of == part));
        base.max_by(|a, b| compare(a.name, b.name))
    }

    /// Whether the name of a layer says what it is for. The game drops the others.
    #[must_use]
    pub fn is_used(layer: &Layer<'_>) -> bool {
        !matches!(Role::of(layer.name), Role::Unused)
    }

    /// The rectangle around the pictures or shadows of all frames, moved by the offset.
    ///
    /// It begins with the first frame that has a width or a height. Of the later ones only those count that have both.
    #[must_use]
    pub fn rect(&self, part: Part) -> Rect {
        let rects = (0..self.frames).filter_map(|number| Some(self.frame(part, number)?.rect));
        let mut rects = rects.skip_while(|rect| rect.left == rect.right && rect.top == rect.bottom);
        let first = rects.next().unwrap_or_default();
        let seen = rects.filter(|rect| rect.left != rect.right && rect.top != rect.bottom);
        let all = seen.fold(first, |all, rect| all.around(&rect));
        self.base(part).map_or(all, |base| all.around(&base.rect)).moved(self.offset)
    }

    /// Draws the picture or the shadow of a frame, below it the base layer.
    ///
    /// `source` is the part to draw, in the places of [`Self::rect`]; its top left corner comes to the point `at`.
    pub fn draw(&self, part: Part, number: u32, surface: &mut Surface<'_>, source: Rect, at: Point, opacity: Opacity) {
        let back = Point { x: self.offset.x.wrapping_neg(), y: self.offset.y.wrapping_neg() };
        for layer in self.base(part).into_iter().chain(self.frame(part, number)) {
            layer.draw(surface, source.moved(back), at, opacity);
        }
    }
}

/// An `actor_sequence`: a creature or hero that does one thing in one direction.
///
/// ```text
/// 2       version
///         image sequence, without its version before version 2
/// 2       number of owners                                         only from version 2
/// 2+n 2   name of an owner, and how often it uses the sequence     for each
/// ```
///
/// Follows `t_actor_sequence_24::read` at `0x0041bf80`.
#[derive(Clone, Copy, Debug)]
pub struct ActorSequence<'a> {
    /// The frames.
    pub image: ImageSequence<'a>,
    /// The number of its version.
    pub version: u16,
    left: u16,
    owners: Reader<'a>,
}

impl<'a> ActorSequence<'a> {
    /// Reads the sequence.
    ///
    /// # Errors
    /// When the image sequence cannot be read, or an owner has no name or no use.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let version = reader.u16()?;
        if version < 2 {
            let image = ImageSequence::read_version(reader, version)?;
            return Ok(Self { image, version, left: 0, owners: *reader });
        }
        let image = ImageSequence::read(reader)?;
        let left = reader.u16()?;
        let owners = *reader;
        for _ in 0..left {
            if reader.string16()?.is_empty() || reader.u16()? == 0 {
                return refuse(reader, Refusal::OwnerWithoutUse);
            }
        }
        Ok(Self { image, version, left, owners })
    }

    /// Writes the sequence as it was read.
    ///
    /// # Errors
    /// When there is no room for the bytes.
    pub fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(self.version)?;
        if self.version < 2 {
            return self.image.write_version(writer);
        }
        self.image.write(writer)?;
        writer.u16(self.left)?;
        self.owners().try_for_each(|(name, uses)| {
            writer.string16(name)?;
            writer.u16(uses)
        })
    }

    /// The names of those that use the sequence, and how often. Version 1 has one owner in the image sequence.
    pub fn owners(&self) -> impl Iterator<Item = (&'a [u8], u16)> + 'a {
        let Self { left, mut owners, image, version } = *self;
        let old = (version == 1 && !image.owner.is_empty()).then_some((image.owner, 1));
        old.into_iter().chain((0..left).map_while(move |_| Some((owners.string16().ok()?, owners.u16().ok()?))))
    }
}
