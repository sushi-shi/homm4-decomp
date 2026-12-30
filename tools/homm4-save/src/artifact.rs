//! Artifacts as heroes, armies and piles have them in a saved game: with their texts and with all that they do.
//!
//! ```text
//! artifact   10001(2)  kind(2): -1 for none, and nothing follows
//!            level(1)  count(2) x effect  help  name  name with article  text when found  in a set(1)
//! effect     kind(1)  target(1)  0(1)  amount(4)  and what the kind has more
//! ```

use core::fmt::{self, Debug};
use core::marker::PhantomData;

use homm4_map::{ArtifactKind, Skill, Spell};
use homm4_read::{Full, Reader, Writer};

use crate::names::keys;
use crate::part::{choice, record};
use crate::view::inside;
use crate::{
    As, Each, Error, Fixed, Key, Known, Listed, Material, Maybe, Name, Part, Place, Sort, Text, TownKind, Versioned,
    View, Why,
};

keys! {
    /// How rare an artifact is.
    ArtifactLevel, "a level of artifacts", &["item", "treasure", "minor", "major", "fragment", "relic", "divine"];
    /// The places of a hero for artifacts.
    Slot, "a place for an artifact", &[
        "bow", "feet", "head", "left_ring", "misc_1", "misc_2", "misc_3", "misc_4", "neck", "right_ring", "left_hand",
        "shoulders", "torso", "right_hand",
    ];
    /// Whom an artifact helps or harms.
    Target, "a target of an artifact", &[
        "owner", "enemy_creatures", "enemy_heroes", "friendly_creatures", "friendly_heroes", "all",
    ];
    /// The kind of a damage.
    Damage, "a kind of damage", &["normal", "unknown_1", "fire", "lightning", "unknown_4"];
    /// What a creature can do.
    Ability, "an ability", &[
        "3_headed_attack", "aging", "area_effect", "berserk", "binding", "blind", "blinding", "block", "bloodlust",
        "breath_attack", "chaos_protection", "charging", "cold_attack", "cold_resistance", "curse", "devouring",
        "death_protection", "elemental", "extra_melee_attack", "extra_ranged_attack", "fire_attack",
        "fire_resistance", "fire_shield", "first_strike", "first_strike_immunity", "flying", "fortune", "freeze",
        "giantslayer", "hydra_strike", "hypnotize", "ignore_wards", "ignore_zones_of_control", "insubstantial",
        "life_protection", "lightning", "long_range", "long_weapon", "magic_immunity", "magic_mirror",
        "magic_resistance", "mana_leech", "mechanical", "melee_giantslayer", "mirth", "negate_mind_immunity",
        "no_retaliation", "normal_melee", "panic", "poison", "random_curse", "ranged", "ranged_first_strike",
        "ranged_giantslayer", "ranged_stun", "rebirth", "regeneration", "resurrection", "sea_bonus", "shoots_twice",
        "short_range", "siege_machine", "skeletal", "spell_vulnerability", "spellcaster", "stealth", "stone_gaze",
        "stone_skin", "strength", "strike_and_return", "strikes_twice", "stunning", "summons_demons", "taxpayer",
        "teleport", "terror", "toughness", "undead", "unlimited_retaliation", "unlimited_shots", "vampire",
        "weakness", "ignore_magic_resistance", "large_area_effect", "arc_breath_attack", "no_ranged_penalties",
    ];
}

/// An artifact, or an empty place for one; `t_artifact::read` at `0x00547840`, `write` at `0x00547ba0`.
pub type Artifact<'a> = Versioned<ArtifactOrNone<'a>>;

/// An artifact without its version, or nothing.
#[derive(Clone, Copy, Debug)]
pub struct ArtifactOrNone<'a>(pub Option<(ArtifactKind, Properties<'a>)>);

impl Known for ArtifactOrNone<'_> {
    const WHAT: &'static str = "an artifact";
    const LAST: u16 = 10001;
}

/// The first saved games have the kind at the place of the version, and that is why the versions begin with 10000. They
/// are refused: there is none to try it with.
const FIRST: u16 = 10000;

