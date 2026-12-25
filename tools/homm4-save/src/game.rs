//! The whole file: the order of everything in it.

use homm4_map::{ArtifactKind, Colour, CreatureKind, Skill, Spell};
use homm4_read::{Full, Reader, Writer};

use crate::part::{choice, record};
use crate::view::inside;
use crate::{
    AdventureAi, Artifact, Artifacts, As, Buffer, Caravan, CaravanCaches, Carryover, Cells, Corners, CutScene, Each,
    Error, Frame, Header, Hero, Id, Importance, Known, Listed, MapEvents, Material, Maybe, Name, ObeliskColour, Object,
    ObjectCache, Optional, Part, Patrol, Place, Player, Point, ReplayEvent, SameVersion, SavedCombat, Set, Shroud,
    Shrouds, Sort, Text, Tile, Tiles, TownKind, UnplacedMapEvents, Versioned, View, Why,
};

/// A saved game: a file `.h4s`, unpacked.
///
/// ```text
/// H4_SAVE_GAME 0(13)  version(4)  Header  Map
/// ```
#[derive(Clone, Copy, Debug)]
pub struct SavedGame<'a> {
    /// The version, from [`SavedGame::FIRST`] to [`SavedGame::LAST`].
    pub version: u16,
    /// What the list of saved games shows.
    pub header: Header<'a>,
    /// The map and everything on it.
    pub map: Map<'a>,
}

impl<'a> SavedGame<'a> {
    const SIGNATURE: &'static [u8; 13] = b"H4_SAVE_GAME\0";

    /// The first version that the game reads.
    pub const FIRST: u16 = 12;
    /// The version that the game writes.
    pub const LAST: u16 = 58;

    /// Reads the file up to its last byte.
    ///
    /// # Errors
    /// When the game could not have written it.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let at = reader.at();
        if reader.array()? != *Self::SIGNATURE {
            return Err(Why::Word { at, what: "saved game" }.into());
        }
        let at = reader.at();
        let found = reader.u32()?;
        let version = match u16::try_from(found) {
            Ok(version @ Self::FIRST..=Self::LAST) => version,
            _ => return Err(Why::Version { at, what: "a saved game", found }.into()),
        };
        let header = Header::read(reader, Place::top(Frame { version, ..Frame::default() }))?;
        let map = Map::read(reader, Place::top(header.frame(version)))?;
        Ok(Self { version, header, map })
    }

    /// Writes the bytes that it was read from.
    ///
    /// # Errors
    /// When there is no room for them.
    pub fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.put(Self::SIGNATURE)?;
        writer.u32(self.version.into())?;
        self.header.write(writer)?;
        self.map.write(writer)
    }

    /// Shows everything in it.
    pub fn show(&self, view: &mut dyn View) {
        inside(view, Name::Field("version"), |view| view.value(Sort::Set, &self.version));
        inside(view, Name::Field("header"), |view| self.header.show(view));
        inside(view, Name::Field("map"), |view| self.map.show(view));
    }
}

impl Header<'_> {
    /// What the other parts need to know.
    #[must_use]
    pub fn frame(&self, version: u16) -> Frame {
        let finished = if self.has_more_scenarios == Some(true) { self.scenario.unwrap_or(0) } else { 0 };
        Frame { version, size: self.size, levels: self.levels, finished }
    }
}

