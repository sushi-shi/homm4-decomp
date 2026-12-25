//! Packs again what was unpacked, and looks whether the same bytes come out.

use std::io::Read;

use flate2::bufread::GzDecoder;
use homm4_h4r::{room, Content, Entry, Packer};
use homm4_map::Campaign;
use homm4_read::Reader;
use rayon::prelude::*;

use crate::archive::{directory, latin1, Archive, Failure};
use crate::campaign;
use crate::census::kind;
use crate::layout::{parts, Part};
use crate::loose::File;

/// The data as one gzip file, with the bytes that the game would write.
pub fn pack(packer: &mut Packer, data: &[u8]) -> Vec<u8> {
    let mut packed = vec![0; room(data.len())];
    let size = packer.pack(data, &mut packed).expect("room for all of it");
    packed.truncate(size);
    packed
}

/// Streams of gzip that were packed again.
#[derive(Default)]
struct Streams {
    same: usize,
    failures: Vec<Failure>,
}

impl Streams {
    fn add(&mut self, result: Result<(), Failure>) {
        match result {
            Ok(()) => self.same += 1,
            Err(failure) => self.failures.push(failure),
        }
    }

    fn join(mut self, other: Self) -> Self {
        self.same += other.same;
        self.failures.extend(other.failures);
        self
    }

    /// One line, and one for each stream that is not the same. False if there is such a one.
    fn print(&self, name: &str, what: &str) -> bool {
        println!("{name}: {} {what} packed again: {} the same", self.same + self.failures.len(), self.same);
        self.failures.iter().for_each(|failure| println!("  {failure}"));
        self.failures.is_empty()
    }
}

/// Unpacks one stream, packs it again and gives what was in it.
fn again(packer: &mut Packer, name: &str, mut stream: &[u8]) -> (Vec<u8>, Result<(), Failure>) {
    let old = stream;
    let mut data = Vec::new();
    if let Err(error) = GzDecoder::new(&mut stream).read_to_end(&mut data) {
        return (data, Err(format!("{name}: {error}")));
    }
    let new = pack(packer, &data);
    let result = if new == old {
        Ok(())
    } else {
        let at = new.iter().zip(old).take_while(|(new, old)| new == old).count();
        Err(format!("{name}: {} bytes instead of {}, other from {at:#x} on", new.len(), old.len()))
    };
    (data, result)
}

/// The maps inside a campaign.
fn maps(packer: &mut Packer, name: &str, file: &[u8]) -> Streams {
    let mut streams = Streams::default();
    match Campaign::read(&mut Reader::new(file)) {
        Err(error) => streams.add(Err(format!("{name}: {error}"))),
        Ok(campaign) => {
            for (number, map) in campaign::packed(&campaign).into_iter().enumerate() {
                streams.add(again(packer, &format!("{name}, map {number}"), map).1);
            }
        }
    }
    streams
}

/// Prints the result for each archive and for the files outside, and every stream that comes out otherwise. False if there is
/// one, or nothing to pack.
pub fn run(archives: &[Archive], files: &[File]) -> Result<bool, Failure> {
    let mut fine = !(archives.is_empty() && files.is_empty());
    for archive in archives {
        let (members, inner) = members(archive);
        fine &= members.print(&archive.name(), "members");
        if inner.same + inner.failures.len() > 0 {
            fine &= inner.print(&archive.name(), "maps inside of them");
        }
        let same = directory(&archive.entries())? == archive.directory_bytes();
        let gaps =
            parts(archive)?.into_iter().filter_map(|part| if let Part::Gap(size) = part { Some(size) } else { None });
        let (count, size) = gaps.fold((0, 0), |(count, sum), size| (count + 1, sum + size));
        println!(
            "{}: directory written again: {}; {count} gaps with {size} bytes",
            archive.name(),
            if same { "the same" } else { "other bytes" }
        );
        fine &= same;
    }
    let loose = files.par_iter().map_init(packer, |packer, file| loose(packer, file)).collect::<Result<Vec<_>, _>>()?;
    if !files.is_empty() {
        let streams = loose.into_iter().fold(Streams::default(), Streams::join);
        fine &= streams.print(&format!("{} files outside the archives", files.len()), "streams");
    }
    Ok(fine)
}

/// Memory for packing. It is made on the stack first: inlined, it would be in every frame of the parallel iterators.
#[inline(never)]
pub fn packer() -> Box<Packer> {
    Box::new(Packer::new())
}

/// The members of an archive, and the maps in those that are campaigns.
fn members(archive: &Archive) -> (Streams, Streams) {
    let mut entries = archive.entries();
    // Only campaigns and films are stored as they are, and a film has nothing that is packed.
    entries.retain(|entry| match entry.content {
        Content::Alias { .. } => false,
        Content::Gzip { .. } => true,
        Content::Stored(_) => kind(entry.name) == "game_maps",
    });
    let mut result = (Streams::default(), Streams::default());
    for batch in archive.batches(entries) {
        let member = |packer: &mut Box<Packer>, (entry, bytes): (Entry<'_>, _)| {
            let name = latin1(entry.name);
            member(packer, &name, &entry, bytes)
                .unwrap_or_else(|failure| (Streams { same: 0, failures: vec![failure] }, Streams::default()))
        };
        let batch: Vec<_> = batch.into_par_iter().map_init(packer, member).collect();
        result = batch.into_iter().fold(result, |(a, b), (c, d)| (a.join(c), b.join(d)));
    }
    result
}

fn member(
    packer: &mut Packer,
    name: &str,
    entry: &Entry<'_>,
    bytes: Result<Vec<u8>, Failure>,
) -> Result<(Streams, Streams), Failure> {
    let mut data = bytes?;
    let mut outer = Streams::default();
    if let Content::Gzip { .. } = entry.content {
        let result;
        (data, result) = again(packer, name, &data);
        outer.add(result);
    }
    let inner = if kind(entry.name) == "game_maps" {
        let file = campaign::member(&mut Reader::new(&data)).map_err(|failure| format!("{name}: {failure}"))?;
        maps(packer, name, &file)
    } else {
        Streams::default()
    };
    Ok((outer, inner))
}

fn loose(packer: &mut Packer, file: &File) -> Result<Streams, Failure> {
    let bytes = file.as_stored()?;
    let mut streams = Streams::default();
    if file.kind == "h4c" {
        streams = maps(packer, &file.name(), &bytes);
    } else if file.is_packed() {
        streams.add(again(packer, &file.name(), &bytes).1);
    }
    Ok(streams)
}