impl<'a> Part<'a> for ArtifactOrNone<'a> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        if place.version < FIRST {
            return Err(Why::Version { at: reader.at(), what: Self::WHAT, found: place.version.into() }.into());
        }
        let kind = Maybe::<i16, ArtifactKind>::read(reader, place)?.0;
        Ok(Self(kind.map(|kind| Ok::<_, Error>((kind, Properties::read(reader, place)?))).transpose()?))
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        let Some((kind, properties)) = &self.0 else { return writer.i16(-1) };
        writer.u16(kind.number())?;
        properties.write(writer)
    }

    fn show(&self, view: &mut dyn View) {
        match &self.0 {
            Some((kind, properties)) => {
                view.value(Sort::Set, kind);
                properties.show(view);
            }
            None => view.value(Sort::Set, &"none"),
        }
    }
}

record! {
    /// What the game keeps of an artifact beside its kind.
    pub struct Properties<'a> {
        level: As<u8, ArtifactLevel>,
        effects: Listed<'a, u16, Effect<'a>>,
        /// The text of the window that explains it.
        help: Text<'a>,
        name: Text<'a>,
        name_with_article: Text<'a>,
        /// What is said when it is found.
        found: Text<'a>,
        /// Whether it belongs to a set, which works when a hero wears all of it.
        in_a_set: bool [10001..],
    }
}

/// A byte that the game writes as 0 and never looks at.
#[derive(Clone, Copy, Debug)]
pub struct Zero;

impl<'a> Part<'a> for Zero {
    fn read(reader: &mut Reader<'a>, _: Place) -> Result<Self, Error> {
        let at = reader.at();
        match reader.u8()? {
            0 => Ok(Self),
            found => Err(Why::Value { at, what: "a byte without a use", found: found.into() }.into()),
        }
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u8(0)
    }

    fn show(&self, _: &mut dyn View) {}
}

