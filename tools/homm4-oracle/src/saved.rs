//! Saved games: everything they say, one line for each value, and what is different in two of them.

use std::collections::HashMap;
use std::fmt::{Display, Write};
use std::io::Read;

use flate2::read::GzDecoder;
use homm4_read::{Reader, Writer};
use homm4_save::{Name, Package, Packing, SavedGame, Sort, View};

use crate::archive::Failure;

/// Reads a saved game up to its last byte.
fn read(bytes: &[u8]) -> Result<SavedGame<'_>, Failure> {
    let mut reader = Reader::new(bytes);
    let game = SavedGame::read(&mut reader).map_err(|error| error.to_string())?;
    match reader.rest().len() {
        0 => Ok(game),
        rest => Err(format!("{rest} bytes are left behind the end")),
    }
}

/// The bytes of a package, put together and unpacked.
fn unpack(package: &dyn Package) -> Result<Vec<u8>, Failure> {
    let mut bytes = Vec::new();
    package.blocks(&mut |block| bytes.extend_from_slice(block));
    Ok(match package.packing() {
        Packing::Plain => bytes,
        Packing::Deflated => {
            let mut unpacked = Vec::new();
            GzDecoder::new(&bytes[..]).read_to_end(&mut unpacked).map_err(|error| error.to_string())?;
            unpacked
        }
    })
}

/// The path to a part, such as `map.objects[#12 army].place.row`.
///
/// Items of a list with the same label get a number behind it, so that no two parts have the same path.
#[derive(Default)]
struct Path {
    text: String,
    /// For each open part the length of the path before it, and how often each label was among its items.
    open: Vec<(usize, HashMap<String, usize>)>,
}

impl Path {
    fn open(&mut self, name: Name<'_>) {
        let before = self.text.len();
        match name {
            Name::Field(name) if before == 0 => self.text.push_str(name),
            Name::Field(name) => write!(self.text, ".{name}").expect("a string takes everything"),
            Name::Number(number) => write!(self.text, "[{number}]").expect("a string takes everything"),
            Name::Label(label) => {
                let label = label.to_string();
                let seen = self.open.last_mut().map_or(1, |(_, labels)| {
                    let seen = labels.entry(label.clone()).or_default();
                    *seen += 1;
                    *seen
                });
                self.text.push('[');
                self.text.push_str(&label);
                if seen > 1 {
                    write!(self.text, " ({seen})").expect("a string takes everything");
                }
                self.text.push(']');
            }
        }
        self.open.push((before, HashMap::new()));
    }

    fn close(&mut self) {
        if let Some((before, _)) = self.open.pop() {
            self.text.truncate(before);
        }
    }
}

/// Checks that each part that lies packed in a saved game comes back as the same bytes.
pub fn packages(game: &SavedGame<'_>) -> Result<(), Failure> {
    struct Check {
        path: Path,
        result: Result<(), Failure>,
    }

    impl View for Check {
        fn open(&mut self, name: Name<'_>) {
            self.path.open(name);
        }

        fn value(&mut self, _: Sort, _: &dyn Display) {}

        fn package(&mut self, package: &dyn Package) {
            if self.result.is_ok() {
                self.result = again(package).map_err(|failure| format!("{}: {failure}", self.path.text));
            }
        }

        fn close(&mut self) {
            self.path.close();
        }
    }

    let mut check = Check { path: Path::default(), result: Ok(()) };
    game.show(&mut check);
    check.result
}

fn again(package: &dyn Package) -> Result<(), Failure> {
    let bytes = unpack(package)?;
    let mut room = vec![0; bytes.len() + 64];
    let mut writer = Writer::new(&mut room);
    package.rewrite(&bytes, &mut writer).map_err(|error| error.to_string())?.map_err(|error| error.to_string())?;
    let length = writer.at();
    if room[..length] == bytes {
        return Ok(());
    }
    let same = room.iter().zip(&bytes).take_while(|(new, old)| new == old).count();
    Err(format!("{length} of {} bytes come back, and differ from {same:#x} on", bytes.len()))
}

/// One line for each value, with its path.
pub fn show(bytes: &[u8]) -> Result<String, Failure> {
    struct Lines {
        path: Path,
        text: String,
        result: Result<(), Failure>,
    }

    impl View for Lines {
        fn open(&mut self, name: Name<'_>) {
            self.path.open(name);
        }

        fn value(&mut self, sort: Sort, value: &dyn Display) {
            let sort = match sort {
                Sort::Set => "",
                Sort::Unset => " (not set)",
                Sort::Clock => " (clock)",
            };
            writeln!(self.text, "{} = {value}{sort}", self.path.text).expect("a string takes everything");
        }

        fn package(&mut self, package: &dyn Package) {
            let shown = unpack(package)
                .and_then(|bytes| package.show(&bytes, self).map_err(|error| error.to_string()))
                .map_err(|failure| format!("{}: {failure}", self.path.text));
            if self.result.is_ok() {
                self.result = shown;
            }
        }

        fn close(&mut self) {
            self.path.close();
        }
    }

    let mut lines = Lines { path: Path::default(), text: String::new(), result: Ok(()) };
    read(bytes)?.show(&mut lines);
    lines.result.map(|()| lines.text)
}
