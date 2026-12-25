//! Finds the repetitions in the data and cuts it into blocks, as zlib does at level 6.
//!
//! ```text
//!         distance
//!     |<----------->|
//!  ...a.b.c.d.e.....a.b.c.d.x...
//!                   |     |
//!                   at    + length
//! ```
//!
//! A repetition is not taken at once: when the next place has a longer one, the byte in front of it is written alone.
//!
//! The order of the search, its limits and the choice between two repetitions are those of `deflate.c`, because the
//! bytes that come out depend on each of them. zlib moves its data through a window of 64 KB; here all data lies in one
//! slice, which finds the same.

/*
  An altered version of a part of zlib 1.1.3, July 9th, 1998, written again in Rust.

  Copyright (C) 1995-1998 Jean-loup Gailly and Mark Adler

  This software is provided 'as-is', without any express or implied
  warranty.  In no event will the authors be held liable for any damages
  arising from the use of this software.

  Permission is granted to anyone to use this software for any purpose,
  including commercial applications, and to alter it and redistribute it
  freely, subject to the following restrictions:

  1. The origin of this software must not be misrepresented; you must not
     claim that you wrote the original software. If you use this software
     in a product, an acknowledgment in the product documentation would be
     appreciated but is not required.
  2. Altered source versions must be plainly marked as such, and must not be
     misrepresented as being the original software.
  3. This notice may not be removed or altered from any source distribution.
*/

use crate::block::{Bits, Block, Last};

/// A shorter repetition is not worth its code.
pub const SHORTEST: usize = 3;
/// The format has no longer one.
pub const LONGEST: usize = 258;
/// How far back the format can reach.
const WINDOW: usize = 1 << 15;
/// How far back zlib looks. It keeps the longest repetition and the start of the next one ahead in the same window.
const FARTHEST: usize = WINDOW - (LONGEST + SHORTEST + 1);
/// A repetition of [`SHORTEST`] bytes that lies farther back costs more than the bytes themselves.
const FARTHEST_SHORTEST: usize = 4096;

/// At level 6 a repetition of this length is not compared with the next place any more.
const LONG_ENOUGH_TO_TAKE: usize = 16;
/// The search ends with a repetition of this length.
const LONG_ENOUGH_TO_STOP: usize = 128;
/// Places that a search compares.
const TRIES: usize = 128;
/// From this length on, the next place is searched with a quarter of the tries.
const LONG_ENOUGH_TO_HURRY: usize = 8;

/// Bytes that stand once more.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Repetition {
    /// [`SHORTEST`] to [`LONGEST`].
    pub length: usize,
    /// 1 to [`FARTHEST`].
    pub distance: usize,
}

const HASHES: usize = 1 << 15;

/// The places with the same hash of three bytes, from the newest to the oldest. 0 is the end of a chain: zlib never finds
/// the first byte of the data either.
struct Chains {
    newest: [usize; HASHES],
    /// The place before a place, by its last 15 bits.
    before: [usize; WINDOW],
}

impl Chains {
    /// Adds a place and gives the newest one before it. The last two bytes of the data are not a place.
    fn add(&mut self, data: &[u8], place: usize) -> usize {
        let Some(&[a, b, c]) = data[place..].first_chunk::<SHORTEST>() else { return 0 };
        let hash = (usize::from(a) << 10 ^ usize::from(b) << 5 ^ usize::from(c)) % HASHES;
        let newest = core::mem::replace(&mut self.newest[hash], place);
        self.before[place % WINDOW] = newest;
        newest
    }

    /// The first repetition of the greatest length that is longer than `length`, from `place` backwards.
    fn search(&self, data: &[u8], at: usize, mut place: usize, mut length: usize) -> Option<Repetition> {
        let ahead = &data[at..];
        let ahead = &ahead[..ahead.len().min(LONGEST)];
        let stop = ahead.len().min(LONG_ENOUGH_TO_STOP);
        let tries = if length >= LONG_ENOUGH_TO_HURRY { TRIES / 4 } else { TRIES };
        let mut found = None;
        for _ in 0..tries {
            // The byte that would make it longer is compared first; most places end here.
            if *ahead.get(length)? == data[place + length] {
                let same = ahead.iter().zip(&data[place..]).take_while(|(a, b)| a == b).count();
                if same > length {
                    found = Some(Repetition { length: same, distance: at - place });
                    if same >= stop {
                        return found;
                    }
                    length = same;
                }
            }
            place = self.before[place % WINDOW];
            if place <= at.saturating_sub(FARTHEST) {
                break;
            }
        }
        found
    }
}

/// What is known about the byte in front, which is not written yet.
enum Waiting {
    /// There is none: the data begins, or a repetition ended here.
    Nothing,
    /// It is a byte of its own.
    Byte,
    /// It begins a repetition.
    Repetition(Repetition),
}

impl Waiting {
    fn new(found: Option<Repetition>) -> Self {
        found.map_or(Self::Byte, Self::Repetition)
    }

    /// A repetition must be longer than this to be taken instead.
    fn length(&self) -> usize {
        match self {
            Self::Nothing | Self::Byte => SHORTEST - 1,
            Self::Repetition(repetition) => repetition.length,
        }
    }
}

/// Memory for the search and for one block.
pub struct Deflate {
    chains: Chains,
    block: Block,
}

impl Deflate {
    pub const fn new() -> Self {
        Self { chains: Chains { newest: [0; HASHES], before: [0; WINDOW] }, block: Block::new() }
    }

    /// Writes the data as one stream of deflate.
    pub fn write(&mut self, data: &[u8], out: &mut Bits<'_>) {
        let Self { chains, block } = self;
        chains.newest.fill(0);
        let mut waiting = Waiting::Nothing;
        let mut start = 0;
        let mut at = 0;
        while at < data.len() {
            let newest = chains.add(data, at);
            let length = waiting.length();
            let found = if newest != 0 && at - newest <= FARTHEST && length < LONG_ENOUGH_TO_TAKE {
                chains
                    .search(data, at, newest, length)
                    .filter(|found| found.length > SHORTEST || found.distance <= FARTHEST_SHORTEST)
            } else {
                None
            };
            let end = match (waiting, found) {
                (Waiting::Nothing, _) => {
                    waiting = Waiting::new(found);
                    at += 1;
                    continue;
                }
                (Waiting::Repetition(repetition), None) => {
                    block.repetition(repetition);
                    let end = at - 1 + repetition.length;
                    for place in at + 1..end {
                        chains.add(data, place);
                    }
                    waiting = Waiting::Nothing;
                    at = end;
                    end
                }
                (Waiting::Byte | Waiting::Repetition(_), _) => {
                    block.byte(data[at - 1]);
                    waiting = Waiting::new(found);
                    at += 1;
                    at - 1
                }
            };
            if block.is_full() {
                block.write(&data[start..end], Last::No, out);
                start = end;
            }
        }
        if let Waiting::Byte | Waiting::Repetition(_) = waiting {
            block.byte(data[at - 1]);
        }
        block.write(&data[start..], Last::Yes, out);
    }
}
