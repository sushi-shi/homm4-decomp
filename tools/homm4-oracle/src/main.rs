//! Runs the format crates over the game's own files.
//!
//! ```text
//! homm4-oracle list    ARCHIVE...                      one line for each member
//! homm4-oracle extract ARCHIVE NAME FILE               one member, unpacked
//! homm4-oracle dump    ARCHIVE NAME FILE.png           one member, drawn
//! homm4-oracle census  [--kind KIND] FILE|FOLDER...    everything through the reader of its kind
//! homm4-oracle rebuild [--kind KIND] FILE|FOLDER...    everything taken apart and put together again
//! homm4-oracle show    ARCHIVE NAME                    a member as text
//! homm4-oracle show    FILE                            a file outside the archives as text
//! homm4-oracle compare [--all] FILE.h4s FILE.h4s       what is different in two saved games
//! homm4-oracle fields  KIND FIELDS FILE|FOLDER...      what the readers find in all files of a kind
//! homm4-oracle scripts CAMPAIGN                        the scripts of a campaign as text
//! homm4-oracle scripts --without-texts CAMPAIGN        the same, but what players read is only a length
//! homm4-oracle scripts --check FILE|FOLDER...          all scripts of all campaigns as text and back
//! homm4-oracle compile TEXT FILE.h4c CAMPAIGN          a campaign with the scripts of a text
//! homm4-oracle unpack  ARCHIVE FOLDER                  an archive as a new folder with a file for each member
//! homm4-oracle pack    FOLDER ARCHIVE                  a new archive of such a folder
//! homm4-oracle repack  FILE|FOLDER...                  everything packed again and compared with the old bytes
//! homm4-oracle test-map [KIND] FILE.h4c                a new small map of ours for tests; KIND is --eight-armies,
//!                                                      --artifact WORD, or --campaign for a file with two maps
//! homm4-oracle test-map --errors FOLDER                small maps of ours in which errors of the game show themselves
//! ```
//!
//! FILE is an archive or a file that the game keeps outside of them. CAMPAIGN is such a file, `.h4c`, or ARCHIVE NAME of
//! a member `game_maps`.
//!
//! The exit code is 0 if everything is well, 1 if a check found something, and 2 if the work could not be done.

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
mod rebuild;
mod repack;
mod saved;
mod scripts;
mod show;
mod test_map;

use std::io::{ErrorKind, Write};
use std::path::{Path, PathBuf};
use std::process::ExitCode;

use archive::{latin1, Archive, Failure};
use homm4_h4r::Content;
use homm4_read::Reader;
use loose::File;

const USAGE: &str = "usage: homm4-oracle list ARCHIVE...
       homm4-oracle extract ARCHIVE NAME FILE
       homm4-oracle dump ARCHIVE NAME FILE.png
       homm4-oracle census [--kind KIND] FILE|FOLDER...
       homm4-oracle rebuild [--kind KIND] FILE|FOLDER...
       homm4-oracle show ARCHIVE NAME
       homm4-oracle show FILE
       homm4-oracle compare [--all] FILE.h4s FILE.h4s
       homm4-oracle fields KIND FIELDS FILE|FOLDER...
       homm4-oracle scripts FILE.h4c|ARCHIVE NAME
       homm4-oracle scripts --without-texts FILE.h4c|ARCHIVE NAME
       homm4-oracle scripts --check FILE|FOLDER...
       homm4-oracle compile TEXT FILE.h4c FILE.h4c|ARCHIVE NAME
       homm4-oracle unpack ARCHIVE FOLDER
       homm4-oracle pack FOLDER ARCHIVE
       homm4-oracle repack FILE|FOLDER...
       homm4-oracle test-map [--campaign|--eight-armies|--artifact WORD] FILE.h4c
       homm4-oracle test-map --errors FOLDER";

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
            Input::open(paths).map(|input| census::run(&input.archives, &input.files, Some(kind), read::read))
        }
        ["census", ref paths @ ..] if !paths.is_empty() => {
            Input::open(paths).map(|input| census::run(&input.archives, &input.files, None, read::read))
        }
        ["rebuild", "--kind", kind, ref paths @ ..] if !paths.is_empty() => {
            Input::open(paths).map(|input| census::run(&input.archives, &input.files, Some(kind), rebuild::rebuild))
        }
        ["rebuild", ref paths @ ..] if !paths.is_empty() => {
            Input::open(paths).map(|input| census::run(&input.archives, &input.files, None, rebuild::rebuild))
        }
        ["show", path, name] => {
            member(Path::new(path), name).and_then(|bytes| show(&census::kind(name.as_bytes()), &bytes)).map(|()| true)
        }
        ["show", path] => File::new(Path::new(path))
            .ok_or_else(|| format!("{path}: not a file of the game that has a reader"))
            .and_then(|file| show(file.kind, &file.bytes()?))
            .map(|()| true),
        ["compare", "--all", first, second] => compare(first, second, true),
        ["compare", first, second] => compare(first, second, false),
        ["fields", kind, fields, ref paths @ ..] if !paths.is_empty() => Input::open(paths)
            .and_then(|input| fields::write(&input.archives, &input.files, kind, Path::new(fields)))
            .map(|sources| {
                sources.iter().for_each(|source| println!("{}", source.display()));
                !sources.is_empty()
            }),
        ["scripts", "--check", ref paths @ ..] if !paths.is_empty() => {
            Input::open(paths).and_then(|input| check_scripts(&input))
        }
        ["scripts", "--without-texts", ref campaign @ ..] => campaign_file(campaign).and_then(|file| {
            print!("{}", scripts::without_texts(&scripts::show(&file)?));
            Ok(true)
        }),
        ["scripts", ref campaign @ ..] => campaign_file(campaign).and_then(|file| {
            print!("{}", scripts::show(&file)?);
            Ok(true)
        }),
        ["compile", text, new, ref campaign @ ..] => campaign_file(campaign).and_then(|file| {
            let fail = |path: &str, error: std::io::Error| format!("{path}: {error}");
            let words = std::fs::read_to_string(text).map_err(|error| fail(text, error))?;
            let file = scripts::build(&file, &words).map_err(|failure| format!("{text}: {failure}"))?;
            std::fs::write(new, file).map_err(|error| fail(new, error))?;
            Ok(true)
        }),
        ["unpack", archive, folder] => folder::unpack(Path::new(archive), Path::new(folder)).map(|others| {
            others.iter().for_each(|name| println!("{name}: pack will not give the bytes that the archive has now"));
            true
        }),
        ["pack", folder, archive] => folder::pack(Path::new(folder), Path::new(archive)).map(|()| true),
        ["repack", ref paths @ ..] if !paths.is_empty() => {
            Input::open(paths).and_then(|input| repack::run(&input.archives, &input.files))
        }
        ["test-map", "--campaign", new] => test_map::campaign().and_then(|file| save(new, &file)),
        ["test-map", "--eight-armies", new] => test_map::eight_armies().and_then(|file| save(new, &file)),
        ["test-map", "--artifact", word, new] => test_map::artifact(word).and_then(|file| save(new, &file)),
        ["test-map", "--errors", folder] => test_map::errors::all().try_fold(true, |_, map| {
            let (name, file) = map?;
            save(&Path::new(folder).join(name).to_string_lossy(), &file)
        }),
        ["test-map", new] => test_map::alone().and_then(|file| save(new, &file)),
        _ => Err(USAGE.to_owned()),
    };
    match result {
        Ok(true) => ExitCode::SUCCESS,
        Ok(false) => ExitCode::FAILURE,
        Err(failure) => {
            eprintln!("{failure}");
            ExitCode::from(2)
        }
    }
}

