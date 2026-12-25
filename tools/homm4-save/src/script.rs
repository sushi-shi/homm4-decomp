//! Scripts, as the game keeps them once a map has begun.
//!
//! The words are those of the scripts in a map. What stands behind them is not: a number that names something has four
//! bytes here, and no version changes the numbers of the players.

use crate::part::{choice, record, Of};
use crate::{
    Artifact, As, Building, CreatureArray, Each, Inside, Listed, Material, Nothing, Owner, Set, Text, TownKind,
    Versioned,
};
use homm4_map::{words, CreatureKind, Mastery, Skill, Spell};

/// The last version of scripts.
pub(crate) const LAST: u16 = 6;

crate::names::keys! {
    /// An army, seen from the object with the event.
    ArmyTarget, "an army of a script", words::ARMIES.words;
    /// A hero or an army, seen from the object with the event.
    StackTarget, "a stack of a script", words::STACKS.words;
    /// A hero, seen from the object with the event.
    HeroTarget, "a hero of a script", words::HEROES.words;
    /// A player, seen from the object with the event, or by the colour.
    PlayerTarget, "a player of a script", words::PLAYERS.words;
}

type Army = As<i32, ArmyTarget>;
type Stack = As<i32, StackTarget>;
type Hero = As<i32, HeroTarget>;
type Player = As<i32, PlayerTarget>;

