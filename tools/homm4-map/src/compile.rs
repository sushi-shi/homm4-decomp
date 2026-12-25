//! Turns the text form of an event or a quest into its bytes, the other way round from the `print` module, which
//! describes the form.
//!
//! The text is read once. The bytes come out in the order of the text but for three things: the number of actions is
//! known behind the last one, an operator stands in front of its two parts, and the message and the schedule of an
//! event lie behind its script.

use crate::object::QuestPart;
use crate::print::{is_letter, Level, VERSION};
use crate::source::Source;
use crate::words::{self, Words};
use crate::{ArtifactKind, GlobalPlaced, Players, Spell, DEPTH};

/// Why a text cannot be turned into bytes.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Mistake {
    /// Offset in the text.
    pub at: usize,
    /// What should be there.
    pub expected: &'static str,
}

impl core::fmt::Display for Mistake {
    fn fmt(&self, f: &mut core::fmt::Formatter<'_>) -> core::fmt::Result {
        write!(f, "{} expected at {}", self.expected, self.at)
    }
}

impl core::error::Error for Mistake {}

impl Source<'_> {
    /// Turns the text of an event or a quest into bytes that can stand in the place of this one, and says how many they
    /// are. Ten times as much room as the text and 100 bytes more are always enough.
    ///
    /// Whether the game accepts the bytes is for the reader of the map to say.
    ///
    /// # Errors
    /// When the text is not one for an event or a quest of this sort, or there is not enough room.
    pub fn compile(&self, text: &str, room: &mut [u8]) -> Result<usize, Mistake> {
        let mut compiler =
            Compiler { text: Text { text, at: 0 }, out: Writer { room, at: 0 }, version: VERSION, depth: 0 };
        compiler.source(self)?;
        match compiler.text.token()? {
            (Token::End, _) => Ok(compiler.out.at),
            _ => Err(compiler.text.expected("the end")),
        }
    }
}

/// A place in a text.
#[derive(Clone, Copy)]
struct Text<'t> {
    text: &'t str,
    at: usize,
}

