//! An archive as a folder: each member unpacked in a file of its own, and `archive.txt`, which has the rest.
//!
//! ```text
//! H4R     5
//! gzip    layers.button.buy.h4d   1015437315  M:\Assets\layers\button\             a member, in the order of the directory
//! stored  bink.intro.h4d          1015474968  M:\Assets\animation\Intro\           one that is not packed
//! alias   layers.buy_button.h4d   1015437315                          layers.button.buy.h4d   6335
//!
//! gap     11964                                                        bytes from the file `gaps`
//! members 0   91                                                       numbers of members, counted from 0
//! directory
//! ```
//!
//! The words stand between tabs; the number behind a name is the time of the source file, in seconds since 1970. What
//! follows the empty line is the order of the file. Without it the archive becomes a new one: the directory, then the
//! members in its order.

use std::collections::HashSet;
use std::fmt::Write;
use std::fs::{self, File};
use std::os::unix::fs::FileExt;
use std::path::Path;

use homm4_h4r::{Content, Entry, Extent, Header, Packer, Version, HEADER_SIZE};
use rayon::prelude::*;

use crate::archive::{directory, latin1, Archive, Failure, BATCH};
use crate::layout::{parts, Part};
use crate::repack::{pack as gzip, packer};

const LIST: &str = "archive.txt";
const GAPS: &str = "gaps";

/// What a line says of a member.
enum Kind {
    Gzip,
    Stored,
    Alias { target: Vec<u8>, unpacked: u32 },
}

struct Member {
    name: Vec<u8>,
    modified: u32,
    source: Vec<u8>,
    kind: Kind,
}

impl Member {
    /// Its record; `extent` and `unpacked` say nothing of an alias.
    fn entry(&self, (extent, unpacked): (Extent, u32)) -> Entry<'_> {
        let content = match &self.kind {
            Kind::Gzip => Content::Gzip { extent, unpacked: Some(unpacked) },
            Kind::Stored => Content::Stored(extent),
            Kind::Alias { target, unpacked } => Content::Alias { target, unpacked: Some(*unpacked) },
        };
        Entry { name: &self.name, source: &self.source, modified: self.modified, content }
    }

    fn has_file(&self) -> bool {
        !matches!(self.kind, Kind::Alias { .. })
    }
}

/// Writes the archive into a new folder. Says which members [`pack`] will not give the bytes that they have now.
pub fn unpack(path: &Path, folder: &Path) -> Result<Vec<String>, Failure> {
    let archive = Archive::open(path)?;
    if archive.version() != Version::V5 as u8 {
        return Err(format!("{}: only archives of version 5 can be written again", path.display()));
    }
    let entries = archive.entries();
    let mut names = HashSet::new();
    for entry in &entries {
        let name = latin1(entry.name);
        if !is_file_name(&name) || !names.insert(name.clone()) {
            return Err(format!("{}: {name} cannot be the name of a file", path.display()));
        }
    }
    let parts = parts(&archive)?;
    let fail = |error: std::io::Error| format!("{}: {error}", folder.display());
    fs::create_dir(folder).map_err(fail)?;
    fs::write(folder.join(LIST), list(&entries, &parts)).map_err(fail)?;

    let mut at = HEADER_SIZE as u64;
    let mut gaps = Vec::new();
    for part in &parts {
        let size = match part {
            Part::Gap(size) => {
                gaps.extend(archive.bytes(at..at + size)?);
                *size
            }
            Part::Directory => archive.directory_bytes().len() as u64,
            Part::Members(members) => entries[members.clone()].iter().map(size).sum(),
        };
        at += size;
    }
    if !gaps.is_empty() {
        fs::write(folder.join(GAPS), gaps).map_err(fail)?;
    }

    let mut others = Vec::new();
    for batch in archive.batches(entries) {
        let write = |packer: &mut Box<Packer>, (entry, bytes): (Entry<'_>, Result<Vec<u8>, Failure>)| {
            let old = bytes?;
            let Some(data) = archive.unpack(&entry, old.clone())? else { return Ok(None) };
            let name = latin1(entry.name);
            fs::write(folder.join(&name), &data).map_err(|error| format!("{name}: {error}"))?;
            let new = match entry.content {
                Content::Gzip { .. } => gzip(packer, &data),
                _ => data,
            };
            Ok::<_, Failure>((new != old).then_some(name))
        };
        let batch: Vec<_> = batch.into_par_iter().map_init(packer, write).collect::<Result<_, _>>()?;
        others.extend(batch.into_iter().flatten());
    }
    Ok(others)
}

