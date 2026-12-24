//! What a reader found, one field in a line: the text that is compared with the one of the game's own reader.
//!
//! `tools/parity/parity.cpp` describes it and writes the same. [`image`] and [`map`] say how images and maps are
//! written. The kind `archive` is the directory of an archive itself.

mod image;
mod map;
mod small;

use std::fmt::{Display, Write as _};
use std::fs::File;
use std::io::{BufWriter, Write as _};
use std::path::{Path, PathBuf};

use homm4_h4r::{Content, Entry};
use homm4_read::Reader;

use crate::archive::{extent, latin1, Archive, Failure};
use crate::{census, loose};

/// Writes the fields of every member and loose file of a kind. Holds one of them at a time. Gives the files that have
/// one.
pub fn write(archives: &[Archive], files: &[loose::File], kind: &str, path: &Path) -> Result<Vec<PathBuf>, Failure> {
    let fail = |error: std::io::Error| format!("{}: {error}", path.display());
    let mut out = BufWriter::new(File::create(path).map_err(fail)?);
    let mut sources = Vec::new();
    for archive in archives {
        if kind == "archive" {
            let mut fields = Fields(String::new());
            fields.archive(archive);
            write!(out, "@ archive {}\n{}", archive.name(), fields.0).map_err(fail)?;
            sources.push(archive.path().to_owned());
            continue;
        }
        let mut entries = archive.entries();
        entries.retain(|entry| extent(entry).is_some() && census::kind(entry.name) == kind);
        entries.sort_by_key(|entry| extent(entry).map(|extent| extent.offset));
        for entry in &entries {
            let bytes = archive.unpack(entry, archive.packed(entry)?)?.unwrap_or_default();
            let fields = fields(kind, &bytes)?;
            write!(out, "@ {kind} {}/{}\n{fields}", archive.name(), latin1(entry.name)).map_err(fail)?;
        }
        if !entries.is_empty() {
            sources.push(archive.path().to_owned());
        }
    }
    for file in files.iter().filter(|file| file.kind == kind) {
        let name = file.path().file_name().unwrap_or_default().to_string_lossy();
        write!(out, "@ {kind} {name}\n{}", fields(kind, &file.bytes()?)?).map_err(fail)?;
        sources.push(file.path().to_owned());
    }
    out.flush().map_err(fail)?;
    Ok(sources)
}

/// The fields of a file of a kind, or `refused`.
///
/// # Errors
/// When there is no reader for the kind.
pub fn fields(kind: &str, bytes: &[u8]) -> Result<String, Failure> {
    let mut reader = Reader::new(bytes);
    let mut fields = Fields(String::new());
    let read = match kind {
        "adv_actor" => fields.adv_actor(&mut reader).is_ok(),
        "battlefield_preset_map" => fields.battlefield(&mut reader).is_some(),
        "brushes" => fields.editor_brushes(&mut reader).is_ok(),
        "castle" => fields.castle(&mut reader).is_ok(),
        "combat_actor" => fields.combat_actor(&mut reader).is_ok(),
        "combat_header_table_cache" => fields.obstacles(&mut reader).is_ok(),
        "game_maps" => fields.member(&mut reader).is_ok(),
        "h4c" => fields.campaign(&mut reader).is_ok(),
        "high_scores" => fields.high_scores(&mut reader).is_ok(),
        "palette" => fields.editor_palette(&mut reader).is_ok(),
        "sound" => fields.sound(&mut reader).is_ok(),
        "strings" => fields.strings(&mut reader).is_ok(),
        "table" => fields.table(&mut reader).is_ok(),
        _ => image::image(&mut fields, kind, &mut reader).ok_or_else(|| format!("no fields for the kind {kind}"))?,
    };
    if !read {
        return Ok("refused\n".to_owned());
    }
    fields.number("rest", bytes.len() - reader.at());
    Ok(fields.0)
}

/// The lines so far.
struct Fields(String);

impl Fields {
    fn archive(&mut self, archive: &Archive) {
        let entries = archive.entries();
        self.number("version", archive.version());
        self.number("directory", archive.directory());
        self.number("entries", entries.len());
        for Entry { name, source, modified, content } in entries {
            self.text("name", name);
            self.text("source", source);
            self.number("date", modified);
            let (alias, stored) = match content {
                Content::Alias(target) => (target, None),
                Content::Stored(extent) => (&b""[..], Some((extent, Some(extent.size), 1))),
                Content::Gzip { extent, unpacked } => (&b""[..], Some((extent, unpacked, 3))),
            };
            self.text("alias", alias);
            let Some((extent, unpacked, compression)) = stored else { continue };
            self.number("offset", extent.offset);
            self.number("length", extent.size);
            self.number("unpacked", unpacked.map_or_else(|| "unknown".to_owned(), |size| size.to_string()));
            self.number("compression", compression);
        }
    }

    fn number(&mut self, label: &str, value: impl Display) {
        self.numbers(label, [value]);
    }

    /// Some numbers in one line; only the label if there are none.
    fn numbers(&mut self, label: &str, values: impl IntoIterator<Item = impl Display>) {
        self.0.push_str(label);
        values.into_iter().for_each(|value| write!(self.0, " {value}").expect("a string takes everything"));
        self.0.push('\n');
    }

    fn flag(&mut self, label: &str, value: bool) {
        self.number(label, u8::from(value));
    }

    fn text(&mut self, label: &str, value: &[u8]) {
        write!(self.0, "{label} \"").expect("a string takes everything");
        for &byte in value {
            match byte {
                b'"' | b'\\' | ..0x20 | 0x7f.. => write!(self.0, "\\{byte:02x}").expect("a string takes everything"),
                _ => self.0.push(byte.into()),
            }
        }
        self.0.push_str("\"\n");
    }

    /// Bytes that are not taken apart: how many, and their CRC.
    fn block(&mut self, label: &str, bytes: &[u8]) {
        let mut crc = flate2::Crc::new();
        crc.update(bytes);
        self.number(label, format_args!("#{} {:08x}", bytes.len(), crc.sum()));
    }
}
