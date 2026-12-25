//! A combat that is still going on when the game is saved.
//!
//! Three saved games of one combat have shown this right: an army with a hero against another one on land, before and after
//! the first moves. For the rest it follows the game's `read` and `write` alone: combats for an object or in a coliseum,
//! castles and their gates, quicksand, ways out that are open, summoned creatures and the older versions.
//!
//! ```text
//! version(2)  who fights where  ground  ways out  seed(4)  battlefield
//!
//! battlefield   version(2)  numbers  cells  corners  numbers  objects  numbers
//! objects       version(2)  object...  the one that acts  obstacle...  gate  ...
//! object        0(4)                         none
//!               number(4)                    one that has come before
//!               number(4) kind(2) what it is    the next number: a new one, which can have new ones in it
//! ```

use core::fmt::{self, Debug, Display};
use core::marker::PhantomData;

use homm4_map::{CreatureKind, Quoted, Spell};
use homm4_read::{Full, Isometric, List, Reader, Row, Writer};

use crate::names::keys;
use crate::part::{choice, record, version};
use crate::view::inside;
use crate::{
    Ability, As, CreatureArray, CreatureStack, Direction, Each, Error, Fixed, Id, Known, Listed, Maybe, Name, Number,
    ObjectKind, Of, Part, Place, RawPoint, Road, RoadTransition, Rock, ShortPoint, Sometimes, Sort, Terrain,
    TerrainTransition, Text, TownKind, Unset, Versioned, View, Visibility, Why,
};

/// A saved combat; `t_saved_combat::read` at `0x0080daf0`, `write` at `0x0080dea0`.
pub type SavedCombat<'a> = Versioned<Combat<'a>>;

keys! {
    /// How far the walls of a town are built.
    CastleLevel, "a level of a castle", &["village", "fort", "citadel", "castle"];
    /// What a click on the battlefield does.
    CombatMode, "a mode of a combat", &["ranged", "strike_and_return", "melee", "spell", "move"];
    /// What the picture of something on the battlefield does.
    CombatAction, "an action in a combat", &[
        "block", "cast_spell", "die", "fidget", "flinch", "melee", "melee_down", "melee_up", "postwalk", "prewalk",
        "walk", "full_walk", "ranged", "base_frame", "wait", "wait_and_base",
    ];
    /// Why a side cannot retreat or surrender.
    EscapeObstacle, "a reason against an escape", &[
        "not_available", "object_prevents", "from_town_or_to_neutral", "town_blocked", "town_blocked_by_enemy",
        "town_too_close", "no_town",
    ];
    /// Why a side cannot leave through a town gate.
    GateObstacle, "a reason against a town gate", &[
        "not_available", "object_prevents", "town_blocked", "town_blocked_by_enemy", "towns_too_close", "no_town",
    ];
}

record! {
    /// What [`SavedCombat`] has behind its version.
    pub struct Combat<'a>: "a saved combat", 2 {
        context: Context<'a>,
        ground: Versioned<Ground<'a>>,
        escape: Versioned<Escape<'a>> [1..],
        /// Where the combat's own random numbers have come to.
        seed: i32 [2..],
        battlefield: Versioned<Battlefield<'a>>,
    }
}

choice! {
    /// Who fights where.
    pub enum Context<'a> by u8, "a reason for a combat" {
        0 "object" => Object(Versioned<ObjectContext>),
        1 "army" => Army(Versioned<ArmyContext>),
        5 "coliseum" => Coliseum(Versioned<ColiseumContext<'a>>),
    }
}

record! {
    /// What all reasons for a combat share; `t_combat_context::write` at `0x0080ea00`.
    pub struct SharedContext: "the place of a combat", 1 {
        garrison: Id,
        town: Id,
        was_cursor_visible: bool [1..],
        place: RawPoint,
    }
}

record! {
    /// An army fights for something on the map.
    pub struct ObjectContext: "a combat for an object", 1 {
        old_shared: Of<0, SharedContext> [..1],
        shared: Versioned<SharedContext> [1..],
        army: Id,
        defender: Id,
    }
}

record! {
    /// An army fights another one.
    pub struct ArmyContext: "a combat of armies", 0 {
        object: Versioned<ObjectContext>,
        /// Where the attacker came from.
        origin: RawPoint,
    }
}

record! {
    /// A hero fights in a coliseum.
    pub struct ColiseumContext<'a>: "a combat in a coliseum", 0 {
        shared: Versioned<SharedContext>,
        coliseum: Id,
        army: Id,
        defenders: Versioned<CreatureArray<'a>>,
        attackers: Versioned<CreatureArray<'a>>,
        /// The place of the hero in the army.
        hero: u8,
        opponent: Versioned<CreatureStack<'a>>,
    }
}

impl EscapeObstacle {
    const BY_OBJECT: Self = Self(1);
}

impl GateObstacle {
    const BY_OBJECT: Self = Self(1);
}

