//! `adv_object` and `combat_object`: what stands on the adventure map and on the battlefield.

use core::num::NonZeroU8;

use homm4_read::{Ends, Reader};

use crate::sequence::Part;
use crate::{refuse, Error, ImageSequence, Point, Rect, Refusal};

/// Yes or no for each of a number of places, eight in a byte, the first in the lowest bit.
#[derive(Clone, Copy, Debug)]
struct Bits<'a>(&'a [u8]);

impl<'a> Bits<'a> {
    fn read(reader: &mut Reader<'a>, count: u64) -> Result<Self, Ends> {
        reader.take(usize::try_from(count.div_ceil(8)).unwrap_or(usize::MAX)).map(Self)
    }

    fn get(&self, place: usize) -> bool {
        self.0.get(place / 8).is_some_and(|eight| eight >> (place % 8) & 1 != 0)
    }
}

/// The cells of the adventure map that an object covers.
///
/// A step in x goes down to the left, a step in y down to the right. Each cell has two upper edges; the lower ones
/// belong to its neighbours. So there is one more row of edges than of cells, and there are vertices at both ends.
///
/// ```text
///                    vertex (0,0)
///                        /\
///     left edge (0,0)   /  \   right edge (0,0)
///                      /    \
///       vertex (1,0)  / (0,0)\  vertex (0,1)
///                    /\      /\
///  left edge (1,0)  /  \    /  \  right edge (0,1)
///                  /    \  /    \
///                 / (1,0)\/ (0,1)\
///                 \      /\      /
///               x  \    /  \    /  y
///                   \  /    \  /
/// ```
#[derive(Clone, Copy, Debug)]
pub struct Footprint<'a> {
    /// Cells in x.
    pub width: u16,
    /// Cells in y.
    pub height: u16,
    impassable: Bits<'a>,
    triggers: Option<Edges<'a>>,
    blocked: Option<Edges<'a>>,
    heights: &'a [u8],
}

/// Something about the upper left and the upper right edges of cells.
#[derive(Clone, Copy, Debug)]
struct Edges<'a> {
    left: Bits<'a>,
    right: Bits<'a>,
}

/// Which of the two upper edges of a cell.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Edge {
    /// The upper left one, to the cell with an y one less.
    Left,
    /// The upper right one, to the cell with an x one less.
    Right,
}

impl<'a> Footprint<'a> {
    // width height
    // cells          w * h                y * w + x         cannot be entered
    // left edges     w * (h + 1)          y * w + x         trigger the object      if the flag is set
    // right edges    (w + 1) * h          x * h + y         trigger the object      if the flag is set
    // cells          w * h                                  not used                if the flag is not set
    // left edges     w * (h + 1) * 2      (y * w + x) * 2   blocked                 from version 6
    // right edges    (w + 1) * h * 2      (x * h + y) * 2   blocked                 from version 6
    // vertices       (w + 1) * (h + 1)    x * (h + 1) + y   a byte: height          from version 6
    fn read(reader: &mut Reader<'a>, version: u16) -> Result<Self, Error> {
        let has_triggers = match if version >= 3 { reader.u16()? } else { 0 } {
            0 => false,
            1 => true,
            _ => return refuse(reader, Refusal::Unknown("trigger flag")),
        };
        let (width, height) = (reader.u16()?, reader.u16()?);
        let (w, h) = (u64::from(width), u64::from(height));
        let edges = |reader: &mut Reader<'a>, each: u64| -> Result<Edges<'a>, Ends> {
            Ok(Edges { left: Bits::read(reader, w * (h + 1) * each)?, right: Bits::read(reader, (w + 1) * h * each)? })
        };
        let impassable = Bits::read(reader, w * h)?;
        let triggers = if has_triggers { Some(edges(reader, 1)?) } else { None };
        if !has_triggers {
            Bits::read(reader, w * h)?;
        }
        let blocked = if version >= 6 { Some(edges(reader, 2)?) } else { None };
        let heights =
            if version >= 6 { reader.take(usize::try_from((w + 1) * (h + 1)).unwrap_or(usize::MAX))? } else { &[] };
        Ok(Self { width, height, impassable, triggers, blocked, heights })
    }

    /// Whether the cell cannot be entered. False outside the footprint.
    #[must_use]
    pub fn is_impassable(&self, x: u16, y: u16) -> bool {
        x < self.width
            && y < self.height
            && self.impassable.get(usize::from(y) * usize::from(self.width) + usize::from(x))
    }

