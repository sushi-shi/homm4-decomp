#![no_std]
#![forbid(unsafe_code)]
//! Reads the numbers and strings that every Heroes IV file is made of.
//!
//! The game reads its files through `streambuf_operators.obj`: little-endian numbers, and strings with their
//! length in front.

use core::fmt;

/// The bytes end inside a value.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Ends {
    /// Where the value starts.
    pub at: usize,
    /// How many bytes it needs.
    pub needed: usize,
}

impl fmt::Display for Ends {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        write!(f, "the data ends inside {} bytes at {:#x}", self.needed, self.at)
    }
}

impl core::error::Error for Ends {}

/// A position in a slice. A read that fails leaves it where it was.
#[derive(Clone, Copy, Debug)]
pub struct Reader<'a> {
    bytes: &'a [u8],
    at: usize,
}

impl<'a> Reader<'a> {
    /// Starts at the first byte.
    #[must_use]
    pub const fn new(bytes: &'a [u8]) -> Self {
        Self { bytes, at: 0 }
    }

    /// Number of bytes read so far.
    #[must_use]
    pub const fn at(&self) -> usize {
        self.at
    }

    /// The bytes not read yet.
    #[must_use]
    pub fn rest(&self) -> &'a [u8] {
        &self.bytes[self.at..]
    }

    /// The next `needed` bytes.
    ///
    /// # Errors
    /// When fewer are left.
    pub fn take(&mut self, needed: usize) -> Result<&'a [u8], Ends> {
        let taken = self.rest().get(..needed).ok_or(Ends { at: self.at, needed })?;
        self.at += needed;
        Ok(taken)
    }

    /// The next `N` bytes.
    ///
    /// # Errors
    /// When fewer are left.
    pub fn array<const N: usize>(&mut self) -> Result<[u8; N], Ends> {
        let taken = self.rest().first_chunk().ok_or(Ends { at: self.at, needed: N })?;
        self.at += N;
        Ok(*taken)
    }

    /// One byte.
    ///
    /// # Errors
    /// At the end of the data.
    pub fn u8(&mut self) -> Result<u8, Ends> {
        self.array().map(u8::from_le_bytes)
    }

    /// Two bytes, unsigned.
    ///
    /// # Errors
    /// When fewer are left.
    pub fn u16(&mut self) -> Result<u16, Ends> {
        self.array().map(u16::from_le_bytes)
    }

    /// Two bytes, signed.
    ///
    /// # Errors
    /// When fewer are left.
    pub fn i16(&mut self) -> Result<i16, Ends> {
        self.array().map(i16::from_le_bytes)
    }

    /// Four bytes, unsigned.
    ///
    /// # Errors
    /// When fewer are left.
    pub fn u32(&mut self) -> Result<u32, Ends> {
        self.array().map(u32::from_le_bytes)
    }

    /// Four bytes, signed.
    ///
    /// # Errors
    /// When fewer are left.
    pub fn i32(&mut self) -> Result<i32, Ends> {
        self.array().map(i32::from_le_bytes)
    }

    /// A string as `read_string16` takes it: its length in two bytes, then its characters.
    ///
    /// # Errors
    /// When the data ends inside the string.
    pub fn string16(&mut self) -> Result<&'a [u8], Ends> {
        let start = *self;
        let length = self.u16()?;
        self.take(usize::from(length)).inspect_err(|_| *self = start)
    }
}
