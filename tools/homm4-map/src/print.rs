//! The text form of scripts, see [`Source`].
//!
//! ```text
//! timed "The bridge" day 8 every 7 for red blue humans
//!     message "They work on it."
//!     gives gold 500 wood 5
//! {
//!     set_num($weeks, $weeks + 1)
//!     if ($weeks >= 3 and not $done) {
//!         text("Now they are ready.") with { give_creature(this_army, dwarf, 10) }
//!         detonate("bridge")
//!         rem_event
//!     }
//! }
//! ```
//!
//! The words are those of the file, which the campaign editor of the game shows too, and targets have the names of the
//! editor's texts. Only the most frequent parts have a form of their own:
//!
//! ```text
//! seq           { ... }
//! if            if (condition) action else action         without else if that is an empty seq
//! ask, combat   ask("text") action else action
//! text          text("text") with { ... }                 without with if nothing is shown
//! lit, var      12   $name   $"any name"
//! operators     or   and   == > >= < <=   + -   * / %     from the weakest to the strongest
//! neg, not      neg(12)   not $name   not (12 > $name)
//! ```
//!
//! Amounts of materials that are 0 are left out, and so are empty messages, empty places at the end of an army, and the
//! version of a script if it is 2.
//!
//! What no map of the game has and the text form cannot say is a `?`, which nobody can turn into bytes again.

use core::fmt::{self, Display, Formatter};

use crate::object::QuestPart;
use crate::source::{BuiltIn, Owned, Source};
use crate::words::{self, Word};
use crate::{
    Action, Artifact, ArtifactKind, ArtifactTarget, Boolean, Colour, Condition, Continuous, Creature, CreatureKind,
    Discrete, GlobalPlaced, HeroAttribute, HeroTarget, Items, Mastery, Numeric, PlayerTarget, Players, Quest, Script,
    Side, Skill, Spell, Stack, Timed, Triggerable,
};

/// The version of all scripts in the game's files.
pub(crate) const VERSION: u16 = 2;

macro_rules! names {
    ($($name:ident $words:ident;)*) => {$(
        /// The word of the game.
        impl Display for $name {
            fn fmt(&self, f: &mut Formatter<'_>) -> fmt::Result {
                words::$words.word(self.number()).fmt(f)
            }
        }
    )*};
}

names! {
    ArtifactKind ARTIFACTS;
    Colour OWNERS;
    CreatureKind CREATURES;
    HeroTarget HEROES;
    Mastery MASTERIES;
    PlayerTarget PLAYERS;
    Side ARMIES;
    Skill SKILLS;
    Spell SPELLS;
}

fn owner(colour: Option<Colour>) -> Word {
    words::OWNERS.word(colour.map_or(Colour::COUNT, Colour::number))
}

fn stack(stack: Option<Side>) -> Word {
    words::STACKS.word(Side::stack_number(stack))
}

impl Display for Artifact {
    fn fmt(&self, f: &mut Formatter<'_>) -> fmt::Result {
        let spelled = |f: &mut Formatter<'_>, word, spell: &Option<Spell>| match spell {
            Some(spell) => write!(f, "{word}({spell})"),
            None => write!(f, "{word}({})", words::NONE),
        };
        match self {
            Self::Plain(kind) => kind.fmt(f),
            Self::Parchment(spell) => spelled(f, "parchment", spell),
            Self::Scroll(spell) => spelled(f, "scroll", spell),
            Self::BehindTheLast => f.write_str(words::NONE),
        }
    }
}

/// A text of a map between quotation marks. Everything but the plain characters of ASCII is written as a number.
pub struct Quoted<'a>(pub &'a [u8]);

impl Display for Quoted<'_> {
    fn fmt(&self, f: &mut Formatter<'_>) -> fmt::Result {
        f.write_str("\"")?;
        for &byte in self.0 {
            match byte {
                b'"' => f.write_str("\\\""),
                b'\\' => f.write_str("\\\\"),
                b'\n' => f.write_str("\\n"),
                b'\r' => f.write_str("\\r"),
                b' '..=b'~' => fmt::Write::write_char(f, byte.into()),
                _ => write!(f, "\\x{byte:02x}"),
            }?;
        }
        f.write_str("\"")
    }
}

