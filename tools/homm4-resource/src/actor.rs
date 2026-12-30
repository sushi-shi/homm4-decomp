//! `adv_actor` and `combat_actor`: which sequences show a creature or hero, on the map and in combat.
//!
//! ```text
//! adv_actor     version(2) footprint(1) steps(6)*                      * from version 2
//!               count(2) action...                                    action = string16  rate(1)  string16 x 8
//!               offset(8) from version 1   flag(8) from version 3
//!
//! combat_actor  version(2) footprint(1) height(1) from 2  steps(6) from 3  missiles(96) from 6
//!               count(2) action...                                    action = string16  rate(1)  key(1)*  string16 x 8
//!               offset(8) from version 4                               * from version 5
//! ```

use homm4_read::{Full, Reader, Writer};

use crate::{string16, version16, Error, Items, ScreenPoint};

/// Directions an actor can face; each action has one sequence for each, with an empty name for none.
pub const DIRECTIONS: usize = 8;

/// Lengths of the parts of a walk: starting, one round of steps, stopping.
///
/// The way to the next cell counts 32 on the adventure map and 16 in combat, that over a corner of the cell 48 and 24.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Steps {
    /// Way covered by `prewalk`.
    pub prewalk: u16,
    /// Way covered by one round of `walk`.
    pub walk: u16,
    /// Way covered by `postwalk`.
    pub postwalk: u16,
}

impl Steps {
    fn read(reader: &mut Reader<'_>) -> Result<Self, Error> {
        Ok(Self { prewalk: reader.u16()?, walk: reader.u16()?, postwalk: reader.u16()? })
    }

    fn write(self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(self.prewalk)?;
        writer.u16(self.walk)?;
        writer.u16(self.postwalk)
    }
}

/// An action of an actor on the adventure map.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum AdvAction {
    /// `wait`, or `stand`.
    Wait,
    /// `wait_and_base`
    WaitAndBase,
    /// `fidget`
    Fidget,
    /// `prewalk`
    Prewalk,
    /// `walk`
    Walk,
    /// `postwalk`
    Postwalk,
    /// `full_walk`
    FullWalk,
    /// `base_frame`
    BaseFrame,
    /// `attack`
    Attack,
}

impl AdvAction {
    /// The actions with their names, in the order in which the game keeps them.
    pub const ALL: [(&str, Self); 9] = [
        ("wait", Self::Wait),
        ("wait_and_base", Self::WaitAndBase),
        ("fidget", Self::Fidget),
        ("prewalk", Self::Prewalk),
        ("walk", Self::Walk),
        ("postwalk", Self::Postwalk),
        ("full_walk", Self::FullWalk),
        ("base_frame", Self::BaseFrame),
        ("attack", Self::Attack),
    ];

    /// Finds an action by name, without regard to case, as `get_adv_action` at `0x00428880` does.
    #[must_use]
    pub fn named(name: &[u8]) -> Option<Self> {
        if name.eq_ignore_ascii_case(b"stand") {
            Some(Self::Wait)
        } else {
            find(&Self::ALL, name)
        }
    }
}

/// An action of an actor in combat.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum CombatAction {
    /// `block`
    Block,
    /// `cast_spell`
    CastSpell,
    /// `die`
    Die,
    /// `fidget`
    Fidget,
    /// `flinch`
    Flinch,
    /// `melee`
    Melee,
    /// `melee_down`
    MeleeDown,
    /// `melee_up`
    MeleeUp,
    /// `postwalk`
    Postwalk,
    /// `prewalk`
    Prewalk,
    /// `walk`
    Walk,
    /// `full_walk`. Whatever the file has, the game replaces it by a copy of `walk`: see [`CombatAction::copy_of`].
    FullWalk,
    /// `ranged`
    Ranged,
    /// `base_frame`, or `stand`.
    BaseFrame,
    /// `wait`
    Wait,
    /// `wait_and_base`. Whatever the file has, the game replaces it by a copy of `wait`: see
    /// [`CombatAction::copy_of`].
    WaitAndBase,
}

