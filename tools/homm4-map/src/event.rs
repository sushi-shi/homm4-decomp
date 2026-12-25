//! Events: scripts, and when and for whom they happen.
//!
//! ```text
//! script       version(2)  action
//! discrete     script  text  materials(7 x 4)
//! timed        discrete  name  day(2)  every(2)
//! triggerable  discrete  name
//! continuous   script  name
//! ```
//!
//! An event of the whole map or of one object has a version(2) in front that must be 0, and behind it two bytes with
//! the players it is for: one bit for each colour, and one each for humans and computers.

use homm4_read::{Full, Reader, Writer};

use crate::script::{materials, write_materials, Place};
use crate::{counted, flag, version16, write_all, write_counted, Action, Colour, Error, Items};

/// An action with the version that its whole tree was written with.
///
/// Follows `t_script_event::read_from_map` at `0x00827ef0`.
#[derive(Clone, Copy, Debug)]
pub struct Script<'a> {
    /// The version. The game takes any number.
    pub version: u16,
    /// What happens.
    pub action: Action<'a>,
}

impl<'a> Script<'a> {
    pub(crate) fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let version = reader.u16()?;
        Ok(Self { version, action: Action::read(reader, Place::top(version))? })
    }

    pub(crate) fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(self.version)?;
        self.action.write(writer, self.version)
    }
}

/// An event that happens at one moment.
///
/// Follows `t_discrete_event::read_from_map` at `0x00705e20`; `execute_effects` at `0x00705ca0` uses text and materials.
#[derive(Clone, Copy, Debug)]
pub struct Discrete<'a> {
    /// What happens.
    pub script: Script<'a>,
    /// Shown to a human together with the materials, unless it is empty.
    pub text: &'a [u8],
    /// What the player gets of each of the seven materials.
    pub materials: [i32; 7],
}

impl<'a> Discrete<'a> {
    fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        Ok(Self { script: Script::read(reader)?, text: reader.string16()?, materials: materials(reader)? })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.script.write(writer)?;
        writer.string16(self.text)?;
        write_materials(&self.materials, writer)
    }

    /// Whether nothing happens.
    pub(crate) fn is_blank(&self) -> bool {
        let Self { script, text, materials } = self;
        matches!(script.action, Action::Sequence(actions) if actions.is_empty())
            && text.is_empty()
            && *materials == [0; 7]
    }
}

/// An event of the calendar.
///
/// Follows `t_timed_event::read_from_map` at `0x0088c700` and `is_active_on_day` at `0x0088c630`.
#[derive(Clone, Copy, Debug)]
pub struct Timed<'a> {
    /// The event.
    pub event: Discrete<'a>,
    /// The name it has in the campaign editor. The game reads it and throws it away.
    pub name: &'a [u8],
    /// The day it happens for the first time; the first day of a game is 1.
    pub day: u16,
    /// It happens again after so many days; 0 for never.
    pub every: u16,
}

impl<'a> Timed<'a> {
    fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let event = Discrete::read(reader)?;
        Ok(Self { event, name: reader.string16()?, day: reader.u16()?, every: reader.u16()? })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.event.write(writer)?;
        writer.string16(self.name)?;
        writer.u16(self.day)?;
        writer.u16(self.every)
    }
}

/// An event that a script calls by its name.
///
/// Follows `t_triggerable_event::read_from_map` at `0x008c8db0`.
#[derive(Clone, Copy, Debug)]
pub struct Triggerable<'a> {
    /// The event.
    pub event: Discrete<'a>,
    /// The name.
    pub name: &'a [u8],
}

impl<'a> Triggerable<'a> {
    fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        Ok(Self { event: Discrete::read(reader)?, name: reader.string16()? })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.event.write(writer)?;
        writer.string16(self.name)
    }
}

/// An event that is tried again and again, so its script begins with a condition.
///
/// Follows `t_continuous_event::read_from_map` at `0x0063bda0`.
#[derive(Clone, Copy, Debug)]
pub struct Continuous<'a> {
    /// What happens.
    pub script: Script<'a>,
    /// The name it has in the campaign editor. The game keeps it and has no use for it.
    pub name: &'a [u8],
}

impl<'a> Continuous<'a> {
    fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        Ok(Self { script: Script::read(reader)?, name: reader.string16()? })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.script.write(writer)?;
        writer.string16(self.name)
    }
}

/// Which players an event is for; `t_ownable_event::ownership_test` at `0x007d2d70`.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Players {
    colours: u8,
    minds: u8,
}