struct Variable<'a>(&'a [u8]);

impl Display for Variable<'_> {
    fn fmt(&self, f: &mut Formatter<'_>) -> fmt::Result {
        let Self(name) = self;
        f.write_str("$")?;
        if name.is_empty() || !name.iter().all(|&letter| is_letter(letter)) {
            return Quoted(name).fmt(f);
        }
        name.iter().try_for_each(|&letter| fmt::Write::write_char(f, letter.into()))
    }
}

/// The letters of words, and of variables without quotation marks: those that the campaign editor lets through.
pub(crate) const fn is_letter(byte: u8) -> bool {
    byte.is_ascii_alphanumeric() || byte == b'_'
}

/// The seven materials, without those of which there are none.
struct Materials<'a>(&'a [i32; 7]);

impl Display for Materials<'_> {
    fn fmt(&self, f: &mut Formatter<'_>) -> fmt::Result {
        let mut between = "";
        for (number, amount) in self.0.iter().enumerate().filter(|(_, &amount)| amount != 0) {
            write!(f, "{between}{} {amount}", words::MATERIALS.word(number))?;
            between = " ";
        }
        Ok(())
    }
}

impl Display for Players {
    fn fmt(&self, f: &mut Formatter<'_>) -> fmt::Result {
        let [colours, minds] = self.bytes();
        match colours {
            0 => f.write_str(words::NONE)?,
            0x7f => f.write_str(words::EVERYBODY)?,
            0x80.. => f.write_str("?")?,
            _ => {
                let mut between = "";
                for number in (0_u8..7).filter(|number| colours >> number & 1 != 0) {
                    write!(f, "{between}{}", words::OWNERS.word(number))?;
                    between = " ";
                }
            }
        }
        match minds {
            3 => Ok(()),
            0..=2 => write!(f, " {}", words::MINDS.word(minds)),
            _ => f.write_str(" ?"),
        }
    }
}

/// How strongly the parts of an expression hold together.
#[derive(Clone, Copy, Debug, PartialEq, Eq, PartialOrd, Ord)]
pub(crate) enum Level {
    Or,
    And,
    Comparison,
    Sum,
    Product,
    Single,
}

impl Level {
    /// The levels that the parts in front of and behind an operator need to stand there without parentheses.
    ///
    /// `$a and $b and $c` is `$a and ($b and $c)`, as nearly all chains in the game's maps are, but `1 - 2 - 3` is
    /// `(1 - 2) - 3`.
    pub const fn sides(self) -> [Self; 2] {
        match self {
            Self::Or => [Self::And, Self::Or],
            Self::And => [Self::Comparison, Self::And],
            Self::Comparison => [Self::Sum; 2],
            Self::Sum => [Self::Sum, Self::Product],
            Self::Product => [Self::Product, Self::Single],
            Self::Single => [Self::Single; 2],
        }
    }
}

/// An expression where one of at least this level can stand; a weaker one gets parentheses.
struct Part<'a, T>(&'a T, Level);

/// The two parts of an operator.
fn operator<'a, T: 'a, C: Copy + 'a>(
    f: &mut Formatter<'_>,
    least: Level,
    level: Level,
    word: &str,
    parts: &Items<'a, T, C>,
) -> fmt::Result
where
    for<'p> Part<'p, T>: Display,
{
    if level < least {
        f.write_str("(")?;
    }
    for (number, (part, level)) in parts.iter().zip(level.sides()).enumerate() {
        if number != 0 {
            write!(f, " {word} ")?;
        }
        Part(&part, level).fmt(f)?;
    }
    if level < least {
        f.write_str(")")?;
    }
    Ok(())
}

impl Display for Boolean<'_> {
    fn fmt(&self, f: &mut Formatter<'_>) -> fmt::Result {
        Part(self, Level::Or).fmt(f)
    }
}