impl CombatAction {
    /// The action that the game copies to this one after reading, and the name of that action.
    ///
    /// The copy has the speed of the source and the key frame 0. In the name of each sequence, the first place that
    /// has the source's name gets the name of the copy: `gold golem.combat.walk.ne` becomes `gold golem.combat.full_walk.ne`.
    #[must_use]
    pub const fn copy_of(self) -> Option<(&'static str, Self)> {
        match self {
            Self::FullWalk => Some(("walk", Self::Walk)),
            Self::WaitAndBase => Some(("wait", Self::Wait)),
            _ => None,
        }
    }

    /// The actions with their names, in the order in which the game keeps them.
    pub const ALL: [(&str, Self); 16] = [
        ("block", Self::Block),
        ("cast_spell", Self::CastSpell),
        ("die", Self::Die),
        ("fidget", Self::Fidget),
        ("flinch", Self::Flinch),
        ("melee", Self::Melee),
        ("melee_down", Self::MeleeDown),
        ("melee_up", Self::MeleeUp),
        ("postwalk", Self::Postwalk),
        ("prewalk", Self::Prewalk),
        ("walk", Self::Walk),
        ("full_walk", Self::FullWalk),
        ("ranged", Self::Ranged),
        ("base_frame", Self::BaseFrame),
        ("wait", Self::Wait),
        ("wait_and_base", Self::WaitAndBase),
    ];

    /// Finds an action by name, without regard to case, as `get_combat_action` at `0x005d6180` does.
    #[must_use]
    pub fn named(name: &[u8]) -> Option<Self> {
        if name.eq_ignore_ascii_case(b"stand") {
            Some(Self::BaseFrame)
        } else {
            find(&Self::ALL, name)
        }
    }
}

fn find<A: Copy>(names: &[(&str, A)], name: &[u8]) -> Option<A> {
    names.iter().find(|(known, _)| known.as_bytes().eq_ignore_ascii_case(name)).map(|&(_, action)| action)
}

/// How an action is shown.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Action<'a> {
    /// Name of the action. The game skips a record whose name it does not know.
    pub name: &'a [u8],
    /// Frames shown in a second.
    pub frames_per_second: u8,
    /// Frame at which the action takes effect, such as the hit of a blow. Only in combat, from version 5; the game
    /// takes 0 where it is missing.
    pub key_frame: Option<u8>,
    /// Name of the sequence for each direction; empty for none.
    pub sequences: [&'a [u8]; DIRECTIONS],
}

impl<'a> Action<'a> {
    fn read(reader: &mut Reader<'a>, has_key_frame: bool) -> Result<Self, Error> {
        let name = reader.string16()?;
        let frames_per_second = reader.u8()?;
        let key_frame = if has_key_frame { Some(reader.u8()?) } else { None };
        let mut sequences: [&[u8]; DIRECTIONS] = [&[]; DIRECTIONS];
        for sequence in &mut sequences {
            *sequence = string16(reader, ())?;
        }
        Ok(Self { name, frames_per_second, key_frame, sequences })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.string16(self.name)?;
        writer.u8(self.frames_per_second)?;
        self.key_frame.map_or(Ok(()), |frame| writer.u8(frame))?;
        self.sequences.iter().try_for_each(|sequence| writer.string16(sequence))
    }
}

/// Definition of an actor on the adventure map.
///
/// Follows `read` at `0x0042cfc0`, which accepts versions 0 to 3.
#[derive(Clone, Copy, Debug)]
pub struct AdvActor<'a> {
    /// Version of the layout.
    pub version: u16,
    /// Side of the square of cells the actor stands on.
    pub footprint: u8,
    /// Lengths of the walk; from version 2, before that the game takes 16, 32 and 16.
    pub steps: Option<Steps>,
    /// The actions.
    pub actions: Items<'a, Action<'a>, bool>,
    /// Where the pictures are drawn, from the place of the actor; from version 1, before that zero.
    pub offset: ScreenPoint,
    /// Where the flag of the owner is drawn; from version 3, before that zero.
    pub flag_offset: ScreenPoint,
}

