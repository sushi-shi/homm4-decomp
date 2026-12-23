//! Runs the format crates over the game's own files.
//!
//! ```text
//! homm4-oracle list    ARCHIVE...              one line for each member
//! homm4-oracle extract ARCHIVE NAME FILE       one member, unpacked
//! homm4-oracle dump    ARCHIVE NAME FILE.png   one member, drawn
//! homm4-oracle census  [--kind KIND] ARCHIVE|FOLDER...    every member through the reader of its kind
//! ```

mod archive;
mod census;
mod dump;

use std::path::{Path, PathBuf};
use std::process::ExitCode;

use archive::{latin1, Archive, Failure};
use homm4_h4r::Content;

const USAGE: &str = "usage: homm4-oracle list ARCHIVE...
       homm4-oracle extract ARCHIVE NAME FILE
       homm4-oracle dump ARCHIVE NAME FILE.png
       homm4-oracle census [--kind KIND] ARCHIVE|FOLDER...";

fn main() -> ExitCode {
    let arguments: Vec<String> = std::env::args().skip(1).collect();
    let arguments: Vec<&str> = arguments.iter().map(String::as_str).collect();
    let result = match arguments[..] {
        ["list", ref paths @ ..] if !paths.is_empty() => archives(paths).map(|all| {
            all.iter().for_each(list);
            true
        }),
        ["extract", path, name, file] => extract(Path::new(path), name, Path::new(file)).map(|()| true),
        ["dump", path, name, file] => dump(Path::new(path), name, Path::new(file)).map(|()| true),
        ["census", "--kind", kind, ref paths @ ..] if !paths.is_empty() => {
            archives(paths).map(|all| census::run(&all, Some(kind)))
        }
        ["census", ref paths @ ..] if !paths.is_empty() => archives(paths).map(|all| census::run(&all, None)),
        _ => Err(USAGE.to_owned()),
    };
    match result {
        Ok(true) => ExitCode::SUCCESS,
        Ok(false) => ExitCode::FAILURE,
        Err(failure) => {
            eprintln!("{failure}");
            ExitCode::FAILURE
        }
    }
}

/// Opens the archives named, and those in the folders named.
fn archives(paths: &[&str]) -> Result<Vec<Archive>, Failure> {
    let mut files = Vec::<PathBuf>::new();
    for path in paths.iter().map(Path::new) {
        if path.is_dir() {
            let folder = path.read_dir().map_err(|e| format!("{}: {e}", path.display()))?;
            let mut inside: Vec<_> = folder.filter_map(|entry| Some(entry.ok()?.path())).collect();
            inside.retain(|file| file.extension().is_some_and(|end| end.eq_ignore_ascii_case("h4r")));
            if inside.is_empty() {
                return Err(format!("{}: no .h4r archive in this folder", path.display()));
            }
            inside.sort();
            files.append(&mut inside);
        } else {
            files.push(path.to_owned());
        }
    }
    files.iter().map(|file| Archive::open(file)).collect()
}

fn list(archive: &Archive) {
    for entry in archive.entries() {
        let name = latin1(entry.name);
        match entry.content {
            Content::Alias(target) => println!("{}\t{name}\talias of {}", archive.name(), latin1(target)),
            Content::Stored(extent) => println!("{}\t{name}\tstored\t{}", archive.name(), extent.size),
            Content::Gzip { extent, unpacked } => {
                let unpacked = unpacked.map_or_else(|| "?".to_owned(), |size| size.to_string());
                println!("{}\t{name}\tgzip\t{}\t{unpacked}", archive.name(), extent.size);
            }
        }
    }
}

fn extract(path: &Path, name: &str, file: &Path) -> Result<(), Failure> {
    std::fs::write(file, member(path, name)?).map_err(|e| format!("{}: {e}", file.display()))
}

fn dump(path: &Path, name: &str, file: &Path) -> Result<(), Failure> {
    let picture = dump::draw(&census::kind(name.as_bytes()), &member(path, name)?)?;
    picture.write(file).map_err(|e| format!("{}: {e}", file.display()))
}

/// The unpacked bytes of a member. Its name can be in capital or small letters.
fn member(path: &Path, name: &str) -> Result<Vec<u8>, Failure> {
    let archive = Archive::open(path)?;
    let entries = archive.entries();
    let entry = entries
        .iter()
        .find(|entry| latin1(entry.name).eq_ignore_ascii_case(name))
        .ok_or_else(|| format!("{}: no member {name}", path.display()))?;
    archive.unpack(entry, archive.packed(entry)?)?.ok_or_else(|| format!("{name} is an alias, see list"))
}
