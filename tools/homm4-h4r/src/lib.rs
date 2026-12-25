#![no_std]
#![forbid(unsafe_code)]
//! Index of a Heroes IV resource archive.
//!
//! ```text
//! 0        'H' '4' 'R'  version
//! 4        offset of the directory
//! 8        members and unused gaps, in any order
//! offset   count, then one record for each member
//! ```
//!
//! The directory is written wherever it fits, so it can stand before, between or behind the members.
//! The caller reads the header, then the bytes from the directory to the end of the file; members are read
//! by their extent. An archive of 600 MB therefore never has to be in memory.
//!
//! Follows `t_resource_file_dir::read` at `0x00801450`, which accepts versions 2 to 5.

mod block;
mod deflate;
mod gzip;

use core::fmt;

use homm4_read::Reader;

pub use gzip::{room, NoRoom, Packer};

/// Bytes of the header.
pub const HEADER_SIZE: usize = 8;

/// Versions of the directory record; each adds a field to the one before.
#[derive(Clone, Copy, Debug, PartialEq, Eq, PartialOrd, Ord)]
pub enum Version {
    /// Offset, size, time, name and source path. The member is gzip.
    V2 = 2,
    /// Adds the name of the member this one is an alias of.
    V3,
    /// Adds the unpacked size.
    V4,
    /// Adds the packing method.
    V5,
}

/// Why an archive cannot be read.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Error {
    /// The file does not start with `H4R`, or ends inside the header.
    NotAnArchive,
    /// The game refuses this version.
    UnknownVersion(u8),
    /// The directory ends inside the record with this number.
    DirectoryEnds(u32),
    /// The record with this number has a packing method that no archive of the game uses.
    UnknownMethod(u32, u32),
    /// The member of the record with this number does not lie inside the file.
    MemberOutside(u32),
}

impl fmt::Display for Error {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match *self {
            Self::NotAnArchive => write!(f, "not an H4R archive"),
            Self::UnknownVersion(version) => write!(f, "version {version} is not 2 to 5"),
            Self::DirectoryEnds(record) => write!(f, "the directory ends inside record {record}"),
            Self::UnknownMethod(record, method) => write!(f, "record {record} has the unknown packing method {method}"),
            Self::MemberOutside(record) => write!(f, "the member of record {record} is outside the file"),
        }
    }
}

impl core::error::Error for Error {}

/// The first eight bytes of an archive.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Header {
    /// Layout of the directory records.
    pub version: Version,
    /// Where the directory starts in the file.
    pub directory: u32,
}

impl Header {
    /// Reads the header.
    ///
    /// # Errors
    /// When the bytes are not the start of an archive the game accepts.
    pub fn parse(bytes: &[u8]) -> Result<Self, Error> {
        let Some(&[b'H', b'4', b'R', version, a, b, c, d]) = bytes.first_chunk::<HEADER_SIZE>() else {
            return Err(Error::NotAnArchive);
        };
        let version = match version {
            2 => Version::V2,
            3 => Version::V3,
            4 => Version::V4,
            5 => Version::V5,
            other => return Err(Error::UnknownVersion(other)),
        };
        Ok(Self { version, directory: u32::from_le_bytes([a, b, c, d]) })
    }
}

/// Bytes of a member in the file.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Extent {
    /// Offset in the file.
    pub offset: u32,
    /// Length as packed.
    pub size: u32,
}

/// What a directory record stands for.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Content<'a> {
    /// Another name for the member with this name.
    Alias(&'a [u8]),
    /// The bytes as they are.
    Stored(Extent),
    /// A gzip file.
    Gzip {
        /// The packed bytes.
        extent: Extent,
        /// Size after unpacking. Before version 4 the game takes it from the last four bytes of the gzip file.
        unpacked: Option<u32>,
    },
}

/// One record of the directory.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Entry<'a> {
    /// Name such as `actor_sequence.Air_Elemental.combat.die.east.h4d`. The game ignores case.
    pub name: &'a [u8],
    /// Folder of the source file on the developers' machine.
    pub source: &'a [u8],
    /// Time of the source file, in seconds since 1970.
    pub modified: u32,
    /// The member itself.
    pub content: Content<'a>,
}

/// A directory whose records have all been read once.
#[derive(Clone, Copy, Debug)]
pub struct Directory<'a> {
    records: Records<'a>,
}

impl<'a> Directory<'a> {
    /// Reads the directory: `bytes` starts at [`Header::directory`], `archive_size` is the size of the file.
    ///
    /// # Errors
    /// When a record is cut off, uses an unknown packing method, or names bytes outside the file.
    pub fn parse(header: Header, bytes: &'a [u8], archive_size: u64) -> Result<Self, Error> {
        let mut reader = Reader::new(bytes);
        let left = reader.u32().map_err(|_| Error::DirectoryEnds(0))?;
        let records = Records { version: header.version, archive_size, next: 0, left, reader };
        let mut check = records;
        while check.left > 0 {
            check.read()?;
        }
        Ok(Self { records })
    }

    /// Number of records.
    #[must_use]
    pub fn len(&self) -> u32 {
        self.records.left
    }

    /// Whether the archive has no member.
    #[must_use]
    pub fn is_empty(&self) -> bool {
        self.len() == 0
    }

    /// The records in the order of the file.
    #[must_use]
    pub fn entries(&self) -> Records<'a> {
        self.records
    }
}

/// Iterator over the records of a [`Directory`].
#[derive(Clone, Copy, Debug)]
pub struct Records<'a> {
    version: Version,
    archive_size: u64,
    next: u32,
    left: u32,
    reader: Reader<'a>,
}

impl<'a> Records<'a> {
    // v2  offset size          time name source
    // v3  offset size          time name source alias
    // v4  offset size unpacked time name source alias
    // v5  offset size unpacked time name source alias method
    fn read(&mut self) -> Result<Entry<'a>, Error> {
        let record = self.next;
        let cut = |_| Error::DirectoryEnds(record);
        let Self { version, ref mut reader, .. } = *self;
        let extent = Extent { offset: reader.u32().map_err(cut)?, size: reader.u32().map_err(cut)? };
        let unpacked = if version >= Version::V4 { Some(reader.u32().map_err(cut)?) } else { None };
        let modified = reader.u32().map_err(cut)?;
        let name = reader.string16().map_err(cut)?;
        let source = reader.string16().map_err(cut)?;
        let alias = if version >= Version::V3 { reader.string16().map_err(cut)? } else { &[] };
        let method = if version >= Version::V5 { reader.u32().map_err(cut)? } else { 3 };
        let content = match (alias, method) {
            ([], 1) => Content::Stored(extent),
            ([], 3) => Content::Gzip { extent, unpacked },
            ([], other) => return Err(Error::UnknownMethod(record, other)),
            (alias, _) => Content::Alias(alias),
        };
        if let Content::Stored(extent) | Content::Gzip { extent, .. } = content {
            if u64::from(extent.offset) + u64::from(extent.size) > self.archive_size {
                return Err(Error::MemberOutside(record));
            }
        }
        self.next += 1;
        self.left -= 1;
        Ok(Entry { name, source, modified, content })
    }
}

impl<'a> Iterator for Records<'a> {
    type Item = Entry<'a>;

    fn next(&mut self) -> Option<Entry<'a>> {
        if self.left == 0 {
            return None;
        }
        self.read().ok()
    }
}