record! {
    /// The map and everything on it; `t_adventure_map::write` at `0x004d2190`, `read` at `0x004d44a0`.
    pub struct Map<'a> {
        current_player: i8,
        local_player: i8,
        is_neutral_turn: bool [37..],
        next_single_use_id: u32,
        day: u16,
        can_choose_position: bool [58..],
        /// The game reads it and forgets it.
        unknown: i32 [50..52],
        cells: Cells<'a, Tile<'a>>,
        heights: Corners<'a, u8>,
        old_used_artifacts: Set<'a, ArtifactKind> [..13],
        /// Artifacts that are in the game already, so that none comes twice.
        used_artifacts: Artifacts<'a> [13..],
        default_heroes: DefaultHeroes<'a>,
        players: Listed<'a, u8, Versioned<Player<'a>>>,
        shroud: Shroud<'a> [17..],
        /// The game always writes 0 and forgets what it reads.
        nothing: u8,
        old_events: Versioned<UnplacedMapEvents<'a>> [..19],
        events: Versioned<MapEvents<'a>> [19..],
        numbers: Listed<'a, u16, NumberVariable<'a>>,
        booleans: Listed<'a, u16, BooleanVariable<'a>>,
        /// Places whose objects a script removes by a name.
        deletion_markers: Listed<'a, u16, DeletionMarker<'a>>,
        obelisks: Each<'a, ObeliskColour, Obelisks<'a>>,
        allowed_artifacts: Artifacts<'a> [13..],
        /// One for each hero of the game's list.
        allowed_heroes: Listed<'a, u16, bool> [13..],
        allowed_skills: Skills<'a> [13..],
        allowed_spells: SizedSpells<'a> [13..],
        old_conditions: Conditions<'a> [16..46],
        conditions: Each<'a, Colour, Conditions<'a>> [46..],
        previous_month_creature: Maybe<u16, CreatureKind, 0xffff> [18..],
        next_month_creature: Maybe<u16, CreatureKind, 0xffff> [18..],
        respawn_points: SameVersion<'a, u16, RespawnPoint> [18..],
        ai: AdventureAi,
        artifact_importance: Versioned<ArtifactImportance<'a>> [28..],
        parchment_importance: Versioned<SpellImportance<'a>> [28..],
        scroll_importance: Versioned<SpellImportance<'a>> [28..],
        prologue: CutScene<'a> [29..],
        epilogue: CutScene<'a> [29..],
        carry_in_artifacts: Artifacts<'a> [32..],
        carry_out_artifacts: Artifacts<'a> [32..],
        carryover: Optional<CarriedOver<'a>> [32..],
        defeated_heroes: Listed<'a, u16, Versioned<Hero<'a>>> [39..],
        objects: Listed<'a, u32, Object<'a>>,
        next_caravan: u32 [54..],
        caravans: SameVersion<'a, u32, Caravan<'a>> [20..],
        caravan_caches: Versioned<CaravanCaches<'a>> [54..],
        /// Before version 23 the events of the replay stand in front of the caches.
        first_replay: Listed<'a, u32, ReplayEvent<'a>> [21..23],
        object_caches: Listed<'a, u32, ObjectCache<'a>> [21..],
        replay: Listed<'a, u32, ReplayEvent<'a>> [23..],
        next_id: Id [24..],
        old_terrain: Buffer<'a, Tiles> [26..54],
        old_shroud: Buffer<'a, Shrouds> [26..54],
        event_tick: u32 [27..],
        combat: Optional<SavedCombat<'a>> [34..],
        /// Whether it is enough to defeat all others.
        has_standard_victory: bool [35..],
        victory_timer: i32 [35..],
        winning_team: i32 [35..],
        obelisk_treasures_placed: Set<'a, ObeliskColour> [41..],
        obelisks_completed: Set<'a, ObeliskColour> [43..],
        old_scores: OldScores<'a> [44..45],
        obelisk_places: Each<'a, ObeliskColour, SmallPoint> [47..],
        turn_duration: u32 [53..],
        turn_time: u32 [53..],
    }
}

record! {
    /// How often each hero of the game's list is in the game, by portrait and by biography;
    /// `t_default_hero_list::write` at `0x006689b0`.
    pub struct DefaultHeroes<'a> {
        portraits: Listed<'a, u16, i32>,
        biographies: Listed<'a, u16, i32>,
    }
}

record! {
    /// A number that scripts can change. Retail bug: it has two bytes here and four in the game.
    pub struct NumberVariable<'a>[name] {
        name: Text<'a>,
        value: i16,
    }
}

record! {
    /// Something true or false that scripts can change.
    pub struct BooleanVariable<'a>[name] {
        name: Text<'a>,
        value: bool,
    }
}

record! {
    /// Places with a name for a script that removes what stands there.
    pub struct DeletionMarker<'a>[name] {
        name: Text<'a>,
        places: Listed<'a, u16, Point>,
    }
}

record! {
    /// The obelisks of one colour: where the treasure may lie, and what it is.
    pub struct Obelisks<'a> {
        places: Listed<'a, u32, Versioned<ObeliskMarker>>,
        treasure: Versioned<ObeliskData<'a>>,
    }
}

record! {
    /// A circle in which the treasure may lie; `t_obelisk_marker::write` at `0x007c6970`.
    pub struct ObeliskMarker: "a place for a treasure", 0 {
        row: i32,
        column: i32,
        level: u8,
        radius: u16,
    }
}

record! {
    /// What the obelisks of a colour lead to; `t_obelisk_data::write` at `0x007c6700`.
    pub struct ObeliskData<'a>: "the data of obelisks", 0 {
        /// How many of them a player has to visit.
        needed: u16,
        rewards: Listed<'a, u16, Versioned<Reward<'a>>>,
    }
}