impl Display for Part<'_, Boolean<'_>> {
    fn fmt(&self, f: &mut Formatter<'_>) -> fmt::Result {
        let &Self(expression, least) = self;
        match expression {
            Boolean::Literal(value) => value.fmt(f),
            Boolean::Variable(name) => Variable(name).fmt(f),
            Boolean::Not(part) => part.iter().try_for_each(|part| write!(f, "not {}", Part(&part, Level::Single))),
            Boolean::And(parts) => operator(f, least, Level::And, "and", parts),
            Boolean::Or(parts) => operator(f, least, Level::Or, "or", parts),
            Boolean::Equal(parts) => operator(f, least, Level::Comparison, "==", parts),
            Boolean::Greater(parts) => operator(f, least, Level::Comparison, ">", parts),
            Boolean::GreaterOrEqual(parts) => operator(f, least, Level::Comparison, ">=", parts),
            Boolean::Less(parts) => operator(f, least, Level::Comparison, "<", parts),
            Boolean::LessOrEqual(parts) => operator(f, least, Level::Comparison, "<=", parts),
            Boolean::ArmyHasAlignment(side, kind) => {
                write!(f, "has_alignment({side}, {})", words::TOWN_KINDS.word(*kind))
            }
            Boolean::ArmyHasHero(side, name) => write!(f, "has_hero({side}, {})", Quoted(name)),
            Boolean::CanLearn(hero, skill, mastery) => write!(f, "give_skill?({hero}, {skill}, {mastery})"),
            Boolean::HasArtifact(ArtifactTarget::Player(player), artifact) => {
                write!(f, "has_artifact({player}, {artifact})")
            }
            Boolean::HasArtifact(ArtifactTarget::Stack(side), artifact) => {
                write!(f, "has_artifact({}, {artifact})", stack(*side))
            }
            Boolean::IsDead(name) => write!(f, "is_dead({})", Quoted(name)),
            Boolean::IsImprisoned(name) => write!(f, "is_imprisoned({})", Quoted(name)),
            Boolean::PlayerIsAlignment(player, kind) => {
                write!(f, "is_alignment({player}, {})", words::TOWN_KINDS.word(*kind))
            }
            Boolean::PlayerIsColour(player, colour) => write!(f, "is_color({player}, {})", owner(*colour)),
            Boolean::PlayerIsComputer(player) => write!(f, "is_computer({player})"),
            Boolean::PlayerIsEliminated(player) => write!(f, "is_eliminated({player})"),
            Boolean::PlayerIsHuman(player) => write!(f, "is_human({player})"),
            Boolean::OwnsHero(player, name) => write!(f, "owns_hero({player}, {})", Quoted(name)),
            Boolean::OwnsTown(player, name) => write!(f, "owns_town({player}, {})", Quoted(name)),
        }
    }
}

impl Display for Numeric<'_> {
    fn fmt(&self, f: &mut Formatter<'_>) -> fmt::Result {
        Part(self, Level::Or).fmt(f)
    }
}

impl Display for Part<'_, Numeric<'_>> {
    fn fmt(&self, f: &mut Formatter<'_>) -> fmt::Result {
        let &Self(expression, least) = self;
        match expression {
            Numeric::Literal(number) => number.fmt(f),
            Numeric::Variable(name) => Variable(name).fmt(f),
            Numeric::Negative(part) => part.iter().try_for_each(|part| write!(f, "neg({part})")),
            Numeric::Sum(parts) => operator(f, least, Level::Sum, "+", parts),
            Numeric::Difference(parts) => operator(f, least, Level::Sum, "-", parts),
            Numeric::Product(parts) => operator(f, least, Level::Product, "*", parts),
            Numeric::Quotient(parts) => operator(f, least, Level::Product, "/", parts),
            Numeric::Remainder(parts) => operator(f, least, Level::Product, "%", parts),
            Numeric::Random(first, last) => write!(f, "rand({first}, {last})"),
            Numeric::Day => f.write_str("day"),
            Numeric::DayOfWeek => f.write_str("dow"),
            Numeric::Week => f.write_str("week"),
            Numeric::WeekOfMonth => f.write_str("wom"),
            Numeric::Month => f.write_str("month"),
            Numeric::Creatures(side, kind) => write!(f, "creatures({side}, {kind})"),
            Numeric::AllCreatures(side) => write!(f, "total_creatures({side})"),
            Numeric::AllHeroes(side) => write!(f, "total_heroes({side})"),
            Numeric::Level(hero) => write!(f, "exp_level({hero})"),
            Numeric::Mastery(hero, skill) => write!(f, "mastery({hero}, {skill})"),
            Numeric::Materials(player, material) => {
                write!(f, "materials({player}, {})", words::MATERIALS.word(*material))
            }
            Numeric::Player(player) => write!(f, "player({player})"),
        }
    }
}

