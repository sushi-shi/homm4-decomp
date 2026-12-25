//! Players.

use homm4_map::Colour;
use homm4_read::{Full, List, Reader, Writer};

use crate::names::keys;
use crate::part::record;
use crate::{
    As, Building, Each, Error, Fixed, Importance, Material, Maybe, Optional, Part, Place, Set, Sort, Text, TownKind,
    View,
};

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
        /// The shroud as it was before those events; `write_shroud_transition_maps`, packed.
        replay_shroud: Buffer<'a> [11..],
        /// The tiles as they were; `write_terrain_map`, packed.
        replay_terrain: Buffer<'a> [11..],
        password: Optional<Text<'a>> [12..],
    }
}

/// Bytes that the game keeps in blocks; `t_memory_buffer::read` and `write`.
///
/// ```text
/// number of blocks(4)  size of a block(4)  blocks { size(4)  bytes }
/// ```
#[derive(Clone, Copy, Debug)]
pub struct Buffer<'a> {
    /// The size that a block is to have. The last one that was written is smaller, and it stands first.
    pub block_size: u32,
    /// The bytes.
    pub blocks: List<'a, &'a [u8], Error>,
}

impl<'a> Part<'a> for Buffer<'a> {
    fn read(reader: &mut Reader<'a>, _: Place) -> Result<Self, Error> {
        let count = reader.u32()?;
        let block_size = reader.u32()?;
        let blocks = List::read(reader, count as usize, (), |reader, ()| {
            let size = reader.u32()?;
            Ok(reader.take(size as usize)?)
        })?;
        Ok(Self { block_size, blocks })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.count32(self.blocks.len())?;
        writer.u32(self.block_size)?;
        self.blocks.iter().try_for_each(|block| {
            writer.count32(block.len())?;
            writer.put(block)
        })
    }

    /// The size and a checksum: the bytes are packed, and somebody who wants to see them has to unpack them.
    fn show(&self, view: &mut dyn View) {
        let bytes = || self.blocks.iter().flatten();
        let checksum = !bytes().fold(!0u32, |sum, &byte| {
            (0..8).fold(sum ^ u32::from(byte), |sum, _| if sum & 1 == 0 { sum >> 1 } else { sum >> 1 ^ 0xedb8_8320 })
        });
        view.value(Sort::Set, &format_args!("{} bytes with the CRC {checksum:08X}", bytes().count()));
    }
}
