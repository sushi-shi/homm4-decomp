//! Members of archives as one file, so that the game's own readers can take them.
//!
//! ```text
//! pack      member...
//! member    size(2) kind  size(2) name  size(4) bytes
//! ```
//!
//! The name is `ARCHIVE/MEMBER`, or the path of a loose file, whose bytes are then unpacked.
//! `tools/parity/parity.cpp` reads the same file.

use std::fs::File;
use std::io::{BufRead, BufReader, BufWriter, Read, Write};
use std::path::Path;

use crate::archive::{extent, latin1, Archive, Failure};
use crate::census::kind;
use crate::fields::fields;
use crate::loose;

/// Writes every member and loose file of a kind; says how many there are.
pub fn write(archives: &[Archive], files: &[loose::File], wanted: &str, path: &Path) -> Result<usize, Failure> {
    let fail = |error: std::io::Error| format!("{}: {error}", path.display());
    let mut pack = BufWriter::new(File::create(path).map_err(fail)?);
    let mut count = 0;
    let mut add = |name: &[u8], bytes: &[u8]| {
        let too_long = |_| format!("{}: too long for a pack", latin1(name));
        pack.write_all(&u16::try_from(wanted.len()).map_err(too_long)?.to_le_bytes()).map_err(fail)?;
        pack.write_all(wanted.as_bytes()).map_err(fail)?;
        pack.write_all(&u16::try_from(name.len()).map_err(too_long)?.to_le_bytes()).map_err(fail)?;
        pack.write_all(name).map_err(fail)?;
        pack.write_all(&u32::try_from(bytes.len()).map_err(too_long)?.to_le_bytes()).map_err(fail)?;
        pack.write_all(bytes).map_err(fail)?;
        count += 1;
        Ok::<_, Failure>(())
    };
    for archive in archives {
        let mut entries = archive.entries();
        entries.retain(|entry| kind(entry.name) == wanted);
        entries.sort_by_key(|entry| extent(entry).map(|extent| extent.offset));
        for entry in entries {
            let Some(bytes) = archive.unpack(&entry, archive.packed(&entry)?)? else { continue };
            add(&[archive.name().as_bytes(), b"/", entry.name].concat(), &bytes)?;
        }
    }
    for file in files.iter().filter(|file| file.kind == wanted) {
        add(file.name().as_bytes(), &file.bytes()?)?;
    }
    pack.flush().map_err(fail)?;
    Ok(count)
}

/// Writes the fields of every member of a pack, as the Rust readers find them. Holds one member at a time.
pub fn read(pack: &Path, path: &Path) -> Result<(), Failure> {
    let fail = |error: std::io::Error| format!("{}: {error}", pack.display());
    let fail_to_write = |error: std::io::Error| format!("{}: {error}", path.display());
    let mut pack = BufReader::new(File::open(pack).map_err(fail)?);
    let mut file = BufWriter::new(File::create(path).map_err(fail_to_write)?);
    while !pack.fill_buf().map_err(fail)?.is_empty() {
        let (kind, name, bytes) = member(&mut pack).map_err(fail)?;
        let fields = fields(&latin1(&kind), &bytes)?;
        write!(file, "@ {} {}\n{fields}", latin1(&kind), latin1(&name)).map_err(fail_to_write)?;
    }
    file.flush().map_err(fail_to_write)
}

fn member(pack: &mut impl Read) -> std::io::Result<(Vec<u8>, Vec<u8>, Vec<u8>)> {
    let mut take = |size: usize| {
        let mut bytes = vec![0; size];
        pack.read_exact(&mut bytes).map(|()| bytes)
    };
    let mut string = |size: usize| {
        let size = take(size)?.iter().rev().fold(0, |size, byte| size << 8 | usize::from(*byte));
        take(size)
    };
    Ok((string(2)?, string(2)?, string(4)?))
}
