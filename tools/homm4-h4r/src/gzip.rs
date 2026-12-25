//! Packs data as the game and its tools do.
//!
//! The game's own code for it is `t_deflate_filter` at `0x00639cc0`, around zlib 1.1.3 at its default level. All packed
//! members of the archives, the maps of all campaigns, saved games and the high scores have these settings, so packing what was
//! unpacked gives the same bytes again. Another library, or a later zlib with other limits, can give a stream that
//! unpacks to the same data and is not the same.
//!
//! ```text
//!  1F 8B   08       00     00 00 00 00   00     0B       ...       ....     ....
//!  gzip    deflate  flags  no time              Windows  deflate   CRC-32   size
//! ```

use crate::block::{Bits, FULL};
use crate::deflate::Deflate;

/// What stands in front of every stream that the game wrote.
const START: [u8; 10] = [0x1F, 0x8B, 8, 0, 0, 0, 0, 0, 0, 11];

/// The slice has less than [`room`] bytes.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct NoRoom;

impl core::fmt::Display for NoRoom {
    fn fmt(&self, f: &mut core::fmt::Formatter<'_>) -> core::fmt::Result {
        write!(f, "not enough room for the packed bytes")
    }
}

impl core::error::Error for NoRoom {}

/// Bytes that are always enough for data of this size: no block becomes longer than its data and 5 bytes.
#[must_use]
pub const fn room(size: usize) -> usize {
    START.len() + size + 5 * (size / FULL + 1) + 1 + 8
}

/// Memory for packing, about 600 KB. It can be used again.
pub struct Packer {
    deflate: Deflate,
}

impl Default for Packer {
    fn default() -> Self {
        Self::new()
    }
}

impl Packer {
    /// Memory without anything in it.
    #[must_use]
    pub const fn new() -> Self {
        Self { deflate: Deflate::new() }
    }

    /// Writes the data as a gzip file to the start of `out`, and says how long it is.
    ///
    /// # Errors
    /// When `out` has less than [`room`] bytes.
    pub fn pack(&mut self, data: &[u8], out: &mut [u8]) -> Result<usize, NoRoom> {
        if out.len() < room(data.len()) {
            return Err(NoRoom);
        }
        let mut bits = Bits::new(out);
        bits.bytes(&START);
        self.deflate.write(data, &mut bits);
        bits.bytes(&crc(data).to_le_bytes());
        // The format has the last 32 bits of the size.
        #[allow(clippy::cast_possible_truncation)]
        bits.bytes(&(data.len() as u32).to_le_bytes());
        Ok(bits.len())
    }
}

const CRC: [u32; 256] = {
    let mut table = [0; 256];
    let mut byte = 0;
    while byte < 256 {
        let mut crc = byte;
        let mut bit = 0;
        while bit < 8 {
            crc = if crc & 1 == 0 { crc >> 1 } else { crc >> 1 ^ 0xEDB8_8320 };
            bit += 1;
        }
        table[byte as usize] = crc;
        byte += 1;
    }
    table
};

fn crc(data: &[u8]) -> u32 {
    !data.iter().fold(!0, |crc: u32, &byte| crc >> 8 ^ CRC[usize::from(crc.to_le_bytes()[0] ^ byte)])
}
