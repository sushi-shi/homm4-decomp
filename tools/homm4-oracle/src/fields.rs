//! What a reader found, one field in a line: the text that is compared with the one of the game's own reader.
//!
//! `tools/parity/parity.cpp` describes it and writes the same.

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
    let result = match kind {
        "strings" => StringTable::read(&mut reader).map(|strings| {
            fields.table(&strings.table);
            fields.number("order", strings.order.len());
            strings.order.iter().for_each(|row| fields.number("row", row));
        }),
        "table" => Table::read(&mut reader).map(|table| fields.table(&table)),
        _ => return Err(format!("no fields for the kind {kind}")),
    };
    if result.is_err() {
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

    fn table(&mut self, table: &Table<'_>) {
        self.number("rows", table.rows.len());
        for cells in table.rows.iter() {
            self.number("cells", cells.len());
            cells.iter().for_each(|cell| self.text("cell", cell));
        }
    }
}
