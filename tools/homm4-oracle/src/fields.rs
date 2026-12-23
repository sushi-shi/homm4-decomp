//! What a reader found, one field in a line: the text that is compared with the one of the game's own reader.
//!
//! `tools/parity/parity.cpp` describes it and writes the same.

mod map;
mod small;

use std::fmt::{Display, Write};

use homm4_read::Reader;

use crate::archive::Failure;

/// The fields of a file of a kind, or `refused`.
///
/// # Errors
/// When there is no reader for the kind.
pub fn fields(kind: &str, bytes: &[u8]) -> Result<String, Failure> {
    let mut reader = Reader::new(bytes);
    let mut fields = Fields(String::new());
    let read = match kind {
        "adv_actor" => fields.adv_actor(&mut reader).is_ok(),
        "battlefield_preset_map" => fields.battlefield(&mut reader).is_ok(),
        "brushes" => fields.brushes(&mut reader).is_ok(),
        "castle" => fields.castle(&mut reader).is_ok(),
        "combat_actor" => fields.combat_actor(&mut reader).is_ok(),
        "combat_header_table_cache" => fields.obstacles(&mut reader).is_ok(),
        "game_maps" => fields.member(&mut reader).is_ok(),
        "h4c" => fields.campaign(&mut reader).is_ok(),
        "high_scores" => fields.high_scores(&mut reader).is_ok(),
        "palette" => fields.palette(&mut reader).is_ok(),
        "sound" => fields.sound(&mut reader).is_ok(),
        "strings" => fields.strings(&mut reader).is_ok(),
        "table" => fields.table(&mut reader).is_ok(),
        _ => return Err(format!("no fields for the kind {kind}")),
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

    /// Bytes that another reader takes apart: how many, and their FNV-1a hash of 64 bits.
    fn bytes(&mut self, label: &str, bytes: &[u8]) {
        let hash = |hash: u64, &byte: &u8| (hash ^ u64::from(byte)).wrapping_mul(0x0100_0000_01b3);
        let hash = bytes.iter().fold(0xcbf2_9ce4_8422_2325, hash);
        self.numbers(label, [bytes.len().to_string(), format!("{hash:016x}")]);
    }
}
