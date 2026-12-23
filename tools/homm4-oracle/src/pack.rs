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
use std::io::{BufWriter, Write};
use std::path::Path;

use homm4_read::{Ends, Reader};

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

/// Writes the fields of every member of a pack, as the Rust readers find them.
pub fn read(pack: &Path, path: &Path) -> Result<(), Failure> {
    let fail = |error: &dyn std::fmt::Display| format!("{}: {error}", pack.display());
    let bytes = std::fs::read(pack).map_err(|e| fail(&e))?;
    let mut reader = Reader::new(&bytes);
    let mut text = String::new();
    while !reader.rest().is_empty() {
        let (kind, name, bytes) = member(&mut reader).map_err(|e| fail(&e))?;
        text += &format!("@ {} {}\n", latin1(kind), latin1(name));
        text.push_str(&fields(&latin1(kind), bytes)?);
    }
    std::fs::write(path, text).map_err(|e| format!("{}: {e}", path.display()))
}

fn member<'a>(reader: &mut Reader<'a>) -> Result<(&'a [u8], &'a [u8], &'a [u8]), Ends> {
    let kind = reader.string16()?;
    let name = reader.string16()?;
    let size = reader.u32()?;
    Ok((kind, name, reader.take(size as usize)?))
}
