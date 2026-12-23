//! The reader of each kind.

use homm4_image::{ActorSequence, AdvObject, Animation, CombatObject, Font, Layers, RawBitmap, Terrain, Transitions};
use homm4_read::Reader;
use homm4_resource::{
    AdvActor, Battlefield, Castle, CombatActor, Error, HighScores, ObstacleTable, Sound, StringTable, Table,
};

use crate::archive::Failure;

/// Reads one file of a kind and says how many bytes its reader used, or nothing if there is no reader.
pub fn read(kind: &str, bytes: &[u8]) -> Option<Result<usize, Failure>> {
    let mut reader = Reader::new(bytes);
    let result = resource(kind, &mut reader).or_else(|| image(kind, &mut reader))?;
    Some(result.map(|()| reader.at()))
}

fn resource(kind: &str, reader: &mut Reader<'_>) -> Option<Result<(), Failure>> {
    let result: Result<(), Error> = match kind {
        "adv_actor" => AdvActor::read(reader).map(drop),
        "battlefield_preset_map" => Battlefield::read(reader).map(drop),
        "castle" => Castle::read(reader).map(drop),
        "combat_actor" => CombatActor::read(reader).map(drop),
        "combat_header_table_cache" => ObstacleTable::read(reader).map(drop),
        "high_scores" => HighScores::read(reader).map(drop),
        "sound" => Sound::read(reader).map(drop),
        "strings" => StringTable::read(reader).map(drop),
        "table" => Table::read(reader).map(drop),
        _ => return None,
    };
    Some(result.map_err(|error| error.to_string()))
}

/// Also compares the stored blocks of each layer with its alpha: the game trusts them.
fn image(kind: &str, reader: &mut Reader<'_>) -> Option<Result<(), Failure>> {
    let layers = match kind {
        "actor_sequence" => ActorSequence::read(reader).map(|actor| Some(actor.image.layers)),
        "adv_object" => AdvObject::read(reader).map(|object| Some(object.image.layers)),
        "animation" => Animation::read(reader).map(|animation| Some(animation.layers)),
        "bitmap_raw" => RawBitmap::read(reader).map(|_| None),
        "combat_object" => CombatObject::read(reader).map(|object| Some(object.image.layers)),
        "font" => Font::read(reader).map(|_| None),
        "layers" => Layers::read(reader).map(Some),
        "terrain" => Terrain::read(reader).map(|_| None),
        "transition" => Transitions::read(reader).map(|_| None),
        _ => return None,
    };
    Some(match layers {
        Err(error) => Err(error.to_string()),
        Ok(Some(layers)) if !layers.iter().all(|layer| layer.blocks_are_right()) => {
            Err("the blocks of a layer do not agree with its alpha".to_owned())
        }
        Ok(_) => Ok(()),
    })
}
