//! Writes one block of a stream of deflate in the shortest of its three forms: as it is, with the fixed codes of the
//! format, or with codes made for the block.
//!
//! The codes are those that `trees.c` makes. Many sets of codes are equally short, so the order in which the tree is
//! built, with its heap and its rule for equal weights, is part of the result.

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

use crate::deflate::{Repetition, SHORTEST};

/// Bytes, the end of a block and the lengths of repetitions.
const LETTERS: usize = 286;
const END: usize = 256;
const DISTANCES: usize = 30;
/// Lengths of codes, and three ways to repeat them.
const LENGTHS: usize = 19;
/// Of a code for a letter or a distance.
const LONGEST: u8 = 15;
/// Of a code for a length.
const LONGEST_LENGTH: u8 = 7;
/// The lengths of the codes for lengths stand in this order, so that those at the end can be left out.
const LENGTH_ORDER: [usize; LENGTHS] = [16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15];

/// Symbols of a full block. zlib has room for one more and does not use it.
pub const FULL: usize = (1 << 14) - 1;

/// Writes bits, the lowest first, into a slice with enough room.
pub struct Bits<'a> {
    out: &'a mut [u8],
    at: usize,
    /// Bits that do not fill a byte yet.
    rest: u32,
    count: u32,
}

impl<'a> Bits<'a> {
    pub fn new(out: &'a mut [u8]) -> Self {
        Self { out, at: 0, rest: 0, count: 0 }
    }

    /// At most 16 bits.
    fn put(&mut self, value: u32, count: u32) {
        self.rest |= value << self.count;
        self.count += count;
        while self.count >= 8 {
            self.byte();
            self.count -= 8;
        }
    }

    fn byte(&mut self) {
        self.out[self.at] = self.rest.to_le_bytes()[0];
        self.at += 1;
        self.rest >>= 8;
    }

    fn symbol(&mut self, symbol: Symbol, code: Code) {
        self.put(u32::from(code.bits), u32::from(code.length));
        self.put(symbol.extra, symbol.extra_bits);
    }

    /// Fills the last byte with zeros.
    fn align(&mut self) {
        if self.count > 0 {
            self.byte();
            self.count = 0;
        }
    }

    /// Whole bytes, behind the last byte that has bits.
    pub fn bytes(&mut self, bytes: &[u8]) {
        self.align();
        self.out[self.at..][..bytes.len()].copy_from_slice(bytes);
        self.at += bytes.len();
    }

    /// How many bytes were written.
    pub fn len(&self) -> usize {
        self.at
    }
}

/// A letter, a distance or a length of codes, with the bits that follow its code.
#[derive(Clone, Copy)]
struct Symbol {
    number: usize,
    extra: u32,
    extra_bits: u32,
}

impl Symbol {
    const fn plain(number: usize) -> Self {
        Self { number, extra: 0, extra_bits: 0 }
    }

    /// Numbers for the values from 0 on: `2 << low` of them stand for one value each, and from there on `1 << low` share
    /// the values up to the next power of two.
    fn growing(value: u32, low: u32) -> Self {
        let extra_bits = (value | 1).ilog2().saturating_sub(low);
        let number = (extra_bits << low) + (value >> extra_bits);
        Self { number: number as usize, extra: value & ((1 << extra_bits) - 1), extra_bits }
    }

    fn length(length: u8) -> Self {
        // The longest one has a number of its own, although the one before could say it too.
        let symbol = if length == u8::MAX { Self::plain(28) } else { Self::growing(length.into(), 2) };
        Self { number: END + 1 + symbol.number, ..symbol }
    }

    fn distance(distance: u16) -> Self {
        Self::growing(distance.into(), 1)
    }
}

/// The bits of a code, the lowest first.
#[derive(Clone, Copy, Default)]
struct Code {
    bits: u16,
    length: u8,
}

impl Code {
    /// `number` is the code with its highest bit first.
    const fn new(number: u16, length: u8) -> Self {
        Self { bits: number.reverse_bits() >> (16 - length), length }
    }
}