#[derive(Clone, Copy, PartialEq, Eq)]
enum Token<'t> {
    End,
    /// Letters; the game has a word with a question mark behind them.
    Word(&'t str),
    /// Digits.
    Number(&'t str),
    /// What stands between quotation marks.
    Quoted(&'t str),
    /// Anything else; `$` is in front of the name of a variable.
    Sign(&'t str),
}

impl<'t> Text<'t> {
    const fn expected(&self, expected: &'static str) -> Mistake {
        Mistake { at: self.at, expected }
    }

    /// Goes on to the next token. `#` begins a comment that ends with the line.
    fn skip_blanks(&mut self) {
        loop {
            let rest = &self.text[self.at..];
            let blanks = rest.len() - rest.trim_start().len();
            let comment = rest[blanks..].strip_prefix('#').map_or(0, |rest| 1 + rest.find('\n').unwrap_or(rest.len()));
            self.at += blanks + comment;
            if comment == 0 {
                return;
            }
        }
    }

    /// The token here and where it ends.
    fn token(&mut self) -> Result<(Token<'t>, usize), Mistake> {
        self.skip_blanks();
        let rest = &self.text[self.at..];
        let letters = rest.bytes().take_while(|&letter| is_letter(letter)).count();
        let (token, length) = match rest.as_bytes() {
            [] => (Token::End, 0),
            [b'0'..=b'9', ..] => (Token::Number(&rest[..letters]), letters),
            [b'"', ..] => {
                let end = Self::end_of_quoted(rest).ok_or(self.expected("a second quotation mark in the line"))?;
                (Token::Quoted(&rest[1..end]), end + 1)
            }
            [b'=' | b'<' | b'>', b'=', ..] => (Token::Sign(&rest[..2]), 2),
            bytes if letters != 0 => {
                let length = letters + usize::from(bytes.get(letters) == Some(&b'?'));
                (Token::Word(&rest[..length]), length)
            }
            _ => {
                let length = rest.chars().next().map_or(0, char::len_utf8);
                (Token::Sign(&rest[..length]), length)
            }
        };
        Ok((token, self.at + length))
    }

    /// Where the second quotation mark stands; one behind a `\` is not meant.
    fn end_of_quoted(rest: &str) -> Option<usize> {
        let mut bytes = rest.bytes().enumerate().skip(1);
        loop {
            match bytes.next()? {
                (end, b'"') => return Some(end),
                (_, b'\n') => return None,
                (_, b'\\') => drop(bytes.next()),
                _ => {}
            }
        }
    }

    /// Goes behind a token if it is the one here.
    fn accept(&mut self, wanted: Token<'_>) -> Result<bool, Mistake> {
        let (token, end) = self.token()?;
        let found = token == wanted;
        if found {
            self.at = end;
        }
        Ok(found)
    }

    fn sign(&mut self, sign: &'static str) -> Result<(), Mistake> {
        if self.accept(Token::Sign(sign))? {
            Ok(())
        } else {
            Err(self.expected(sign))
        }
    }

    fn word(&mut self, word: &'static str) -> Result<(), Mistake> {
        if self.accept(Token::Word(word))? {
            Ok(())
        } else {
            Err(self.expected(word))
        }
    }

    /// Goes behind a word if the list has it, and gives its number.
    fn one_of(&mut self, words: Words) -> Result<Option<u8>, Mistake> {
        let (Token::Word(word), end) = self.token()? else { return Ok(None) };
        let number = words.number(word);
        if number.is_some() {
            self.at = end;
        }
        Ok(number)
    }

    fn quoted(&mut self) -> Result<Quoted<'t>, Mistake> {
        match self.token()? {
            (Token::Quoted(text), end) => {
                let quoted = Quoted { at: self.at + 1, text };
                self.at = end;
                Ok(quoted)
            }
            _ => Err(self.expected("a text")),
        }
    }

    /// A number that is not too great for its place.
    fn number<T: TryFrom<i64>>(&mut self) -> Result<T, Mistake> {
        let start = *self;
        let sign = if self.accept(Token::Sign("-"))? { -1 } else { 1 };
        let (token, end) = self.token()?;
        self.at = end;
        let number: Option<i64> = if let Token::Number(digits) = token { digits.parse().ok() } else { None };
        number.and_then(|number| T::try_from(sign * number).ok()).ok_or(start.expected("a number that has room here"))
    }
}

/// What stands between two quotation marks.
#[derive(Clone, Copy)]
struct Quoted<'t> {
    at: usize,
    text: &'t str,
}

impl Quoted<'_> {
    const EMPTY: Self = Self { at: 0, text: "" };
}

/// A slice that is filled from its start.
struct Writer<'b> {
    room: &'b mut [u8],
    at: usize,
}

/// There is not enough room.
struct Full;

impl From<Full> for Mistake {
    fn from(Full: Full) -> Self {
        Self { at: 0, expected: "more room for the bytes" }
    }
}

impl Writer<'_> {
    fn put(&mut self, bytes: &[u8]) -> Result<(), Full> {
        let end = self.at + bytes.len();
        self.room.get_mut(self.at..end).ok_or(Full)?.copy_from_slice(bytes);
        self.at = end;
        Ok(())
    }

    /// Moves what was written from `at` on, and puts a word in front of it.
    fn insert(&mut self, at: usize, word: &str) -> Result<(), Full> {
        let (length, end) = (word.len() + 2, self.at);
        if end + length > self.room.len() {
            return Err(Full);
        }
        self.room.copy_within(at..end, at + length);
        self.at = at;
        self.word(word)?;
        self.at = end + length;
        Ok(())
    }

    /// A word of the game, which are all short.
    fn word(&mut self, word: &str) -> Result<(), Full> {
        self.put(&u16::try_from(word.len()).map_err(|_| Full)?.to_le_bytes())?;
        self.put(word.as_bytes())
    }
}

