//! Runs the reader of each resource kind over every member.

use std::collections::BTreeMap;

use rayon::prelude::*;

use homm4_h4r::Entry;
use homm4_image::{ActorSequence, AdvObject, Animation, CombatObject, Font, Layers, RawBitmap, Terrain, Transitions};
use homm4_read::Reader;

use crate::archive::{extent, latin1, Archive, Failure};

/// Packed bytes held at once. Members are read one after the other, for the sake of hard disks, and checked in parallel.
const BATCH: usize = 64 << 20;

/// Outcome for one member.
enum Outcome {
    /// Another name for a member that is counted itself.
    Alias,
    /// Read to its last byte.
    Read(usize),
    /// Unpacked, but its kind has no reader yet.
    NoReader(usize),
    /// The reader refused it.
    Failed(Failure),
}

#[derive(Default)]
struct Count {
    read: usize,
    no_reader: usize,
    failed: usize,
    aliases: usize,
    bytes: usize,
}

/// Reads one member of a kind and says how many bytes its reader used, or nothing if there is no reader.
fn read(kind: &str, bytes: &[u8]) -> Option<Result<usize, Failure>> {
    let reader = &mut Reader::new(bytes);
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
        Ok(_) => Ok(reader.at()),
    })
}

/// Prints one line for each kind, or for the one asked for, and every failure. False if a member failed or none was found.
pub fn run(archives: &[Archive], only: Option<&str>) -> bool {
    let mut counts = BTreeMap::<String, Count>::new();
    let mut failures = Vec::new();
    for archive in archives {
        for (entry, outcome) in outcomes(archive, only) {
            let count = counts.entry(kind(entry.name)).or_default();
            match outcome {
                Outcome::Alias => count.aliases += 1,
                Outcome::Read(size) => (count.read, count.bytes) = (count.read + 1, count.bytes + size),
                Outcome::NoReader(size) => (count.no_reader, count.bytes) = (count.no_reader + 1, count.bytes + size),
                Outcome::Failed(failure) => {
                    count.failed += 1;
                    failures.push(failure);
                }
            }
        }
    }
    println!("{:<28}{:>8}{:>8}{:>10}{:>8}{:>14}", "kind", "read", "failed", "no reader", "alias", "bytes");
    for (kind, count) in &counts {
        let Count { read, failed, no_reader, aliases, bytes } = count;
        println!("{kind:<28}{read:>8}{failed:>8}{no_reader:>10}{aliases:>8}{bytes:>14}");
    }
    for failure in &failures {
        println!("{failure}");
    }
    failures.is_empty() && !counts.is_empty()
}

fn outcomes<'a>(archive: &'a Archive, only: Option<&str>) -> Vec<(Entry<'a>, Outcome)> {
    let mut entries = archive.entries();
    entries.retain(|entry| only.is_none_or(|only| kind(entry.name) == only));
    entries.sort_by_key(|entry| extent(entry).map(|extent| extent.offset));
    let mut outcomes = Vec::with_capacity(entries.len());
    let mut entries = entries.into_iter().peekable();
    while entries.peek().is_some() {
        let mut batch = Vec::new();
        let mut size = 0;
        while let Some(entry) = entries.next_if(|_| size < BATCH) {
            let packed = archive.packed(&entry);
            size += packed.as_ref().map_or(0, Vec::len);
            batch.push((entry, packed));
        }
        outcomes.par_extend(batch.into_par_iter().map(|(entry, packed)| {
            let outcome = packed.map_or_else(Outcome::Failed, |packed| check(archive, &entry, packed));
            (entry, outcome)
        }));
    }
    outcomes
}

fn check(archive: &Archive, entry: &Entry<'_>, packed: Vec<u8>) -> Outcome {
    let bytes = match archive.unpack(entry, packed) {
        Ok(None) => return Outcome::Alias,
        Ok(Some(bytes)) => bytes,
        Err(failure) => return Outcome::Failed(failure),
    };
    let fail = |what: String| Outcome::Failed(format!("{} {}: {what}", archive.name(), latin1(entry.name)));
    match read(&kind(entry.name), &bytes) {
        None => Outcome::NoReader(bytes.len()),
        Some(Err(failure)) => fail(failure),
        Some(Ok(used)) if used != bytes.len() => fail(format!("{used} of {} bytes read", bytes.len())),
        Some(Ok(used)) => Outcome::Read(used),
    }
}

/// `actor_sequence` of `actor_sequence.Air_Elemental.combat.die.east.h4d`.
pub fn kind(name: &[u8]) -> String {
    latin1(name.split(|&c| c == b'.').next().unwrap_or_default()).to_lowercase()
}