/// An action whose first line is already indented.
#[derive(Clone, Copy)]
struct Block<'a, 'm> {
    action: &'a Action<'m>,
    /// By how many steps the lines are indented.
    depth: usize,
    /// Whether an `else` for something around it can follow. Then every `if` inside needs its own.
    before_else: bool,
}

impl<'m> Block<'_, 'm> {
    /// Actions between braces.
    fn list<C: Copy + 'm>(&self, f: &mut Formatter<'_>, actions: &Items<'m, Action<'m>, C>) -> fmt::Result {
        if actions.is_empty() {
            return f.write_str("{}");
        }
        f.write_str("{\n")?;
        let depth = self.depth + 1;
        for action in actions.iter() {
            writeln!(f, "{:1$}{2}", "", depth * INDENT, Block { action: &action, depth, before_else: false })?;
        }
        write!(f, "{:1$}}}", "", self.depth * INDENT)
    }

    /// The action for yes and the one for no.
    fn branches<C: Copy + 'm>(&self, f: &mut Formatter<'_>, branches: &Items<'m, Action<'m>, C>) -> fmt::Result {
        for (number, action) in branches.iter().enumerate() {
            if number == 0 {
                let before_else = self.before_else || branches.iter().nth(1).is_some_and(|other| !does_nothing(&other));
                write!(f, " {}", Block { action: &action, before_else, ..*self })?;
            } else if self.before_else || !does_nothing(&action) {
                write!(f, " else {}", Block { action: &action, ..*self })?;
            }
        }
        Ok(())
    }
}

/// How many blanks a step of the lines has.
const INDENT: usize = 4;

/// Whether it is an empty `seq`.
fn does_nothing(action: &Action<'_>) -> bool {
    matches!(action, Action::Sequence(actions) if actions.is_empty())
}

impl Display for Action<'_> {
    fn fmt(&self, f: &mut Formatter<'_>) -> fmt::Result {
        Block { action: self, depth: 0, before_else: false }.fmt(f)
    }
}

