//! Scripts: what an event does.
//!
//! A script is a tree. Each part is a word followed by what the word needs, and that can be further parts:
//!
//! ```text
//! script      version(2)  action
//! action      word  arguments          "seq" 2(2) ["give_creature" ...] ["set_bool" "met" ["true"]]
//! boolean     word  arguments          ">=" ["day"] ["lit" 7(4)]
//! numeric     word  arguments
//! ```
//!
//! The case of letters in words does not matter. The version at the top holds for the whole tree; the game takes any
//! number, and something changes at 1 and 2.
//!
//! The words are registered at `0x0081bb00` (actions), `0x008286b0` (booleans) and `0x00828000` (numbers).

use homm4_read::{Full, Reader, Writer};

use crate::{
    army, below, counted, flag, write_all, write_counted, Artifact, Colour, CreatureKind, Error, Items, Mastery, Skill,
    Spell, Stack, Why, DEPTH,
};

/// What the reading of a part depends on.
#[derive(Clone, Copy, Debug)]
pub struct Place {
    version: u16,
    /// How many parts this one lies in.
    depth: u8,
}

impl Place {
    pub(crate) const fn top(version: u16) -> Self {
        Self { version, depth: 0 }
    }

    fn inside(self, reader: &Reader<'_>) -> Result<Self, Error> {
        match self.depth {
            DEPTH.. => Err(Why::Deep { at: reader.at() }.into()),
            depth => Ok(Self { depth: depth + 1, ..self }),
        }
    }
}

/// Exactly one or two parts that lie inside another one.
type Parts<'a, T> = Items<'a, T, Place>;

/// Whose heroes, creatures or army, seen from the object with the event.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Side {
    /// The army with the event; for a town the army that visits it.
    Own,
    /// The garrison of the town with the event.
    Garrison,
    /// The other army: the one that is met, fought or visits.
    Other,
}

/// Which hero of an army.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Pick {
    /// The first one that is found.
    Any,
    /// The strongest one.
    Strongest,
    /// The weakest one.
    Weakest,
}

/// A hero; `select_hero_by_target` at `0x00836aa0`.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum HeroTarget {
    /// The hero with the event.
    This,
    /// A hero of an army.
    Of(Pick, Side),
}

impl HeroTarget {
    fn read(reader: &mut Reader<'_>) -> Result<Self, Error> {
        Ok(match below(reader, "a hero of a script", 10)? {
            0 => Self::This,
            1 => Self::Of(Pick::Any, Side::Own),
            2 => Self::Of(Pick::Any, Side::Garrison),
            3 => Self::Of(Pick::Any, Side::Other),
            4 => Self::Of(Pick::Strongest, Side::Own),
            5 => Self::Of(Pick::Strongest, Side::Garrison),
            6 => Self::Of(Pick::Strongest, Side::Other),
            7 => Self::Of(Pick::Weakest, Side::Own),
            8 => Self::Of(Pick::Weakest, Side::Garrison),
            _ => Self::Of(Pick::Weakest, Side::Other),
        })
    }

    /// The number in the file.
    #[must_use]
    pub const fn number(self) -> u8 {
        match self {
            Self::This => 0,
            Self::Of(pick, of) => 1 + 3 * pick as u8 + of.number(),
        }
    }
}

impl Side {
    /// Follows `select_army_by_target` at `0x00836d40`.
    fn read(reader: &mut Reader<'_>) -> Result<Self, Error> {
        Ok(match below(reader, "an army of a script", 3)? {
            0 => Self::Own,
            1 => Self::Garrison,
            _ => Self::Other,
        })
    }

    /// The side, or nothing for the hero with the event; `select_creature_array_by_target` at `0x00836ca0`.
    fn stack(reader: &mut Reader<'_>) -> Result<Option<Self>, Error> {
        Ok(match below(reader, "a stack of a script", 4)? {
            0 => None,
            1 => Some(Self::Own),
            2 => Some(Self::Garrison),
            _ => Some(Self::Other),
        })
    }

    /// The number in the file.
    #[must_use]
    pub const fn number(self) -> u8 {
        self as u8
    }

    /// The number of a side, or of the hero with the event, where a file can have both.
    #[must_use]
    pub const fn stack_number(stack: Option<Self>) -> u8 {
        match stack {
            None => 0,
            Some(side) => 1 + side.number(),
        }
    }
}

/// A player; `select_player_by_target` at `0x00836c20`.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum PlayerTarget {
    /// The owner of the object with the event.
    Owner,
    /// The player whose turn it is; from version 2 of scripts.
    Current,
    /// The player of the other army.
    Other,
    /// The player of a colour.
    Colour(Colour),
}

impl PlayerTarget {
    /// Before version 2 there is no number for the player whose turn it is, and the others after it are one lower.
    fn read(reader: &mut Reader<'_>, place: Place) -> Result<Self, Error> {
        const WHAT: &str = "a player of a script";
        let number = match place.version {
            2.. => below(reader, WHAT, 9)?,
            _ => match below(reader, WHAT, 8)? {
                0 => 0,
                number => number + 1,
            },
        };
        Ok(match number {
            0 => Self::Owner,
            1 => Self::Current,
            2 => Self::Other,
            3.. => Self::Colour(Colour::check(reader.at() - 1, number - 3)?),
        })
    }

