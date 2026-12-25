//! A whole map.

use homm4_read::Reader;

use crate::terrain::Shape;
use crate::{
    counted, flag, optional, records, string16, version16, Artifact, ArtifactKind, Bits, Colour, Continuous, CutScene,
    Error, ForPlayers, GlobalPlaced, Heights, HeroKind, Items, MapHeader, Object, Spell, Tiles, Triggerable, Why,
    Within,
};

/// A map, unpacked.
///
/// ```text
/// header
/// events of the calendar, triggerable, continuous, placed     each with their number(2) in front
/// 12 kinds of obelisks
/// what each player may do
/// artifacts, heroes, skills, spells of the map                each after a flag(1)
/// objects                                                     with their number(4) in front
/// tiles
/// heights of their corners
/// ```
///
/// The first header version the game accepts is 20, so its many branches for older maps never run. Follows
/// `t_adventure_map::read_from_map` at `0x004d12d0`.
#[derive(Clone, Copy, Debug)]
pub struct Map<'a> {
    /// What is shown before the game begins.
    pub header: MapHeader<'a>,
    /// Events of the calendar.
    pub timed: Items<'a, ForPlayers<'a>>,
    /// Events that scripts call.
    pub triggerable: Items<'a, Triggerable<'a>>,
    /// Events that are tried again and again.
    pub continuous: Items<'a, Continuous<'a>>,
    /// Events that an object on the map has by their name.
    pub placed: Items<'a, GlobalPlaced<'a>>,
    /// What the twelve kinds of obelisks lead to.
    pub obelisks: Items<'a, Obelisk<'a>>,
    /// What each player may do, in the order of the players in the header.
    pub limits: Items<'a, PlayerLimit, u16>,
    /// What there is in the map.
    pub rules: Rules<'a>,
    /// What stands on it.
    pub objects: Items<'a, Object<'a>>,
    /// The cells.
    pub tiles: Tiles<'a>,
    /// The heights of their corners.
    pub heights: Heights<'a>,
}

impl<'a> Map<'a> {
    /// Reads a map.
    ///
    /// # Errors
    /// When the data ends early or the game refuses them.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let start = reader.at();
        let header = MapHeader::read(reader)?;
        let what = "the size of a map";
        let shape =
            Shape::new(header.size, header.levels).ok_or(Why::Value { at: start, what, found: header.size.into() })?;
        let timed = events(reader, "timed event", ForPlayers::read)?;
        let triggerable = events(reader, "triggerable event", Triggerable::global)?;
        let continuous = events(reader, "continuous event", Continuous::global)?;
        let placed = events(reader, "placed event", GlobalPlaced::read)?;
        let obelisks = records(reader, "obelisk", 12, (), Obelisk::read)?;
        let limits = records(reader, "player", header.players.len(), header.version, PlayerLimit::read)?;
        for (number, limit) in limits.iter().enumerate() {
            if !header.players.iter().any(|player| player.colour == limit.colour) {
                let found = limit.colour.number().into();
                let why = Why::Value { at: reader.at(), what: "the colour of a player who is not there", found };
                return Err(Error { why, within: Some(Within { what: "player", number }) });
            }
        }
        let rules = Rules::read(reader, header.version)?;
        let count = reader.u32()?;
        let count = usize::try_from(count).unwrap_or(usize::MAX);
        let objects = records(reader, "object", count, (), Object::read)?;
        let tiles = Tiles::read(reader, shape, header.version)?;
        let heights = Heights::read(reader, shape)?;
        Ok(Self { header, timed, triggerable, continuous, placed, obelisks, limits, rules, objects, tiles, heights })
    }
}

fn events<'a, T>(
    reader: &mut Reader<'a>,
    what: &'static str,
    read: fn(&mut Reader<'a>, ()) -> Result<T, Error>,
) -> Result<Items<'a, T>, Error> {
    let count = reader.u16()?;
    records(reader, what, count.into(), (), read)
}

/// One of the twelve kinds of obelisks.
///
/// ```text
/// version(2)  has rewards(1)  needed(2)  { count(2) reward... }
/// ```
///
/// Follows `t_obelisk_data::read_from_map` at `0x007c6340`.
#[derive(Clone, Copy, Debug)]
pub struct Obelisk<'a> {
    /// How many obelisks of this kind a player must visit before the reward is put on the map. If there are fewer, all
    /// of them; the maps of the game mostly have 65535.
    pub needed: u16,
    /// What can lie near the mark; nothing for the usual artifact.
    pub rewards: Option<Items<'a, Reward>>,
}

impl<'a> Obelisk<'a> {
    fn read(reader: &mut Reader<'a>, (): ()) -> Result<Self, Error> {
        version16(reader, "an obelisk", 0)?;
        let has_rewards = flag(reader)?;
        let needed = reader.u16()?;
        let rewards = has_rewards.then(|| counted(reader, (), Reward::read)).transpose()?;
        Ok(Self { needed, rewards })
    }
}

/// What an obelisk leads to.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Reward {
    /// Some artifacts of a kind.
    Artifact(Artifact, u32),
    /// Some of a material. The game does not check the number of the material here.
    Material(u8, u32),
}

impl Reward {
    /// Follows `t_obelisk_reward::read_from_map` at `0x007c7130`.
    fn read(reader: &mut Reader<'_>, (): ()) -> Result<Self, Error> {
        version16(reader, "a reward", 0)?;
        let at = reader.at();
        let word = string16(reader, ())?;
        if word.eq_ignore_ascii_case(b"artifact") {
            Ok(Self::Artifact(Artifact::read(reader, ())?, reader.u32()?))
        } else if word.eq_ignore_ascii_case(b"material") {
            Ok(Self::Material(reader.u8()?, reader.u32()?))
        } else {
            Err(Why::Word { at, what: "reward" }.into())
        }
    }
}

