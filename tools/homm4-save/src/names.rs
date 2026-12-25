//! Numbers that name something: a row of a table of the game, or one of a few states.

use core::fmt::Display;

use homm4_map::{ArtifactKind, Colour, CreatureKind, Mastery, Skill, Spell};

/// A number below an end, with a word for each.
pub trait Key: Copy + Display {
    /// What it names, for errors.
    const WHAT: &'static str;
    /// How many there are.
    const COUNT: u16;

    /// The one with a number, if there is one.
    fn new(number: u16) -> Option<Self>;

    /// Its number.
    fn number(self) -> u16;
}

macro_rules! of_the_map {
    ($($name:ident, $what:literal;)*) => {$(
        impl Key for $name {
            const WHAT: &'static str = $what;
            const COUNT: u16 = Self::COUNT;

            fn new(number: u16) -> Option<Self> {
                Self::new(number)
            }

            fn number(self) -> u16 {
                self.number()
            }
        }
    )*};
}

of_the_map! {
    ArtifactKind, "an artifact";
    Colour, "a colour";
    CreatureKind, "a creature";
    Mastery, "a mastery";
    Skill, "a skill";
    Spell, "a spell";
}

/// Makes a type for each table of words.
///
/// ```text
/// keys! {
///     /// The kind of a town.
///     TownKind, "a kind of town", homm4_map::words::TOWN_KINDS.words;
///     /// Whether a hero is a man or a woman.
///     Gender, "a gender", &["male", "female"];
/// }
/// ```
macro_rules! keys {
    ($($(#[$doc:meta])* $name:ident, $what:literal, $words:expr;)*) => {$(
        $(#[$doc])*
        #[derive(Clone, Copy, Debug, PartialEq, Eq, PartialOrd, Ord)]
        pub struct $name(u16);

        impl $name {
            const WORDS: &'static [&'static str] = $words;
        }

        impl $crate::Key for $name {
            const WHAT: &'static str = $what;
            #[allow(clippy::cast_possible_truncation)]
            const COUNT: u16 = Self::WORDS.len() as u16;

            fn new(number: u16) -> Option<Self> {
                (number < Self::COUNT).then_some(Self(number))
            }

            fn number(self) -> u16 {
                self.0
            }
        }

        impl core::fmt::Display for $name {
            fn fmt(&self, f: &mut core::fmt::Formatter<'_>) -> core::fmt::Result {
                f.write_str(Self::WORDS[usize::from(self.0)])
            }
        }
    )*};
}
pub(crate) use keys;

keys! {
    /// The kind of a town, and what a creature or a hero belongs to.
    TownKind, "a kind of town", homm4_map::words::TOWN_KINDS.words;
    /// A material.
    Material, "a material", homm4_map::words::MATERIALS.words;
    /// A building of a town.
    Building, "a building", homm4_map::words::BUILDINGS.words;
    /// The owner of an object: a colour, or nobody, which has a number of its own.
    Owner, "an owner", homm4_map::words::OWNERS.words;
}
