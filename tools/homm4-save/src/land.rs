//! What a saved game says about each cell of the map, and about each corner of a cell.
//!
//! ```text
//! level 0, level 1
//!   row 0, 1, 2 ...          only the cells that exist: homm4_map::Shape
//!     column first .. end
//! ```

use core::fmt::Debug;

use homm4_map::{Colour, Shape};
use homm4_read::{Full, List, Reader, Row, Writer};

use crate::part::record;
use crate::view::inside;
use crate::{As, Error, Key, Listed, Name, Part, Place, Set, Sort, View, Why};

crate::names::keys! {
    /// What covers a cell.
    Terrain, "a terrain", &[
        "water", "grass", "rough", "swamp", "volcanic", "snow", "sand", "dirt", "subterranean", "water_river",
        "lava_river", "ice_river", "special", "special_life", "special_order", "special_death", "special_chaos",
        "special_nature", "special_might",
    ];
    /// What a road is made of.
    Road, "a road", &["none", "gravel", "dirt", "cobblestone"];
    /// What stands in the way below the ground.
    Rock, "a rock", &["none", "cave", "stone"];
    /// How much a team knows of a cell. Behind the third word: the creatures that hide there and that it sees.
    Knowledge, "the knowledge of a cell", &[
        "unexplored", "explored", "visible", "visible_basic", "visible_advanced", "visible_expert", "visible_master",
        "visible_grandmaster",
    ];
    /// What a team sees of a cell.
    Seen, "the sight of a cell", &["unexplored", "explored", "visible"];
}

/// The cells or corners of a map, each with something.
macro_rules! spread {
    ($($(#[$doc:meta])* $name:ident, $rows:ident, $over:literal;)*) => {$(
        $(#[$doc])*
        #[derive(Clone, Copy, Debug)]
        pub struct $name<'a, T: 'a> {
            shape: Shape,
            items: List<'a, T, Error, Place>,
        }

        impl<'a, T: Part<'a>> $name<'a, T> {
            /// Level, row and the columns, in the order of the file.
            fn rows(shape: Shape) -> impl Iterator<Item = (u8, i32, Row)> {
                (0..shape.levels())
                    .flat_map(move |level| (0..shape.size() + $over).map(move |row| (level, row, shape.$rows(row))))
            }
        }

        impl<'a, T: Part<'a>> Part<'a> for $name<'a, T> {
            fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
                let shape = shape(reader, place)?;
                let count = Self::rows(shape).map(|(_, _, row)| row.len()).sum();
                Ok(Self { shape, items: List::read(reader, count, place, T::read)? })
            }

            fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
                self.items.iter().try_for_each(|item| item.write(writer))
            }

            fn show(&self, view: &mut dyn View) {
                let places = Self::rows(self.shape)
                    .flat_map(|(level, row, columns)| (columns.first..columns.end).map(move |at| (level, row, at)));
                for ((level, row, column), item) in places.zip(self.items.iter()) {
                    let name = format_args!("{level}:{row}:{column}");
                    inside(view, Name::Label(&name), |view| item.show(view));
                }
            }
        }
    )*};
}

spread! {
    /// Something for each cell.
    Cells, cells, 0;
    /// Something for each corner of a cell.
    Corners, corners, 1;
}

fn shape(reader: &Reader<'_>, place: Place) -> Result<Shape, Error> {
    let size = place.frame.size;
    let found = size.into();
    Ok(Shape::new(size, place.frame.levels).ok_or(Why::Value { at: reader.at(), what: "the size of a map", found })?)
}

/// What each team knows of a cell: three bits for each, and three more for those without a team.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Visibility(u32);

impl Visibility {
    /// The knowledge of the teams from 0 to 5, and at 6 of those without a team.
    pub fn teams(self) -> impl Iterator<Item = Knowledge> {
        (0..7).filter_map(move |team| Knowledge::new((self.0 >> (3 * team) & 7) as u16))
    }
}

impl<'a> Part<'a> for Visibility {
    fn read(reader: &mut Reader<'a>, _: Place) -> Result<Self, Error> {
        let at = reader.at();
        match reader.u32()? {
            bits @ 0..=0x1f_ffff => Ok(Self(bits)),
            found => Err(Why::Value { at, what: "the knowledge of a cell", found: found.into() }.into()),
        }
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u32(self.0)
    }

    /// Teams that know nothing are left out.
    fn show(&self, view: &mut dyn View) {
        for (team, knowledge) in self.teams().enumerate().filter(|(_, knowledge)| knowledge.number() != 0) {
            inside(view, Name::Number(team), |view| view.value(Sort::Set, &knowledge));
        }
    }
}

record! {
    /// A cell; `t_abstract_tile::write` at `0x00413740`.
    pub struct Tile<'a> {
        terrain: As<u8, Terrain>,
        texture: u8,
        road: As<u8, Road>,
        rock: As<u8, Rock>,
        has_rock_transition: bool,
        /// Before version 36 of saved games, two bits for each team and nothing about those that hide.
        old_visibility: u16 [14..36],
        visibility: Visibility [36..],
        terrain_transitions: Listed<'a, u8, TerrainTransition>,
        road_transitions: Listed<'a, u8, RoadTransition>,
    }
}

record! {
    /// A terrain that reaches into a cell from its neighbours.
    pub struct TerrainTransition {
        terrain: As<u8, Terrain>,
        texture: u8,
        image: u16,
        mask: u8,
    }
}

record! {
    /// A road that reaches into a cell from its neighbours.
    pub struct RoadTransition {
        road: As<u8, Road>,
        image: u16,
        mask: u8,
    }
}

record! {
    /// An edge of what a team has not seen.
    pub struct ShroudTransition {
        seen: As<u8, Seen>,
        image: u16,
        mask: u8,
    }
}

/// The edges of what each team has not seen; `t_adventure_map::write_shroud_transition_maps`.
///
/// ```text
/// the teams that play (6 bits in 1 byte)
/// for each of them, for each cell: number of edges(1)  edges
/// ```
#[derive(Clone, Copy, Debug)]
pub struct Shroud<'a> {
    teams: Set<'a, Colour>,
    maps: List<'a, Cells<'a, Listed<'a, u8, ShroudTransition>>, Error, Place>,
}

impl<'a> Part<'a> for Shroud<'a> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        // The bits are numbers of teams; they have the same end as the colours.
        let teams = Set::read(reader, place)?;
        let count = teams.iter().count();
        Ok(Self { teams, maps: List::read(reader, count, place, Part::read)? })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.teams.write(writer)?;
        self.maps.iter().try_for_each(|map| map.write(writer))
    }

    fn show(&self, view: &mut dyn View) {
        for (team, map) in self.teams.iter().zip(self.maps.iter()) {
            inside(view, Name::Number(team.number().into()), |view| map.show(view));
        }
    }
}