    /// Number of an edge in its row of bits, if there is such an edge.
    fn edge(&self, edge: Edge, x: u16, y: u16) -> Option<usize> {
        let (w, h) = (usize::from(self.width), usize::from(self.height));
        let (x, y) = (usize::from(x), usize::from(y));
        match edge {
            Edge::Left => (x < w && y <= h).then_some(y * w + x),
            Edge::Right => (x <= w && y < h).then_some(x * h + y),
        }
    }

    /// Whether the edge of a cell triggers the object: `is_left_edge_trigger` and `is_right_edge_trigger`. `None` for
    /// objects that do not say.
    #[must_use]
    pub fn is_trigger(&self, edge: Edge, x: u16, y: u16) -> Option<bool> {
        let Edges { left, right } = self.triggers?;
        let place = self.edge(edge, x, y);
        let bits = if edge == Edge::Left { left } else { right };
        Some(place.is_some_and(|place| bits.get(place)))
    }

    /// Whether the edge of a cell is blocked: `is_left_edge_blocked` and `is_right_edge_blocked`. The game
    /// keeps two answers for each edge and asks for one of them with a `bool`; what that stands for is not known here.
    /// Both are false before version 6.
    #[must_use]
    pub fn is_blocked(&self, edge: Edge, x: u16, y: u16) -> [bool; 2] {
        let (Some(Edges { left, right }), Some(place)) = (self.blocked, self.edge(edge, x, y)) else {
            return [false; 2];
        };
        let bits = if edge == Edge::Left { left } else { right };
        [bits.get(place * 2), bits.get(place * 2 + 1)]
    }

    /// The height of a corner of the cells, 0 before version 6. This is `get_vertex_height`.
    #[must_use]
    pub fn vertex_height(&self, x: u16, y: u16) -> u8 {
        let row = usize::from(self.height) + 1;
        let place = (y <= self.height).then_some(usize::from(x) * row + usize::from(y));
        place.and_then(|place| self.heights.get(place)).copied().unwrap_or(0)
    }
}

/// A number and the name that goes with it. When the two do not agree, the game takes the name if it knows it.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Named<'a> {
    /// A number of the game that wrote the file.
    pub number: u16,
    /// Its name.
    pub name: &'a [u8],
}

/// Which cells of an adventure object the game treats as flat ground.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Flatness {
    /// None.
    None,
    /// Those that cannot be entered.
    Impassable,
    /// All.
    All,
}

/// How an adventure object is drawn among others.
#[derive(Clone, Copy, Debug)]
pub enum Layering<'a> {
    /// `t_underlay_adv_object_image`: below the overlays.
    Underlay,
    /// `t_overlay_adv_object_image`: sorted among other overlays, by the depth of each column.
    Overlay(Depths<'a>),
}

/// A number for each column of 32 pixels of the image, which changes the order in which that column is drawn. This is
/// `get_depth_offset` at `0x007d0080`.
///
/// ```text
///   x of the map    -32        0        32       64
///                    |      +--+--------+----+    |        rectangle of the image
///                    |      |  |        |    |    |
///                    |      +--+--------+----+    |
///                    | -1   |     0     | 1  |             columns: from the first to the last that it touches
/// ```
#[derive(Clone, Copy, Debug)]
pub struct Depths<'a> {
    first: i32,
    offsets: &'a [u8],
}

impl<'a> Depths<'a> {
    // 4        number of columns
    // 2 * n    depth of each
    //
    // Version 2 counts the columns of the image. Before, the columns of the image and its shadow together were
    // counted; the game then drops those that only the shadow touches.
    fn read(reader: &mut Reader<'a>, version: u16, image: &ImageSequence<'_>) -> Result<Self, Error> {
        let count = usize::try_from(reader.u32()?).unwrap_or(usize::MAX);
        let offsets = reader.take(count.saturating_mul(2))?;
        let mut rect = image.rect(Part::Image);
        if version < 2 {
            rect = rect.around(&image.rect(Part::Shadow));
        }
        let (first, end) = columns(rect);
        if i64::from(end) - i64::from(first) != i64::try_from(count).unwrap_or(i64::MAX) {
            return refuse(reader, Refusal::Unknown("number of depth columns"));
        }
        let depths = Self { first, offsets };
        let (first, end) = columns(image.rect(Part::Image));
        let wanted = usize::try_from(end - first).unwrap_or(0) * 2;
        let skipped = usize::try_from(first - depths.first).unwrap_or(0) * 2;
        Ok(Self { first, offsets: offsets.get(skipped..skipped + wanted).unwrap_or_default() })
    }

