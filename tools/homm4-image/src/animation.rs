//! `animation`: layers and the order in which they are shown.

use homm4_read::{Full, Reader, Writer};

use crate::{refuse, Error, Layer, Layers, Point, Refusal};

/// Layers that are shown one after the other.
///
/// ```text
///          layers
/// 2        version
/// 2        milliseconds that a frame is shown
/// 4        number of frames
/// 4 * n    number of the layer of each frame, in the order of names
/// 1 1      whether the x and the y of the base point are given    only from version 2
/// 8        base point: x, y                                       only from version 2
/// ```
///
/// Follows `t_animation_24::read` at `0x0051f4e0`.
#[derive(Clone, Copy, Debug)]
pub struct Animation<'a> {
    /// The pictures.
    pub layers: Layers<'a>,
    /// The number of its version. Above 10 the game reads nothing behind it, and shows each layer once.
    pub version: u16,
    /// Milliseconds that a frame is shown. 0 when the version is above 10.
    pub delay: u16,
    /// The place in the picture that is put where the animation is played, as far as it is given. For what is not given
    /// `t_combat_creature::get_animation_position` takes the middle in x and the bottom in y.
    pub base: (Coordinate, Coordinate),
    order: Order<'a>,
}

/// One number of the base point.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Coordinate {
    /// It is given.
    Given(i32),
    /// It is not. The file has a number all the same, which means nothing.
    Unused(i32),
}

impl Coordinate {
    /// The number if it is given.
    #[must_use]
    pub const fn given(self) -> Option<i32> {
        match self {
            Self::Given(number) => Some(number),
            Self::Unused(_) => None,
        }
    }
}

/// The layer of each frame.
#[derive(Clone, Copy, Debug)]
enum Order<'a> {
    /// The file gives no order: each layer once.
    Each(usize),
    /// Four bytes for each frame.
    Given(&'a [u8]),
}

impl<'a> Animation<'a> {
    /// Reads the animation.
    ///
    /// # Errors
    /// When the bytes end too early, a layer cannot be read, or a frame has no layer.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let layers = Layers::read(reader)?;
        let version = reader.u16()?;
        let mut animation = Self {
            layers,
            version,
            delay: 0,
            base: (Coordinate::Unused(0), Coordinate::Unused(0)),
            order: Order::Each(layers.len()),
        };
        if version > 10 {
            return Ok(animation);
        }
        animation.delay = reader.u16()?;
        let count = usize::try_from(reader.u32()?).unwrap_or(usize::MAX);
        let order = reader.take(count.saturating_mul(4))?;
        animation.order = if order.is_empty() { Order::Each(layers.len()) } else { Order::Given(order) };
        if version >= 2 {
            let [has_x, has_y] = reader.array()?;
            let Point { x, y } = Point::read(reader)?;
            let coordinate =
                |given: u8, number| if given == 0 { Coordinate::Unused(number) } else { Coordinate::Given(number) };
            animation.base = (coordinate(has_x, x), coordinate(has_y, y));
        }
        if animation.order().any(|layer| layer >= layers.len()) {
            return refuse(reader, Refusal::OutsideLayers);
        }
        Ok(animation)
    }

    /// Writes the animation as it was read.
    ///
    /// # Errors
    /// When there is no room for the bytes.
    pub fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.layers.write(writer)?;
        writer.u16(self.version)?;
        if self.version > 10 {
            return Ok(());
        }
        writer.u16(self.delay)?;
        let order = if let Order::Given(order) = self.order { order } else { &[] };
        writer.count32(order.len() / 4)?;
        writer.put(order)?;
        if self.version >= 2 {
            let base = [self.base.0, self.base.1];
            writer.put(&base.map(|coordinate| coordinate.given().is_some().into()))?;
            for Coordinate::Given(number) | Coordinate::Unused(number) in base {
                writer.i32(number)?;
            }
        }
        Ok(())
    }

    /// The layer that each frame shows, as its place in the order of the names.
    pub fn order(&self) -> impl Iterator<Item = usize> + 'a {
        let order = self.order;
        (0..self.frame_count()).map(move |frame| match order {
            Order::Each(_) => frame,
            Order::Given(order) => {
                let layer = order[frame * 4..].first_chunk().map(|layer| u32::from_le_bytes(*layer));
                layer.and_then(|layer| usize::try_from(layer).ok()).unwrap_or(usize::MAX)
            }
        })
    }

    /// Number of frames.
    #[must_use]
    pub const fn frame_count(&self) -> usize {
        match self.order {
            Order::Each(layers) => layers,
            Order::Given(order) => order.len() / 4,
        }
    }

    /// The picture of a frame, counted from 0.
    #[must_use]
    pub fn frame(&self, number: usize) -> Option<Layer<'a>> {
        self.layers.by_name(self.order().nth(number)?)
    }
}