impl<'a> AdvActor<'a> {
    /// Reads a definition.
    ///
    /// # Errors
    /// When the version is unknown or the data ends early.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let version = version16(reader, 3)?;
        let footprint = reader.u8()?;
        let steps = if version >= 2 { Some(Steps::read(reader)?) } else { None };
        let count = reader.u16()?;
        let actions = Items::read(reader, count.into(), false, Action::read)?;
        let offset = if version >= 1 { ScreenPoint::read(reader)? } else { ScreenPoint::default() };
        let flag_offset = if version >= 3 { ScreenPoint::read(reader)? } else { ScreenPoint::default() };
        Ok(Self { version, footprint, steps, actions, offset, flag_offset })
    }

    /// Writes the definition as it was read.
    ///
    /// # Errors
    /// When there is no room for the bytes.
    pub fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(self.version)?;
        writer.u8(self.footprint)?;
        self.steps.map_or(Ok(()), |steps| steps.write(writer))?;
        writer.count16(self.actions.len())?;
        self.actions.iter().try_for_each(|action| action.write(writer))?;
        if self.version >= 1 {
            self.offset.write(writer)?;
        }
        if self.version >= 3 {
            self.flag_offset.write(writer)?;
        }
        Ok(())
    }
}

/// A place above the battlefield, from the place of the actor.
///
/// ```text
///             /\
///        row /  \ column       height goes up from the ground
///           /    \
///          v      v
/// ```
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct MapPoint {
    /// First number of a place on the map.
    pub row: i32,
    /// Second number of a place on the map.
    pub column: i32,
    /// Height above the ground.
    pub height: i32,
}

/// Definition of an actor in combat.
///
/// Follows `read` at `0x005defd0`, which accepts versions 0 to 6.
#[derive(Clone, Copy, Debug)]
pub struct CombatActor<'a> {
    /// Version of the layout.
    pub version: u16,
    /// Side of the square of cells the actor stands on. The game reads it in version 0 too, but then takes 0.
    pub footprint: u8,
    /// Height of the actor; from version 2, before that 0.
    pub height: u8,
    /// Lengths of the walk; from version 3, before that the game takes 16, 64 and 16.
    pub steps: Option<Steps>,
    /// Where a missile starts, for each direction, in 16ths of a cell; from version 6. Before that the game takes half
    /// the footprint, half the footprint and half the height, but the footprint counts whole cells.
    pub missile_origins: Option<[MapPoint; DIRECTIONS]>,
    /// The actions.
    pub actions: Items<'a, Action<'a>, bool>,
    /// Where the pictures are drawn, from the place of the actor; from version 4, before that zero.
    pub offset: ScreenPoint,
}

impl<'a> CombatActor<'a> {
    /// Reads a definition.
    ///
    /// # Errors
    /// When the version is unknown or the data ends early.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let version = version16(reader, 6)?;
        let footprint = reader.u8()?;
        let height = if version >= 2 { reader.u8()? } else { 0 };
        let steps = if version >= 3 { Some(Steps::read(reader)?) } else { None };
        let missile_origins = if version >= 6 {
            let mut origins = [MapPoint { row: 0, column: 0, height: 0 }; DIRECTIONS];
            for origin in &mut origins {
                *origin = MapPoint { row: reader.i32()?, column: reader.i32()?, height: reader.i32()? };
            }
            Some(origins)
        } else {
            None
        };
        let count = reader.u16()?;
        let actions = Items::read(reader, count.into(), version >= 5, Action::read)?;
        let offset = if version >= 4 { ScreenPoint::read(reader)? } else { ScreenPoint::default() };
        Ok(Self { version, footprint, height, steps, missile_origins, actions, offset })
    }

    /// Writes the definition as it was read.
    ///
    /// # Errors
    /// When there is no room for the bytes.
    pub fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(self.version)?;
        writer.u8(self.footprint)?;
        if self.version >= 2 {
            writer.u8(self.height)?;
        }
        self.steps.map_or(Ok(()), |steps| steps.write(writer))?;
        for MapPoint { row, column, height } in self.missile_origins.into_iter().flatten() {
            [row, column, height].into_iter().try_for_each(|number| writer.i32(number))?;
        }
        writer.count16(self.actions.len())?;
        self.actions.iter().try_for_each(|action| action.write(writer))?;
        if self.version >= 4 {
            self.offset.write(writer)?;
        }
        Ok(())
    }
}