    fn write(self, writer: &mut Writer<'_>, version: u16) -> Result<(), Full> {
        writer.count8(
            match self {
                Self::Owner => 0,
                Self::Current if version < 2 => return Err(Full),
                _ if version < 2 => self.number() - 1,
                _ => self.number(),
            }
            .into(),
        )
    }

    /// The number in a file from version 2 of scripts.
    #[must_use]
    pub const fn number(self) -> u16 {
        match self {
            Self::Owner => 0,
            Self::Current => 1,
            Self::Other => 2,
            Self::Colour(colour) => 3 + colour.number(),
        }
    }
}

/// A number of a hero that a script can raise or lower.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum HeroAttribute {
    /// `damage`, which the campaign editor calls attack.
    Damage,
    /// `max_hp`: hit points, which the campaign editor calls defense.
    HitPoints,
    /// `max_mana`: spell points.
    SpellPoints,
    /// `speed`
    Speed,
}

impl HeroAttribute {
    /// The word of the game, which stands behind `inc_` or `dec_`.
    pub(crate) const fn word(self) -> &'static str {
        match self {
            Self::Damage => "damage",
            Self::HitPoints => "max_hp",
            Self::SpellPoints => "max_mana",
            Self::Speed => "speed",
        }
    }
}

/// Something that happens.
///
/// The numbers of an adjustment say by how much; the word says whether up or down.
#[derive(Clone, Copy, Debug)]
pub enum Action<'a> {
    /// `ask`: a question; yes leads to the first action, no to the second.
    Ask(&'a [u8], Parts<'a, Action<'a>>),
    /// `build`: a building of the town, by its number from 0 to 42.
    Build(u8),
    /// `change_owner`: gives the object to a player, or to nobody.
    ChangeOwner(Option<Colour>),
    /// `clear_lc_text`: takes the words for losing away from a player.
    ClearLossText(PlayerTarget),
    /// `clear_l_msg`: the same for the words that are shown when the map is lost.
    ClearLossMessage(PlayerTarget),
    /// `clear_vc_text`: takes the words for winning away from a player.
    ClearVictoryText(PlayerTarget),
    /// `clear_v_msg`: the same for the words that are shown when the map is won.
    ClearVictoryMessage(PlayerTarget),
    /// `combat`: these creatures attack an army. Two actions follow, by all other words the one for yes and the one for
    /// no, but the game forgets who won and always goes on with the second (`0x00824330` returns false).
    Combat(Side, Items<'a, Stack<'a>>, Parts<'a, Action<'a>>),
    /// `if`: the first action if it is true, else the second.
    If(Boolean<'a>, Parts<'a, Action<'a>>),
    /// `inc_` or `dec_` with an attribute of a hero.
    HeroAttribute {
        /// Whether up or down.
        up: bool,
        /// What changes.
        attribute: HeroAttribute,
        /// Whose.
        hero: HeroTarget,
        /// By how much.
        by: u16,
        /// Whether it stays like that; else it is a bonus for a while.
        lasting: bool,
    },
    /// `inc_mana`, `dec_mana`: spell points that a hero has now.
    SpellPoints {
        /// Whether up or down.
        up: bool,
        /// Whose.
        hero: HeroTarget,
        /// By how much.
        by: u16,
    },
    /// `inc_luck`, `dec_luck`: of a side, or of the hero with the event.
    Luck {
        /// Whether up or down.
        up: bool,
        /// Whose.
        stack: Option<Side>,
        /// By how much.
        by: u8,
    },
    /// `inc_morale`, `dec_morale`: the same for morale.
    Morale {
        /// Whether up or down.
        up: bool,
        /// Whose.
        stack: Option<Side>,
        /// By how much.
        by: u8,
    },
    /// `inc_pop`, `dec_pop`: creatures that wait in a dwelling of the town.
    Population {
        /// Whether up or down.
        up: bool,
        /// The dwelling, from 0 to 7; 8 is let through too.
        dwelling: u8,
        /// By how much.
        by: u16,
    },
    /// `detonate`: removes the objects that have an event of this name.
    Detonate(&'a [u8]),
    /// `disable_vc`: a team that owns all towns no longer wins. The game does this for all players, whoever is named.
    DisableVictory(PlayerTarget),
    /// `enable_vc`: takes that back, also for all.
    EnableVictory(PlayerTarget),
    /// `text`: shows a text; from version 1 there are actions behind it, whose gifts are shown as pictures.
    Text(&'a [u8], Option<Items<'a, Action<'a>, Place>>),
    /// `give_artifact`: to a side, or to the hero with the event.
    GiveArtifacts(Option<Side>, Items<'a, Artifact>),
    /// `rem_artifact`: takes them away.
    TakeArtifacts(Option<Side>, Items<'a, Artifact>),
    /// `give_creature`: some creatures join an army.
    GiveCreatures(Side, CreatureKind, u16),
    /// `take_creature`: they leave it.
    TakeCreatures(Side, CreatureKind, u16),
    /// `give_material`: amounts of the seven materials.
    GiveMaterials(PlayerTarget, [i32; 7]),
    /// `take_material`: the same the other way.
    TakeMaterials(PlayerTarget, [i32; 7]),
    /// `give_skill`: teaches a hero a skill up to a mastery.
    GiveSkill(HeroTarget, Skill, Mastery),
    /// `inc_skill`: a skill gets better by a number of masteries.
    RaiseSkill {
        /// Whose.
        hero: HeroTarget,
        /// By how much. The game does not check it.
        by: u8,
        /// The skill.
        skill: Skill,
    },
    /// `give_spell`. The game refuses a spell that has not the property `0x10000000` in its table of spells.
    GiveSpell(HeroTarget, Spell),
    /// `inc_move`: steps an army can go today.
    Movement(Side, u8),
    /// `inc_exp`: experience for a hero.
    Experience(HeroTarget, u32),
    /// `inc_level`: levels for a hero.
    Levels(HeroTarget, u8),
    /// `no_op`: nothing.
    Nothing,
    /// `win`
    Win(PlayerTarget),
    /// `lose`
    Lose(PlayerTarget),
    /// `rem_event`: the event does not happen again.
    RemoveEvent,
    /// `rem_this`: the object with the event goes away.
    RemoveThis,
    /// `seq`: one after the other.
    Sequence(Items<'a, Action<'a>, Place>),
    /// `set_bool`: a variable that is true or false.
    SetBoolean(&'a [u8], Boolean<'a>),
    /// `set_num`: a variable with a number.
    SetNumeric(&'a [u8], Numeric<'a>),
    /// `set_lc_text`: words for how a player loses.
    SetLossText(PlayerTarget, &'a [u8]),
    /// `set_l_msg`: words that are shown to a player who lost.
    SetLossMessage(PlayerTarget, &'a [u8]),
    /// `set_vc_text`: words for how a player wins.
    SetVictoryText(PlayerTarget, &'a [u8]),
    /// `set_v_msg`: words that are shown to a player who won.
    SetVictoryMessage(PlayerTarget, &'a [u8]),
    /// `gosub`: makes the triggerable events of this name happen.
    Trigger(&'a [u8]),
}

/// The word in front of a part, in lower case.
struct Word {
    at: usize,
    letters: [u8; Word::LONGEST],
    length: usize,
}

impl Word {
    /// More letters than the longest word has.
    const LONGEST: usize = 16;

    fn read(reader: &mut Reader<'_>, what: &'static str) -> Result<Self, Error> {
        let at = reader.at();
        let word = reader.string16()?;
        let mut letters = [0; Self::LONGEST];
        letters.get_mut(..word.len()).ok_or(Why::Word { at, what })?.copy_from_slice(word);
        letters.make_ascii_lowercase();
        Ok(Self { at, letters, length: word.len() })
    }

    fn get(&self) -> &[u8] {
        &self.letters[..self.length]
    }
}

impl<'a> Action<'a> {
    /// Follows `t_abstract_script_action::reconstruct_from_map` at `0x004109a0` and the `read_from_map` of each action.
    pub(crate) fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        const WHAT: &str = "action";
        let inside = place.inside(reader)?;
        let word = Word::read(reader, WHAT)?;
        let word_at = word.at;
        let player = |reader: &mut Reader<'a>| PlayerTarget::read(reader, place);
        let attribute = |reader: &mut Reader<'a>, up, attribute| {
            let hero = HeroTarget::read(reader)?;
            Ok::<_, Error>(Self::HeroAttribute { up, attribute, hero, by: reader.u16()?, lasting: flag(reader)? })
        };
        let branches = |reader: &mut Reader<'a>| Parts::read(reader, 2, inside, Self::read);
        Ok(match word.get() {
            b"ask" => Self::Ask(reader.string16()?, branches(reader)?),
            b"build" => Self::Build(below(reader, "a building", 43)?),
            b"change_owner" => Self::ChangeOwner(Colour::owner(reader)?),
            b"clear_lc_text" => Self::ClearLossText(player(reader)?),
            b"clear_l_msg" => Self::ClearLossMessage(player(reader)?),
            b"clear_vc_text" => Self::ClearVictoryText(player(reader)?),
            b"clear_v_msg" => Self::ClearVictoryMessage(player(reader)?),
            b"combat" => Self::Combat(Side::read(reader)?, army::stacks(reader)?, branches(reader)?),
            b"if" => Self::If(Boolean::read(reader, inside)?, branches(reader)?),
            b"dec_damage" => attribute(reader, false, HeroAttribute::Damage)?,
            b"dec_max_hp" => attribute(reader, false, HeroAttribute::HitPoints)?,
            b"dec_max_mana" => attribute(reader, false, HeroAttribute::SpellPoints)?,
            b"dec_speed" => attribute(reader, false, HeroAttribute::Speed)?,
            b"inc_damage" => attribute(reader, true, HeroAttribute::Damage)?,
            b"inc_max_hp" => attribute(reader, true, HeroAttribute::HitPoints)?,
            b"inc_max_mana" => attribute(reader, true, HeroAttribute::SpellPoints)?,
            b"inc_speed" => attribute(reader, true, HeroAttribute::Speed)?,
            b"dec_mana" => Self::SpellPoints { up: false, hero: HeroTarget::read(reader)?, by: reader.u16()? },
            b"inc_mana" => Self::SpellPoints { up: true, hero: HeroTarget::read(reader)?, by: reader.u16()? },
            b"dec_luck" => Self::Luck { up: false, stack: Side::stack(reader)?, by: reader.u8()? },
            b"inc_luck" => Self::Luck { up: true, stack: Side::stack(reader)?, by: reader.u8()? },
            b"dec_morale" => Self::Morale { up: false, stack: Side::stack(reader)?, by: reader.u8()? },
            b"inc_morale" => Self::Morale { up: true, stack: Side::stack(reader)?, by: reader.u8()? },
            b"dec_pop" => Self::Population { up: false, dwelling: below(reader, "a dwelling", 9)?, by: reader.u16()? },
            b"inc_pop" => Self::Population { up: true, dwelling: below(reader, "a dwelling", 9)?, by: reader.u16()? },
            b"detonate" => Self::Detonate(reader.string16()?),
            b"disable_vc" => Self::DisableVictory(player(reader)?),
            b"enable_vc" => Self::EnableVictory(player(reader)?),
            b"text" => {
                let text = reader.string16()?;
                let shown = (place.version >= 1).then(|| counted(reader, inside, Self::read)).transpose()?;
                Self::Text(text, shown)
            }
            b"give_artifact" => Self::GiveArtifacts(Side::stack(reader)?, counted(reader, (), Artifact::read)?),
            b"rem_artifact" => Self::TakeArtifacts(Side::stack(reader)?, counted(reader, (), Artifact::read)?),
            b"give_creature" => Self::GiveCreatures(Side::read(reader)?, creature(reader)?, reader.u16()?),
            b"take_creature" => Self::TakeCreatures(Side::read(reader)?, creature(reader)?, reader.u16()?),
            b"give_material" => Self::GiveMaterials(player(reader)?, materials(reader)?),
            b"take_material" => Self::TakeMaterials(player(reader)?, materials(reader)?),
            b"give_skill" => {
                Self::GiveSkill(HeroTarget::read(reader)?, Skill::read(reader, ())?, Mastery::read(reader, ())?)
            }
            b"inc_skill" => {
                let hero = HeroTarget::read(reader)?;
                Self::RaiseSkill { hero, by: reader.u8()?, skill: Skill::read(reader, ())? }
            }
            b"give_spell" => {
                let hero = HeroTarget::read(reader)?;
                let at = reader.at();
                Self::GiveSpell(hero, Spell::check(at, reader.u16()?)?)
            }
            b"inc_move" => Self::Movement(Side::read(reader)?, reader.u8()?),
            b"inc_exp" => Self::Experience(HeroTarget::read(reader)?, reader.u32()?),
            b"inc_level" => Self::Levels(HeroTarget::read(reader)?, reader.u8()?),
            b"no_op" => Self::Nothing,
            b"win" => Self::Win(player(reader)?),
            b"lose" => Self::Lose(player(reader)?),
            b"rem_event" => Self::RemoveEvent,
            b"rem_this" => Self::RemoveThis,
            b"seq" => Self::Sequence(counted(reader, inside, Self::read)?),
            b"set_bool" => Self::SetBoolean(reader.string16()?, Boolean::read(reader, inside)?),
            b"set_num" => Self::SetNumeric(reader.string16()?, Numeric::read(reader, inside)?),
            b"set_lc_text" => Self::SetLossText(player(reader)?, reader.string16()?),
            b"set_l_msg" => Self::SetLossMessage(player(reader)?, reader.string16()?),
            b"set_vc_text" => Self::SetVictoryText(player(reader)?, reader.string16()?),
            b"set_v_msg" => Self::SetVictoryMessage(player(reader)?, reader.string16()?),
            b"gosub" => Self::Trigger(reader.string16()?),
            _ => return Err(Why::Word { at: word_at, what: WHAT }.into()),
        })
    }

    pub(crate) fn write(&self, writer: &mut Writer<'_>, version: u16) -> Result<(), Full> {
        let mut out = Out { writer, version };
        match self {
            Self::Ask(text, branches) => {
                out.text("ask", text)?;
                out.actions(branches)
            }
            Self::Build(building) => out.numbers("build", &[*building]),
            Self::ChangeOwner(owner) => {
                out.word("change_owner")?;
                Colour::write_owner(*owner, out.writer)
            }
            Self::ClearLossText(player) => out.player("clear_lc_text", *player),
            Self::ClearLossMessage(player) => out.player("clear_l_msg", *player),
            Self::ClearVictoryText(player) => out.player("clear_vc_text", *player),
            Self::ClearVictoryMessage(player) => out.player("clear_v_msg", *player),
            Self::Combat(side, stacks, branches) => {
                out.numbers("combat", &[side.number()])?;
                army::write_stacks(stacks, out.writer)?;
                out.actions(branches)
            }
            Self::If(condition, branches) => {
                out.word("if")?;
                condition.write(out.writer, version)?;
                out.actions(branches)
            }
            Self::HeroAttribute { up, attribute, hero, by, lasting } => {
                out.change(*up, attribute.word(), hero.number())?;
                out.writer.u16(*by)?;
                out.writer.u8((*lasting).into())
            }
            Self::SpellPoints { up, hero, by } => {
                out.change(*up, "mana", hero.number())?;
                out.writer.u16(*by)
            }
            Self::Luck { up, stack, by } => {
                out.change(*up, "luck", Side::stack_number(*stack))?;
                out.writer.u8(*by)
            }
            Self::Morale { up, stack, by } => {
                out.change(*up, "morale", Side::stack_number(*stack))?;
                out.writer.u8(*by)
            }
            Self::Population { up, dwelling, by } => {
                out.change(*up, "pop", *dwelling)?;
                out.writer.u16(*by)
            }
            Self::Detonate(name) => out.text("detonate", name),
            Self::DisableVictory(player) => out.player("disable_vc", *player),
            Self::EnableVictory(player) => out.player("enable_vc", *player),
            Self::Text(text, shown) => {
                out.text("text", text)?;
                let Some(shown) = shown else { return Ok(()) };
                out.writer.count16(shown.len())?;
                out.actions(shown)
            }
            Self::GiveArtifacts(stack, artifacts) => {
                out.numbers("give_artifact", &[Side::stack_number(*stack)])?;
                write_counted(out.writer, artifacts, Artifact::write)
            }
            Self::TakeArtifacts(stack, artifacts) => {
                out.numbers("rem_artifact", &[Side::stack_number(*stack)])?;
                write_counted(out.writer, artifacts, Artifact::write)
            }
            Self::GiveCreatures(side, kind, count) => {
                out.numbers("give_creature", &[side.number()])?;
                kind.write16(out.writer)?;
                out.writer.u16(*count)
            }
            Self::TakeCreatures(side, kind, count) => {
                out.numbers("take_creature", &[side.number()])?;
                kind.write16(out.writer)?;
                out.writer.u16(*count)
            }
            Self::GiveMaterials(player, amounts) => {
                out.player("give_material", *player)?;
                write_materials(amounts, out.writer)
            }
            Self::TakeMaterials(player, amounts) => {
                out.player("take_material", *player)?;
                write_materials(amounts, out.writer)
            }
            Self::GiveSkill(hero, skill, mastery) => {
                out.numbers("give_skill", &[hero.number()])?;
                skill.write8(out.writer)?;
                mastery.write8(out.writer)
            }
            Self::RaiseSkill { hero, by, skill } => {
                out.numbers("inc_skill", &[hero.number(), *by])?;
                skill.write8(out.writer)
            }
            Self::GiveSpell(hero, spell) => {
                out.numbers("give_spell", &[hero.number()])?;
                spell.write16(out.writer)
            }
            Self::Movement(side, by) => out.numbers("inc_move", &[side.number(), *by]),
            Self::Experience(hero, by) => {
                out.numbers("inc_exp", &[hero.number()])?;
                out.writer.u32(*by)
            }
            Self::Levels(hero, by) => out.numbers("inc_level", &[hero.number(), *by]),
            Self::Nothing => out.word("no_op"),
            Self::Win(player) => out.player("win", *player),
            Self::Lose(player) => out.player("lose", *player),
            Self::RemoveEvent => out.word("rem_event"),
            Self::RemoveThis => out.word("rem_this"),
            Self::Sequence(actions) => {
                out.word("seq")?;
                out.writer.count16(actions.len())?;
                out.actions(actions)
            }
            Self::SetBoolean(name, value) => {
                out.text("set_bool", name)?;
                value.write(out.writer, version)
            }
            Self::SetNumeric(name, value) => {
                out.text("set_num", name)?;
                value.write(out.writer, version)
            }
            Self::SetLossText(player, text) => out.player_text("set_lc_text", *player, text),
            Self::SetLossMessage(player, text) => out.player_text("set_l_msg", *player, text),
            Self::SetVictoryText(player, text) => out.player_text("set_vc_text", *player, text),
            Self::SetVictoryMessage(player, text) => out.player_text("set_v_msg", *player, text),
            Self::Trigger(name) => out.text("gosub", name),
        }
    }
}

/// Where a part of a script goes, with the version of the script.
struct Out<'w, 'b> {
    writer: &'w mut Writer<'b>,
    version: u16,
}

impl Out<'_, '_> {
    fn word(&mut self, word: &str) -> Result<(), Full> {
        self.writer.string16(word.as_bytes())
    }

    fn numbers(&mut self, word: &str, numbers: &[u8]) -> Result<(), Full> {
        self.word(word)?;
        self.writer.put(numbers)
    }

    fn text(&mut self, word: &str, text: &[u8]) -> Result<(), Full> {
        self.word(word)?;
        self.writer.string16(text)
    }

    fn player(&mut self, word: &str, player: PlayerTarget) -> Result<(), Full> {
        self.word(word)?;
        player.write(self.writer, self.version)
    }

    fn player_text(&mut self, word: &str, player: PlayerTarget, text: &[u8]) -> Result<(), Full> {
        self.player(word, player)?;
        self.writer.string16(text)
    }

    /// A word that begins with the direction, and whose number changes.
    fn change(&mut self, up: bool, what: &str, whose: u8) -> Result<(), Full> {
        let direction = if up { "inc_" } else { "dec_" };
        self.writer.count16(direction.len() + what.len())?;
        self.writer.put(direction.as_bytes())?;
        self.writer.put(what.as_bytes())?;
        self.writer.u8(whose)
    }

    fn actions<'a>(&mut self, actions: &Parts<'a, Action<'a>>) -> Result<(), Full> {
        write_all(self.writer, actions, |action, writer| action.write(writer, self.version))
    }

    fn booleans<'a>(&mut self, word: &str, parts: &Parts<'a, Boolean<'a>>) -> Result<(), Full> {
        self.word(word)?;
        write_all(self.writer, parts, |part, writer| part.write(writer, self.version))
    }

    fn numerics<'a>(&mut self, word: &str, parts: &Parts<'a, Numeric<'a>>) -> Result<(), Full> {
        self.word(word)?;
        write_all(self.writer, parts, |part, writer| part.write(writer, self.version))
    }
}

fn creature(reader: &mut Reader<'_>) -> Result<CreatureKind, Error> {
    let at = reader.at();
    CreatureKind::check(at, reader.u16()?)
}

/// Amounts of the seven materials.
pub(crate) fn materials(reader: &mut Reader<'_>) -> Result<[i32; 7], Error> {
    let mut amounts = [0; 7];
    for amount in &mut amounts {
        *amount = reader.i32()?;
    }
    Ok(amounts)
}

pub(crate) fn write_materials(amounts: &[i32; 7], writer: &mut Writer<'_>) -> Result<(), Full> {
    amounts.iter().try_for_each(|&amount| writer.i32(amount))
}

/// Who should have an artifact.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum ArtifactTarget {
    /// Any army of a player.
    Player(PlayerTarget),
    /// A side, or the hero with the event.
    Stack(Option<Side>),
}

/// Something that is true or false.
#[derive(Clone, Copy, Debug)]
pub enum Boolean<'a> {
    /// `true`, `false`
    Literal(bool),
    /// `var`: a variable.
    Variable(&'a [u8]),
    /// `not`
    Not(Parts<'a, Boolean<'a>>),
    /// `and`
    And(Parts<'a, Boolean<'a>>),
    /// `or`
    Or(Parts<'a, Boolean<'a>>),
    /// `==`
    Equal(Parts<'a, Numeric<'a>>),
    /// `>`
    Greater(Parts<'a, Numeric<'a>>),
    /// `>=`
    GreaterOrEqual(Parts<'a, Numeric<'a>>),
    /// `<`
    Less(Parts<'a, Numeric<'a>>),
    /// `<=`
    LessOrEqual(Parts<'a, Numeric<'a>>),
    /// `has_alignment`: an army has creatures of a kind of town, from 0 to 5.
    ArmyHasAlignment(Side, u8),
    /// `has_hero`: an army has the hero of this name.
    ArmyHasHero(Side, &'a [u8]),
    /// `give_skill?`: a hero can learn a skill with a mastery.
    CanLearn(HeroTarget, Skill, Mastery),
    /// `has_artifact`
    HasArtifact(ArtifactTarget, Artifact),
    /// `is_dead`: the hero of this name is dead. The name is never empty.
    IsDead(&'a [u8]),
    /// `is_imprisoned`: the hero of this name is a prisoner. The name is never empty.
    IsImprisoned(&'a [u8]),
    /// `is_alignment`: a player has a kind of town, from 0 to 5.
    PlayerIsAlignment(PlayerTarget, u8),
    /// `is_color`: a player has a colour, or is nobody.
    PlayerIsColour(PlayerTarget, Option<Colour>),
    /// `is_computer`
    PlayerIsComputer(PlayerTarget),
    /// `is_eliminated`
    PlayerIsEliminated(PlayerTarget),
    /// `is_human`
    PlayerIsHuman(PlayerTarget),
    /// `owns_hero`: a player has the hero of this name.
    OwnsHero(PlayerTarget, &'a [u8]),
    /// `owns_town`: a player has the town of this name.
    OwnsTown(PlayerTarget, &'a [u8]),
}

impl<'a> Boolean<'a> {
    /// Follows `0x00411800` and the `read_from_map` of each expression.
    pub(crate) fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        const WHAT: &str = "boolean";
        let inside = place.inside(reader)?;
        let word = Word::read(reader, WHAT)?;
        let player = |reader: &mut Reader<'a>| PlayerTarget::read(reader, place);
        let booleans = |reader: &mut Reader<'a>, count| Parts::read(reader, count, inside, Self::read);
        let numbers = |reader: &mut Reader<'a>| Parts::read(reader, 2, inside, Numeric::read);
        let hero_name = |reader: &mut Reader<'a>| match (reader.at(), reader.string16()?) {
            (at, b"") => Err(Error::from(Why::Word { at, what: "hero" })),
            (_, name) => Ok(name),
        };
        Ok(match word.get() {
            b"true" => Self::Literal(true),
            b"false" => Self::Literal(false),
            b"var" => Self::Variable(reader.string16()?),
            b"not" => Self::Not(booleans(reader, 1)?),
            b"and" => Self::And(booleans(reader, 2)?),
            b"or" => Self::Or(booleans(reader, 2)?),
            b"==" => Self::Equal(numbers(reader)?),
            b">" => Self::Greater(numbers(reader)?),
            b">=" => Self::GreaterOrEqual(numbers(reader)?),
            b"<" => Self::Less(numbers(reader)?),
            b"<=" => Self::LessOrEqual(numbers(reader)?),
            b"has_alignment" => Self::ArmyHasAlignment(Side::read(reader)?, below(reader, "a kind of town", 6)?),
            b"has_hero" => Self::ArmyHasHero(Side::read(reader)?, reader.string16()?),
            b"give_skill?" => {
                Self::CanLearn(HeroTarget::read(reader)?, Skill::read(reader, ())?, Mastery::read(reader, ())?)
            }
            b"has_artifact" => {
                let target = if flag(reader)? {
                    ArtifactTarget::Player(player(reader)?)
                } else {
                    ArtifactTarget::Stack(Side::stack(reader)?)
                };
                Self::HasArtifact(target, Artifact::read(reader, ())?)
            }
            b"is_dead" => Self::IsDead(hero_name(reader)?),
            b"is_imprisoned" => Self::IsImprisoned(hero_name(reader)?),
            b"is_alignment" => Self::PlayerIsAlignment(player(reader)?, below(reader, "a kind of town", 6)?),
            b"is_color" => Self::PlayerIsColour(player(reader)?, Colour::owner(reader)?),
            b"is_computer" => Self::PlayerIsComputer(player(reader)?),
            b"is_eliminated" => Self::PlayerIsEliminated(player(reader)?),
            b"is_human" => Self::PlayerIsHuman(player(reader)?),
            b"owns_hero" => Self::OwnsHero(player(reader)?, reader.string16()?),
            b"owns_town" => Self::OwnsTown(player(reader)?, reader.string16()?),
            _ => return Err(Why::Word { at: word.at, what: WHAT }.into()),
        })
    }

    fn write(&self, writer: &mut Writer<'_>, version: u16) -> Result<(), Full> {
        let mut out = Out { writer, version };
        match self {
            Self::Literal(value) => out.word(if *value { "true" } else { "false" }),
            Self::Variable(name) => out.text("var", name),
            Self::Not(part) => out.booleans("not", part),
            Self::And(parts) => out.booleans("and", parts),
            Self::Or(parts) => out.booleans("or", parts),
            Self::Equal(parts) => out.numerics("==", parts),
            Self::Greater(parts) => out.numerics(">", parts),
            Self::GreaterOrEqual(parts) => out.numerics(">=", parts),
            Self::Less(parts) => out.numerics("<", parts),
            Self::LessOrEqual(parts) => out.numerics("<=", parts),
            Self::ArmyHasAlignment(side, kind) => out.numbers("has_alignment", &[side.number(), *kind]),
            Self::ArmyHasHero(side, name) => {
                out.numbers("has_hero", &[side.number()])?;
                out.writer.string16(name)
            }
            Self::CanLearn(hero, skill, mastery) => {
                out.numbers("give_skill?", &[hero.number()])?;
                skill.write8(out.writer)?;
                mastery.write8(out.writer)
            }
            Self::HasArtifact(target, artifact) => {
                match *target {
                    ArtifactTarget::Player(player) => {
                        out.numbers("has_artifact", &[1])?;
                        player.write(out.writer, version)?;
                    }
                    ArtifactTarget::Stack(stack) => out.numbers("has_artifact", &[0, Side::stack_number(stack)])?,
                }
                artifact.write(out.writer)
            }
            Self::IsDead(name) => out.text("is_dead", name),
            Self::IsImprisoned(name) => out.text("is_imprisoned", name),
            Self::PlayerIsAlignment(player, kind) => {
                out.player("is_alignment", *player)?;
                out.writer.u8(*kind)
            }
            Self::PlayerIsColour(player, colour) => {
                out.player("is_color", *player)?;
                Colour::write_owner(*colour, out.writer)
            }
            Self::PlayerIsComputer(player) => out.player("is_computer", *player),
            Self::PlayerIsEliminated(player) => out.player("is_eliminated", *player),
            Self::PlayerIsHuman(player) => out.player("is_human", *player),
            Self::OwnsHero(player, name) => out.player_text("owns_hero", *player, name),
            Self::OwnsTown(player, name) => out.player_text("owns_town", *player, name),
        }
    }
}

/// A boolean with the version that its whole tree was written with, as quests have it.
#[derive(Clone, Copy, Debug)]
pub struct Condition<'a> {
    /// The version. The game takes any number.
    pub version: u16,
    /// What must be true.
    pub expression: Boolean<'a>,
}

impl<'a> Condition<'a> {
    pub(crate) fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let version = reader.u16()?;
        Ok(Self { version, expression: Boolean::read(reader, Place::top(version))? })
    }

    pub(crate) fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(self.version)?;
        self.expression.write(writer, self.version)
    }
}

/// A number.
#[derive(Clone, Copy, Debug)]
pub enum Numeric<'a> {
    /// `lit`: this number.
    Literal(i32),
    /// `var`: a variable.
    Variable(&'a [u8]),
    /// `neg`: the other sign by its name, but the game gives 1 for 0 and 0 for all others (`0x0081fc20`).
    Negative(Parts<'a, Numeric<'a>>),
    /// `+`
    Sum(Parts<'a, Numeric<'a>>),
    /// `-`
    Difference(Parts<'a, Numeric<'a>>),
    /// `*`
    Product(Parts<'a, Numeric<'a>>),
    /// `/`. The game gives the second number, or 1 if the quotient is 0 (`0x0081fbe0`).
    Quotient(Parts<'a, Numeric<'a>>),
    /// `%`. The game gives the second number, or 1 if the remainder is 0 (`0x0081fc00`).
    Remainder(Parts<'a, Numeric<'a>>),
    /// `rand`: any number from the first to the second; the first is not below 0, the second not below the first.
    Random(i32, i32),
    /// `day`
    Day,
    /// `dow`: day of the week.
    DayOfWeek,
    /// `week`
    Week,
    /// `wom`: week of the month.
    WeekOfMonth,
    /// `month`
    Month,
    /// `creatures`: how many creatures of a kind an army has.
    Creatures(Side, CreatureKind),
    /// `total_creatures`: how many creatures an army has.
    AllCreatures(Side),
    /// `total_heroes`: how many heroes an army has.
    AllHeroes(Side),
    /// `exp_level`: level of a hero.
    Level(HeroTarget),
    /// `mastery`: how well a hero knows a skill.
    Mastery(HeroTarget, Skill),
    /// `materials`: how much a player has of one of the seven materials.
    Materials(PlayerTarget, u8),
    /// `player`: number of a player by its name, but the game gives 0 for everybody.
    Player(PlayerTarget),
}

impl<'a> Numeric<'a> {
    /// Follows `t_abstract_script_numeric_expression::reconstruct_from_map` at `0x00411230` and the `read_from_map` of
    /// each expression.
    pub(crate) fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        const WHAT: &str = "number";
        let inside = place.inside(reader)?;
        let word = Word::read(reader, WHAT)?;
        let player = |reader: &mut Reader<'a>| PlayerTarget::read(reader, place);
        let parts = |reader: &mut Reader<'a>, count| Parts::read(reader, count, inside, Self::read);
        Ok(match word.get() {
            b"lit" => Self::Literal(reader.i32()?),
            b"var" => Self::Variable(reader.string16()?),
            b"neg" => Self::Negative(parts(reader, 1)?),
            b"+" => Self::Sum(parts(reader, 2)?),
            b"-" => Self::Difference(parts(reader, 2)?),
            b"*" => Self::Product(parts(reader, 2)?),
            b"/" => Self::Quotient(parts(reader, 2)?),
            b"%" => Self::Remainder(parts(reader, 2)?),
            b"rand" => {
                let at = reader.at();
                let (first, last) = (reader.i32()?, reader.i32()?);
                if first < 0 || last < first {
                    return Err(Why::Value { at, what: "the first of random numbers", found: first.into() }.into());
                }
                Self::Random(first, last)
            }
            b"day" => Self::Day,
            b"dow" => Self::DayOfWeek,
            b"week" => Self::Week,
            b"wom" => Self::WeekOfMonth,
            b"month" => Self::Month,
            b"creatures" => Self::Creatures(Side::read(reader)?, creature(reader)?),
            b"total_creatures" => Self::AllCreatures(Side::read(reader)?),
            b"total_heroes" => Self::AllHeroes(Side::read(reader)?),
            b"exp_level" => Self::Level(HeroTarget::read(reader)?),
            b"mastery" => Self::Mastery(HeroTarget::read(reader)?, Skill::read(reader, ())?),
            b"materials" => Self::Materials(player(reader)?, below(reader, "a material", 7)?),
            b"player" => Self::Player(player(reader)?),
            _ => return Err(Why::Word { at: word.at, what: WHAT }.into()),
        })
    }

    fn write(&self, writer: &mut Writer<'_>, version: u16) -> Result<(), Full> {
        let mut out = Out { writer, version };
        match self {
            Self::Literal(number) => {
                out.word("lit")?;
                out.writer.i32(*number)
            }
            Self::Variable(name) => out.text("var", name),
            Self::Negative(part) => out.numerics("neg", part),
            Self::Sum(parts) => out.numerics("+", parts),
            Self::Difference(parts) => out.numerics("-", parts),
            Self::Product(parts) => out.numerics("*", parts),
            Self::Quotient(parts) => out.numerics("/", parts),
            Self::Remainder(parts) => out.numerics("%", parts),
            Self::Random(first, last) => {
                out.word("rand")?;
                out.writer.i32(*first)?;
                out.writer.i32(*last)
            }
            Self::Day => out.word("day"),
            Self::DayOfWeek => out.word("dow"),
            Self::Week => out.word("week"),
            Self::WeekOfMonth => out.word("wom"),
            Self::Month => out.word("month"),
            Self::Creatures(side, kind) => {
                out.numbers("creatures", &[side.number()])?;
                kind.write16(out.writer)
            }
            Self::AllCreatures(side) => out.numbers("total_creatures", &[side.number()]),
            Self::AllHeroes(side) => out.numbers("total_heroes", &[side.number()]),
            Self::Level(hero) => out.numbers("exp_level", &[hero.number()]),
            Self::Mastery(hero, skill) => {
                out.numbers("mastery", &[hero.number()])?;
                skill.write8(out.writer)
            }
            Self::Materials(player, material) => {
                out.player("materials", *player)?;
                out.writer.u8(*material)
            }
            Self::Player(player) => out.player("player", *player),
        }
    }
}