/// How each side can leave the combat; `t_combat_escape_data::read` at `0x007e6e10`, `write` at `0x007e7310`.
#[derive(Clone, Copy, Debug)]
pub struct Escape<'a> {
    /// The ways of the attacker.
    pub attacker: Exits<'a>,
    /// The ways of the defender.
    pub defender: Exits<'a>,
    /// The object of the map that keeps the defender; only there when one of the defender's ways says so.
    pub object: Option<Versioned<ObjectKind<'a>>>,
}

impl Known for Escape<'_> {
    const WHAT: &'static str = "the ways out of a combat";
    const LAST: u16 = 0;
}

impl<'a> Part<'a> for Escape<'a> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        let (attacker, defender) = (Exits::read(reader, place)?, Exits::read(reader, place)?);
        let object = if defender.need_object() { Some(Part::read(reader, place)?) } else { None };
        Ok(Self { attacker, defender, object })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.attacker.write(writer)?;
        self.defender.write(writer)?;
        self.object.map_or(Ok(()), |object| object.write(writer))
    }

    fn show(&self, view: &mut dyn View) {
        inside(view, Name::Field("attacker"), |view| self.attacker.show(view));
        inside(view, Name::Field("defender"), |view| self.defender.show(view));
        if let Some(object) = &self.object {
            inside(view, Name::Field("object"), |view| object.show(view));
        }
    }
}

/// The three ways of a side out of the combat.
///
/// ```text
/// retreat(2)  surrender(2)  town gate(2)   each 0 for an open way, or 1 + what is in the way
/// refuge of the retreat   refuge and gold of the surrender   refuge of the town gate   of the open ones only
/// ```
#[derive(Clone, Copy, Debug)]
pub struct Exits<'a> {
    /// The army leaves with what the heroes carry.
    pub retreat: Exit<Refuge<'a>, EscapeObstacle>,
    /// The army pays and leaves.
    pub surrender: Exit<Surrender<'a>, EscapeObstacle>,
    /// The army leaves by the spell.
    pub town_gate: Exit<Refuge<'a>, GateObstacle>,
}

/// A way out of a combat.
#[derive(Clone, Copy, Debug)]
pub enum Exit<T, K> {
    /// Where it leads.
    Open(T),
    /// What is in the way.
    Closed(K),
}

impl<'a, T: Part<'a>, K: crate::Key + Debug + 'a> Exit<T, K> {
    /// What is in the way, if something is.
    fn obstacle(reader: &mut Reader<'a>) -> Result<Option<K>, Error> {
        let at = reader.at();
        let found = reader.u16()?;
        let Some(number) = found.checked_sub(1) else {
            return Ok(None);
        };
        Ok(Some(K::new(number).ok_or(Why::Value { at, what: K::WHAT, found: found.into() })?))
    }

    fn read(reader: &mut Reader<'a>, place: Place, obstacle: Option<K>) -> Result<Self, Error> {
        obstacle.map_or_else(|| T::read(reader, place).map(Self::Open), |obstacle| Ok(Self::Closed(obstacle)))
    }

    fn write_state(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(match self {
            Self::Open(_) => 0,
            Self::Closed(obstacle) => 1 + obstacle.number(),
        })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        match self {
            Self::Open(goal) => goal.write(writer),
            Self::Closed(_) => Ok(()),
        }
    }

    fn show(&self, view: &mut dyn View) {
        match self {
            Self::Open(goal) => goal.show(view),
            Self::Closed(obstacle) => view.value(Sort::Set, obstacle),
        }
    }
}

impl Exits<'_> {
    /// Whether an object of the map closes one of them; the object stands behind the ways then.
    fn need_object(&self) -> bool {
        let by_object = |obstacle| obstacle == EscapeObstacle::BY_OBJECT;
        matches!(self.retreat, Exit::Closed(obstacle) if by_object(obstacle))
            || matches!(self.surrender, Exit::Closed(obstacle) if by_object(obstacle))
            || matches!(self.town_gate, Exit::Closed(obstacle) if obstacle == GateObstacle::BY_OBJECT)
    }
}

impl<'a> Part<'a> for Exits<'a> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        let retreat = Exit::<Refuge<'_>, _>::obstacle(reader)?;
        let surrender = Exit::<Surrender<'_>, _>::obstacle(reader)?;
        let town_gate = Exit::<Refuge<'_>, _>::obstacle(reader)?;
        Ok(Self {
            retreat: Exit::read(reader, place, retreat)?,
            surrender: Exit::read(reader, place, surrender)?,
            town_gate: Exit::read(reader, place, town_gate)?,
        })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.retreat.write_state(writer)?;
        self.surrender.write_state(writer)?;
        self.town_gate.write_state(writer)?;
        self.retreat.write(writer)?;
        self.surrender.write(writer)?;
        self.town_gate.write(writer)
    }

    fn show(&self, view: &mut dyn View) {
        inside(view, Name::Field("retreat"), |view| self.retreat.show(view));
        inside(view, Name::Field("surrender"), |view| self.surrender.show(view));
        inside(view, Name::Field("town_gate"), |view| self.town_gate.show(view));
    }
}

record! {
    /// A town that a beaten army comes to.
    pub struct Refuge<'a> {
        town_name: Text<'a>,
        place: ShortPoint,
        town: Id,
    }
}

