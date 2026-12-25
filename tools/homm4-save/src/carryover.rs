//! What a campaign keeps from one of its maps for the next: artifacts, heroes and scores.
//!
//! Tried on a `carryover.dat` of a game of version 2, with version 4 of the lists and version 2 of the heroes. The newer
//! versions follow the game's `read` and `write` alone.

use homm4_map::{Colour, Mastery, Skill};
use homm4_read::Reader;

use crate::part::record;
use crate::{
    Artifact, As, Buffer, CampaignState, Each, Error, Frame, HeroClass, Listed, Maybe, Of, Optional, Owner, Part,
    Place, Slot, SpellSet, Stat, Text, TownKind, Versioned,
};

/// Heroes that wait for the next map, with their number in front.
///
/// The game keeps them as a heap: the first one is the strongest.
pub type Pool<'a> = Listed<'a, u16, Versioned<CarriedHero<'a>>>;

/// The same in version 1, where the versions of the heroes are wrong.
pub type OldPool<'a> = Listed<'a, u16, OldCarriedHero<'a>>;

record! {
    /// `t_carryover_data::append` at `0x005bc000`, `write` at `0x005bcf60`.
    pub struct Carryover<'a>: "what a campaign keeps", 5 {
        old_artifacts: Listed<'a, u16, Artifact<'a>> [..5],
        artifacts: Listed<'a, u16, Versioned<CarriedArtifact<'a>>> [5..],
        oldest_heroes: Each<'a, Colour, Pool<'a>> [..1],
        oldest_human_heroes: Pool<'a> [..1],
        old_heroes: Each<'a, Colour, OldPool<'a>> [1..2],
        old_human_heroes: OldPool<'a> [1..2],
        heroes: Each<'a, Colour, Pool<'a>> [2..],
        /// The heroes for the human player, whatever colour that is.
        human_heroes: Pool<'a> [2..],
        /// One for each map that is won.
        scores: Listed<'a, u16, Score> [3..],
    }
}

record! {
    /// What a finished campaign leaves for others: a member of the archive `data/carryover.dat`, with the name of the
    /// campaign; `t_cross_campaign_carryover::read` at `0x006586d0`, `write` at `0x00658790`.
    ///
    /// A campaign that lets nobody take its heroes says only that it is won.
    pub struct FinishedCampaign<'a>: "a finished campaign", 1 {
        old_carryover: Buffer<'a, CampaignState> [..1],
        carryover: Optional<Buffer<'a, CampaignState>> [1..],
    }
}

impl<'a> Versioned<FinishedCampaign<'a>> {
    /// Reads a member of the archive.
    ///
    /// # Errors
    /// When the game could not have written it.
    pub fn from_member(reader: &mut Reader<'a>) -> Result<Self, Error> {
        Self::read(reader, Place::top(Frame::default()))
    }
}

record! {
    /// An artifact and who had it; `t_carryover_artifact`.
    pub struct CarriedArtifact<'a>: "an artifact that a campaign keeps", 0 {
        player: Maybe<u8, Owner, 0xff>,
        artifact: Artifact<'a>,
    }
}

record! {
    /// What a map of a campaign has brought.
    pub struct Score {
        score: i32,
        days: i32 [4..],
    }
}

record! {
    /// A hero between two maps; `t_hero_carryover_data::read` at `0x005baf30`, `write` at `0x005bb570`.
    pub struct CarriedHero<'a>[name]: "a hero that a campaign keeps", 3 {
        alignment: As<i8, TownKind>,
        artifacts: Each<'a, Slot, Artifact<'a>>,
        backpack: Listed<'a, u16, Artifact<'a>>,
        biography: Text<'a>,
        biography_number: i16,
        experience: u32,
        class: As<u8, HeroClass>,
        male: bool,
        name: Text<'a>,
        named_by_the_map: bool,
        portrait: u16,
        looks_like_a_spellcaster: bool [1..],
        skills: Each<'a, Skill, Maybe<i8, Mastery>>,
        known_spells: SpellSet<'a>,
        /// What lasts and changes the numbers of the hero.
        bonuses: Each<'a, Stat, i32> [2..],
        /// Who had the hero.
        player: Maybe<u8, Owner, 0xff> [3..],
    }
}

record! {
    /// The same with a number that the game does not trust: it reads the hero as one of version 1.
    pub struct OldCarriedHero<'a>[hero] {
        wrong_version: u16,
        hero: Of<1, CarriedHero<'a>>,
    }
}