choice! {
    /// What a script does.
    pub enum Action<'a> by word, "an action" {
        "build" => Build(As<i32, Building>),
        "change_owner" => ChangeOwner(As<i32, Owner>),
        "clear_lc_text" => ClearLossText(Player),
        "clear_l_msg" => ClearLossMessage(Player),
        "clear_vc_text" => ClearVictoryText(Player),
        "clear_v_msg" => ClearVictoryMessage(Player),
        "combat" => Combat(Combat<'a>),
        "if" => If(If<'a>),
        "dec_mana" => LowerSpellPoints(ByPoints),
        "dec_damage" => LowerDamage(ByAttribute),
        "dec_luck" => LowerLuck(ByMood),
        "dec_max_hp" => LowerHitPoints(ByAttribute),
        "dec_max_mana" => LowerMostSpellPoints(ByAttribute),
        "dec_morale" => LowerMorale(ByMood),
        "dec_pop" => LowerPopulation(ByPopulation),
        "dec_speed" => LowerSpeed(ByAttribute),
        "detonate" => Detonate(Text<'a>),
        "disable_vc" => DisableVictory(Player),
        "text" => Text(Shown<'a>),
        "enable_vc" => EnableVictory(Player),
        "give_artifact" => GiveArtifacts(StackArtifacts<'a>),
        "give_creature" => GiveCreatures(Creatures),
        "give_material" => GiveMaterials(Materials<'a>),
        "give_skill" => GiveSkill(HeroSkill),
        "give_spell" => GiveSpell(HeroSpell),
        "inc_move" => RaiseMovement(ByMovement),
        "inc_mana" => RaiseSpellPoints(ByPoints),
        "inc_damage" => RaiseDamage(ByAttribute),
        "inc_exp" => RaiseExperience(ByExperience),
        "inc_level" => RaiseLevel(ByLevel),
        "inc_luck" => RaiseLuck(ByMood),
        "inc_max_hp" => RaiseHitPoints(ByAttribute),
        "inc_max_mana" => RaiseMostSpellPoints(ByAttribute),
        "inc_morale" => RaiseMorale(ByMood),
        "inc_pop" => RaisePopulation(ByPopulation),
        "inc_skill" => RaiseSkill(BySkill),
        "inc_speed" => RaiseSpeed(ByAttribute),
        "no_op" => DoNothing(Nothing),
        "lose" => Lose(Player),
        "ask" => Ask(Ask<'a>),
        "rem_event" => RemoveEvent(Nothing),
        "rem_this" => RemoveThis(Nothing),
        "seq" => Sequence(Listed<'a, u16, Action<'a>>),
        "set_bool" => SetBoolean(SetBoolean<'a>),
        "set_lc_text" => SetLossText(Message<'a>),
        "set_l_msg" => SetLossMessage(Message<'a>),
        "set_num" => SetNumeric(SetNumeric<'a>),
        "set_vc_text" => SetVictoryText(Message<'a>),
        "set_v_msg" => SetVictoryMessage(Message<'a>),
        "rem_artifact" => TakeArtifacts(StackArtifacts<'a>),
        "take_creature" => TakeCreatures(Creatures),
        "take_material" => TakeMaterials(Materials<'a>),
        "gosub" => Trigger(Text<'a>),
        "win" => Win(Player),
    }
}

record! {
    /// Two scripts, of which one runs.
    pub struct Branches<'a> {
        yes: Inside<'a, Action<'a>>,
        no: Inside<'a, Action<'a>>,
    }
}

record! {
    /// A fight against creatures.
    pub struct Combat<'a> {
        after: Branches<'a>,
        army: Army,
        oldest_opponents: Of<0, CreatureArray<'a>> [..4],
        older_opponents: Of<1, CreatureArray<'a>> [4..5],
        opponents: Versioned<CreatureArray<'a>> [5..],
    }
}

record! {
    /// A condition.
    pub struct If<'a> {
        then: Branches<'a>,
        condition: Boolean<'a>,
    }
}

record! {
    /// A question to the player.
    pub struct Ask<'a> {
        then: Branches<'a>,
        text: Text<'a>,
    }
}

record! {
    /// A text, shown together with what the actions in it give.
    pub struct Shown<'a> {
        actions: Listed<'a, u16, Action<'a>>,
        text: Text<'a>,
    }
}

record! {
    /// Artifacts for a hero or an army, or from one.
    pub struct StackArtifacts<'a> {
        stack: Stack,
        artifacts: Listed<'a, u16, Artifact<'a>>,
    }
}

record! {
    /// Creatures for an army, or from one.
    pub struct Creatures {
        army: Army,
        kind: As<i32, CreatureKind>,
        number: u16,
    }
}

record! {
    /// Materials for a player, or from one.
    pub struct Materials<'a> {
        player: Player,
        materials: Each<'a, Material, i32>,
    }
}

record! {
    /// A skill for a hero.
    pub struct HeroSkill {
        hero: Hero,
        skill: As<i32, Skill>,
        mastery: As<i32, Mastery>,
    }
}

record! {
    /// A spell for a hero.
    pub struct HeroSpell {
        hero: Hero,
        spell: As<i32, Spell>,
    }
}

record! {
    /// By how much a hero gets better or worse.
    pub struct ByAttribute {
        hero: Hero,
        by: u16,
        /// The same number again, and the one that counts after loading. Retail bug: it has one byte, so more than 127
        /// comes back wrong.
        by_after_loading: i8,
        lasting: bool,
    }
}

record! {
    /// How many spell points a hero gets or loses.
    pub struct ByPoints {
        hero: Hero,
        by: u16,
    }
}

record! {
    /// How much luck or morale a stack gets or loses.
    pub struct ByMood {
        stack: Stack,
        by: u8,
    }
}

record! {
    /// How many creatures a dwelling of the town gets or loses.
    pub struct ByPopulation {
        dwelling: u8,
        by: u16,
    }
}

record! {
    /// How much further an army can go today.
    pub struct ByMovement {
        army: Army,
        by: u8,
    }
}

record! {
    /// How much experience a hero gets.
    pub struct ByExperience {
        hero: Hero,
        by: u32,
    }
}

record! {
    /// How many levels a hero gets.
    pub struct ByLevel {
        hero: Hero,
        by: u8,
    }
}

record! {
    /// How many masteries of a skill a hero gets.
    pub struct BySkill {
        hero: Hero,
        by: u8,
        skill: As<i32, Skill>,
    }
}

record! {
    /// A variable gets a value.
    pub struct SetBoolean<'a> {
        variable: Text<'a>,
        value: Boolean<'a>,
    }
}

record! {
    /// A variable gets a value.
    pub struct SetNumeric<'a> {
        variable: Text<'a>,
        value: Numeric<'a>,
    }
}

record! {
    /// A text for a player.
    pub struct Message<'a> {
        player: Player,
        text: Text<'a> [6..],
    }
}

choice! {
    /// Something that is true or false.
    pub enum Boolean<'a> by word, "a boolean" {
        "true" => True(Nothing),
        "false" => False(Nothing),
        "var" => Variable(Text<'a>),
        "not" => Not(Inside<'a, Boolean<'a>>),
        "and" => And(Booleans<'a>),
        "or" => Or(Booleans<'a>),
        "==" => Equal(Numerics<'a>),
        ">" => Greater(Numerics<'a>),
        ">=" => GreaterOrEqual(Numerics<'a>),
        "<" => Less(Numerics<'a>),
        "<=" => LessOrEqual(Numerics<'a>),
        "has_alignment" => ArmyHasAlignment(ArmyAlignment),
        "has_hero" => ArmyHasHero(ArmyHero<'a>),
        "give_skill?" => CanLearn(HeroSkill),
        "has_artifact" => HasArtifact(HasArtifact<'a>),
        "is_dead" => IsDead(Text<'a>),
        "is_imprisoned" => IsImprisoned(Text<'a>),
        "is_alignment" => PlayerIsAlignment(PlayerAlignment),
        "is_color" => PlayerIsColour(PlayerColour),
        "is_computer" => PlayerIsComputer(Player),
        "is_eliminated" => PlayerIsEliminated(Player),
        "is_human" => PlayerIsHuman(Player),
        "owns_hero" => OwnsHero(PlayerOwns<'a>),
        "owns_town" => OwnsTown(PlayerOwns<'a>),
    }
}

record! {
    /// Two parts of a larger boolean.
    pub struct Booleans<'a> {
        left: Inside<'a, Boolean<'a>>,
        right: Inside<'a, Boolean<'a>>,
    }
}

record! {
    /// Two numbers.
    pub struct Numerics<'a> {
        left: Inside<'a, Numeric<'a>>,
        right: Inside<'a, Numeric<'a>>,
    }
}

record! {
    /// Whether an army has creatures of a kind of town.
    pub struct ArmyAlignment {
        army: Army,
        alignment: As<i32, TownKind>,
    }
}

record! {
    /// Whether an army has a hero.
    pub struct ArmyHero<'a> {
        army: Army,
        hero: Text<'a>,
    }
}

record! {
    /// Whether somebody has an artifact.
    pub struct HasArtifact<'a> {
        holder: Holder,
        artifact: Artifact<'a>,
    }
}

choice! {
    /// Who should have an artifact.
    pub enum Holder by u8, "who has an artifact" {
        0 "stack" => Stack(Stack),
        1 "player" => Player(Player),
    }
}

record! {
    /// Whether a player has a kind of town.
    pub struct PlayerAlignment {
        player: Player,
        alignment: As<i32, TownKind>,
    }
}

record! {
    /// Whether a player has a colour.
    pub struct PlayerColour {
        player: Player,
        colour: As<i32, Owner>,
    }
}

record! {
    /// Whether a player has a hero or a town with a name.
    pub struct PlayerOwns<'a> {
        player: Player,
        name: Text<'a>,
    }
}

choice! {
    /// A number.
    pub enum Numeric<'a> by word, "a number" {
        "lit" => Literal(i32),
        "var" => Variable(Text<'a>),
        "neg" => Negative(Inside<'a, Numeric<'a>>),
        "+" => Sum(Numerics<'a>),
        "-" => Difference(Numerics<'a>),
        "*" => Product(Numerics<'a>),
        "/" => Quotient(Numerics<'a>),
        "%" => Remainder(Numerics<'a>),
        "rand" => Random(Random),
        "day" => Day(Nothing),
        "dow" => DayOfWeek(Nothing),
        "week" => Week(Nothing),
        "wom" => WeekOfMonth(Nothing),
        "month" => Month(Nothing),
        "creatures" => Creatures(ArmyCreatures),
        "total_creatures" => AllCreatures(Army),
        "total_heroes" => AllHeroes(Army),
        "exp_level" => Level(Hero),
        "mastery" => Mastery(HeroMastery),
        "materials" => Materials(PlayerMaterial),
        "player" => Player(Player),
    }
}

record! {
    /// Any number between two.
    pub struct Random {
        least: i32,
        most: i32,
    }
}

record! {
    /// How many creatures of a kind an army has.
    pub struct ArmyCreatures {
        army: Army,
        kind: As<i32, CreatureKind>,
    }
}

record! {
    /// How well a hero knows a skill.
    pub struct HeroMastery {
        hero: Hero,
        skill: As<i32, Skill>,
    }
}

record! {
    /// How much a player has of a material; the first versions only know gold.
    pub struct PlayerMaterial {
        player: Player,
        material: As<i32, Material> [3..],
    }
}

record! {
    /// For whom an event is.
    pub struct ForOwners<'a> {
        colours: Set<'a, Owner>,
        humans: bool,
        computers: bool,
    }
}
