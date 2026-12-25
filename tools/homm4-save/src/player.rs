//! Players.

use crate::names::keys;
use crate::part::record;
use crate::{
    As, Buffer, Building, Each, Fixed, Importance, Material, Maybe, Optional, Set, Shrouds, Text, Tiles, TownKind,
};
use homm4_map::Colour;

keys! {
    /// The colour of an obelisk.
    ObeliskColour, "a colour of an obelisk", &[
        "gold", "red", "blue", "white", "black", "green", "purple", "orange", "yellow", "brown", "silver", "bronze",
    ];
}

record! {
    /// A player; `t_player::read` at `0x007e2600`, `write` at `0x007e21e0`.
    ///
    /// The first saved games have the version 0 without a number for it.
    pub struct Player<'a>: "a player", 12 {
        name: Text<'a> [2..],
        colour: As<u8, Colour> [1..],
        alignment: Maybe<u8, TownKind, 255> [1..],
        old_alignment: Maybe<i32, TownKind> [..1],
        computer: bool,
        funds: Each<'a, Material, i32>,
        team: u8,
        /// The colours of the keymasters that the player has visited.
        keys: Fixed<'a, bool, 6> [3..],
        obelisks: Each<'a, ObeliskColour, u8> [4..],
        /// The level at which heroes rise no more, if there is one.
        highest_level: Optional<u16> [5..],
        network_number: u32 [6..],
        importance: As<u8, Importance> [7..],
        out_of_the_game: bool [8..],
        to_be_put_out: bool [8..],
        /// The buildings whose text the player has seen.
        seen_buildings: Set<'a, Building> [9..],
        can_be_human: bool [10..],
        /// Up to where the player has seen the events of the others.
        last_seen_event: u32 [11..],
        /// The shroud as it was before those events; `write_shroud_transition_maps`.
        replay_shroud: Buffer<'a, Shrouds> [11..],
        /// The tiles as they were; `write_terrain_map`.
        replay_terrain: Buffer<'a, Tiles> [11..],
        password: Optional<Text<'a>> [12..],
    }
}