/// What an expression gives.
#[derive(Clone, Copy, PartialEq, Eq)]
enum Sort {
    Boolean,
    Number,
    /// A variable: the bytes do not say which it is.
    Either,
}

/// An argument of a word of the game, and with it how the bytes have it.
#[derive(Clone, Copy)]
enum Argument {
    /// A word of a list, in one byte.
    Byte(Words),
    /// The same in two bytes.
    Short(Words),
    /// A player, with the number of the version.
    Player,
    /// A number of one byte.
    U8,
    /// Of two bytes.
    U16,
    /// Of four bytes.
    U32,
    /// Of four bytes, with a sign.
    I32,
    /// A text.
    Text,
    /// The name of a variable.
    Variable,
    /// Amounts of the seven materials.
    Materials,
    /// An artifact.
    Artifact,
    /// All further arguments, with their number.
    Artifacts,
    /// Up to seven further arguments, for the places of an army.
    Stacks,
    /// A player or a stack.
    Holder,
    /// Something that is true or false.
    Boolean,
    /// A number to be worked out.
    Number,
}

/// A word of the game with its arguments in the order of the file, which is that of the text form too.
type Call = (&'static str, &'static [Argument]);

use Argument as A;

const ARMY: Argument = A::Byte(words::ARMIES);
const HERO: Argument = A::Byte(words::HEROES);
const STACK: Argument = A::Byte(words::STACKS);
const OWNER: Argument = A::Byte(words::OWNERS);
const CREATURE: Argument = A::Short(words::CREATURES);
const SKILL: Argument = A::Byte(words::SKILLS);
const MASTERY: Argument = A::Byte(words::MASTERIES);
const TOWN_KIND: Argument = A::Byte(words::TOWN_KINDS);
const DWELLING: Argument = A::Byte(words::DWELLINGS);
const DURATION: Argument = A::Byte(words::DURATIONS);

/// All actions but `seq`. More follows behind the arguments of `ask`, `combat`, `if` and `text`.
const ACTIONS: [Call; 53] = [
    ("ask", &[A::Text]),
    ("build", &[A::Byte(words::BUILDINGS)]),
    ("change_owner", &[OWNER]),
    ("clear_l_msg", &[A::Player]),
    ("clear_lc_text", &[A::Player]),
    ("clear_v_msg", &[A::Player]),
    ("clear_vc_text", &[A::Player]),
    ("combat", &[ARMY, A::Stacks]),
    ("dec_damage", &[HERO, A::U16, DURATION]),
    ("dec_luck", &[STACK, A::U8]),
    ("dec_mana", &[HERO, A::U16]),
    ("dec_max_hp", &[HERO, A::U16, DURATION]),
    ("dec_max_mana", &[HERO, A::U16, DURATION]),
    ("dec_morale", &[STACK, A::U8]),
    ("dec_pop", &[DWELLING, A::U16]),
    ("dec_speed", &[HERO, A::U16, DURATION]),
    ("detonate", &[A::Text]),
    ("disable_vc", &[A::Player]),
    ("enable_vc", &[A::Player]),
    ("give_artifact", &[STACK, A::Artifacts]),
    ("give_creature", &[ARMY, CREATURE, A::U16]),
    ("give_material", &[A::Player, A::Materials]),
    ("give_skill", &[HERO, SKILL, MASTERY]),
    ("give_spell", &[HERO, A::Short(words::SPELLS)]),
    ("gosub", &[A::Text]),
    ("if", &[A::Boolean]),
    ("inc_damage", &[HERO, A::U16, DURATION]),
    ("inc_exp", &[HERO, A::U32]),
    ("inc_level", &[HERO, A::U8]),
    ("inc_luck", &[STACK, A::U8]),
    ("inc_mana", &[HERO, A::U16]),
    ("inc_max_hp", &[HERO, A::U16, DURATION]),
    ("inc_max_mana", &[HERO, A::U16, DURATION]),
    ("inc_morale", &[STACK, A::U8]),
    ("inc_move", &[ARMY, A::U8]),
    ("inc_pop", &[DWELLING, A::U16]),
    ("inc_skill", &[HERO, A::U8, SKILL]),
    ("inc_speed", &[HERO, A::U16, DURATION]),
    ("lose", &[A::Player]),
    ("no_op", &[]),
    ("rem_artifact", &[STACK, A::Artifacts]),
    ("rem_event", &[]),
    ("rem_this", &[]),
    ("set_bool", &[A::Variable, A::Boolean]),
    ("set_l_msg", &[A::Player, A::Text]),
    ("set_lc_text", &[A::Player, A::Text]),
    ("set_num", &[A::Variable, A::Number]),
    ("set_v_msg", &[A::Player, A::Text]),
    ("set_vc_text", &[A::Player, A::Text]),
    ("take_creature", &[ARMY, CREATURE, A::U16]),
    ("take_material", &[A::Player, A::Materials]),
    ("text", &[A::Text]),
    ("win", &[A::Player]),
];

