//! Heroes.

use homm4_map::{Mastery, Skill};

use crate::names::keys;
use crate::part::record;
use crate::{
    Artifact, As, Each, Fixed, HeroEvents, Id, Importance, LevelPoint, Listed, Maybe, Of, OldHeroEvents, SharedPart,
    Slot, SpellSet, Text, TownKind, Versioned,
};

keys! {
    /// The class of a hero.
    HeroClass, "a class of heroes", &[
        "knight", "priest", "lord", "mage", "death_knight", "necromancer", "thief", "sorcerer", "archer", "druid",
        "barbarian", "crusader", "paladin", "prophet", "cardinal", "monk", "illusionist", "battle_mage", "seer",
        "wizard_king", "wizard", "enchanter", "reaver", "assassin", "ninja", "dark_lord", "dark_priest",
        "shadow_mage", "demonologist", "pyromancer", "fireguard", "fire_diviner", "witch_king", "heretic", "lich",
        "warlock", "warden", "green_knight", "bard", "beast_lord", "summoner", "guildmaster", "general",
        "lord_commander", "warlord", "ranger", "field_marshal", "archmage",
    ];
}

record! {
    /// A hero; `t_hero::read` at `0x0072e990`, `write` at `0x0072e230`.
    ///
    /// A map has heroes in another form, [`homm4_map::Hero`].
    pub struct Hero<'a>[name]: "a hero", 23 {
        shared: SharedPart<'a>,
        alignment: Maybe<i32, TownKind>,
        artifacts: Each<'a, Slot, Artifact<'a>>,
        biography: Text<'a>,
        /// The number of the biography in the game's list, -1 for one that a map brings.
        biography_number: i16 [15..],
        class: Maybe<i32, HeroClass>,
        looks_like_a_spellcaster: bool [16..],
        experience: u32,
        male: bool,
        level: u16,
        name: Text<'a>,
        portrait: u16,
        skills: Each<'a, Skill, Maybe<i32, Mastery>>,
        diplomas: Listed<'a, u16, Diploma<'a>> [17..],
        known_spells: SpellSet<'a>,
        spell_points: u16,
        summoning_points: u16 [21..],
        dead: bool [3..],
        wounds: u16 [3..],
        /// By the number of the objects that work only once for a hero.
        visited: Listed<'a, u32, bool>,
        /// The armies that the hero has eluded.
        eluded_armies: Listed<'a, u32, Id> [19..],
        /// The level of the last magic well.
        well_level: u8,
        /// Each sphinx gives 500 experience more than the one before.
        sphinxes: u8,
        imprisoned: bool [20..],
        named_by_the_map: bool [8..],
        town_place: LevelPoint [9..14],
        /// The town where the hero is lord, or wants to be.
        town: Id [14..],
        /// Of heroes with the same skill the one with the highest number here is the lord.
        town_priority: i32 [11..],
        /// The level at which the hero was last offered toughness.
        toughness_offer: u16 [12..],
        oldest_events: Of<0, OldHeroEvents<'a>> [4..5],
        old_events: Versioned<OldHeroEvents<'a>> [5..10],
        events: Versioned<HeroEvents<'a>> [10..],
        importance: As<u8, Importance> [14..],
        /// Whether the player has heard that the hero cannot rise any more.
        knows_highest_level: bool [22..],
        ranged_model: Text<'a> [23..],
        model: Text<'a> [23..],
    }
}

record! {
    /// What a hero learned in a university, by the number of the university.
    pub struct Diploma<'a> {
        university: u32,
        skills: Fixed<'a, SkillLevel, 4>,
    }
}

record! {
    /// A skill and how well it is known.
    pub struct SkillLevel {
        skill: Maybe<i32, Skill>,
        mastery: Maybe<i32, Mastery>,
    }
}
