//! What a saved game says, one name and one value after the other.

use core::fmt::{self, Display};

use homm4_map::Quoted;

use crate::Package;

/// The name of a part inside the part around it.
#[derive(Clone, Copy)]
pub enum Name<'n> {
    /// A field of a record.
    Field(&'static str),
    /// Its place in a list, from 0.
    Number(usize),
    /// What tells it from others in the same list, wherever it stands: a colour, the number of an object.
    Label(&'n dyn Display),
}

/// How much a value says.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Sort {
    /// The game sets it.
    Set,
    /// The game writes what happened to be in its memory. Two games that are the same can differ here.
    Unset,
    /// The game sets it in some cases and leaves it in others, and the saved game does not say which one this is.
    Sometimes,
    /// A time of the clock of the computer.
    Clock,
}

/// Takes what a [`Part`](crate::Part) shows. Each part is opened, can have one value and further parts, and is closed.
pub trait View {
    /// A part with a name begins.
    fn open(&mut self, name: Name<'_>);

    /// The value of the part that was opened last.
    fn value(&mut self, sort: Sort, value: &dyn Display);

    /// Bytes that hold a whole part, for the part that was opened last.
    fn package(&mut self, package: &dyn Package);

    /// The part that was opened last ends.
    fn close(&mut self);
}

/// Shows one part inside another.
pub(crate) fn inside(view: &mut dyn View, name: Name<'_>, show: impl FnOnce(&mut dyn View)) {
    view.open(name);
    show(view);
    view.close();
}

/// What tells one item of a list from the others.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Label<'a> {
    /// A name.
    Text(&'a [u8]),
    /// The number that the game gives to an object for as long as it exists.
    Id(u32),
    /// The same with the word for its kind.
    Object(u32, &'a [u8]),
}

impl Display for Label<'_> {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::Text(text) => Quoted(text).fmt(f),
            Self::Id(id) => write!(f, "#{id}"),
            Self::Object(id, kind) => write!(f, "#{id} {}", kind.escape_ascii()),
        }
    }
}
