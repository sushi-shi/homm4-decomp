//! The reader of each kind.

use std::fmt::Display;

use homm4_map::{Boxed, Brushes, Palette};
use homm4_read::Reader;
use homm4_resource::{
    AdvActor, Battlefield, Castle, CombatActor, HighScores, ObstacleTable, Sound, StringTable, Table,
};

use crate::archive::{latin1, Failure};
use crate::campaign;

/// Reads one file of a kind and says how many bytes its reader used, or nothing if there is no reader.
pub fn read(kind: &str, bytes: &[u8]) -> Option<Result<usize, Failure>> {
    let mut reader = Reader::new(bytes);
    let result = match kind {
        "adv_actor" => checked(AdvActor::read(&mut reader)),
        "battlefield_preset_map" => checked(Battlefield::read(&mut reader)),
        "brushes" => checked(Brushes::read(&mut reader)),
        "castle" => checked(Castle::read(&mut reader)),
        "combat_actor" => checked(CombatActor::read(&mut reader)),
        "combat_header_table_cache" => checked(ObstacleTable::read(&mut reader)),
        "game_maps" => campaign::member(&mut reader).and_then(|file| campaign::read(&mut Reader::new(&file))),
        "h4c" => campaign::read(&mut reader),
        "high_scores" => checked(HighScores::read(&mut reader)),
        "palette" => palette(&mut reader),
        "sound" => checked(Sound::read(&mut reader)),
        "strings" => checked(StringTable::read(&mut reader)),
        "table" => checked(Table::read(&mut reader)),
        _ => return None,
    };
    Some(result.map(|()| reader.at()))
}

fn checked<T>(result: Result<T, impl Display>) -> Result<(), Failure> {
    result.map(drop).map_err(|error| error.to_string())
}

/// A palette, whose entries must be read to their last byte too.
fn palette(reader: &mut Reader<'_>) -> Result<(), Failure> {
    let palette = Palette::read(reader).map_err(|error| error.to_string())?;
    for page in palette.pages.iter() {
        for group in page.groups.iter() {
            for (number, Boxed { unread, .. }) in group.entries.iter().enumerate() {
                if !unread.is_empty() {
                    let (page, group) = (latin1(page.name), latin1(group.name));
                    return Err(format!("{page}, {group}, entry {number}: {} bytes not read", unread.len()));
                }
            }
        }
    }
    Ok(())
}
