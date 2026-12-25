//! Takes the bytes of each kind apart and puts them together again.

use std::fmt::Display;

use homm4_image::{ActorSequence, AdvObject, Animation, CombatObject, Font, Layers, RawBitmap, Terrain, Transitions};
use homm4_map::{Brushes, Campaign, Map, Memory, Palette};
use homm4_read::{Full, Reader, Writer};
use homm4_resource::{
    AdvActor, Battlefield, Castle, CombatActor, HighScores, ObstacleTable, Sound, StringTable, Table,
};
use homm4_save::{FinishedCampaign, Part, SavedGame, Versioned};

use crate::archive::Failure;
use crate::{campaign, repack, saved};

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
        "brushes" => both(Brushes::read(reader), |brushes| brushes.write(writer)),
        "castle" => both(Castle::read(reader), |castle| castle.write(writer)),
        "combat_actor" => both(CombatActor::read(reader), |actor| actor.write(writer)),
        "combat_header_table_cache" => both(ObstacleTable::read(reader), |table| table.write(writer)),
        "combat_object" => both(CombatObject::read(reader), |object| object.write(writer)),
        "cross_campaign_carryover" => {
            let campaign = Versioned::<FinishedCampaign>::from_member(reader);
            let packages = campaign.as_ref().map_or(Ok(()), |campaign| saved::packages(|view| campaign.show(view)));
            both(campaign, |campaign| campaign.write(writer)).and(packages)
        }
        "font" => both(Font::read(reader), |font| font.write(writer)),
        "game_maps" => {
            let file = campaign::member(&mut Reader::new(bytes)).and_then(|file| rebuild("h4c", &file).transpose());
            both(Memory::read(reader), |memory| memory.write(writer)).and(file.map(drop))
        }
        "h4c" => maps(bytes).and_then(|maps| {
            let maps: Vec<&[u8]> = maps.iter().map(Vec::as_slice).collect();
            both(Campaign::read(reader), |campaign| campaign.write(&maps, writer))
        }),
        "high_scores" => both(HighScores::read(reader), |scores| scores.write(writer)),
        "layers" => both(Layers::read(reader), |layers| layers.write(writer)),
        "map" => both(Map::read(reader), |map| map.write(writer)),
        "palette" => both(Palette::read(reader), |palette| palette.write(writer)),
        "saved_game" => {
            let game = SavedGame::read(reader);
            let packages = game.as_ref().map_or(Ok(()), |game| saved::packages(|view| game.show(view)));
            both(game, |game| game.write(writer)).and(packages)
        }
        "sound" => both(Sound::read(reader), |sound| sound.write(writer)),
        "strings" => both(StringTable::read(reader), |table| table.write(writer)),
        "table" => both(Table::read(reader), |table| table.write(writer)),
        "terrain" => both(Terrain::read(reader), |terrain| terrain.write(writer)),
        "transition" => both(Transitions::read(reader), |transitions| transitions.write(writer)),
        _ => return None,
    };
    let length = writer.at();
    Some(result.and_then(|()| compare(&room[..length], bytes)).map(|()| length))
}

fn compare(new: &[u8], old: &[u8]) -> Result<(), Failure> {
    if new == old {
        return Ok(());
    }
    let same = new.iter().zip(old).take_while(|(new, old)| new == old).count();
    Err(format!("{} of {} bytes come back, and differ from {same:#x} on", new.len(), old.len()))
}

/// The maps of a campaign, each written from what was read, compared, and packed again.
fn maps(file: &[u8]) -> Result<Vec<Vec<u8>>, Failure> {
    let campaign = Campaign::read(&mut Reader::new(file)).map_err(|error| error.to_string())?;
    let mut packer = repack::packer();
    let maps = campaign::unpack(&campaign)?;
    let maps = maps.iter().enumerate().map(|(number, map)| {
        if let Some(Err(failure)) = rebuild("map", map) {
            return Err(format!("map {number}: {failure}"));
        }
        Ok(repack::pack(&mut packer, map))
    });
    maps.collect()
}

fn both<T>(read: Result<T, impl Display>, write: impl FnOnce(&T) -> Result<(), Full>) -> Result<(), Failure> {
    write(&read.map_err(|error| error.to_string())?).map_err(|error| error.to_string())
}