impl Display for Block<'_, '_> {
    fn fmt(&self, f: &mut Formatter<'_>) -> fmt::Result {
        let direction = |up: &bool| if *up { "inc" } else { "dec" };
        let player = |f: &mut Formatter<'_>, word, player: &PlayerTarget| write!(f, "{word}({player})");
        let words = |f: &mut Formatter<'_>, word, player: &PlayerTarget, text: &[u8]| {
            write!(f, "{word}({player}, {})", Quoted(text))
        };
        match self.action {
            Action::Ask(text, branches) => {
                write!(f, "ask({})", Quoted(text))?;
                self.branches(f, branches)
            }
            Action::Build(building) => write!(f, "build({})", words::BUILDINGS.word(*building)),
            Action::ChangeOwner(colour) => write!(f, "change_owner({})", owner(*colour)),
            Action::ClearLossText(target) => player(f, "clear_lc_text", target),
            Action::ClearLossMessage(target) => player(f, "clear_l_msg", target),
            Action::ClearVictoryText(target) => player(f, "clear_vc_text", target),
            Action::ClearVictoryMessage(target) => player(f, "clear_v_msg", target),
            Action::Combat(side, stacks, branches) => {
                write!(f, "combat({side}")?;
                let last = stacks.iter().enumerate().filter(|(_, stack)| !matches!(stack, Stack::Empty)).last();
                let places = last.map_or(0, |(last, _)| last + 1);
                stacks.iter().take(places).try_for_each(|stack| write!(f, ", {stack}"))?;
                f.write_str(")")?;
                self.branches(f, branches)
            }
            Action::If(condition, branches) => {
                write!(f, "if ({condition})")?;
                self.branches(f, branches)
            }
            Action::HeroAttribute { up, attribute, hero, by, lasting } => {
                let attribute = match attribute {
                    HeroAttribute::Damage => "damage",
                    HeroAttribute::HitPoints => "max_hp",
                    HeroAttribute::SpellPoints => "max_mana",
                    HeroAttribute::Speed => "speed",
                };
                write!(f, "{}_{attribute}({hero}, {by}, {})", direction(up), words::DURATIONS.word(*lasting))
            }
            Action::SpellPoints { up, hero, by } => write!(f, "{}_mana({hero}, {by})", direction(up)),
            Action::Luck { up, stack: side, by } => write!(f, "{}_luck({}, {by})", direction(up), stack(*side)),
            Action::Morale { up, stack: side, by } => write!(f, "{}_morale({}, {by})", direction(up), stack(*side)),
            Action::Population { up, dwelling, by } => {
                write!(f, "{}_pop({}, {by})", direction(up), words::DWELLINGS.word(*dwelling))
            }
            Action::Detonate(name) => write!(f, "detonate({})", Quoted(name)),
            Action::DisableVictory(target) => player(f, "disable_vc", target),
            Action::EnableVictory(target) => player(f, "enable_vc", target),
            Action::Text(text, shown) => {
                write!(f, "text({})", Quoted(text))?;
                let Some(shown) = shown.filter(|shown| !shown.is_empty()) else { return Ok(()) };
                f.write_str(" with ")?;
                self.list(f, &shown)
            }
            Action::GiveArtifacts(side, artifacts) => {
                write!(f, "give_artifact({}", stack(*side))?;
                artifacts.iter().try_for_each(|artifact| write!(f, ", {artifact}"))?;
                f.write_str(")")
            }
            Action::TakeArtifacts(side, artifacts) => {
                write!(f, "rem_artifact({}", stack(*side))?;
                artifacts.iter().try_for_each(|artifact| write!(f, ", {artifact}"))?;
                f.write_str(")")
            }
            Action::GiveCreatures(side, kind, count) => write!(f, "give_creature({side}, {kind}, {count})"),
            Action::TakeCreatures(side, kind, count) => write!(f, "take_creature({side}, {kind}, {count})"),
            Action::GiveMaterials(target, amounts) => write!(f, "give_material({target}, {})", Materials(amounts)),
            Action::TakeMaterials(target, amounts) => write!(f, "take_material({target}, {})", Materials(amounts)),
            Action::GiveSkill(hero, skill, mastery) => write!(f, "give_skill({hero}, {skill}, {mastery})"),
            Action::RaiseSkill { hero, by, skill } => write!(f, "inc_skill({hero}, {by}, {skill})"),
            Action::GiveSpell(hero, spell) => write!(f, "give_spell({hero}, {spell})"),
            Action::Movement(side, by) => write!(f, "inc_move({side}, {by})"),
            Action::Experience(hero, by) => write!(f, "inc_exp({hero}, {by})"),
            Action::Levels(hero, by) => write!(f, "inc_level({hero}, {by})"),
            Action::Nothing => f.write_str("no_op"),
            Action::Win(target) => player(f, "win", target),
            Action::Lose(target) => player(f, "lose", target),
            Action::RemoveEvent => f.write_str("rem_event"),
            Action::RemoveThis => f.write_str("rem_this"),
            Action::Sequence(actions) => self.list(f, actions),
            Action::SetBoolean(name, value) => write!(f, "set_bool({}, {value})", Variable(name)),
            Action::SetNumeric(name, value) => write!(f, "set_num({}, {value})", Variable(name)),
            Action::SetLossText(target, text) => words(f, "set_lc_text", target, text),
            Action::SetLossMessage(target, text) => words(f, "set_l_msg", target, text),
            Action::SetVictoryText(target, text) => words(f, "set_vc_text", target, text),
            Action::SetVictoryMessage(target, text) => words(f, "set_v_msg", target, text),
            Action::Trigger(name) => write!(f, "gosub({})", Quoted(name)),
        }
    }
}