record! {
    /// Where an army comes to when it has paid.
    pub struct Surrender<'a> {
        refuge: Refuge<'a>,
        gold: i32,
    }
}

/// Something for each cell of a battlefield (`OVER` 0), or for each corner of a cell (`OVER` 1).
///
/// ```text
/// row 0, 1, 2 ... side - 1 + OVER       each with the columns that touch the picture
/// ```
#[derive(Clone, Copy)]
pub struct Field<'a, T, const OVER: i32> {
    shape: Isometric,
    items: List<'a, T, Error, Place>,
}

impl<'a, T: Debug + 'a, const OVER: i32> Debug for Field<'a, T, OVER> {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        self.items.fmt(f)
    }
}

impl<'a, T: Part<'a>, const OVER: i32> Field<'a, T, OVER> {
    /// Width and height in pixels of what one sees of a battlefield.
    const PICTURE: [i32; 2] = [1180, 1024];

    fn read(reader: &mut Reader<'a>, place: Place, side: i32, cell_height: i32) -> Result<Self, Error> {
        let at = reader.at();
        let [width, height] = Self::PICTURE;
        let what = "the size of a battlefield";
        let shape =
            Isometric::new(side, cell_height, width, height).ok_or(Why::Value { at, what, found: side.into() })?;
        let count = Self::rows(shape).map(|(_, row)| row.len()).sum();
        Ok(Self { shape, items: List::read(reader, count, place, T::read)? })
    }

    /// The rows with their columns. A row of corners has those of the cells above and below it.
    fn rows(shape: Isometric) -> impl Iterator<Item = (i32, Row)> {
        (0..shape.side + OVER).map(move |row| {
            let (above, below) = (shape.row((row - OVER).max(0)), shape.row(row.min(shape.side - 1)));
            (row, Row { first: above.first.min(below.first), end: above.end.max(below.end) + OVER })
        })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.items.iter().try_for_each(|item| item.write(writer))
    }

    fn show(&self, view: &mut dyn View) {
        let places =
            Self::rows(self.shape).flat_map(|(row, columns)| (columns.first..columns.end).map(move |at| (row, at)));
        for ((row, column), item) in places.zip(self.items.iter()) {
            inside(view, Name::Label(&format_args!("{row}:{column}")), |view| item.show(view));
        }
    }
}

/// A [`Field`] of the ground: its cells have twice the size of those for the fight, and the file does not say how many
/// there are.
#[derive(Clone, Copy, Debug)]
pub struct GroundField<'a, T: Debug + 'a, const OVER: i32>(pub Field<'a, T, OVER>);

impl<'a, T: Part<'a>, const OVER: i32> Part<'a> for GroundField<'a, T, OVER> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        // What t_isometric_tile_map_base::initialize at 0x0074df70 makes of the picture.
        const HEIGHT: i32 = 32;
        let [width, height] = Field::<T, OVER>::PICTURE;
        let side = (2 * height + width + 2 * HEIGHT - 1) / (2 * HEIGHT);
        Field::read(reader, place, side, HEIGHT).map(Self)
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.0.write(writer)
    }

    fn show(&self, view: &mut dyn View) {
        self.0.show(view);
    }
}

/// A [`Field`] with the number of its rows of cells in two bytes in front.
#[derive(Clone, Copy, Debug)]
pub struct SizedField<'a, T: Debug + 'a, const OVER: i32>(pub Field<'a, T, OVER>);

impl<'a, T: Part<'a>, const OVER: i32> Part<'a> for SizedField<'a, T, OVER> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        let side = reader.u16()?.into();
        Field::read(reader, place, side, 16).map(Self)
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(self.0.shape.side.try_into().map_err(|_| Full)?)?;
        self.0.write(writer)
    }

    fn show(&self, view: &mut dyn View) {
        self.0.show(view);
    }
}

record! {
    /// The picture of the ground; `t_battlefield_terrain_map::read` at `0x005863e0`, `write` at `0x00586590`.
    pub struct Ground<'a>: "the ground of a battlefield", 0 {
        cells: Versioned<GroundCells<'a>>,
        heights: GroundField<'a, u8, 1>,
    }
}

record! {
    /// The cells of the ground, all with one version.
    pub struct GroundCells<'a>: "the cells of a battlefield", 4 {
        cells: GroundField<'a, GroundCell<'a>, 0>,
    }
}

record! {
    /// A cell of the ground, as `t_abstract_tile::write` at `0x00413740` writes those of the map too.
    pub struct GroundCell<'a> {
        /// By a list of terrains that the game no longer has.
        old_terrain: u8 [..2],
        terrain: As<u8, Terrain> [2..],
        texture: u8,
        road: As<u8, Road>,
        rock: As<u8, Rock> [1..],
        has_rock_transition: bool [1..],
        old_visibility: u16 [3..4],
        /// Nobody asks for it here.
        visibility: Visibility [4..],
        old_terrain_transitions: Listed<'a, u8, OldTerrainTransition> [..2],
        terrain_transitions: Listed<'a, u8, TerrainTransition> [2..],
        road_transitions: Listed<'a, u8, RoadTransition>,
    }
}