/// The code that the format gives a letter.
fn fixed_letter(letter: usize) -> Code {
    let (first, code, length) = match letter {
        0..=143 => (0, 0x30, 8),
        144..=255 => (144, 0x190, 9),
        256..=279 => (256, 0, 7),
        _ => (280, 0xC0, 8),
    };
    Code::new(code + small(letter - first), length)
}

/// The code that the format gives a distance.
fn fixed_distance(distance: usize) -> Code {
    Code::new(small(distance), 5)
}

fn small(number: usize) -> u16 {
    u16::try_from(number).expect("less than the number of letters")
}

/// Codes made for the symbols of a block.
struct Codes<const N: usize> {
    codes: [Code; N],
    /// Number of the last symbol with a code, and one more.
    end: usize,
}

const NODES: usize = 2 * LETTERS - 1;

/// The nodes of a tree: the symbols, and behind them those that join two others.
struct Nodes {
    weight: [u32; NODES],
    height: [u8; NODES],
    /// The lightest first; both sons of an entry are not lighter: `heap[i]` has `heap[2 * i + 1]` and `heap[2 * i + 2]`.
    heap: [usize; LETTERS],
    count: usize,
}

impl Nodes {
    /// Of two nodes of the same weight the lower one comes first.
    fn is_first(&self, a: usize, b: usize) -> bool {
        (self.weight[a], self.height[a]) <= (self.weight[b], self.height[b])
    }

    fn push(&mut self, node: usize) {
        self.heap[self.count] = node;
        self.count += 1;
    }

    /// Moves an entry down to its place.
    fn sink(&mut self, mut at: usize) {
        let node = self.heap[at];
        loop {
            let mut son = 2 * at + 1;
            if son >= self.count {
                break;
            }
            if son + 1 < self.count && self.is_first(self.heap[son + 1], self.heap[son]) {
                son += 1;
            }
            if self.is_first(node, self.heap[son]) {
                break;
            }
            self.heap[at] = self.heap[son];
            at = son;
        }
        self.heap[at] = node;
    }

    fn pop(&mut self) -> usize {
        let first = self.heap[0];
        self.count -= 1;
        self.heap[0] = self.heap[self.count];
        self.sink(0);
        first
    }
}

impl<const N: usize> Codes<N> {
    /// The shortest codes that have at most `longest` bits. At least two symbols get one, whether they are used or not.
    fn new(weights: &[u16; N], longest: u8) -> Self {
        let mut nodes = Nodes { weight: [0; NODES], height: [0; NODES], heap: [0; LETTERS], count: 0 };
        let mut end = 0;
        for (symbol, &weight) in weights.iter().enumerate().filter(|(_, &weight)| weight != 0) {
            nodes.weight[symbol] = weight.into();
            nodes.push(symbol);
            end = symbol + 1;
        }
        while nodes.count < 2 {
            let symbol = if end < 3 { end } else { 0 };
            nodes.weight[symbol] = 1;
            nodes.push(symbol);
            end = end.max(symbol + 1);
        }
        for at in (0..nodes.count / 2).rev() {
            nodes.sink(at);
        }

        // Joins the two lightest nodes until one is left.
        let mut father = [0; NODES];
        let mut order = [0; NODES];
        let mut joined = 0;
        let mut node = N;
        while nodes.count >= 2 {
            let sons = [nodes.pop(), nodes.heap[0]];
            for son in sons {
                father[son] = node;
                order[joined] = son;
                joined += 1;
            }
            nodes.weight[node] = nodes.weight[sons[0]] + nodes.weight[sons[1]];
            nodes.height[node] = nodes.height[sons[0]].max(nodes.height[sons[1]]) + 1;
            nodes.heap[0] = node;
            nodes.sink(0);
            node += 1;
        }

        let (lengths, numbers) = lengths::<N>(&order[..joined], &father, longest);
        let mut next = [0; LONGEST as usize + 1];
        for length in 1..=LONGEST as usize {
            next[length] = (next[length - 1] + numbers[length - 1]) << 1;
        }
        let mut codes = [Code::default(); N];
        for (code, &length) in codes.iter_mut().zip(&lengths).filter(|(_, &length)| length != 0) {
            let next = &mut next[usize::from(length)];
            *code = Code::new(*next, length);
            *next += 1;
        }
        Self { codes, end }
    }

