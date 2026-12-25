#![no_std]
#![forbid(unsafe_code)]
//! Reads and writes the numbers and strings that every Heroes IV file is made of.
//!
//! The game reads its files through `streambuf_operators.obj`: little-endian numbers, and strings with their
//! length in front.

mod isometric;
mod writer;

use core::fmt;

pub use isometric::{Isometric, Row};
pub use writer::{Full, Writer};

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

    /// A reader for the next `needed` bytes only. It counts its position from the same start.
    ///
    /// # Errors
    /// When fewer are left.
    pub fn part(&mut self, needed: usize) -> Result<Self, Ends> {
        let at = self.at;
        self.take(needed)?;
        Ok(Self { bytes: &self.bytes[..self.at], at })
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

/// A byte that says yes unless it is 0, where the files also have other numbers than 1 for yes.
///
/// `combat_object.obstacles.cactus.14` has 0x24 and 0x32. The game keeps the byte and only asks whether it is 0.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Flag(pub u8);

impl Flag {
    /// Whether it says yes.
    #[must_use]
    pub const fn is_set(self) -> bool {
        self.0 != 0
    }
}

/// Something together with the bytes that it was read from.
#[derive(Clone, Copy, Debug)]
pub struct Stored<'a, T> {
    /// Where the bytes begin.
    pub at: usize,
    /// The bytes.
    pub bytes: &'a [u8],
    /// What they say.
    pub item: T,
}

impl<'a, T> Stored<'a, T> {
    /// Reads an item and keeps its bytes.
    ///
    /// # Errors
    /// Those of `read`.
    pub fn read<E>(reader: &mut Reader<'a>, read: impl FnOnce(&mut Reader<'a>) -> Result<T, E>) -> Result<Self, E> {
        let at = reader.at;
        let item = read(reader)?;
        Ok(Self { at, bytes: &reader.bytes[at..reader.at], item })
    }

    /// The same bytes, seen as something else.
    pub fn map<U>(self, see: impl FnOnce(T) -> U) -> Stored<'a, U> {
        Stored { at: self.at, bytes: self.bytes, item: see(self.item) }
    }
}

/// A stored sequence whose items have all been read once.
///
/// It keeps where the items start and how to read one, and reads them again when asked: nothing is copied or
/// allocated, and an item can itself hold lists.
#[derive(Clone, Copy)]
pub struct List<'a, T, E, C = ()> {
    count: usize,
    items: Reader<'a>,
    context: C,
    read: fn(&mut Reader<'a>, C) -> Result<T, E>,
}

impl<'a, T, E, C: Copy> List<'a, T, E, C> {
    /// Reads `count` items; `context` is what their layout depends on, such as the version of the file.
    ///
    /// # Errors
    /// The error of the first item that cannot be read.
    pub fn read(
        reader: &mut Reader<'a>,
        count: usize,
        context: C,
        read: fn(&mut Reader<'a>, C) -> Result<T, E>,
    ) -> Result<Self, E> {
        Self::numbered(reader, count, context, read, |_, error| error)
    }

    /// The same for items whose number belongs in the error: `fail` puts it there.
    ///
    /// # Errors
    /// What `fail` makes of the error of the first item that cannot be read.
    pub fn numbered(
        reader: &mut Reader<'a>,
        count: usize,
        context: C,
        read: fn(&mut Reader<'a>, C) -> Result<T, E>,
        fail: impl Fn(usize, E) -> E,
    ) -> Result<Self, E> {
        let items = *reader;
        for number in 0..count {
            read(reader, context).map_err(|error| fail(number, error))?;
        }
        Ok(Self { count, items, context, read })
    }

    /// Number of items.
    #[must_use]
    pub const fn len(&self) -> usize {
        self.count
    }

    /// Whether there is no item.
    #[must_use]
    pub const fn is_empty(&self) -> bool {
        self.count == 0
    }

    /// The items in the order of the file.
    pub fn iter(&self) -> impl Iterator<Item = T> + 'a
    where
        T: 'a,
        E: 'a,
        C: 'a,
    {
        self.stored().map(|stored| stored.item)
    }

    /// The items with their bytes.
    pub fn stored(&self) -> impl Iterator<Item = Stored<'a, T>> + 'a
    where
        T: 'a,
        E: 'a,
        C: 'a,
    {
        let Self { count, mut items, context, read } = *self;
        // `read` accepted these bytes before and depends on nothing else.
        (0..count).map_while(move |_| Stored::read(&mut items, |reader| read(reader, context)).ok())
    }
}

impl<'a, T: fmt::Debug + 'a, E: 'a, C: Copy + 'a> fmt::Debug for List<'a, T, E, C> {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.debug_list().entries(self.iter()).finish()
    }
}