record! {
    /// A terrain of the old list that reaches into a cell from its neighbours.
    pub struct OldTerrainTransition {
        terrain: u8,
        texture: u8,
        image: u16,
        mask: u8,
    }
}

record! {
    /// The fight; `t_battlefield::read` at `0x005780a0`, `write` at `0x00578f20`.
    pub struct Battlefield<'a>: "a battlefield", 6 {
        height: i16,
        castle_level: As<i8, CastleLevel>,
        castle_row: i16,
        /// Before version 2 three less than the row of the castle.
        castle_inside_row: u16 [2..],
        old_cells: Of<0, SizedField<'a, FightCell, 0>> [..3],
        cells: Versioned<FightCells<'a>> [3..],
        heights: SizedField<'a, i16, 1>,
        mode: Maybe<i8, CombatMode>,
        at_sea: bool,
        last_side_is_defender: bool,
        morale_changes: Fixed<'a, i32, 2>,
        retreat_checked: Fixed<'a, bool, 2> [1..],
        unused: i32 [..5],
        next_creature_id: u32 [5..],
        next_stationary_id: u32 [5..],
        old_objects: Of<0, Objects<'a>> [..5],
        objects: Versioned<Objects<'a>> [5..],
        magic_dampeners: Fixed<'a, u8, 2> [4..],
        sanctuaries: Fixed<'a, Sanctuary, 2> [6..],
    }
}

record! {
    /// The cells for the fight, all with one version.
    pub struct FightCells<'a>: "the cells of a fight", 1 {
        cells: SizedField<'a, FightCell, 0>,
    }
}

record! {
    /// A cell that a creature can stand on; `t_battlefield_cell::read` at `0x00583d90`.
    pub struct FightCell {
        terrain: As<i8, Terrain>,
        texture: i8,
        forbidden: bool,
        without_grid: bool [1..],
    }
}

record! {
    /// How long the spell holds the creatures of the other side back.
    pub struct Sanctuary {
        speed: i32,
        last_turn: i32,
    }
}

/// Where the objects of a combat begin.
#[derive(Clone, Copy)]
struct Start<'a> {
    reader: Reader<'a>,
    place: Place,
    /// The version of [`ObjectData`] in all of them.
    version: u16,
}

impl<'a> Start<'a> {
    /// Reads all objects again and gives the one with this number.
    fn find(self, number: u32) -> Option<Object<'a>> {
        let mut table = Table { count: 0, start: self, wanted: number, found: None };
        ObjectLists::read_linked(&mut { self.reader }, self.place, &mut table).ok()?;
        table.found?.object()
    }
}

/// What the reading of an object needs to know of the objects before it.
struct Table<'a> {
    /// How many there are; the next one has the number behind that.
    count: u32,
    start: Start<'a>,
    /// The number of an object that somebody looks for, or 0.
    wanted: u32,
    found: Option<First<'a>>,
}

impl<'a> Table<'a> {
    /// With so many objects before, and nobody looks for one.
    fn new(count: u32, start: Start<'a>) -> Self {
        Self { count, start, wanted: 0, found: None }
    }
}

/// A part of the objects of a combat. [`Part`]s are among them; the others hold objects, by number or whole.
trait Linked<'a>: Copy + Debug + 'a {
    fn read_linked(reader: &mut Reader<'a>, place: Place, table: &mut Table<'a>) -> Result<Self, Error>;
    fn write_linked(&self, writer: &mut Writer<'_>) -> Result<(), Full>;
    fn show_linked(&self, view: &mut dyn View);
}

impl<'a, T: Part<'a>> Linked<'a> for T {
    fn read_linked(reader: &mut Reader<'a>, place: Place, _: &mut Table<'a>) -> Result<Self, Error> {
        Part::read(reader, place)
    }

    fn write_linked(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        Part::write(self, writer)
    }

    fn show_linked(&self, view: &mut dyn View) {
        Part::show(self, view);
    }
}