/// What is true or false; without `var` and the operators.
const BOOLEANS: [Call; 15] = [
    ("false", &[]),
    ("give_skill?", &[HERO, SKILL, MASTERY]),
    ("has_alignment", &[ARMY, TOWN_KIND]),
    ("has_artifact", &[A::Holder, A::Artifact]),
    ("has_hero", &[ARMY, A::Text]),
    ("is_alignment", &[A::Player, TOWN_KIND]),
    ("is_color", &[A::Player, OWNER]),
    ("is_computer", &[A::Player]),
    ("is_dead", &[A::Text]),
    ("is_eliminated", &[A::Player]),
    ("is_human", &[A::Player]),
    ("is_imprisoned", &[A::Text]),
    ("owns_hero", &[A::Player, A::Text]),
    ("owns_town", &[A::Player, A::Text]),
    ("true", &[]),
];

/// Numbers; without `lit`, `var` and the operators.
const NUMBERS: [Call; 14] = [
    ("creatures", &[ARMY, CREATURE]),
    ("day", &[]),
    ("dow", &[]),
    ("exp_level", &[HERO]),
    ("mastery", &[HERO, SKILL]),
    ("materials", &[A::Player, A::Byte(words::MATERIALS)]),
    ("month", &[]),
    ("neg", &[A::Number]),
    ("player", &[A::Player]),
    ("rand", &[A::I32, A::I32]),
    ("total_creatures", &[ARMY]),
    ("total_heroes", &[ARMY]),
    ("week", &[]),
    ("wom", &[]),
];

/// An operator between two parts.
struct Operator {
    word: &'static str,
    level: Level,
    takes: Sort,
    gives: Sort,
}

const OPERATORS: [Operator; 12] = {
    const fn operator(word: &'static str, level: Level) -> Operator {
        let (takes, gives) = match level {
            Level::Or | Level::And => (Sort::Boolean, Sort::Boolean),
            Level::Comparison => (Sort::Number, Sort::Boolean),
            Level::Sum | Level::Product | Level::Single => (Sort::Number, Sort::Number),
        };
        Operator { word, level, takes, gives }
    }
    [
        operator("or", Level::Or),
        operator("and", Level::And),
        operator("==", Level::Comparison),
        operator(">", Level::Comparison),
        operator(">=", Level::Comparison),
        operator("<", Level::Comparison),
        operator("<=", Level::Comparison),
        operator("+", Level::Sum),
        operator("-", Level::Sum),
        operator("*", Level::Product),
        operator("/", Level::Product),
        operator("%", Level::Product),
    ]
};

struct Compiler<'t, 'b> {
    text: Text<'t>,
    out: Writer<'b>,
    /// The version of the script that is read.
    version: u16,
    /// How many parts of a script the one that is read lies in.
    depth: u8,
}