    /// The depth of each column, from the left.
    pub fn columns(&self) -> impl Iterator<Item = i16> + 'a {
        self.offsets.chunks_exact(2).filter_map(<[u8]>::first_chunk).map(|depth| i16::from_le_bytes(*depth))
    }

    /// The depth at an x of the image. Outside the image it is that of the nearest column; 0 for an empty image.
    #[must_use]
    pub fn at(&self, x: i32) -> i16 {
        let last = (self.offsets.len() / 2).saturating_sub(1);
        let column = usize::try_from(x.div_euclid(32).saturating_sub(self.first)).unwrap_or(0).min(last);
        self.columns().nth(column).unwrap_or(0)
    }
}

/// The first column of 32 pixels that a rectangle touches, and the one behind the last.
fn columns(rect: Rect) -> (i32, i32) {
    (rect.left.div_euclid(32), rect.right.div_euclid(32) + i32::from(rect.right.rem_euclid(32) != 0))
}

/// An `adv_object`: something on the adventure map.
///
/// ```text
/// 2      version, 0 to 6
/// 1      frames in a second
///        footprint
///        type                       only from version 2
/// 1      flatness, 0 to 2           only from version 4
/// 1      whether there is a flag    only from version 5
/// 8      place of the flag: x, y    only if there is one
/// 1      0 overlay, 1 underlay
/// 2      version of the layering    only from version 1
/// 2      version of the image       only if the version before is there and not 0
///        image sequence             with its version only if the version before is there and not 0
///        depths                     only for an overlay
/// ```
///
/// Follows `t_adv_object_model_24::read` at `0x0044d860`, which calls `t_adv_object_model_base_base::read` at
/// `0x0044cea0` and `reconstruct_adv_object_image` at `0x0044cab0`.
#[derive(Clone, Copy, Debug)]
pub struct AdvObject<'a> {
    /// The number of its version.
    pub version: u16,
    /// Frames that are shown in a second.
    pub frames_per_second: u8,
    /// The cells it covers.
    pub footprint: Footprint<'a>,
    /// Type, subtype and a third number, each with its name. Without it the game takes the type 0x2e.
    pub kind: Option<[Named<'a>; 3]>,
    /// Which cells are flat.
    pub flatness: Flatness,
    /// Where the flag is drawn, if the object has one. This is `get_flag_offset`.
    pub flag: Option<Point>,
    /// How it is drawn among others.
    pub layering: Layering<'a>,
    /// The frames.
    pub image: ImageSequence<'a>,
}

impl<'a> AdvObject<'a> {
    /// Reads the object.
    ///
    /// # Errors
    /// When the bytes end too early, a part cannot be read, or a number has no meaning for the game.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let version = reader.u16()?;
        if version > 6 {
            return refuse(reader, Refusal::Unknown("version"));
        }
        let frames_per_second = reader.u8()?;
        let footprint = Footprint::read(reader, version)?;
        // The type has a version of its own. If that is not 0 the game reads on behind it and has no type.
        let kind = if version >= 2 && reader.u16()? == 0 {
            let mut named = || Ok::<_, Ends>(Named { number: reader.u16()?, name: reader.string16()? });
            Some([named()?, named()?, named()?])
        } else {
            None
        };
        let flatness = match version {
            4.. => match reader.u8()? {
                0 => Flatness::None,
                1 => Flatness::Impassable,
                2 => Flatness::All,
                _ => return refuse(reader, Refusal::Unknown("flatness")),
            },
            _ if footprint.width > 1 || footprint.height > 1 => Flatness::Impassable,
            _ => Flatness::None,
        };
        let flag = if version >= 5 && reader.u8()? != 0 { Some(Point::read(reader)?) } else { None };

