//! The reader of each kind.

use std::fmt::Display;

use homm4_image::{ActorSequence, AdvObject, Animation, CombatObject, Font, Layers, RawBitmap, Terrain, Transitions};
use homm4_map::{Boxed, Brushes, Palette};
use homm4_read::Reader;
use homm4_resource::{
    AdvActor, Battlefield, Castle, CombatActor, HighScores, ObstacleTable, Sound, StringTable, Table,
};
use homm4_save::{FinishedCampaign, Part, SavedGame, Versioned};

use crate::archive::{latin1, Failure};
use crate::{campaign, saved};

/// Reads one file of a kind and says how many bytes its reader used, or nothing if there is no reader.
pub fn read(kind: &str, bytes: &[u8]) -> Option<Result<usize, Failure>> {
    let mut reader = Reader::new(bytes);
    let result = data(kind, &mut reader).or_else(|| image(kind, &mut reader))?;
    Some(result.map(|()| reader.at()))
}

fn data(kind: &str, reader: &mut Reader<'_>) -> Option<Result<(), Failure>> {
    Some(match kind {
        "adv_actor" => checked(AdvActor::read(reader)),
        "battlefield_preset_map" => checked(Battlefield::read(reader)),
        "brushes" => checked(Brushes::read(reader)),
        "castle" => checked(Castle::read(reader)),
        "combat_actor" => checked(CombatActor::read(reader)),
        "combat_header_table_cache" => checked(ObstacleTable::read(reader)),
        "cross_campaign_carryover" => Versioned::<FinishedCampaign>::from_member(reader)
            .map_err(|error| error.to_string())
            .and_then(|campaign| saved::packages(|view| campaign.show(view))),
        "game_maps" => campaign::member(reader).and_then(|file| campaign::read(&mut Reader::new(&file))),
        "h4c" => campaign::read(reader),
        "high_scores" => checked(HighScores::read(reader)),
        "palette" => palette(reader),
        "saved_game" => SavedGame::read(reader)
            .map_err(|error| error.to_string())
            .and_then(|game| saved::packages(|view| game.show(view))),
        "sound" => checked(Sound::read(reader)),
        "strings" => checked(StringTable::read(reader)),
        "table" => checked(Table::read(reader)),
        _ => return None,
    })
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
