//! The reader of each kind.

use homm4_read::Reader;
use homm4_resource::{
    AdvActor, Battlefield, Castle, CombatActor, Error, HighScores, ObstacleTable, Sound, StringTable, Table,
};

use crate::archive::Failure;
use crate::campaign;

/// Reads one file of a kind and says how many bytes its reader used, or nothing if there is no reader.
pub fn read(kind: &str, bytes: &[u8]) -> Option<Result<usize, Failure>> {
    let mut reader = Reader::new(bytes);
    let result: Result<(), Error> = match kind {
        "adv_actor" => AdvActor::read(&mut reader).map(drop),
        "battlefield_preset_map" => Battlefield::read(&mut reader).map(drop),
        "castle" => Castle::read(&mut reader).map(drop),
        "combat_actor" => CombatActor::read(&mut reader).map(drop),
        "combat_header_table_cache" => ObstacleTable::read(&mut reader).map(drop),
        "high_scores" => HighScores::read(&mut reader).map(drop),
        "sound" => Sound::read(&mut reader).map(drop),
        "strings" => StringTable::read(&mut reader).map(drop),
        "table" => Table::read(&mut reader).map(drop),
        "game_maps" => return Some(campaign::file(bytes).and_then(|file| campaign::read(&file)).map(|_| bytes.len())),
        "h4c" => return Some(campaign::read(bytes)),
        _ => return None,
    };
    Some(result.map(|()| reader.at()).map_err(|error| error.to_string()))
}