/// A place of an army that fights in a script.
impl Display for Stack<'_> {
    fn fmt(&self, f: &mut Formatter<'_>) -> fmt::Result {
        match self {
            Self::Empty => f.write_str(words::NONE),
            Self::Creature(Creature { kind: Some(kind), count, backpack: Some(backpack) }) if backpack.is_empty() => {
                write!(f, "{kind} {count}")
            }
            _ => f.write_str("?"),
        }
    }
}

/// A script whose first line is already indented.
struct Indented<'a, 'm>(&'a Script<'m>, usize);

impl Display for Indented<'_, '_> {
    fn fmt(&self, f: &mut Formatter<'_>) -> fmt::Result {
        let Self(Script { version, action }, depth) = *self;
        write!(f, "{}{}", Version(*version), Block { action, depth, before_else: false })
    }
}

/// A version in front of a script or a condition.
struct Version(u16);

impl Display for Version {
    fn fmt(&self, f: &mut Formatter<'_>) -> fmt::Result {
        match self.0 {
            VERSION => Ok(()),
            version => write!(f, "version {version} "),
        }
    }
}

impl Display for BuiltIn {
    fn fmt(&self, f: &mut Formatter<'_>) -> fmt::Result {
        f.write_str(self.word())
    }
}

impl Display for Discrete<'_> {
    fn fmt(&self, f: &mut Formatter<'_>) -> fmt::Result {
        let Self { script, text, materials } = self;
        if !text.is_empty() {
            write!(f, "{:INDENT$}message {}\n", "", Quoted(text))?;
        }
        if *materials != [0; 7] {
            write!(f, "{:INDENT$}gives {}\n", "", Materials(materials))?;
        }
        Indented(script, 0).fmt(f)
    }
}

impl Display for Source<'_> {
    fn fmt(&self, f: &mut Formatter<'_>) -> fmt::Result {
        match self {
            Self::BuiltIn(which, event, owners) => write!(f, "{which} for {owners}\n{event}"),
            Self::Timed(Timed { event, name, day, every }, players) => {
                write!(f, "timed {} day {day}", Quoted(name))?;
                if *every != 0 {
                    write!(f, " every {every}")?;
                }
                write!(f, " for {players}\n{event}")
            }
            Self::Triggerable(Triggerable { event, name }, players) => {
                write!(f, "triggerable {}{}\n{event}", Quoted(name), For(*players))
            }
            Self::Continuous(Continuous { script, name }, owned) => {
                write!(f, "continuous {}", Quoted(name))?;
                if let Some(Owned { own_turn, owners }) = owned {
                    write!(f, "{} for {owners}", if *own_turn { " own_turn" } else { "" })?;
                }
                write!(f, "\n{}", Indented(script, 0))
            }
            Self::Placed(GlobalPlaced { event, players, name }) => {
                write!(f, "placed {}{}\n{event}", Quoted(name), For(*players))
            }
            Self::Quest(quest) => quest.fmt(f),
        }
    }
}

/// The players of an event that need not have them.
struct For(Option<Players>);

impl Display for For {
    fn fmt(&self, f: &mut Formatter<'_>) -> fmt::Result {
        self.0.iter().try_for_each(|players| write!(f, " for {players}"))
    }
}

impl Display for Quest<'_> {
    fn fmt(&self, f: &mut Formatter<'_>) -> fmt::Result {
        write!(f, "quest {}", Quoted(self.name))?;
        self.parts().try_for_each(|(word, part)| {
            write!(f, "\n{:INDENT$}{word} ", "")?;
            match part {
                QuestPart::Text(text) => Quoted(text).fmt(f),
                QuestPart::Script(script) => Indented(&script, 1).fmt(f),
                QuestPart::Condition(Condition { version, expression }) => {
                    write!(f, "{}{expression}", Version(version))
                }
            }
        })
    }
}