        let is_underlay = match reader.u8()? {
            0 => false,
            1 => true,
            _ => return refuse(reader, Refusal::Unknown("kind of image")),
        };
        let layering_version = if version >= 1 { reader.u16()? } else { 0 };
        if !is_underlay && layering_version > 2 {
            return refuse(reader, Refusal::Unknown("version of the depths"));
        }
        let image_version = if layering_version >= 1 { reader.u16()? } else { 0 };
        let image =
            if image_version >= 1 { ImageSequence::read(reader)? } else { ImageSequence::read_version(reader, 0)? };
        let layering = if is_underlay {
            Layering::Underlay
        } else {
            Layering::Overlay(Depths::read(reader, layering_version, &image)?)
        };
        Ok(Self { version, frames_per_second, footprint, kind, flatness, flag, layering, image })
    }
}

/// A `combat_object`: an obstacle or a part of a castle on the battlefield.
///
/// ```text
/// 2        version, 0 to 2
/// 1 1      size of the footprint: x, y           one byte for both before version 2
/// 1        height
/// 1        frames in a second
/// 1        whether it is drawn below others
/// 1 1 1 1  blocks movement, can be destroyed,
///          can be summoned, hinders movement     only from version 1
/// 1        blocks the view                       only from version 1
/// 2        type of obstacle                      only from version 1
/// 2+n      name of the type                      only from version 1
///          image sequence
/// ```
///
/// Follows `t_combat_object_model_24::read` at `0x00606eb0`, which calls `t_combat_object_model_base::read` at
/// `0x00606aa0`.
#[derive(Clone, Copy, Debug)]
pub struct CombatObject<'a> {
    /// The number of its version.
    pub version: u16,
    /// Cells it covers in x and in y.
    pub footprint: (u8, u8),
    /// This is `get_height`. A creature in a tower stands this far above the ground.
    pub height: u8,
    /// Frames that are shown in a second. The game divides by it.
    pub frames_per_second: NonZeroU8,
    /// Drawn below what is not an underlay.
    pub is_underlay: bool,
    /// What it does to creatures; before version 1 the game takes no for all.
    pub obstacle: Option<Obstacle<'a>>,
    /// The frames.
    pub image: ImageSequence<'a>,
}

/// The part of a [`CombatObject`] that makes it an obstacle.
#[derive(Clone, Copy, Debug)]
#[allow(clippy::struct_excessive_bools, reason = "independent answers, each a byte of the file")]
pub struct Obstacle<'a> {
    /// The byte that `t_stationary_combat_object::blocks_movement` returns.
    pub blocks_movement: bool,
    /// Named by elimination: the debug build has `can_be_destroyed`, and the functions of the other four are known. No
    /// use of this byte was looked up.
    pub can_be_destroyed: bool,
    /// `t_summon_obstacle::execute` chooses only among objects with this byte set.
    pub can_be_summoned: bool,
    /// The byte that `t_stationary_combat_object::hinders_movement` returns.
    pub hinders_movement: bool,
    /// The byte that `t_stationary_combat_object::obscures_vision` returns.
    pub obscures_vision: bool,
    /// Type of the obstacle. Outside 0 to 0x25 the game takes 0x25.
    pub kind: Named<'a>,
}

impl<'a> CombatObject<'a> {
    /// Reads the object.
    ///
    /// # Errors
    /// When the bytes end too early, the version is above 2, the image cannot be read, or there are 0 frames in a
    /// second.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let version = reader.u16()?;
        if version > 2 {
            return refuse(reader, Refusal::Unknown("version"));
        }
        let width = reader.u8()?;
        let footprint = (width, if version >= 2 { reader.u8()? } else { width });
        let height = reader.u8()?;
        let Some(frames_per_second) = NonZeroU8::new(reader.u8()?) else {
            return refuse(reader, Refusal::Unknown("number of frames in a second"));
        };
        let is_underlay = reader.u8()? != 0;
        let obstacle = if version >= 1 {
            let [blocks_movement, can_be_destroyed, can_be_summoned, hinders_movement, obscures_vision] =
                reader.array()?.map(|byte| byte != 0);
            let kind = Named { number: reader.u16()?, name: reader.string16()? };
            Some(Obstacle {
                blocks_movement,
                can_be_destroyed,
                can_be_summoned,
                hinders_movement,
                obscures_vision,
                kind,
            })
        } else {
            None
        };
        let image = ImageSequence::read(reader)?;
        Ok(Self { version, footprint, height, frames_per_second, is_underlay, obstacle, image })
    }
}