choice! {
    /// What an artifact does; `create_effect` at `0x005487e0`. A kind whose use nobody found has only its number.
    ///
    /// The name of 11 is wrong: it is the 50% more damage that the Angel's Blade promises against creatures of Death
    /// (`k_artifact_effect_demon_slayer`), and no combat asks for it.
    pub enum Effect<'a> by u8, "an effect of an artifact" {
        0 "movement" => Movement(Movement),
        1 "aligned_bonus" => AlignedBonus(AlignedBonus),
        2 "unknown_2" => Unknown2(InCombat),
        3 "block_chance" => BlockChance(Strength),
        4 "scroll" => Scroll(OneSpell),
        5 "combat_movement" => CombatMovement(Strength),
        6 "recruitment_discount" => RecruitmentDiscount(Strength),
        7 "creature_growth" => CreatureGrowth(CreatureGrowth<'a>),
        8 "creature_attack" => CreatureAttack(Strength),
        9 "magic_weapon" => MagicWeapon(MagicWeapon),
        10 "defense" => Defense(InCombat),
        11 "creature_defense" => CreatureDefense(InCombat),
        12 "unknown_12" => Unknown12(InCombat),
        13 "fragment" => Fragment(Fragment),
        14 "unknown_14" => Unknown14(InCombat),
        15 "guardian_robe" => GuardianRobe(Strength),
        16 "health" => Health(Strength),
        17 "immunity" => Immunity(Spells<'a>),
        18 "income" => Income(Income<'a>),
        19 "unknown_19" => Unknown19(Strength),
        20 "parchment" => Parchment(OneSpell),
        21 "unknown_21" => Unknown21(Strength),
        22 "luck" => Luck(Strength),
        23 "magic_resistance" => MagicResistance(Strength),
        24 "unknown_24" => Unknown24(Strength),
        25 "spell_points" => SpellPoints(Strength),
        26 "spell_point_recovery" => SpellPointRecovery(Strength),
        27 "morale" => Morale(Strength),
        28 "unknown_28" => Unknown28(Strength),
        29 "unknown_29" => Unknown29(Strength),
        30 "unknown_30" => Unknown30(Strength),
        31 "unknown_31" => Unknown31(Strength),
        32 "unknown_32" => Unknown32(Strength),
        33 "unknown_33" => Unknown33(Strength),
        34 "unknown_34" => Unknown34(Strength),
        35 "unknown_35" => Unknown35(Strength),
        36 "shackles_of_war" => ShacklesOfWar(Strength),
        37 "unknown_37" => Unknown37(Strength),
        38 "scouting" => Scouting(Strength),
        39 "logbook" => Logbook(Strength),
        40 "seamans_hat" => SeamansHat(Strength),
        41 "unknown_41" => Unknown41(InCombat),
        42 "speed" => Speed(Strength),
        43 "spell" => Spell(OneSpell),
        44 "spell_book" => SpellBook(Spells<'a>),
        45 "spell_power" => SpellPower(Spells<'a>),
        46 "spell_charges" => SpellCharges(SpellCharges),
        47 "spell_cost" => SpellCost(SpellCost<'a>),
        48 "unknown_48" => Unknown48(Strength),
        49 "spell_with_attack" => SpellWithAttack(SpellWithAttack),
        50 "skill" => Skill(OneSkill),
        51 "skill_level" => SkillLevel(OneSkill),
        52 "unknown_52" => Unknown52(Strength),
        53 "unknown_53" => Unknown53(Strength),
        54 "terrain" => Terrain(Strength),
        55 "weapon" => Weapon(InCombat),
        56 "ability" => Ability(OneAbility),
        57 "grail" => Grail(Strength),
        58 "cast_once_in_combat" => CastOnceInCombat(OneSpell),
        59 "set" => ArtifactSet(ArtifactSet<'a>),
    }
}

record! {
    /// What every effect has but a set.
    pub struct Strength {
        target: As<u8, Target>,
        zero: Zero,
        amount: i32,
    }
}

record! {
    /// More movement.
    pub struct Movement {
        target: As<u8, Target>,
        zero: Zero,
        amount: i32,
        land: bool,
        sea: bool,
    }
}

record! {
    /// Something for the creatures of one kind of town. What the three numbers add is not known.
    pub struct AlignedBonus {
        target: As<u8, Target>,
        zero: Zero,
        amount: i32,
        town: As<u8, TownKind>,
        bonus_2: i16,
        bonus_3: i8,
    }
}

record! {
    /// Something for a fight hand to hand or from afar.
    pub struct InCombat {
        target: As<u8, Target>,
        zero: Zero,
        amount: i32,
        melee: bool,
        ranged: bool,
    }
}

record! {
    /// How many more creatures of each of the four levels grow in the towns.
    pub struct CreatureGrowth<'a> {
        target: As<u8, Target>,
        zero: Zero,
        amount: i32,
        levels: Fixed<'a, i32, 4>,
    }
}

record! {
    /// A weapon that does damage of its own kind, more of it for heroes of higher levels.
    pub struct MagicWeapon {
        target: As<u8, Target>,
        zero: Zero,
        amount: i32,
        melee: bool,
        ranged: bool,
        additional_bonus: i16,
        levels_per_bonus: u8,
        damage: As<u8, Damage>,
    }
}

record! {
    /// A part of a larger artifact.
    pub struct Fragment {
        target: As<u8, Target>,
        zero: Zero,
        amount: i32,
        whole: As<u16, ArtifactKind>,
        /// How many parts the whole one has.
        parts: u8,
    }
}

record! {
    /// Materials for every day.
    pub struct Income<'a> {
        target: As<u8, Target>,
        zero: Zero,
        amount: i32,
        materials: Each<'a, Material, i32>,
    }
}

record! {
    /// Something with one spell.
    pub struct OneSpell {
        target: As<u8, Target>,
        zero: Zero,
        amount: i32,
        spell: As<u16, Spell>,
    }
}

record! {
    /// Something with several spells.
    pub struct Spells<'a> {
        target: As<u8, Target>,
        zero: Zero,
        amount: i32,
        spells: Listed<'a, u16, As<u16, Spell>>,
    }
}

record! {
    /// Spell points of its own for one spell. The amount is how often it can be cast when the artifact is full.
    pub struct SpellCharges {
        target: As<u8, Target>,
        zero: Zero,
        amount: i32,
        spell: As<u16, Spell>,
        spell_points: i16,
        points_per_round: u8,
    }
}

record! {
    /// Spells that cost less or more.
    pub struct SpellCost<'a> {
        target: As<u8, Target>,
        zero: Zero,
        amount: i32,
        spells: Listed<'a, u16, As<u16, Spell>>,
        percentage: i8,
    }
}

record! {
    /// A spell that each hit casts with the chance of the amount.
    pub struct SpellWithAttack {
        target: As<u8, Target>,
        zero: Zero,
        amount: i32,
        spell: As<u16, Spell>,
        melee: bool,
        ranged: bool,
    }
}

record! {
    /// Something with one skill.
    pub struct OneSkill {
        target: As<u8, Target>,
        zero: Zero,
        amount: i32,
        skill: As<u16, Skill>,
    }
}

record! {
    /// Something that creatures can do with it; `t_give_ability::write` at `0x0054fc30`.
    pub struct OneAbility {
        target: As<u8, Target>,
        zero: Zero,
        amount: i32,
        ability: As<u8, Ability>,
    }
}

record! {
    /// What several artifacts do when a hero wears all of them.
    pub struct ArtifactSet<'a> {
        effects: Listed<'a, u16, Effect<'a>>,
        artifacts: Listed<'a, u16, As<u8, ArtifactKind>>,
    }
}

/// A set with the number of its bits in two bytes in front.
///
/// A game that knew fewer things wrote fewer bits. For the things behind the last bit the game then takes what it would
/// choose without a file, so this set does not know them.
#[derive(Clone, Copy)]
pub struct SizedSet<'a, K> {
    count: u16,
    bytes: &'a [u8],
    keys: PhantomData<K>,
}