    fn code(&self, symbol: usize) -> Code {
        self.codes[symbol]
    }
}

/// The length of the code of each node, and how many symbols there are of each length. `order` has all nodes but the root,
/// the lightest first.
fn lengths<const N: usize>(
    order: &[usize],
    father: &[usize; NODES],
    longest: u8,
) -> ([u8; NODES], [u16; LONGEST as usize + 1]) {
    let mut lengths = [0; NODES];
    let mut numbers = [0; LONGEST as usize + 1];
    let mut too_long = 0;
    for &node in order.iter().rev() {
        lengths[node] = lengths[father[node]] + 1;
        if lengths[node] > longest {
            lengths[node] = longest;
            too_long += 1;
        }
        if node < N {
            numbers[usize::from(lengths[node])] += 1;
        }
    }
    if too_long > 0 {
        // Two nodes that were too deep find room below a code that becomes one bit longer.
        let longest = usize::from(longest);
        while too_long > 0 {
            let length = (1..longest).rev().find(|&length| numbers[length] != 0).expect("a tree has a shorter code");
            numbers[length] -= 1;
            numbers[length + 1] += 2;
            numbers[longest] -= 1;
            too_long -= 2;
        }
        // The lightest symbols get the longest codes.
        let mut symbols = order.iter().filter(|&&node| node < N);
        for length in (1..=longest).rev() {
            for &symbol in symbols.by_ref().take(numbers[length].into()) {
                lengths[symbol] = u8::try_from(length).expect("at most the longest");
            }
        }
    }
    (lengths, numbers)
}

/// Gives the lengths of codes as symbols, equal ones in runs.
fn runs<const N: usize>(codes: &Codes<N>, mut give: impl FnMut(Symbol)) {
    let mut before = None;
    let mut rest = &codes.codes[..codes.end];
    while let [Code { length, .. }, ..] = *rest {
        let (shortest, longest) = match length {
            0 => (3, 138),
            _ if before == Some(length) => (3, 6),
            _ => (4, 7),
        };
        let run = rest.iter().take(longest).take_while(|code| code.length == length).count();
        rest = &rest[run..];
        let plain = Symbol::plain(length.into());
        let repeated = |number, run, extra_bits| Symbol { number, extra: small(run).into(), extra_bits };
        if run < shortest {
            (0..run).for_each(|_| give(plain));
        } else if length == 0 {
            give(if run <= 10 { repeated(17, run - 3, 3) } else { repeated(18, run - 11, 7) });
        } else if before == Some(length) {
            give(repeated(16, run - 3, 2));
        } else {
            give(plain);
            give(repeated(16, run - 4, 2));
        }
        before = Some(length);
    }
}

/// Whether another block follows.
#[derive(Clone, Copy)]
pub enum Last {
    /// One does.
    No = 0,
    /// The stream ends with this one.
    Yes = 1,
}

/// A part of the data.
#[derive(Clone, Copy)]
enum Piece {
    Byte(u8),
    /// The length is counted from [`SHORTEST`], the distance from 1.
    Repetition {
        length: u8,
        distance: u16,
    },
}

/// The data of a block, and how often it has each symbol.
pub struct Block {
    pieces: [Piece; FULL],
    count: usize,
    letters: [u16; LETTERS],
    distances: [u16; DISTANCES],
}

impl Block {
    pub const fn new() -> Self {
        Self { pieces: [Piece::Byte(0); FULL], count: 0, letters: [0; LETTERS], distances: [0; DISTANCES] }
    }

    pub fn byte(&mut self, byte: u8) {
        self.letters[usize::from(byte)] += 1;
        self.push(Piece::Byte(byte));
    }

    pub fn repetition(&mut self, repetition: Repetition) {
        let length = u8::try_from(repetition.length - SHORTEST).expect("not longer than the format allows");
        let distance = small(repetition.distance - 1);
        self.letters[Symbol::length(length).number] += 1;
        self.distances[Symbol::distance(distance).number] += 1;
        self.push(Piece::Repetition { length, distance });
    }

    fn push(&mut self, piece: Piece) {
        self.pieces[self.count] = piece;
        self.count += 1;
    }