impl Players {
    /// Everybody on a map, as the game takes it where a file has no players.
    pub const ALL: Self = Self { colours: 0x3f, minds: 3 };

    fn read(reader: &mut Reader<'_>) -> Result<Self, Error> {
        Ok(Self { colours: reader.u8()?, minds: reader.u8()? })
    }

    fn write(self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.put(&self.bytes())
    }

    pub(crate) const fn new(colours: u8, minds: u8) -> Self {
        Self { colours, minds }
    }

    /// The two bytes of the file.
    pub(crate) const fn bytes(self) -> [u8; 2] {
        [self.colours, self.minds]
    }

    /// The colours.
    pub fn colours(self) -> impl Iterator<Item = Colour> {
        (0..6).filter(move |colour| self.colours >> colour & 1 != 0).filter_map(Colour::new)
    }

    /// Whether it is for objects of nobody. Events of the whole map do not have this.
    #[must_use]
    pub const fn nobody(self) -> bool {
        self.colours & 0x40 != 0
    }

    /// Whether it is for humans.
    #[must_use]
    pub const fn humans(self) -> bool {
        self.minds & 1 != 0
    }

    /// Whether it is for computers.
    #[must_use]
    pub const fn computers(self) -> bool {
        self.minds & 2 != 0
    }
}

/// An event of the calendar for players of the map; `t_global_timed_event::read_from_map` at `0x00726af0`.
#[derive(Clone, Copy, Debug)]
pub struct ForPlayers<'a> {
    /// The event.
    pub event: Timed<'a>,
    /// The players.
    pub players: Players,
}

impl<'a> ForPlayers<'a> {
    pub(crate) fn read(reader: &mut Reader<'a>, (): ()) -> Result<Self, Error> {
        version16(reader, "a timed event", 0)?;
        Ok(Self { event: Timed::read(reader)?, players: Players::read(reader)? })
    }

    pub(crate) fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(0)?;
        self.event.write(writer)?;
        self.players.write(writer)
    }
}

impl<'a> Triggerable<'a> {
    /// Follows `t_global_triggerable_event::read_from_map` at `0x00726d70`.
    pub(crate) fn global(reader: &mut Reader<'a>, (): ()) -> Result<Self, Error> {
        version16(reader, "a triggerable event", 0)?;
        Self::read(reader)
    }

    pub(crate) fn write_global(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(0)?;
        self.write(writer)
    }
}

impl<'a> Continuous<'a> {
    /// Follows `t_global_continuous_event::read_from_map` at `0x00726de0`.
    pub(crate) fn global(reader: &mut Reader<'a>, (): ()) -> Result<Self, Error> {
        version16(reader, "a continuous event", 0)?;
        Self::read(reader)
    }

    pub(crate) fn write_global(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(0)?;
        self.write(writer)
    }
}

/// An event for the place on the map with the same name, see [`Data::Named`](crate::Data::Named).
///
/// Follows `t_global_placed_event::read_from_map` at `0x00726f90`.
#[derive(Clone, Copy, Debug)]
pub struct GlobalPlaced<'a> {
    /// The event.
    pub event: Discrete<'a>,
    /// The players; from version 1, else [`Players::ALL`].
    pub players: Option<Players>,
    /// The name.
    pub name: &'a [u8],
}

impl<'a> GlobalPlaced<'a> {
    pub(crate) fn read(reader: &mut Reader<'a>, (): ()) -> Result<Self, Error> {
        let version = version16(reader, "a placed event", 1)?;
        let event = Discrete::read(reader)?;
        let players = (version >= 1).then(|| Players::read(reader)).transpose()?;
        Ok(Self { event, players, name: reader.string16()? })
    }

    pub(crate) fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(self.players.is_some().into())?;
        self.event.write(writer)?;
        self.players.map_or(Ok(()), |players| players.write(writer))?;
        writer.string16(self.name)
    }
}

/// An event of an object, for some of its owners.
#[derive(Clone, Copy, Debug)]
pub struct ForOwners<T> {
    /// The event.
    pub event: T,
    /// The owners.
    pub owners: Players,
}

/// Reads an event of an object with the version in front and the owners behind it.
fn for_owners<'a, T>(
    reader: &mut Reader<'a>,
    read: fn(&mut Reader<'a>) -> Result<T, Error>,
) -> Result<ForOwners<T>, Error> {
    version16(reader, "an event of an object", 0)?;
    Ok(ForOwners { event: read(reader)?, owners: Players::read(reader)? })
}

