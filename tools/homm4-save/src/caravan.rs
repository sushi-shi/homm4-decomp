//! Caravans, and the copies of caravans and objects that the game keeps to play the last turn again.

use crate::buffer::{CaravanState, ObjectState};
use crate::part::record;
use crate::{Buffer, CreatureArray, Id, Listed, Of, Optional, Stored, Text, Versioned};

record! {
    /// Creatures on their way to a town; `t_caravan::write` at `0x005b8430`, `read` at `0x005b7f20`.
    pub struct Caravan<'a>: "a caravan", 3 {
        old_creatures: Of<1, CreatureArray<'a>> [..2],
        creatures: Versioned<CreatureArray<'a>> [2..],
        arrival_day: i32,
        owner: u8,
        /// The first version has the places of the town and of the origin instead of their number and name.
        old_destination: SmallPlace [..1],
        old_origin: SmallPlace [..1],
        destination: Id [1..],
        origin: Text<'a> [1..],
        id: Id [3..],
    }
}

record! {
    /// A place of the map with the level in one byte.
    pub struct SmallPlace {
        row: i32,
        column: i32,
        level: u8,
    }
}

record! {
    /// The copies of all caravans; `t_caravan_cache_manager::write` at `0x005b9060`.
    pub struct CaravanCaches<'a>: "the copies of the caravans", 0 {
        caches: Listed<'a, u32, CaravanCache<'a>>,
    }
}

record! {
    /// The copy of a caravan as it was before the events.
    pub struct CaravanCache<'a>[id] {
        id: Id,
        copy: Optional<CaravanCopy<'a>>,
    }
}

record! {
    /// A caravan and the version in which it was written.
    pub struct CaravanCopy<'a> {
        state: Buffer<'a, CaravanState>,
        version: u16,
    }
}

record! {
    /// The copy of an object as it was before the events; `t_adventure_object_cache_manager::write` at `0x004fc560`.
    pub struct ObjectCache<'a>[id] {
        id: Id,
        state: Stored<Buffer<'a, ObjectState>>,
        /// Nothing in the game sets it.
        unused: bool,
    }
}