    pub fn is_full(&self) -> bool {
        self.count == FULL
    }

    /// Writes the block, whose pieces make `data`, and begins a new one.
    pub fn write(&mut self, data: &[u8], last: Last, out: &mut Bits<'_>) {
        self.letters[END] = 1;
        let letters = Codes::new(&self.letters, LONGEST);
        let distances = Codes::new(&self.distances, LONGEST);
        let mut lengths = [0; LENGTHS];
        let mut extra = 0;
        let mut add = |symbol: Symbol| {
            lengths[symbol.number] += 1;
            extra += symbol.extra_bits as usize;
        };
        runs(&letters, &mut add);
        runs(&distances, &mut add);
        let lengths = (Codes::new(&lengths, LONGEST_LENGTH), lengths);
        let listed = LENGTH_ORDER.iter().rposition(|&length| lengths.0.code(length).length != 0);
        let listed = 1 + listed.expect("the codes have lengths");
        let codes_bits = 5 + 5 + 4 + 3 * listed + extra + weigh(&lengths.1, |length| lengths.0.code(length));

        let own = self.bits(|letter| letters.code(letter), |distance| distances.code(distance)) + codes_bits;
        let fixed = self.bits(fixed_letter, fixed_distance);
        // Three bits stand in front of each block.
        let [own, fixed] = [own, fixed].map(|bits| (3 + bits).div_ceil(8));
        let last = last as u32;
        if data.len() + 4 <= own.min(fixed) {
            let size = u16::try_from(data.len()).expect("shorter than its pieces");
            out.put(last, 3);
            out.bytes(&size.to_le_bytes());
            out.bytes(&(!size).to_le_bytes());
            out.bytes(data);
        } else if fixed <= own {
            out.put(1 << 1 | last, 3);
            self.pieces(out, fixed_letter, fixed_distance);
        } else {
            out.put(2 << 1 | last, 3);
            out.put(small(letters.end - (END + 1)).into(), 5);
            out.put(small(distances.end - 1).into(), 5);
            out.put(small(listed - 4).into(), 4);
            for &length in &LENGTH_ORDER[..listed] {
                out.put(lengths.0.code(length).length.into(), 3);
            }
            let mut length = |symbol: Symbol| out.symbol(symbol, lengths.0.code(symbol.number));
            runs(&letters, &mut length);
            runs(&distances, &mut length);
            self.pieces(out, |letter| letters.code(letter), |distance| distances.code(distance));
        }
        if last == 1 {
            out.align();
        }
        self.count = 0;
        self.letters.fill(0);
        self.distances.fill(0);
    }

    /// Bits of the pieces and the end with these codes.
    fn bits(&self, letter: impl Fn(usize) -> Code, distance: impl Fn(usize) -> Code) -> usize {
        // The same in every form, but the data as it is has them not.
        let extra: u32 = self.pieces[..self.count]
            .iter()
            .map(|&piece| match piece {
                Piece::Byte(_) => 0,
                Piece::Repetition { length, distance } => {
                    Symbol::length(length).extra_bits + Symbol::distance(distance).extra_bits
                }
            })
            .sum();
        extra as usize + weigh(&self.letters, letter) + weigh(&self.distances, distance)
    }

    fn pieces(&self, out: &mut Bits<'_>, letter: impl Fn(usize) -> Code, distance: impl Fn(usize) -> Code) {
        for &piece in &self.pieces[..self.count] {
            match piece {
                Piece::Byte(byte) => out.symbol(Symbol::plain(byte.into()), letter(byte.into())),
                Piece::Repetition { length, distance: far } => {
                    let (length, far) = (Symbol::length(length), Symbol::distance(far));
                    out.symbol(length, letter(length.number));
                    out.symbol(far, distance(far.number));
                }
            }
        }
        out.symbol(Symbol::plain(END), letter(END));
    }
}

/// Bits of all codes of an alphabet.
fn weigh(weights: &[u16], code: impl Fn(usize) -> Code) -> usize {
    let bits = |(symbol, &weight): (usize, &u16)| usize::from(weight) * usize::from(code(symbol).length);
    weights.iter().enumerate().map(bits).sum()
}
