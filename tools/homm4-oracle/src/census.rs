//! Runs a check of each kind, such as its reader, over every member and file.

use std::collections::BTreeMap;

use rayon::prelude::*;

use homm4_h4r::Entry;

use crate::archive::{extent, latin1, Archive, Failure};
use crate::loose::File;

/// What is done with the bytes of a file of a kind: how many were used, or nothing if the kind cannot be handled.
pub type Check = fn(&str, &[u8]) -> Option<Result<usize, Failure>>;

/// Packed bytes held at once. Members are read one after the other, for the sake of hard disks, and checked in parallel.
const BATCH: usize = 64 << 20;

/// Outcome for one member or file.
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

#[derive(Default)]
struct Counts {
    kinds: BTreeMap<String, Count>,
    failures: Vec<Failure>,
}

impl Counts {
    fn add(&mut self, kind: String, outcome: Outcome) {
        let count = self.kinds.entry(kind).or_default();
        match outcome {
            Outcome::Alias => count.aliases += 1,
            Outcome::Read(size) => (count.read, count.bytes) = (count.read + 1, count.bytes + size),
            Outcome::NoReader(size) => (count.no_reader, count.bytes) = (count.no_reader + 1, count.bytes + size),
            Outcome::Failed(failure) => {
                count.failed += 1;
                self.failures.push(failure);
            }
        }
    }
}

/// Prints one line for each kind, or for the one asked for, and every failure. False if something failed or nothing
/// was found.
pub fn run(archives: &[Archive], files: &[File], only: Option<&str>, check: Check) -> bool {
    let mut counts = Counts::default();
    for archive in archives {
        for (entry, outcome) in outcomes(archive, only, check) {
            counts.add(kind(entry.name), outcome);
        }
    }
    for file in files.iter().filter(|file| only.is_none_or(|only| file.kind == only)) {
        let outcome =
            file.bytes().map_or_else(Outcome::Failed, |bytes| outcome(check, file.kind, &file.name(), &bytes));
        counts.add(file.kind.to_owned(), outcome);
    }
    let Counts { kinds, failures } = counts;
    println!("{:<28}{:>8}{:>8}{:>10}{:>8}{:>14}", "kind", "read", "failed", "no reader", "alias", "bytes");
    for (kind, count) in &kinds {
        let Count { read, failed, no_reader, aliases, bytes } = count;
        println!("{kind:<28}{read:>8}{failed:>8}{no_reader:>10}{aliases:>8}{bytes:>14}");
    }
    for failure in &failures {
        println!("{failure}");
    }
    failures.is_empty() && !kinds.is_empty()
}

fn outcomes<'a>(archive: &'a Archive, only: Option<&str>, check: Check) -> Vec<(Entry<'a>, Outcome)> {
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
            let outcome = packed.map_or_else(Outcome::Failed, |packed| member(archive, &entry, packed, check));
            (entry, outcome)
        }));
    }
    outcomes
}

fn member(archive: &Archive, entry: &Entry<'_>, packed: Vec<u8>, check: Check) -> Outcome {
    match archive.unpack(entry, packed) {
        Ok(None) => Outcome::Alias,
        Ok(Some(bytes)) => {
            outcome(check, &kind(entry.name), &format!("{} {}", archive.name(), latin1(entry.name)), &bytes)
        }
        Err(failure) => Outcome::Failed(failure),
    }
}

fn outcome(check: Check, kind: &str, name: &str, bytes: &[u8]) -> Outcome {
    let fail = |what: String| Outcome::Failed(format!("{name}: {what}"));
    match check(kind, bytes) {
        None => Outcome::NoReader(bytes.len()),
        Some(Err(failure)) => fail(failure),
        Some(Ok(used)) if used != bytes.len() => fail(format!("{used} of {} bytes used", bytes.len())),
        Some(Ok(used)) => Outcome::Read(used),
    }
}

/// `actor_sequence` of `actor_sequence.Air_Elemental.combat.die.east.h4d`.
pub fn kind(name: &[u8]) -> String {
    latin1(name.split(|&c| c == b'.').next().unwrap_or_default()).to_lowercase()
}