/// Makes a record of [`Linked`] parts, as `record!` does from [`Part`]s.
macro_rules! linked {
    ($($(#[$doc:meta])* pub struct $name:ident $(<$life:lifetime>)? {
        $($(#[$about:meta])* $field:ident: $type:ty $([$($range:tt)*])?,)*
    })*) => {$(
        $(#[$doc])*
        #[derive(Clone, Copy, Debug)]
        pub struct $name $(<$life>)? {
            $($(#[$about])* #[allow(missing_docs)] pub $field: linked!(@type $type $([$($range)*])?),)*
        }

        impl<'a> Linked<'a> for $name $(<$life>)? {
            fn read_linked(reader: &mut Reader<'a>, place: Place, table: &mut Table<'a>) -> Result<Self, Error> {
                $(let $field = linked!(@read reader place table $type $([$($range)*])?);)*
                Ok(Self { $($field,)* })
            }

            fn write_linked(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
                $(linked!(@write self writer $field $([$($range)*])?);)*
                Ok(())
            }

            fn show_linked(&self, view: &mut dyn View) {
                $(linked!(@show self view $field $([$($range)*])?);)*
            }
        }
    )*};

    (@type $type:ty) => { $type };
    (@type $type:ty [$($range:tt)*]) => { Option<$type> };
    (@read $reader:ident $place:ident $table:ident $type:ty) => { <$type as Linked>::read_linked($reader, $place, $table)? };
    (@read $reader:ident $place:ident $table:ident $type:ty [$($range:tt)*]) => {
        if ($($range)*).contains(&$place.version) {
            Some(<$type as Linked>::read_linked($reader, $place, $table)?)
        } else {
            None
        }
    };
    (@write $self:ident $writer:ident $field:ident) => { Linked::write_linked(&$self.$field, $writer)? };
    (@write $self:ident $writer:ident $field:ident [$($range:tt)*]) => {
        if let Some(field) = &$self.$field {
            Linked::write_linked(field, $writer)?;
        }
    };
    (@show $self:ident $view:ident $field:ident) => {
        inside($view, Name::Field(stringify!($field)), |view| Linked::show_linked(&$self.$field, view));
    };
    (@show $self:ident $view:ident $field:ident [$($range:tt)*]) => {
        if let Some(field) = &$self.$field {
            inside($view, Name::Field(stringify!($field)), |view| Linked::show_linked(field, view));
        }
    };
}

/// A [`Linked`] part with its version in two bytes in front, as [`Versioned`] is for the others.
#[derive(Clone, Copy, Debug)]
pub struct Dated<T> {
    /// The version.
    pub version: u16,
    /// The part.
    pub part: T,
}

impl<'a, T: Linked<'a> + Known> Linked<'a> for Dated<T> {
    fn read_linked(reader: &mut Reader<'a>, place: Place, table: &mut Table<'a>) -> Result<Self, Error> {
        let version = version::<T>(reader)?;
        Ok(Self { version, part: T::read_linked(reader, place.at_version(version), table)? })
    }

    fn write_linked(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(self.version)?;
        self.part.write_linked(writer)
    }

    fn show_linked(&self, view: &mut dyn View) {
        if self.version != T::LAST {
            inside(view, Name::Field("version"), |view| view.value(Sort::Set, &self.version));
        }
        self.part.show_linked(view);
    }
}

/// An object of the combat: what it is where it comes for the first time, and only its number everywhere else.
///
/// Objects can hold objects without an end, so what it is is read again when asked.
#[derive(Clone, Copy)]
pub struct Link<'a> {
    /// The objects count from 1 in the order in which they come; 0 stands for none.
    pub number: u32,
    target: Target<'a>,
}

/// Where the object of a [`Link`] is described.
#[derive(Clone, Copy)]
enum Target<'a> {
    None,
    Here(First<'a>),
    Before(Start<'a>),
}

/// A place in the objects of a combat.
#[derive(Clone, Copy)]
struct First<'a> {
    reader: Reader<'a>,
    place: Place,
    /// How many objects come before.
    count: u32,
    start: Start<'a>,
}

impl<'a> First<'a> {
    fn object(self) -> Option<Object<'a>> {
        Linked::read_linked(&mut { self.reader }, self.place, &mut Table::new(self.count, self.start)).ok()
    }
}

impl<'a> Link<'a> {
    /// The object, if this is the place that describes it.
    #[must_use]
    pub fn object(&self) -> Option<Object<'a>> {
        match self.target {
            Target::Here(first) => first.object(),
            Target::None | Target::Before(_) => None,
        }
    }

    /// The object, wherever it is described.
    #[must_use]
    pub fn target(&self) -> Option<Object<'a>> {
        match self.target {
            Target::None => None,
            Target::Here(first) => first.object(),
            Target::Before(start) => start.find(self.number),
        }
    }
}

impl Debug for Link<'_> {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.debug_struct("Link").field("number", &self.number).field("object", &self.object()).finish()
    }
}

/// What the object is called in every saved game of the same combat. The numbers of the links change when a creature moves.
impl Display for Link<'_> {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self.target() {
            None => f.write_str("none"),
            Some(Object::Compound(object)) => {
                let CompoundObject { model, position, .. } = object.part;
                write!(f, "{} {}:{}", Quoted(model.0), position.row, position.column)
            }
            Some(Object::Creature(Dated { part: CombatCreature { id: Some(id), .. }, .. })) => {
                write!(f, "creature #{id}")
            }
            Some(Object::Label(label)) => write!(f, "label of {}", label.part.creature),
            Some(Object::Stationary(Dated { part: StationaryObject { id: Some(id), .. }, .. })) => {
                write!(f, "stationary #{id}")
            }
            Some(object) => f.write_str(object.word()),
        }
    }
}

