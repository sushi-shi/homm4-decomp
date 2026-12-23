//! `animation`: layers and the order in which they are shown.

use homm4_read::Reader;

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
    /// The number of its version. Above 10 the game reads nothing behind it, and accepts the animation.
    pub version: u16,
    /// Milliseconds that a frame is shown. 0 when the version is above 10.
    pub delay: u16,
    /// The place in the picture that is put where the animation is played, as far as it is given. For what is not given
    /// `t_combat_creature::get_animation_position` takes the middle in x and the bottom in y.
    pub base: (Option<i32>, Option<i32>),
    order: &'a [u8],
}

impl<'a> Animation<'a> {
    /// Reads the animation.
    ///
    /// # Errors
    /// When the bytes end too early, a layer cannot be read, or a frame has no layer.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let layers = Layers::read(reader)?;
        let version = reader.u16()?;
        let mut animation = Self { layers, version, delay: 0, base: (None, None), order: &[] };
        if version > 10 {
            return Ok(animation);
        }
        animation.delay = reader.u16()?;
        let count = usize::try_from(reader.u32()?).unwrap_or(usize::MAX);
        animation.order = reader.take(count.saturating_mul(4))?;
        if version >= 2 {
            let [has_x, has_y] = reader.array()?;
            let Point { x, y } = Point::read(reader)?;
            animation.base = ((has_x != 0).then_some(x), (has_y != 0).then_some(y));
        }
        if animation.order().any(|layer| layer >= layers.len()) {
            return refuse(reader, Refusal::OutsideLayers);
        }
        Ok(animation)
    }

    fn order(&self) -> impl Iterator<Item = usize> + 'a {
        let numbers = self.order.chunks_exact(4).filter_map(|number| number.first_chunk());
        numbers.map(|number| usize::try_from(u32::from_le_bytes(*number)).unwrap_or(usize::MAX))
    }

    /// Number of frames.
    #[must_use]
    pub const fn frame_count(&self) -> usize {
        if self.order.is_empty() {
            self.layers.len()
        } else {
            self.order.len() / 4
        }
    }

    /// The picture of a frame, counted from 0. Without an order each layer is shown once.
    #[must_use]
    pub fn frame(&self, number: usize) -> Option<Layer<'a>> {
        let layer = if self.order.is_empty() { number } else { self.order().nth(number)? };
        self.layers.by_name(layer)
    }
}
