//! What lies behind one another in the file of an archive.
//!
//! ```text
//! header | directory | member 1 .. member n                          a new archive
//! header | gap | member 2 .. member n | gap | member 1 | directory   one that was changed: both were written anew
//! ```
//!
//! The game puts a member or the directory into the first gap that is large enough, `t_resource_file_dir::allocate`, and
//! leaves the bytes in the gaps as they were. So the order tells what was changed last, and a gap holds what stood there:
//! older members and older directories. Neither can be worked out from the members.

use std::fmt;
use std::ops::RangeInclusive;
use std::str::FromStr;

use homm4_h4r::HEADER_SIZE;

use crate::archive::{extent, latin1, Archive, Failure};

/// A stretch of the file.
#[derive(Clone, Debug, PartialEq, Eq)]
pub enum Part {
    /// The directory.
    Directory,
    /// Members with these numbers in the directory, in its order. Aliases among them have no bytes.
    Members(RangeInclusive<usize>),
    /// This many bytes that nothing names.
    Gap(u64),
}

/// The parts of the file behind its header.
///
/// # Errors
/// When two of them lie on the same bytes.
pub fn parts(archive: &Archive) -> Result<Vec<Part>, Failure> {
    let entries = archive.entries();
    let mut found: Vec<(u64, u64, Option<usize>)> = entries
        .iter()
        .enumerate()
        .filter_map(|(number, entry)| {
            extent(entry).map(|extent| (extent.offset.into(), extent.size.into(), Some(number)))
        })
        .collect();
    let directory = archive.directory_bytes().len();
    found.push((archive.directory().into(), directory as u64, None));
    found.sort_unstable();

    // The next member that has bytes of its own.
    let next = |number: usize| (number + 1..entries.len()).find(|&number| extent(&entries[number]).is_some());
    let mut parts = Vec::new();
    let mut end = HEADER_SIZE as u64;
    for (offset, size, number) in found {
        if offset < end {
            let what = number.map_or_else(|| "the directory".to_owned(), |number| latin1(entries[number].name));
            return Err(format!("{}: {what} at {offset} lies on what stands before it", archive.name()));
        }
        if offset > end {
            parts.push(Part::Gap(offset - end));
        }
        end = offset + size;
        match (number, parts.last_mut()) {
            (None, _) => parts.push(Part::Directory),
            (Some(number), Some(Part::Members(members))) if next(*members.end()) == Some(number) => {
                *members = *members.start()..=number;
            }
            (Some(number), _) => parts.push(Part::Members(number..=number)),
        }
    }
    if archive.size() > end {
        parts.push(Part::Gap(archive.size() - end));
    }
    Ok(parts)
}

impl fmt::Display for Part {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::Directory => write!(f, "directory"),
            Self::Members(members) => write!(f, "members\t{}\t{}", members.start(), members.end()),
            Self::Gap(size) => write!(f, "gap\t{size}"),
        }
    }
}

impl FromStr for Part {
    type Err = Failure;

    fn from_str(line: &str) -> Result<Self, Failure> {
        let number = |text: &str| text.parse().map_err(|error| format!("{text}: {error}"));
        match line.split('\t').collect::<Vec<_>>()[..] {
            ["directory"] => Ok(Self::Directory),
            ["members", first, last] => Ok(Self::Members(number(first)?..=number(last)?)),
            ["gap", size] => Ok(Self::Gap(size.parse().map_err(|error| format!("{size}: {error}"))?)),
            _ => Err(format!("not a part of an archive: {line}")),
        }
    }
}
