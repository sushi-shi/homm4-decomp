//! `sound`: the header of a sound and the extent of its data. The game plays the samples
//! with DirectSound; the Miles sound system only unpacks MP3 streams for it.
//!
//! ```text
//! kind(1)  version(2) bits(1) channels(1) rate(4) size(4) ?(2)      kind 0: size bytes of samples
//!                                                                   else    length(4), then an MP3 stream
//! ```

use homm4_read::{Full, Reader, Writer};

use crate::{version16, Error};

/// A sound.
///
/// Follows `t_sound_cache_data::do_read` at `0x0085dbd0` and `t_sound_header::read` at `0x0085b6c0`.
#[derive(Clone, Copy, Debug)]
pub struct Sound<'a> {
    /// Loudspeaker channels: 1 or 2.
    pub channels: u8,
    /// Bits of a sample after unpacking.
    pub bits_per_sample: u8,
    /// Samples of a channel in a second.
    pub samples_per_second: u32,
    /// Bytes of the samples after unpacking.
    pub size: u32,
    /// The reader only stores it. It is 1 in every file of the game but `sound.castle.chaos.die`, which has 3. In WAVE
    /// files 1 would be the number of the format PCM; that this is the same number is a guess.
    pub unknown: u16,
    /// How the samples are stored.
    pub encoding: Encoding,
    /// The samples or the MP3 stream.
    pub data: &'a [u8],
}

/// How the samples of a sound are stored.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Encoding {
    /// As they are.
    Pcm,
    /// As an MP3 stream.
    Mp3,
}

impl<'a> Sound<'a> {
    /// Reads a sound.
    ///
    /// # Errors
    /// When the version is unknown or the data ends early.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let encoding = if reader.u8()? == 0 { Encoding::Pcm } else { Encoding::Mp3 };
        version16(reader, 0)?;
        let bits_per_sample = reader.u8()?;
        let channels = reader.u8()?;
        let samples_per_second = reader.u32()?;
        let size = reader.u32()?;
        let unknown = reader.u16()?;
        let stored = match encoding {
            Encoding::Pcm => size,
            Encoding::Mp3 => reader.u32()?,
        };
        let data = reader.take(stored as usize)?;
        Ok(Self { channels, bits_per_sample, samples_per_second, size, unknown, encoding, data })
    }

    /// Writes the sound as it was read.
    ///
    /// # Errors
    /// When there is no room for the bytes.
    pub fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u8(u8::from(self.encoding == Encoding::Mp3))?;
        writer.u16(0)?;
        writer.put(&[self.bits_per_sample, self.channels])?;
        writer.u32(self.samples_per_second)?;
        writer.u32(self.size)?;
        writer.u16(self.unknown)?;
        if self.encoding == Encoding::Mp3 {
            writer.count32(self.data.len())?;
        }
        writer.put(self.data)
    }
}