impl<'a> Linked<'a> for Link<'a> {
    fn read_linked(reader: &mut Reader<'a>, place: Place, table: &mut Table<'a>) -> Result<Self, Error> {
        let at = reader.at();
        let number = reader.u32()?;
        if number == 0 {
            return Ok(Self { number, target: Target::None });
        }
        if number <= table.count {
            return Ok(Self { number, target: Target::Before(table.start) });
        }
        table.count += 1;
        if number != table.count {
            let what = "the number of an object in a combat";
            return Err(Why::Value { at, what, found: number.into() }.into());
        }
        let first = First { reader: *reader, place: place.deeper(reader)?, count: number, start: table.start };
        if number == table.wanted {
            table.found = Some(first);
        }
        <Object<'_> as Linked>::read_linked(reader, first.place, table)?;
        Ok(Self { number, target: Target::Here(first) })
    }

    fn write_linked(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u32(self.number)?;
        self.object().map_or(Ok(()), |object| object.write_linked(writer))
    }

    fn show_linked(&self, view: &mut dyn View) {
        match self.object() {
            None => view.value(Sort::Set, self),
            Some(object) => object.show_linked(view),
        }
    }
}

/// A list of [`Link`]s with their number in front, in the width `N`.
#[derive(Clone, Copy)]
pub struct Links<'a, N> {
    count: usize,
    first: First<'a>,
    width: PhantomData<N>,
}

impl<'a, N> Links<'a, N> {
    /// The objects in the order of the file.
    pub fn iter(&self) -> impl Iterator<Item = Link<'a>> + 'a {
        let First { mut reader, place, count, start } = self.first;
        let mut table = Table::new(count, start);
        (0..self.count).map_while(move |_| Linked::read_linked(&mut reader, place, &mut table).ok())
    }
}

impl<N> Debug for Links<'_, N> {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.debug_list().entries(self.iter()).finish()
    }
}

impl<'a, N: Number> Linked<'a> for Links<'a, N> {
    fn read_linked(reader: &mut Reader<'a>, place: Place, table: &mut Table<'a>) -> Result<Self, Error> {
        let at = reader.at();
        let found = <N as Part>::read(reader, place)?.wide();
        let count = found.try_into().map_err(|_| Why::Value { at, what: "a number of objects", found })?;
        let first = First { reader: *reader, place, count: table.count, start: table.start };
        for _ in 0..count {
            <Link<'_> as Linked>::read_linked(reader, place, table)?;
        }
        Ok(Self { count, first, width: PhantomData })
    }

    fn write_linked(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        let count = self.count.try_into().ok().and_then(N::narrow).ok_or(Full)?;
        Part::write(&count, writer)?;
        self.iter().try_for_each(|link| link.write_linked(writer))
    }

    fn show_linked(&self, view: &mut dyn View) {
        for link in self.iter() {
            inside(view, Name::Label(&link), |view| link.show_linked(view));
        }
    }
}

linked! {
    /// What [`Objects`] hold.
    pub struct ObjectLists<'a> {
        objects: Links<'a, i32>,
        acting_creature: Link<'a>,
        attackable_obstacles: Links<'a, u32>,
        gate: Link<'a>,
        /// The hit points of each side when the combat began.
        initial_hits: Fixed<'a, i32, 2>,
        selected_creatures: Links<'a, u32>,
        turn: u32,
        castle_objects: Links<'a, u32>,
    }
}

/// The objects of a battlefield, and the numbers that the game writes between them.
#[derive(Clone, Copy, Debug)]
pub struct Objects<'a>(pub ObjectLists<'a>);

impl Known for Objects<'_> {
    const WHAT: &'static str = "the objects of a battlefield";
    const LAST: u16 = 1;
}

impl<'a> Part<'a> for Objects<'a> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        let start = Start { reader: *reader, place, version: place.version };
        Linked::read_linked(reader, place, &mut Table::new(0, start)).map(Self)
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        Linked::write_linked(&self.0, writer)
    }

    fn show(&self, view: &mut dyn View) {
        Linked::show_linked(&self.0, view);
    }
}

/// Makes the choice between the objects.
macro_rules! objects {
    ($($(#[$doc:meta])* $number:literal $word:literal => $variant:ident($type:ty),)*) => {
        /// What stands on a battlefield or lies there; `t_combat_reader::read_object` at `0x0060f4f0`.
        #[derive(Clone, Copy, Debug)]
        pub enum Object<'a> {
            $($(#[$doc])* $variant($type),)*
        }

        impl Object<'_> {
            /// The word for what it is.
            #[must_use]
            pub fn word(&self) -> &'static str {
                match self {
                    $(Self::$variant(_) => $word,)*
                }
            }
        }

        impl<'a> Linked<'a> for Object<'a> {
            fn read_linked(reader: &mut Reader<'a>, place: Place, table: &mut Table<'a>) -> Result<Self, Error> {
                let at = reader.at();
                match reader.i16()? {
                    $($number => <$type as Linked>::read_linked(reader, place, table).map(Self::$variant),)*
                    found => Err(Why::Value { at, what: "an object in a combat", found: found.into() }.into()),
                }
            }

            fn write_linked(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
                match self {
                    $(Self::$variant(object) => {
                        writer.u16($number)?;
                        Linked::write_linked(object, writer)
                    })*
                }
            }

            fn show_linked(&self, view: &mut dyn View) {
                inside(view, Name::Field("kind"), |view| view.value(Sort::Set, &self.word()));
                match self {
                    $(Self::$variant(object) => Linked::show_linked(object, view),)*
                }
            }
        }
    };
}

