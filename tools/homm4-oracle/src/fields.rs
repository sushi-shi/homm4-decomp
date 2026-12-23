//! What a reader found, one field in a line: the text that is compared with the one of the game's own reader.
//!
//! `tools/parity/parity.cpp` describes it and writes the same. [`image`] says how images are written.

mod image;

use std::fmt::Write;

use homm4_read::Reader;
use homm4_resource::{StringTable, Table};

use crate::archive::Failure;

/// The fields of a file of a kind, or `refused`.
///
/// # Errors
/// When there is no reader for the kind.
pub fn fields(kind: &str, bytes: &[u8]) -> Result<String, Failure> {
    let mut reader = Reader::new(bytes);
    let mut fields = Fields(String::new());
    let is_read = match kind {
        "strings" => StringTable::read(&mut reader)
            .map(|strings| {
                fields.table(&strings.table);
                fields.number("order", strings.order.len());
                strings.order.iter().for_each(|row| fields.number("row", row));
            })
            .is_ok(),
        "table" => Table::read(&mut reader).map(|table| fields.table(&table)).is_ok(),
        _ => image::image(&mut fields, kind, &mut reader).ok_or_else(|| format!("no fields for the kind {kind}"))?,
    };
    if !is_read {
        return Ok("refused\n".to_owned());
    }
    fields.number("rest", bytes.len() - reader.at());
    Ok(fields.0)
}

struct Fields(String);

impl Fields {
    fn number(&mut self, label: &str, value: impl std::fmt::Display) {
        writeln!(self.0, "{label} {value}").expect("a string takes everything");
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

    fn block(&mut self, label: &str, bytes: &[u8]) {
        let mut crc = flate2::Crc::new();
        crc.update(bytes);
        self.number(label, format_args!("#{} {:08x}", bytes.len(), crc.sum()));
    }

    fn table(&mut self, table: &Table<'_>) {
        self.number("rows", table.rows.len());
        for cells in table.rows.iter() {
            self.number("cells", cells.len());
            cells.iter().for_each(|cell| self.text("cell", cell));
        }
    }
}