impl<'t> Compiler<'t, '_> {
    fn source(&mut self, source: &Source<'_>) -> Result<(), Mistake> {
        match source {
            Source::BuiltIn(which, ..) => {
                self.text.word(which.word())?;
                let owners = self.players()?;
                self.discrete(0)?;
                self.put(&owners.bytes())
            }
            Source::Timed(..) => {
                let name = self.head("timed")?;
                self.text.word("day")?;
                let day: u16 = self.text.number()?;
                let every: u16 = if self.text.accept(Token::Word("every"))? { self.text.number()? } else { 0 };
                let players = self.players()?;
                self.discrete(0)?;
                self.string(name)?;
                self.put(&day.to_le_bytes())?;
                self.put(&every.to_le_bytes())?;
                self.put(&players.bytes())
            }
            Source::Triggerable(_, players) => {
                let name = self.head("triggerable")?;
                let players = players.map(|_| self.players()).transpose()?;
                self.discrete(0)?;
                self.string(name)?;
                players.map_or(Ok(()), |players| self.put(&players.bytes()))
            }
            Source::Continuous(_, owned) => {
                let name = self.head("continuous")?;
                let owned = match owned {
                    Some(_) => Some((self.text.accept(Token::Word("own_turn"))?, self.players()?)),
                    None => None,
                };
                self.put(&[0; 2])?;
                self.script()?;
                self.string(name)?;
                let Some((own_turn, owners)) = owned else { return Ok(()) };
                self.put(&[own_turn.into()])?;
                self.put(&owners.bytes())
            }
            Source::Placed(GlobalPlaced { players, .. }) => {
                let name = self.head("placed")?;
                let players = players.map(|_| self.players()).transpose()?;
                self.discrete(players.is_some().into())?;
                players.map_or(Ok(()), |players| self.put(&players.bytes()))?;
                self.string(name)
            }
            Source::Quest(quest) => {
                let name = self.head("quest")?;
                self.string(name)?;
                quest.parts().try_for_each(|(word, part)| {
                    self.text.word(word)?;
                    match part {
                        QuestPart::Text(_) => {
                            let text = self.text.quoted()?;
                            self.string(text)
                        }
                        QuestPart::Script(_) => self.script(),
                        QuestPart::Condition(_) => {
                            self.version()?;
                            self.expression(Level::Or, Sort::Boolean)
                        }
                    }
                })
            }
        }
    }

    /// The sort of an event or quest and its name.
    fn head(&mut self, word: &'static str) -> Result<Quoted<'t>, Mistake> {
        self.text.word(word)?;
        self.text.quoted()
    }

    fn players(&mut self) -> Result<Players, Mistake> {
        self.text.word("for")?;
        let mut colours = 0;
        if self.text.accept(Token::Word(words::EVERYBODY))? {
            colours = 0x7f;
        } else if !self.text.accept(Token::Word(words::NONE))? {
            while let Some(colour) = self.text.one_of(words::OWNERS)? {
                colours |= 1 << colour;
            }
            if colours == 0 {
                return Err(self.text.expected("a colour"));
            }
        }
        Ok(Players::new(colours, self.text.one_of(words::MINDS)?.unwrap_or(3)))
    }

    /// The version of an event, its script, its message and its gifts.
    fn discrete(&mut self, version: u16) -> Result<(), Mistake> {
        let message = if self.text.accept(Token::Word("message"))? { self.text.quoted()? } else { Quoted::EMPTY };
        let gifts = if self.text.accept(Token::Word("gives"))? { self.materials()? } else { [[0; 4]; 7] };
        self.put(&version.to_le_bytes())?;
        self.script()?;
        self.string(message)?;
        self.put(gifts.as_flattened())
    }

    fn script(&mut self) -> Result<(), Mistake> {
        self.version()?;
        self.action()
    }

    fn version(&mut self) -> Result<(), Mistake> {
        self.version = if self.text.accept(Token::Word("version"))? { self.text.number()? } else { VERSION };
        self.put(&self.version.to_le_bytes())
    }

    /// Reads a part of a script that lies in another one. The reader of maps has the same limit.
    fn inside<T>(&mut self, read: impl FnOnce(&mut Self) -> Result<T, Mistake>) -> Result<T, Mistake> {
        if self.depth == DEPTH {
            return Err(self.text.expected("no further part inside this one"));
        }
        self.depth += 1;
        let result = read(self);
        self.depth -= 1;
        result
    }

    fn action(&mut self) -> Result<(), Mistake> {
        self.inside(|compiler| {
            if compiler.text.accept(Token::Sign("{"))? {
                compiler.word("seq")?;
                return compiler.actions();
            }
            let Some((word, arguments)) = compiler.call(&ACTIONS)? else {
                return Err(compiler.text.expected("an action"));
            };
            compiler.word(word)?;
            compiler.arguments(arguments)?;
            match word {
                "ask" | "combat" | "if" => {
                    compiler.action()?;
                    if compiler.text.accept(Token::Word("else"))? {
                        return compiler.action();
                    }
                    compiler.word("seq")?;
                    compiler.put(&[0; 2])
                }
                "text" if compiler.version >= 1 => {
                    if !compiler.text.accept(Token::Word("with"))? {
                        return compiler.put(&[0; 2]);
                    }
                    compiler.text.sign("{")?;
                    compiler.actions()
                }
                _ => Ok(()),
            }
        })
    }

    /// Actions up to the `}` behind them, with their number in front.
    fn actions(&mut self) -> Result<(), Mistake> {
        self.counted(|compiler| {
            if compiler.text.accept(Token::Sign("}"))? {
                return Ok(false);
            }
            compiler.action().map(|()| true)
        })
    }

    /// Reads things as long as `read` finds one, and puts their number in front of them.
    fn counted(&mut self, mut read: impl FnMut(&mut Self) -> Result<bool, Mistake>) -> Result<(), Mistake> {
        let at = self.out.at;
        self.put(&[0; 2])?;
        let mut count: u16 = 0;
        while read(self)? {
            count = count.checked_add(1).ok_or(self.text.expected("no more of these"))?;
        }
        self.out.room[at..at + 2].copy_from_slice(&count.to_le_bytes());
        Ok(())
    }

    /// Goes behind the word here if the list has it.
    fn call(&mut self, calls: &[Call]) -> Result<Option<Call>, Mistake> {
        let (token, end) = self.text.token()?;
        let call = calls.iter().find(|(word, _)| token == Token::Word(word));
        if call.is_some() {
            self.text.at = end;
        }
        Ok(call.copied())
    }

    /// The arguments between parentheses. A word without arguments has no parentheses.
    fn arguments(&mut self, arguments: &[Argument]) -> Result<(), Mistake> {
        if arguments.is_empty() {
            return Ok(());
        }
        self.text.sign("(")?;
        for (number, &argument) in arguments.iter().enumerate() {
            match argument {
                Argument::Artifacts => self.counted(|compiler| {
                    let more = compiler.text.accept(Token::Sign(","))?;
                    if more {
                        compiler.artifact()?;
                    }
                    Ok(more)
                })?,
                Argument::Stacks => self.stacks()?,
                _ => {
                    if number != 0 {
                        self.text.sign(",")?;
                    }
                    self.argument(argument)?;
                }
            }
        }
        self.text.sign(")")
    }

    fn argument(&mut self, argument: Argument) -> Result<(), Mistake> {
        match argument {
            Argument::Byte(words) => {
                let number = self.one_of(words)?;
                self.put(&[number])
            }
            Argument::Short(words) => {
                let number = self.one_of(words)?;
                self.put(&[number, 0])
            }
            Argument::Player => self.player(),
            Argument::U8 => {
                let number: u8 = self.text.number()?;
                self.put(&[number])
            }
            Argument::U16 => {
                let number: u16 = self.text.number()?;
                self.put(&number.to_le_bytes())
            }
            Argument::U32 => {
                let number: u32 = self.text.number()?;
                self.put(&number.to_le_bytes())
            }
            Argument::I32 => {
                let number: i32 = self.text.number()?;
                self.put(&number.to_le_bytes())
            }
            Argument::Text => {
                let text = self.text.quoted()?;
                self.string(text)
            }
            Argument::Variable => {
                self.text.sign("$")?;
                self.variable()
            }
            Argument::Materials => {
                let amounts = self.materials()?;
                self.put(amounts.as_flattened())
            }
            Argument::Artifact => self.artifact(),
            Argument::Holder => {
                if let Some(stack) = self.text.one_of(words::STACKS)? {
                    return self.put(&[0, stack]);
                }
                self.put(&[1])?;
                self.player()
            }
            Argument::Boolean => self.expression(Level::Or, Sort::Boolean),
            Argument::Number => self.expression(Level::Or, Sort::Number),
            Argument::Artifacts | Argument::Stacks => Ok(()),
        }
    }

    /// Before version 2 there is no number for the player whose turn it is, and the others after it are one lower.
    fn player(&mut self) -> Result<(), Mistake> {
        let start = self.text;
        let number = match (self.one_of(words::PLAYERS)?, self.version) {
            (number, 2..) => number,
            (0, _) => 0,
            (1, _) => return Err(start.expected("a player that this version has")),
            (number, _) => number - 1,
        };
        self.put(&[number])
    }

    fn artifact(&mut self) -> Result<(), Mistake> {
        if self.text.accept(Token::Word(words::NONE))? {
            return self.put(&ArtifactKind::COUNT.to_le_bytes());
        }
        let number = self.one_of(words::ARTIFACTS)?;
        self.put(&[number, 0])?;
        if self.text.accept(Token::Sign("("))? {
            if self.text.accept(Token::Word(words::NONE))? {
                self.put(&Spell::COUNT.to_le_bytes())?;
            } else {
                self.argument(Argument::Short(words::SPELLS))?;
            }
            self.text.sign(")")?;
        }
        Ok(())
    }

    /// The places of an army that fights in a script.
    fn stacks(&mut self) -> Result<(), Mistake> {
        self.put(&[0; 2])?;
        for _ in 0..7 {
            if !self.text.accept(Token::Sign(","))? || self.text.accept(Token::Word(words::NONE))? {
                self.put(&[0xff])?;
                continue;
            }
            // Creatures of version 1, their kind, their number, and nothing in the backpack.
            self.put(&[0, 1, 0])?;
            self.argument(Argument::Short(words::CREATURES))?;
            let count: i16 = self.text.number()?;
            self.put(&count.to_le_bytes())?;
            self.put(&[0; 2])?;
        }
        Ok(())
    }

    /// Amounts of materials as the file has them. Those that are not named are 0.
    fn materials(&mut self) -> Result<[[u8; 4]; 7], Mistake> {
        let mut amounts = [[0; 4]; 7];
        while let Some(material) = self.text.one_of(words::MATERIALS)? {
            let amount: i32 = self.text.number()?;
            amounts[usize::from(material)] = amount.to_le_bytes();
        }
        Ok(amounts)
    }

    /// An expression whose operators all are of this level or a stronger one.
    fn expression(&mut self, level: Level, wanted: Sort) -> Result<(), Mistake> {
        let start = self.text;
        let found = self.operators(level)?;
        wanted.check(found, start)
    }

    fn operators(&mut self, least: Level) -> Result<Sort, Mistake> {
        let (start, at) = (self.text, self.out.at);
        let mut left = self.operand()?;
        loop {
            let (token, end) = self.text.token()?;
            let operator = OPERATORS.iter().find(|operator| match token {
                Token::Word(word) | Token::Sign(word) => operator.word == word && operator.level >= least,
                _ => false,
            });
            let Some(&Operator { word, level, takes, gives }) = operator else { return Ok(left) };
            takes.check(left, start)?;
            self.text.at = end;
            self.out.insert(at, word)?;
            let [_, behind] = level.sides();
            self.expression(behind, takes)?;
            left = gives;
        }
    }

    /// A part of an expression without operators, or with parentheses around them.
    fn operand(&mut self) -> Result<Sort, Mistake> {
        self.inside(|compiler| {
            let (token, end) = compiler.text.token()?;
            match token {
                Token::Sign("(") => {
                    compiler.text.at = end;
                    let sort = compiler.operators(Level::Or)?;
                    compiler.text.sign(")")?;
                    Ok(sort)
                }
                Token::Sign("$") => {
                    compiler.text.at = end;
                    compiler.word("var")?;
                    compiler.variable()?;
                    Ok(Sort::Either)
                }
                Token::Sign("-") | Token::Number(_) => {
                    compiler.word("lit")?;
                    compiler.argument(Argument::I32)?;
                    Ok(Sort::Number)
                }
                Token::Word("not") => {
                    compiler.text.at = end;
                    compiler.word("not")?;
                    let start = compiler.text;
                    let sort = compiler.operand()?;
                    Sort::Boolean.check(sort, start)?;
                    Ok(Sort::Boolean)
                }
                _ => {
                    let (call, sort) = match compiler.call(&BOOLEANS)? {
                        Some(call) => (Some(call), Sort::Boolean),
                        None => (compiler.call(&NUMBERS)?, Sort::Number),
                    };
                    let Some((word, arguments)) = call else {
                        return Err(compiler.text.expected("something that is true or false, or a number"));
                    };
                    compiler.word(word)?;
                    compiler.arguments(arguments)?;
                    Ok(sort)
                }
            }
        })
    }

    /// The name of a variable, which stands behind a `$`.
    fn variable(&mut self) -> Result<(), Mistake> {
        match self.text.token()? {
            (Token::Word(name) | Token::Number(name), end) => {
                self.text.at = end;
                self.word(name)
            }
            _ => {
                let name = self.text.quoted()?;
                self.string(name)
            }
        }
    }

    fn one_of(&mut self, words: Words) -> Result<u8, Mistake> {
        self.text.one_of(words)?.ok_or(self.text.expected(words.what))
    }

    /// A text with its length in front.
    fn string(&mut self, Quoted { at, text }: Quoted<'_>) -> Result<(), Mistake> {
        let start = self.out.at;
        self.put(&[0; 2])?;
        let mut rest = text;
        while !rest.is_empty() {
            let here = |expected| Mistake { at: at + text.len() - rest.len(), expected };
            let (byte, length) = match *rest.as_bytes() {
                [b'\\', b'n', ..] => (b'\n', 2),
                [b'\\', b'r', ..] => (b'\r', 2),
                [b'\\', byte @ (b'"' | b'\\'), ..] => (byte, 2),
                [b'\\', b'x', ..] => {
                    let byte = rest.get(2..4).and_then(|digits| u8::from_str_radix(digits, 16).ok());
                    (byte.ok_or(here("two digits"))?, 4)
                }
                [byte @ b' '..=b'~', ..] if byte != b'\\' => (byte, 1),
                _ => return Err(here("a plain character, or \\x and its number")),
            };
            self.put(&[byte])?;
            rest = &rest[length..];
        }
        let length = u16::try_from(self.out.at - start - 2).map_err(|_| Mistake { at, expected: "a shorter text" })?;
        self.out.room[start..start + 2].copy_from_slice(&length.to_le_bytes());
        Ok(())
    }

    fn word(&mut self, word: &str) -> Result<(), Mistake> {
        Ok(self.out.word(word)?)
    }

    fn put(&mut self, bytes: &[u8]) -> Result<(), Mistake> {
        Ok(self.out.put(bytes)?)
    }
}

impl Sort {
    /// Whether an expression that begins at `start` is of this sort.
    const fn check(self, found: Self, start: Text<'_>) -> Result<(), Mistake> {
        match (self, found) {
            (Self::Boolean, Self::Number) => Err(start.expected("something that is true or false")),
            (Self::Number, Self::Boolean) => Err(start.expected("a number")),
            _ => Ok(()),
        }
    }
}