objects! {
    /// Several pictures that belong together.
    1 "compound" => Compound(Versioned<CompoundObject<'a>>),
    /// Creatures of one kind, or a hero.
    2 "creature" => Creature(Dated<CombatCreature<'a>>),
    /// The number below a creature.
    3 "label" => Label(Dated<CombatLabel<'a>>),
    /// The gate of a castle.
    4 "castle_gate" => CastleGate(Dated<CastleGate<'a>>),
    /// A place where creatures sink.
    5 "quicksand" => Quicksand(Dated<CombatActor>),
    /// A picture that does not move, such as an obstacle.
    6 "stationary" => Stationary(Dated<StationaryObject<'a>>),
}

/// What everything on a battlefield has; `t_abstract_combat_object::read_data` at `0x0040fa30`.
///
/// Its version stands in front of all objects.
#[derive(Clone, Copy, Debug)]
pub struct ObjectData(pub SeenObject);

record! {
    /// A place on the battlefield in parts of a cell, 16 to a side, and how high it is.
    pub struct FieldPoint {
        row: i32,
        column: i32,
        height: i32,
    }
}

record! {
    /// How an object looks.
    pub struct SeenObject {
        alpha: u8,
        unused: i32 [..1],
        maximum_alpha: u8,
        position: FieldPoint,
    }
}

impl<'a> Linked<'a> for ObjectData {
    fn read_linked(reader: &mut Reader<'a>, place: Place, table: &mut Table<'a>) -> Result<Self, Error> {
        Part::read(reader, place.at_version(table.start.version)).map(Self)
    }

    fn write_linked(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        Part::write(&self.0, writer)
    }

    fn show_linked(&self, view: &mut dyn View) {
        Part::show(&self.0, view);
    }
}

record! {
    /// Several pictures that belong together; `t_compound_object::read` at `0x00638360`.
    pub struct CompoundObject<'a>: "a compound object", 0 {
        animated: bool,
        underlay: bool,
        model: Text<'a>,
        position: FieldPoint,
    }
}

record! {
    /// A cell of the battlefield.
    pub struct CellPoint {
        row: i32,
        column: i32,
    }
}

linked! {
    /// An obstacle that can be destroyed; `t_attackable_obstacle::read` at `0x00556720`.
    pub struct AttackableObstacle<'a> {
        compound: Versioned<CompoundObject<'a>>,
        middle: Link<'a>,
        wounds: u16,
        hit_points: u16,
    }

    /// The gate of a castle; `t_castle_gate::read` at `0x005c09d0`.
    pub struct CastleGate<'a> {
        obstacle: AttackableObstacle<'a>,
        level: As<i8, CastleLevel>,
        town: Maybe<i8, TownKind>,
        place: CellPoint,
    }

    /// The number below a creature; `t_combat_label::read` at `0x00601930`.
    pub struct CombatLabel<'a> {
        data: ObjectData,
        creature: Link<'a>,
        selected: bool,
    }

    /// A picture that does not move; `t_stationary_combat_object::read` at `0x008775b0`.
    pub struct StationaryObject<'a> {
        data: ObjectData,
        frame: i16,
        model: Text<'a>,
        compound: Link<'a>,
        id: u32 [1..],
    }

    /// Something with a picture that moves; `t_combat_actor::read` at `0x005d5c90`.
    pub struct CombatActor {
        data: ObjectData,
        look: ActorLook,
    }

    /// A creature in a combat; `t_combat_creature::read` at `0x005f97a0`, `write` at `0x005fa430`.
    pub struct CombatCreature<'a> {
        actor: Dated<CombatActor>,
        state: Versioned<CreatureState<'a>>,
        stack: Stock,
        /// The picture below the creature that acts.
        active_shadow: Link<'a>,
        /// How much the computer player lowers the weight of what comes back, for melee and for ranged attacks. It works
        /// both out before it asks for them.
        retaliation_weight_reductions: Fixed<'a, Sometimes<Double>, 2>,
        added_movement: i16,
        artifact_spell_cost: i16,
        /// Two numbers that nothing sets or asks for.
        unused: Unset<8>,
        block_chance: i16,
        default_spell: Maybe<i16, Spell>,
        defending: bool,
        defense_bonus: i16,
        /// Of the stack when it came, for melee and for ranged attacks.
        defense_factors: Fixed<'a, f32, 2>,
        got_bad_luck: bool,
        got_bad_morale: bool,
        got_good_luck: bool,
        got_good_morale: bool,
        has_leeched: bool,
        has_regenerated: bool,
        guardian_robe: i16,
        id: u32 [2..],
        abilities: Listed<'a, u16, As<i16, Ability>>,
        underlay: bool,
        label: Link<'a>,
        luck_bonus: i16,
        magic_leech_client: Link<'a>,
        magic_resistance_bonus: i16,
        martyr_clients: Links<'a, i16>,
        martyr_protector: Link<'a>,
        morale: i16,
        morale_bonus: i16,
        /// From 0 to 9: good morale if the morale is higher.
        morale_roll: u8,
        morale_shown: bool,
        movement_bonus: i16,
        normal_alpha: u8,
        own_abilities: Listed<'a, u16, As<i16, Ability>>,
        offense_bonus: i16,
        plague_checked: bool,
        poison_checked: bool,
        preferred_mode: Maybe<i8, CombatMode>,
        /// When the creature can strike back again; set when it strikes back for the first time.
        retaliation_time: Sometimes<i32>,
        selected: bool,
        /// The picture below a creature that is a target.
        selection_shadow: Link<'a>,
        speed_bonus: i16,
        waiting: bool,
        elevated: bool [1..],
    }
}