impl<K: Key> SizedSet<'_, K> {
    /// The things that the set knows, each with whether it is in the set.
    pub fn iter(&self) -> impl Iterator<Item = (K, bool)> + '_ {
        (0..self.count).filter_map(|bit| {
            let is_in = self.bytes[usize::from(bit / 8)] >> (bit % 8) & 1 != 0;
            K::new(bit).map(|key| (key, is_in))
        })
    }
}

impl<K: Key> Debug for SizedSet<'_, K> {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.debug_map().entries(self.iter().map(|(key, is_in)| (key.number(), is_in))).finish()
    }
}

impl<'a, K: Key + 'a> Part<'a> for SizedSet<'a, K> {
    fn read(reader: &mut Reader<'a>, _: Place) -> Result<Self, Error> {
        let at = reader.at();
        let count = reader.u16()?;
        if count > K::COUNT {
            return Err(Why::Value { at, what: "the size of a set", found: count.into() }.into());
        }
        Ok(Self { count, bytes: reader.take(usize::from(count).div_ceil(8))?, keys: PhantomData })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(self.count)?;
        writer.put(self.bytes)
    }

    /// Shows what is in the set, and how much it knows if that is not everything.
    fn show(&self, view: &mut dyn View) {
        if self.count != K::COUNT {
            inside(view, Name::Field("size"), |view| view.value(Sort::Set, &self.count));
        }
        for (key, _) in self.iter().filter(|&(_, is_in)| is_in) {
            inside(view, Name::Label(&key), |view| view.value(Sort::Set, &"yes"));
        }
    }
}

/// A set of artifacts, such as those that a map allows; `t_artifact_set::read_impl` at `0x00551980`, `write` at
/// `0x005517f0`.
///
/// ```text
/// version(2), which the game reads and never looks at  number of bits(2)  bits
/// ```
#[derive(Clone, Copy, Debug)]
pub struct Artifacts<'a>(pub SizedSet<'a, ArtifactKind>);

impl<'a> Part<'a> for Artifacts<'a> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        let at = reader.at();
        match reader.u16()? {
            0 => Ok(Self(SizedSet::read(reader, place)?)),
            found => Err(Why::Version { at, what: "a set of artifacts", found: found.into() }.into()),
        }
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(0)?;
        self.0.write(writer)
    }

    fn show(&self, view: &mut dyn View) {
        self.0.show(view);
    }
}