choice! {
    /// A treasure; `t_obelisk_reward::read` at `0x007c7040`.
    pub enum Reward<'a> by word, "a treasure of obelisks" {
        "artifact" => Artifact(RewardArtifact<'a>),
        "material" => Material(RewardMaterial),
    }
}

impl Known for Reward<'_> {
    const WHAT: &'static str = "a treasure of obelisks";
    const LAST: u16 = 0;
}

record! {
    /// An artifact, or several of its kind.
    pub struct RewardArtifact<'a> {
        artifact: Artifact<'a>,
        count: u32,
    }
}

record! {
    /// Some of a material.
    pub struct RewardMaterial {
        material: As<u8, Material>,
        amount: u32,
    }
}

record! {
    /// What a player has to do and to avoid, as the author of the map put it.
    pub struct Conditions<'a> {
        loss: Text<'a>,
        victory: Text<'a>,
    }
}

record! {
    /// Where creatures come again in the next month; `t_respawn_point::write` at `0x008033c0`.
    pub struct RespawnPoint: "a place where creatures come again", 0 {
        alignment: Maybe<u8, TownKind, 0xff>,
        creature_experience: i32,
        growth: i32,
        hero_experience: i32,
        is_on_water: bool,
        patrol_radius: u8,
        patrol: As<u8, Patrol>,
        place: Point,
    }
}

record! {
    /// Which artifacts the author of the map made more or less important for the computer players.
    pub struct ArtifactImportance<'a>: "the importance of artifacts", 0 {
        artifacts: Listed<'a, u16, ImportantArtifact>,
    }
}

record! {
    /// An artifact that is not of normal importance.
    pub struct ImportantArtifact {
        artifact: As<u16, ArtifactKind>,
        importance: As<u8, Importance>,
    }
}

record! {
    /// The same for the spells on parchments or scrolls.
    pub struct SpellImportance<'a>: "the importance of spells", 0 {
        spells: Listed<'a, u16, ImportantSpell>,
    }
}

record! {
    /// A spell that is not of normal importance.
    pub struct ImportantSpell {
        spell: As<u16, Spell>,
        importance: As<u8, Importance>,
    }
}

record! {
    /// What a campaign brought from the maps before, and what it takes to the next one.
    pub struct CarriedOver<'a> {
        came_in: Versioned<Carryover<'a>>,
        goes_out: Versioned<Carryover<'a>> [38..],
    }
}

record! {
    /// A place of the map with the level in one byte.
    pub struct SmallPoint {
        row: i32,
        column: i32,
        level: i8,
    }
}

/// The skills that a map allows: a version, always 0, and a bit for each; `t_skill_set::write` at `0x00857fc0`.
#[derive(Clone, Copy, Debug)]
pub struct Skills<'a>(pub Set<'a, Skill>);

impl<'a> Part<'a> for Skills<'a> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        let at = reader.at();
        match reader.u8()? {
            0 => Ok(Self(Set::read(reader, place)?)),
            found => Err(Why::Version { at, what: "a set of skills", found: found.into() }.into()),
        }
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u8(0)?;
        self.0.write(writer)
    }

    fn show(&self, view: &mut dyn View) {
        self.0.show(view);
    }
}

/// The spells that a map allows, with the number of bits in front.
#[derive(Clone, Copy, Debug)]
pub struct SizedSpells<'a>(pub Set<'a, Spell>);

impl<'a> Part<'a> for SizedSpells<'a> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        let at = reader.at();
        // An older game with fewer spells writes fewer bits.
        match reader.u16()? {
            Spell::COUNT => Ok(Self(Set::read(reader, place)?)),
            found => Err(Why::Value { at, what: "the size of a set of spells", found: found.into() }.into()),
        }
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(Spell::COUNT)?;
        self.0.write(writer)
    }

    fn show(&self, view: &mut dyn View) {
        self.0.show(view);
    }
}

/// The scores of the maps of the campaign that are finished, which only version 44 has here.
#[derive(Clone, Copy, Debug)]
pub struct OldScores<'a>(homm4_read::List<'a, i32, Error, Place>);

impl<'a> Part<'a> for OldScores<'a> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        Ok(Self(homm4_read::List::read(reader, place.frame.finished.into(), place, i32::read)?))
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.0.iter().try_for_each(|score| writer.i32(score))
    }

    fn show(&self, view: &mut dyn View) {
        for (map, score) in self.0.iter().enumerate() {
            inside(view, Name::Number(map), |view| view.value(Sort::Set, &score));
        }
    }
}