fn size(entry: &Entry<'_>) -> u64 {
    crate::archive::extent(entry).map_or(0, |extent| extent.size.into())
}

fn is_file_name(name: &str) -> bool {
    !name.contains(|letter: char| letter.is_control() || letter == '/' || letter == '\\')
        && !["", ".", "..", LIST, GAPS].contains(&name)
}

fn list(entries: &[Entry<'_>], parts: &[Part]) -> String {
    let mut list = format!("H4R\t{}\n", Version::V5 as u8);
    for Entry { name, source, modified, content } in entries {
        let (kind, rest) = match content {
            Content::Gzip { .. } => ("gzip", String::new()),
            Content::Stored(_) => ("stored", String::new()),
            Content::Alias { target, unpacked } => {
                ("alias", format!("\t{}\t{}", latin1(target), unpacked.unwrap_or_default()))
            }
        };
        writeln!(list, "{kind}\t{}\t{modified}\t{}{rest}", latin1(name), latin1(source)).expect("a string takes all");
    }
    if *parts != new_archive(entries.len()) {
        list.push('\n');
        parts.iter().for_each(|part| writeln!(list, "{part}").expect("a string takes all"));
    }
    list
}

fn new_archive(members: usize) -> Vec<Part> {
    match members {
        0 => vec![Part::Directory],
        _ => vec![Part::Directory, Part::Members(0..=members - 1)],
    }
}

fn read_list(text: &str) -> Result<(Vec<Member>, Vec<Part>), Failure> {
    let mut lines = text.lines();
    if lines.next() != Some("H4R\t5") {
        return Err("the first line is not H4R and 5".to_owned());
    }
    let members = lines.by_ref().take_while(|line| !line.is_empty()).map(member).collect::<Result<Vec<_>, _>>()?;
    let mut parts = lines.map(str::parse).collect::<Result<Vec<Part>, _>>()?;
    if parts.is_empty() {
        parts = new_archive(members.len());
    }
    let mut places = vec![0; members.len()];
    for part in &parts {
        if let Part::Members(range) = part {
            let last = members.len().checked_sub(1).filter(|last| range.end() <= last && range.start() <= range.end());
            last.ok_or_else(|| format!("no such members: {part}"))?;
            places[range.clone()].iter_mut().for_each(|places| *places += 1);
        }
    }
    let wrong = members.iter().zip(places).find(|(member, places)| member.has_file() && *places != 1);
    if let Some((member, places)) = wrong {
        return Err(format!("{} has {places} places in the order of the file", latin1(&member.name)));
    }
    match parts.iter().filter(|part| **part == Part::Directory).count() {
        1 => Ok((members, parts)),
        places => Err(format!("the directory has {places} places in the order of the file")),
    }
}

fn member(line: &str) -> Result<Member, Failure> {
    let bytes = |text: &str| {
        let bytes: Result<Vec<u8>, _> = text.chars().map(u8::try_from).collect();
        bytes.map_err(|_| format!("{text}: the game has no such letters"))
    };
    let number = |text: &str| text.parse::<u32>().map_err(|error| format!("{text}: {error}"));
    let (kind, name, modified, source) = match line.split('\t').collect::<Vec<_>>()[..] {
        ["gzip", name, modified, source] => (Kind::Gzip, name, modified, source),
        ["stored", name, modified, source] => (Kind::Stored, name, modified, source),
        ["alias", name, modified, source, target, unpacked] => {
            (Kind::Alias { target: bytes(target)?, unpacked: number(unpacked)? }, name, modified, source)
        }
        _ => return Err(format!("not a member: {line}")),
    };
    if !is_file_name(name) {
        return Err(format!("{name} cannot be the name of a member"));
    }
    Ok(Member { name: bytes(name)?, modified: number(modified)?, source: bytes(source)?, kind })
}

/// Makes a new archive of a folder.
pub fn pack(folder: &Path, path: &Path) -> Result<(), Failure> {
    let list = folder.join(LIST);
    let fail = |path: &Path, error: &dyn std::fmt::Display| format!("{}: {error}", path.display());
    let text = fs::read_to_string(&list).map_err(|error| fail(&list, &error))?;
    let (members, parts) = read_list(&text).map_err(|error| fail(&list, &error))?;
    let mut places = vec![(Extent { offset: 0, size: 0 }, 0); members.len()];
    let records = |places: &[(Extent, u32)]| -> Result<Vec<u8>, Failure> {
        directory(&members.iter().zip(places).map(|(member, &place)| member.entry(place)).collect::<Vec<_>>())
    };
    // Its size does not depend on the places.
    let directory_size = records(&places)?.len();

    let file = File::create_new(path).map_err(|error| fail(path, &error))?;
    let mut write = Writer { file, at: 0 };
    let mut gaps = match parts.iter().any(|part| matches!(part, Part::Gap(_))) {
        true => fs::read(folder.join(GAPS)).map_err(|error| fail(&folder.join(GAPS), &error))?,
        false => Vec::new(),
    };
    let mut header = Header { version: Version::V5, directory: 0 };
    write.bytes(&header.bytes()).map_err(|error| fail(path, &error))?;
    for part in &parts {
        match part {
            Part::Directory => {
                header.directory = write.skip(directory_size).map_err(|error| fail(path, &error))?.offset;
            }
            Part::Gap(size) => {
                let size = usize::try_from(*size).ok().filter(|&size| size <= gaps.len());
                let size = size.ok_or_else(|| fail(&folder.join(GAPS), &"fewer bytes than the gaps have"))?;
                let rest = gaps.split_off(size);
                write.bytes(&std::mem::replace(&mut gaps, rest)).map_err(|error| fail(path, &error))?;
            }
            Part::Members(range) => {
                let mut numbers = range.clone().filter(|&number| members[number].has_file()).peekable();
                while numbers.peek().is_some() {
                    let mut batch = Vec::new();
                    let mut size = 0;
                    while let Some(number) = numbers.next_if(|_| size < BATCH as u64) {
                        let file = folder.join(latin1(&members[number].name));
                        size += fs::metadata(&file).map_err(|error| fail(&file, &error))?.len();
                        batch.push((number, file));
                    }
                    let packed: Vec<_> = batch
                        .into_par_iter()
                        .map_init(packer, |packer, (number, file)| {
                            let data = fs::read(&file).map_err(|error| fail(&file, &error))?;
                            let size = u32::try_from(data.len()).map_err(|error| fail(&file, &error))?;
                            let bytes = match members[number].kind {
                                Kind::Gzip => gzip(packer, &data),
                                _ => data,
                            };
                            Ok::<_, Failure>((number, bytes, size))
                        })
                        .collect::<Result<_, _>>()?;
                    for (number, bytes, size) in packed {
                        places[number] = (write.bytes(&bytes).map_err(|error| fail(path, &error))?, size);
                    }
                }
            }
        }
    }
    if !gaps.is_empty() {
        return Err(fail(&folder.join(GAPS), &format!("{} bytes more than the gaps have", gaps.len())));
    }
    write.at = 0;
    write.bytes(&header.bytes()).map_err(|error| fail(path, &error))?;
    write.at = header.directory.into();
    write.bytes(&records(&places)?).map_err(|error| fail(path, &error))?;
    Ok(())
}

struct Writer {
    file: File,
    at: u64,
}

impl Writer {
    /// Writes the bytes behind those before, and says where they are.
    fn bytes(&mut self, bytes: &[u8]) -> Result<Extent, Failure> {
        let at = self.at;
        let extent = self.skip(bytes.len())?;
        self.file.write_all_at(bytes, at).map_err(|error| error.to_string())?;
        Ok(extent)
    }

    /// Leaves room for bytes that are written later.
    fn skip(&mut self, size: usize) -> Result<Extent, Failure> {
        // The game reads offsets as signed numbers.
        let end = self.at + size as u64;
        i32::try_from(end).map_err(|_| "the archive would have more than 2 GB".to_owned())?;
        let number = |value: u64| u32::try_from(value).expect("less than the end");
        let extent = Extent { offset: number(self.at), size: number(size as u64) };
        self.at = end;
        Ok(extent)
    }
}