/// What a player may do.
///
/// Follows `t_adventure_map::read_player_data_body_from_map` at `0x004d0530`.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct PlayerLimit {
    /// The player.
    pub colour: Colour,
    /// The highest level of heroes, if there is one.
    pub level: Option<u16>,
    /// How much this player matters to the computer players, "AI Importance" in the campaign editor: 0 normal, 1 high,
    /// 2 vital. From version 23 of maps.
    pub importance: u8,
}

impl PlayerLimit {
    fn read(reader: &mut Reader<'_>, version: u16) -> Result<Self, Error> {
        let colour = Colour::read(reader, ())?;
        let level = optional(reader, |reader| Ok(reader.u16()?))?;
        let importance = if version >= 23 { reader.u8()? } else { 0 };
        Ok(Self { colour, level, importance })
    }
}

/// How much the computer wants something.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Importance<T> {
    /// What it wants.
    pub what: T,
    /// 1 or 2; the usual importance is not stored.
    pub importance: u8,
}

/// Reads a list of things with their importance. A thing that is there twice makes the game refuse the map.
///
/// Follows `t_artifact_ai_importance_map::read` at `0x005480b0` and `t_spell_ai_importance_map::read` at `0x0085e790`.
fn importance<'a, T: PartialEq + 'a>(
    reader: &mut Reader<'a>,
    read: fn(&mut Reader<'a>, ()) -> Result<Importance<T>, Error>,
) -> Result<Items<'a, Importance<T>>, Error> {
    version16(reader, "a list of importances", 0)?;
    let at = reader.at();
    let list = counted(reader, (), read)?;
    for (number, item) in list.iter().enumerate() {
        if list.iter().take(number).any(|other| other.what == item.what) {
            let found = i64::try_from(number).unwrap_or(i64::MAX);
            return Err(Why::Value { at, what: "a thing with a second importance", found }.into());
        }
    }
    Ok(list)
}

fn degree(reader: &mut Reader<'_>) -> Result<u8, Error> {
    let at = reader.at();
    match reader.u8()? {
        degree @ 1..=2 => Ok(degree),
        found => Err(Why::Value { at, what: "an importance", found: found.into() }.into()),
    }
}

/// What there is in a map. Where a set is missing, the game takes the usual things.
#[derive(Clone, Copy, Debug)]
pub struct Rules<'a> {
    /// Artifacts that can be found.
    pub artifacts: Option<Bits<'a>>,
    /// For each hero of the game's list, whether he can be hired. The list can be shorter than the game's; heroes
    /// behind its end are as usual.
    pub heroes: Option<Items<'a, bool>>,
    /// Skills that can be learned.
    pub skills: Option<Bits<'a>>,
    /// Spells that can be learned.
    pub spells: Option<Bits<'a>>,
    /// Shown before and after the map, for versions 21 to 23. Later maps have them in the header.
    pub scenes: [Option<CutScene<'a>>; 2],
    /// The artifacts that carry over from the maps before, and those that carry over to the next ones. From version 22.
    pub carried_artifacts: Option<[Bits<'a>; 2]>,
    /// What the computer thinks of artifacts and spells; from version 23.
    pub importances: Option<Importances<'a>>,
}

/// What the computer thinks of artifacts, and of parchments and scrolls. The game keeps and saves it and does not use it.
#[derive(Clone, Copy, Debug)]
pub struct Importances<'a> {
    /// Artifacts.
    pub artifacts: Items<'a, Importance<ArtifactKind>>,
    /// Parchments, by the spell on them.
    pub parchments: Items<'a, Importance<Spell>>,
    /// Scrolls, by the spell on them.
    pub scrolls: Items<'a, Importance<Spell>>,
}

impl<'a> Rules<'a> {
    fn read(reader: &mut Reader<'a>, version: u16) -> Result<Self, Error> {
        let artifacts = optional(reader, Bits::artifacts)?;
        let heroes = optional(reader, |reader| {
            let at = reader.at();
            let count = reader.u16()?;
            if count > HeroKind::COUNT {
                return Err(Why::Value { at, what: "the number of heroes", found: count.into() }.into());
            }
            Items::read(reader, count.into(), (), |reader, ()| flag(reader))
        })?;
        let skills = optional(reader, Bits::skills)?;
        let spells = optional(reader, |reader| Bits::sized(reader, "the size of a spell set", Spell::COUNT))?;
        let scenes = if (21..=23).contains(&version) {
            [optional(reader, CutScene::read)?, optional(reader, CutScene::read)?]
        } else {
            [None; 2]
        };
        let carried_artifacts =
            if version >= 22 { Some([Bits::artifacts(reader)?, Bits::artifacts(reader)?]) } else { None };
        let importances = if version >= 23 {
            Some(Importances {
                artifacts: importance(reader, |reader, ()| {
                    let at = reader.at();
                    let what = ArtifactKind::check(at, reader.u16()?)?;
                    Ok(Importance { what, importance: degree(reader)? })
                })?,
                parchments: importance(reader, spell_importance)?,
                scrolls: importance(reader, spell_importance)?,
            })
        } else {
            None
        };
        Ok(Self { artifacts, heroes, skills, spells, scenes, carried_artifacts, importances })
    }
}

fn spell_importance(reader: &mut Reader<'_>, (): ()) -> Result<Importance<Spell>, Error> {
    let at = reader.at();
    let what = Spell::check(at, reader.u16()?)?;
    Ok(Importance { what, importance: degree(reader)? })
}