fn save(new: &str, file: &[u8]) -> Result<bool, Failure> {
    std::fs::write(new, file).map_err(|error| format!("{new}: {error}"))?;
    Ok(true)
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
        let is_archive = path.extension().is_some_and(|end| end.eq_ignore_ascii_case("h4r"))
            || path.file_name().is_some_and(|name| name.eq_ignore_ascii_case("carryover.dat"));
        if is_archive {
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

/// The file of a campaign, wherever the game keeps it.
fn campaign_file(words: &[&str]) -> Result<Vec<u8>, Failure> {
    match words {
        [path] => match File::new(Path::new(path)) {
            Some(file) if file.kind == "h4c" => file.bytes(),
            _ => Err(format!("{path}: not a campaign")),
        },
        [path, name] => campaign::member(&mut Reader::new(&member(Path::new(path), name)?)),
        _ => Err(USAGE.to_owned()),
    }
}

/// Prints how many scripts of the campaigns come back from their text as the same bytes, and which do not.
fn check_scripts(input: &Input) -> Result<bool, Failure> {
    let mut counts = scripts::Counts::default();
    let mut campaigns = 0;
    for file in input.files.iter().filter(|file| file.kind == "h4c") {
        campaigns += 1;
        counts += scripts::check(&file.name(), &file.bytes()?)?;
    }
    for archive in &input.archives {
        for entry in archive.entries().iter().filter(|entry| census::kind(entry.name) == "game_maps") {
            let Some(bytes) = archive.unpack(entry, archive.packed(entry)?)? else { continue };
            let name = format!("{} {}", archive.name(), latin1(entry.name));
            campaigns += 1;
            counts += scripts::check(&name, &campaign::member(&mut Reader::new(&bytes))?)?;
        }
    }
    counts.different.iter().for_each(|different| println!("{different}"));
    println!("{campaigns} campaigns, {counts}");
    Ok(campaigns != 0 && counts.different.is_empty())
}

/// Prints a long text, or as much of it as somebody reads.
fn print(text: &str) -> Result<(), Failure> {
    match std::io::stdout().write_all(text.as_bytes()) {
        Err(error) if error.kind() != ErrorKind::BrokenPipe => Err(error.to_string()),
        _ => Ok(()),
    }
}

/// Compares two saved games by names.
fn compare(first: &str, second: &str, all: bool) -> Result<bool, Failure> {
    let bytes = |path: &str| match File::new(Path::new(path)) {
        Some(file) if file.kind == "saved_game" => file.bytes(),
        _ => Err(format!("{path}: not a saved game")),
    };
    let (text, is_the_same) = saved::compare(&bytes(first)?, &bytes(second)?, all)?;
    print(&text)?;
    Ok(is_the_same)
}

fn show(kind: &str, bytes: &[u8]) -> Result<(), Failure> {
    print(&show::show(kind, bytes).ok_or_else(|| format!("no text for the kind {kind}"))??)
}