impl<T> ForOwners<T> {
    fn write(
        &self,
        writer: &mut Writer<'_>,
        write: impl FnOnce(&T, &mut Writer<'_>) -> Result<(), Full>,
    ) -> Result<(), Full> {
        writer.u16(0)?;
        write(&self.event, writer)?;
        self.owners.write(writer)
    }
}

impl ForOwners<Triggerable<'_>> {
    pub(crate) fn write_triggerable(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.write(writer, Triggerable::write)
    }
}

/// A continuous event of an object; `t_ownable_continuous_event::read_from_map` at `0x007d37f0`.
#[derive(Clone, Copy, Debug)]
pub struct OwnedContinuous<'a> {
    /// The event.
    pub event: Continuous<'a>,
    /// Whether it is tried only while it is its owner's turn.
    pub own_turn: bool,
    /// The owners.
    pub owners: Players,
}

impl<'a> OwnedContinuous<'a> {
    fn read(reader: &mut Reader<'a>, (): ()) -> Result<Self, Error> {
        version16(reader, "an event of an object", 0)?;
        Ok(Self { event: Continuous::read(reader)?, own_turn: flag(reader)?, owners: Players::read(reader)? })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(0)?;
        self.event.write(writer)?;
        writer.u8(self.own_turn.into())?;
        self.owners.write(writer)
    }
}

/// An event of an object that a script calls; `t_ownable_triggerable_event::read_from_map` at `0x007d3530`.
pub(crate) fn owned_triggerable<'a>(reader: &mut Reader<'a>, (): ()) -> Result<ForOwners<Triggerable<'a>>, Error> {
    for_owners(reader, Triggerable::read)
}

/// The events of an army, a hero, a town, a mine or a garrison.
#[derive(Clone, Copy, Debug)]
pub struct Events<'a> {
    /// Those that happen by themselves:
    ///
    /// | number | hero                | army         | town, mine, garrison              |
    /// |--------|---------------------|--------------|-----------------------------------|
    /// | 0      | before a combat     | is met       | is attacked                       |
    /// | 1      | fell in a combat    | is defeated  | is taken                          |
    /// | 2      | after a combat won  | wins         | the attack is beaten back         |
    /// | 3      |                     |              | is visited by an army of its owner|
    pub built_in: Items<'a, ForOwners<Discrete<'a>>>,
    /// Those of the calendar.
    pub timed: Items<'a, ForOwners<Timed<'a>>>,
    /// Those that a script calls.
    pub triggerable: Items<'a, ForOwners<Triggerable<'a>>>,
    /// Those that are tried again and again.
    pub continuous: Items<'a, OwnedContinuous<'a>>,
}

/// In which order the lists of an object lie in the file.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(crate) enum Order {
    /// Three events that happen by themselves, timed, triggerable, continuous: armies and heroes.
    Army,
    /// Four of them, timed, triggerable, continuous: towns.
    Town,
    /// Four of them, continuous, timed, triggerable: mines and garrisons.
    Garrison,
}

impl<'a> Events<'a> {
    pub(crate) fn read(reader: &mut Reader<'a>, order: Order) -> Result<Self, Error> {
        let built_in = Items::read(reader, if order == Order::Army { 3 } else { 4 }, (), |reader, ()| {
            for_owners(reader, Discrete::read)
        })?;
        let first = if order == Order::Garrison { Some(counted(reader, (), OwnedContinuous::read)?) } else { None };
        let timed = counted(reader, (), |reader, ()| for_owners(reader, Timed::read))?;
        let triggerable = counted(reader, (), owned_triggerable)?;
        let continuous = match first {
            Some(continuous) => continuous,
            None => counted(reader, (), OwnedContinuous::read)?,
        };
        Ok(Self { built_in, timed, triggerable, continuous })
    }

    pub(crate) fn write(&self, writer: &mut Writer<'_>, order: Order) -> Result<(), Full> {
        let continuous = |writer: &mut Writer<'_>| write_counted(writer, &self.continuous, OwnedContinuous::write);
        write_all(writer, &self.built_in, |event, writer| event.write(writer, Discrete::write))?;
        if order == Order::Garrison {
            continuous(writer)?;
        }
        write_counted(writer, &self.timed, |event, writer| event.write(writer, Timed::write))?;
        write_counted(writer, &self.triggerable, ForOwners::write_triggerable)?;
        if order != Order::Garrison {
            continuous(writer)?;
        }
        Ok(())
    }
}