/// Says what the versions of the objects are.
macro_rules! known {
    ($($name:ty, $what:literal, $last:literal;)*) => {$(
        impl Known for $name {
            const WHAT: &'static str = $what;
            const LAST: u16 = $last;
        }
    )*};
}

known! {
    CastleGate<'_>, "a castle gate", 0;
    CombatLabel<'_>, "the label of a creature", 0;
    StationaryObject<'_>, "a stationary object", 1;
    CombatActor, "an actor in a combat", 0;
    CombatCreature<'_>, "a creature in a combat", 3;
}

record! {
    /// The picture of something that moves on a battlefield.
    pub struct ActorLook {
        brightness: u16,
        action: As<i8, CombatAction>,
        direction: As<i8, Direction>,
        frame: i8,
        hue_change: i16,
        hue: i16,
        saturation: i16,
        with_shadow: bool,
    }
}

record! {
    /// The state of a creature that the computer player reckons with; `t_abstract_combat_creature::read` at
    /// `0x0040d2b0`, `write` at `0x0040d7f0`.
    pub struct CreatureState<'a>: "the state of a creature", 1 {
        defender: bool,
        has_moved: bool,
        has_retaliated: bool,
        magic_resistance: i16,
        number: u32,
        /// Its place in the army, -1 for one that is summoned.
        place: i8,
        permanent_deaths: u32,
        shots: u16,
        immunities: Listed<'a, u16, Immunity<'a>>,
        spell_points: u32,
        spells: Each<'a, Spell, SpellEffect>,
        wounds: u32 [1..],
        /// Those that artifacts of others give. Retail bug: the game writes its own ones a second time.
        influence_immunities: Listed<'a, u16, Immunity<'a>>,
    }
}

record! {
    /// A spell that an artifact keeps away.
    pub struct Immunity<'a> {
        spell: As<i16, Spell>,
        kept_away: As<i16, Spell>,
        artifact: Text<'a>,
    }
}

record! {
    /// A spell that works on a creature, as it lies in the memory of the game.
    pub struct SpellEffect {
        active: bool,
        /// In turns; 0 if the spell does not end.
        turns: i8,
        filler: Unset<2>,
        power: i32,
        cast: bool,
        by_artifact: bool,
        by_a_creature_near: bool,
        last_filler: Unset<1>,
    }
}

/// Where the creatures of a combat come from.
///
/// ```text
/// place(1) 0 to 6: defender(1)    -1: kind(2)  number(4)
/// ```
#[derive(Clone, Copy, Debug)]
pub enum Stock {
    /// From one of the armies; the numbers are there.
    Army(ArmyStack),
    /// They are not of an army, such as those that a spell has brought.
    Summoned(Summoned),
}

record! {
    /// A place of one of the armies.
    pub struct ArmyStack {
        place: u8,
        defender: bool,
    }
}

record! {
    /// Creatures that no army has.
    pub struct Summoned {
        kind: As<i16, CreatureKind>,
        number: u32,
    }
}

impl<'a> Part<'a> for Stock {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        let mut ahead = *reader;
        match ahead.u8()? {
            0..=6 => Part::read(reader, place).map(Self::Army),
            0xff => {
                *reader = ahead;
                Part::read(reader, place).map(Self::Summoned)
            }
            found => Err(Why::Value { at: reader.at(), what: "a place in an army", found: found.into() }.into()),
        }
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        match self {
            Self::Army(stack) => Part::write(stack, writer),
            Self::Summoned(creatures) => {
                writer.u8(0xff)?;
                Part::write(creatures, writer)
            }
        }
    }

    fn show(&self, view: &mut dyn View) {
        match self {
            Self::Army(stack) => Part::show(stack, view),
            Self::Summoned(creatures) => Part::show(creatures, view),
        }
    }
}

/// A number with a fraction in eight bytes.
#[derive(Clone, Copy, PartialEq)]
pub struct Double(pub f64);

impl Debug for Double {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        Debug::fmt(&self.0, f)
    }
}

impl<'a> Part<'a> for Double {
    fn read(reader: &mut Reader<'a>, _: Place) -> Result<Self, Error> {
        Ok(Self(f64::from_le_bytes(reader.array()?)))
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.put(&self.0.to_le_bytes())
    }

    fn show(&self, view: &mut dyn View) {
        view.value(Sort::Set, &self.0);
    }
}
