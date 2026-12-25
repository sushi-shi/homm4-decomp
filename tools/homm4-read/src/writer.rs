//! Writes what [`Reader`](crate::Reader) reads.

use core::fmt;

/// The bytes do not fit: the room for them is too small, or a number is too large for its place in the file.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Full;

impl fmt::Display for Full {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        write!(f, "not enough room for the bytes")
    }
}

impl core::error::Error for Full {}

/// A place in a slice that is filled from its start.
#[derive(Debug)]
pub struct Writer<'b> {
    room: &'b mut [u8],
    at: usize,
}

impl<'b> Writer<'b> {
    /// Starts at the first byte.
    #[must_use]
    pub fn new(room: &'b mut [u8]) -> Self {
        Self { room, at: 0 }
    }

    /// Number of bytes written so far.
    #[must_use]
    pub const fn at(&self) -> usize {
        self.at
    }

    /// Bytes as they are.
    ///
    /// # Errors
    /// When there is no room for them.
    pub fn put(&mut self, bytes: &[u8]) -> Result<(), Full> {
        let end = self.at + bytes.len();
        self.room.get_mut(self.at..end).ok_or(Full)?.copy_from_slice(bytes);
        self.at = end;
        Ok(())
    }

    /// One byte.
    ///
    /// # Errors
    /// When there is no room for it.
    pub fn u8(&mut self, number: u8) -> Result<(), Full> {
        self.put(&[number])
    }

    /// Two bytes, unsigned.
    ///
    /// # Errors
    /// When there is no room for them.
    pub fn u16(&mut self, number: u16) -> Result<(), Full> {
        self.put(&number.to_le_bytes())
    }

    /// Two bytes, signed.
    ///
    /// # Errors
    /// When there is no room for them.
    pub fn i16(&mut self, number: i16) -> Result<(), Full> {
        self.put(&number.to_le_bytes())
    }

    /// Four bytes, unsigned.
    ///
    /// # Errors
    /// When there is no room for them.
    pub fn u32(&mut self, number: u32) -> Result<(), Full> {
        self.put(&number.to_le_bytes())
    }

    /// Four bytes, signed.
    ///
    /// # Errors
    /// When there is no room for them.
    pub fn i32(&mut self, number: i32) -> Result<(), Full> {
        self.put(&number.to_le_bytes())
    }

    /// How many things follow, in one byte.
    ///
    /// # Errors
    /// When there is no room, or there are too many things for one byte.
    pub fn count8(&mut self, count: usize) -> Result<(), Full> {
        self.u8(count.try_into().map_err(|_| Full)?)
    }

    /// How many things follow, in two bytes.
    ///
    /// # Errors
    /// When there is no room, or there are too many things for two bytes.
    pub fn count16(&mut self, count: usize) -> Result<(), Full> {
        self.u16(count.try_into().map_err(|_| Full)?)
    }

    /// How many things follow, in four bytes.
    ///
    /// # Errors
    /// When there is no room, or there are too many things for four bytes.
    pub fn count32(&mut self, count: usize) -> Result<(), Full> {
        self.u32(count.try_into().map_err(|_| Full)?)
    }

    /// A string with its length in two bytes in front.
    ///
    /// # Errors
    /// When there is no room, or the string is too long.
    pub fn string16(&mut self, string: &[u8]) -> Result<(), Full> {
        self.count16(string.len())?;
        self.put(string)
    }

    /// Two bytes of what was written before, for a number that is known only now.
    ///
    /// # Errors
    /// When they were not written yet, or the number is too large.
    pub fn count16_at(&mut self, at: usize, count: usize) -> Result<(), Full> {
        let count: u16 = count.try_into().map_err(|_| Full)?;
        self.room[..self.at].get_mut(at..at + 2).ok_or(Full)?.copy_from_slice(&count.to_le_bytes());
        Ok(())
    }

    /// The same for four bytes.
    ///
    /// # Errors
    /// When they were not written yet, or the number is too large.
    pub fn count32_at(&mut self, at: usize, count: usize) -> Result<(), Full> {
        let count: u32 = count.try_into().map_err(|_| Full)?;
        self.room[..self.at].get_mut(at..at + 4).ok_or(Full)?.copy_from_slice(&count.to_le_bytes());
        Ok(())
    }

    /// Puts a string in front of what was written from `at` on.
    ///
    /// # Errors
    /// When there is no room, or the string is too long.
    pub fn insert_string16(&mut self, at: usize, string: &[u8]) -> Result<(), Full> {
        let (length, end) = (string.len() + 2, self.at);
        if end + length > self.room.len() {
            return Err(Full);
        }
        self.room.copy_within(at..end, at + length);
        self.at = at;
        self.string16(string)?;
        self.at = end + length;
        Ok(())
    }
}
