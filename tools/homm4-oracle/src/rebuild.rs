//! Takes the bytes of each kind apart and puts them together again.

use std::fmt::Display;

use homm4_image::{ActorSequence, AdvObject, Animation, CombatObject, Font, Layers, RawBitmap, Terrain, Transitions};
use homm4_read::{Full, Reader, Writer};
use homm4_resource::{
    AdvActor, Battlefield, Castle, CombatActor, HighScores, ObstacleTable, Sound, StringTable, Table,
};

use crate::archive::Failure;

/// Reads one file of a kind, writes it from what was read, and says how many bytes came back, or nothing if there is no
/// writer. A failure if they are not the same.
pub fn rebuild(kind: &str, bytes: &[u8]) -> Option<Result<usize, Failure>> {
    let mut reader = Reader::new(bytes);
    let reader = &mut reader;
    // Bytes that come out too many must show, too.
    let mut room = vec![0; bytes.len() + 64];
    let mut writer = Writer::new(&mut room);
    let writer = &mut writer;
    let result = match kind {
        "actor_sequence" => both(ActorSequence::read(reader), |actor| actor.write(writer)),
        "adv_actor" => both(AdvActor::read(reader), |actor| actor.write(writer)),
        "adv_object" => both(AdvObject::read(reader), |object| object.write(writer)),
        "animation" => both(Animation::read(reader), |animation| animation.write(writer)),
        "battlefield_preset_map" => {
            let field = Battlefield::read(reader);
            let layers = field.as_ref().ok().and_then(|field| rebuild("layers", field.layers));
            both(field, |field| field.write(writer)).and_then(|()| layers.transpose().map(drop))
        }
        "bitmap_raw" => both(RawBitmap::read(reader), |bitmap| bitmap.write(writer)),
        "castle" => both(Castle::read(reader), |castle| castle.write(writer)),
        "combat_actor" => both(CombatActor::read(reader), |actor| actor.write(writer)),
        "combat_header_table_cache" => both(ObstacleTable::read(reader), |table| table.write(writer)),
        "combat_object" => both(CombatObject::read(reader), |object| object.write(writer)),
        "font" => both(Font::read(reader), |font| font.write(writer)),
        "high_scores" => both(HighScores::read(reader), |scores| scores.write(writer)),
        "layers" => both(Layers::read(reader), |layers| layers.write(writer)),
        "sound" => both(Sound::read(reader), |sound| sound.write(writer)),
        "strings" => both(StringTable::read(reader), |table| table.write(writer)),
        "table" => both(Table::read(reader), |table| table.write(writer)),
        "terrain" => both(Terrain::read(reader), |terrain| terrain.write(writer)),
        "transition" => both(Transitions::read(reader), |transitions| transitions.write(writer)),
        _ => return None,
    };
    let length = writer.at();
    Some(result.and_then(|()| {
        let new = &room[..length];
        if new == bytes {
            return Ok(length);
        }
        let same = new.iter().zip(bytes).take_while(|(new, old)| new == old).count();
        Err(format!("{length} of {} bytes come back, and differ from {same:#x} on", bytes.len()))
    }))
}

fn both<T>(read: Result<T, impl Display>, write: impl FnOnce(&T) -> Result<(), Full>) -> Result<(), Failure> {
    write(&read.map_err(|error| error.to_string())?).map_err(|error| error.to_string())
}
