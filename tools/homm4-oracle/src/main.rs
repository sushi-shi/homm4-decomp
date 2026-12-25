//! Runs the format crates over the game's own files.
//!
//! ```text
//! homm4-oracle list    ARCHIVE...                      one line for each member
//! homm4-oracle extract ARCHIVE NAME FILE               one member, unpacked
//! homm4-oracle dump    ARCHIVE NAME FILE.png           one member, drawn
//! homm4-oracle census  [--kind KIND] FILE|FOLDER...    everything through the reader of its kind
//! homm4-oracle show    ARCHIVE NAME                    a member as text
//! homm4-oracle show    FILE                            a file outside the archives as text
//! homm4-oracle fields  KIND FIELDS FILE|FOLDER...      what the readers find in all files of a kind
//! homm4-oracle unpack  ARCHIVE FOLDER                  an archive as a new folder with a file for each member
//! homm4-oracle pack    FOLDER ARCHIVE                  a new archive of such a folder
//! homm4-oracle repack  FILE|FOLDER...                  everything packed again and compared with the old bytes
//! ```
//!
//! FILE is an archive or a file that the game keeps outside of them.

mod archive;
mod campaign;
mod census;
mod dump;
mod fields;
mod folder;
mod layout;
mod loose;
mod palette;
mod read;
mod repack;
mod show;

use std::path::{Path, PathBuf};
use std::process::ExitCode;

use archive::{latin1, Archive, Failure};
use homm4_h4r::Content;
use loose::File;

const USAGE: &str = "usage: homm4-oracle list ARCHIVE...
       homm4-oracle extract ARCHIVE NAME FILE
       homm4-oracle dump ARCHIVE NAME FILE.png
       homm4-oracle census [--kind KIND] FILE|FOLDER...
       homm4-oracle show ARCHIVE NAME
       homm4-oracle show FILE
       homm4-oracle fields KIND FIELDS FILE|FOLDER...
       homm4-oracle unpack ARCHIVE FOLDER
       homm4-oracle pack FOLDER ARCHIVE
       homm4-oracle repack FILE|FOLDER...";

fn main() -> ExitCode {
    let arguments: Vec<String> = std::env::args().skip(1).collect();
    let arguments: Vec<&str> = arguments.iter().map(String::as_str).collect();
    let result = match arguments[..] {
        ["list", ref paths @ ..] if !paths.is_empty() => Input::open(paths).map(|input| {
            input.archives.iter().for_each(list);
            true
        }),
        ["extract", path, name, file] => extract(Path::new(path), name, Path::new(file)).map(|()| true),
        ["dump", path, name, file] => dump(Path::new(path), name, Path::new(file)).map(|()| true),
        ["census", "--kind", kind, ref paths @ ..] if !paths.is_empty() => {
            Input::open(paths).map(|input| census::run(&input.archives, &input.files, Some(kind)))
        }
        ["census", ref paths @ ..] if !paths.is_empty() => {
            Input::open(paths).map(|input| census::run(&input.archives, &input.files, None))
        }
        ["show", path, name] => {
            member(Path::new(path), name).and_then(|bytes| show(&census::kind(name.as_bytes()), &bytes)).map(|()| true)
        }
        ["show", path] => File::new(Path::new(path))
            .ok_or_else(|| format!("{path}: not a file of the game that has a reader"))
            .and_then(|file| show(file.kind, &file.bytes()?))
            .map(|()| true),
        ["fields", kind, fields, ref paths @ ..] if !paths.is_empty() => Input::open(paths)
            .and_then(|input| fields::write(&input.archives, &input.files, kind, Path::new(fields)))
            .map(|sources| {
                sources.iter().for_each(|source| println!("{}", source.display()));
                !sources.is_empty()
            }),
        ["unpack", archive, folder] => folder::unpack(Path::new(archive), Path::new(folder)).map(|others| {
            others.iter().for_each(|name| println!("{name}: pack will not give the bytes that the archive has now"));
            true
        }),
        ["pack", folder, archive] => folder::pack(Path::new(folder), Path::new(archive)).map(|()| true),
        ["repack", ref paths @ ..] if !paths.is_empty() => {
            Input::open(paths).and_then(|input| repack::run(&input.archives, &input.files))
        }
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

/// The files of the game to work on.
#[derive(Default)]
struct Input {
    archives: Vec<Archive>,
    files: Vec<File>,
}

impl Input {
    /// Takes the files named, and those that are recognised in the folders named and the folders inside them. Says
    /// which files it leaves out.
    fn open(paths: &[&str]) -> Result<Self, Failure> {
        let mut input = Self::default();
        for path in paths.iter().map(Path::new) {
            if path.is_dir() {
                let before = input.archives.len() + input.files.len();
                input.add_folder(path)?;
                if input.archives.len() + input.files.len() == before {
                    return Err(format!("{}: no file of the game in this folder", path.display()));
                }
            } else if !input.add(path)? {
                return Err(format!("{}: not a file of the game that has a reader", path.display()));
            }
        }
        Ok(input)
    }

    fn add_folder(&mut self, folder: &Path) -> Result<(), Failure> {
        let fail = |error: std::io::Error| format!("{}: {error}", folder.display());
        let inside: Result<Vec<PathBuf>, _> =
            folder.read_dir().map_err(fail)?.map(|entry| entry.map(|entry| entry.path())).collect();
        let mut inside = inside.map_err(fail)?;
        inside.sort();
        for path in inside {
            if path.is_dir() {
                self.add_folder(&path)?;
            } else if !self.add(&path)? {
                eprintln!("no reader: {}", path.display());
            }
        }
        Ok(())
    }

    /// Whether the file is one of the game.
    fn add(&mut self, path: &Path) -> Result<bool, Failure> {
        if path.extension().is_some_and(|end| end.eq_ignore_ascii_case("h4r")) {
            self.archives.push(Archive::open(path)?);
            return Ok(true);
        }
        let file = File::new(path);
        let found = file.is_some();
        self.files.extend(file);
        Ok(found)
    }
}

fn list(archive: &Archive) {
    for entry in archive.entries() {
        let name = latin1(entry.name);
        match entry.content {
            Content::Alias { target, .. } => println!("{}\t{name}\talias of {}", archive.name(), latin1(target)),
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

fn show(kind: &str, bytes: &[u8]) -> Result<(), Failure> {
    print!("{}", show::show(kind, bytes).ok_or_else(|| format!("no text for the kind {kind}"))??);
    Ok(())
}
