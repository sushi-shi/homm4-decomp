//! Saved games: everything they say, one line for each value, and what is different in two of them. The same for what a
//! finished campaign leaves for others.

mod compare;

use std::collections::HashMap;
use std::fmt::{Display, Write};
use std::io::Read;

use flate2::read::GzDecoder;
use homm4_read::{Reader, Writer};
use homm4_save::{FinishedCampaign, Name, Package, Packing, Part, SavedGame, Sort, Versioned, View};

use crate::archive::Failure;

pub use compare::compare;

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

/// What a part is called inside the part around it.
#[derive(Clone, Debug, PartialEq, Eq, Hash)]
enum Title {
    Field(&'static str),
    Number(usize),
    /// Each label only once in a list: the second one with the same words gets a number behind it.
    Label(Box<str>),
}

impl Title {
    /// Writes it behind the path of the part around it.
    fn add_to(&self, path: &mut String) {
        match self {
            Self::Field(name) if path.is_empty() => path.push_str(name),
            Self::Field(name) => write!(path, ".{name}").expect("a string takes everything"),
            Self::Number(number) => write!(path, "[{number}]").expect("a string takes everything"),
            Self::Label(label) => write!(path, "[{label}]").expect("a string takes everything"),
        }
    }
}

/// The path to a part, such as `map.objects[#12 army].place.row`.
/// No two parts of a game have the same.
#[derive(Default)]
struct Path {
    text: String,
    /// For each open part the length of the path before it, and how often each label was among its items.
    open: Vec<(usize, HashMap<String, usize>)>,
}

impl Path {
    fn open(&mut self, name: Name<'_>) -> Title {
        let title = match name {
            Name::Field(name) => Title::Field(name),
            Name::Number(number) => Title::Number(number),
            Name::Label(label) => {
                let mut label = label.to_string();
                if let Some((_, labels)) = self.open.last_mut() {
                    let seen = labels.entry(label.clone()).or_default();
                    *seen += 1;
                    if *seen > 1 {
                        write!(label, " ({seen})").expect("a string takes everything");
                    }
                }
                Title::Label(label.into())
            }
        };
        self.open.push((self.text.len(), HashMap::new()));
        title.add_to(&mut self.text);
        title
    }

    fn close(&mut self) {
        if let Some((before, _)) = self.open.pop() {
            self.text.truncate(before);
        }
    }
}

/// Checks that each part that lies packed in what `show` shows comes back as the same bytes.
pub fn packages(show: impl FnOnce(&mut dyn View)) -> Result<(), Failure> {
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
    show(&mut check);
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

/// The values of a saved game.
pub fn game(bytes: &[u8]) -> Result<String, Failure> {
    let game = read(bytes)?;
    lines(|view| game.show(view))
}

/// The values of what a campaign leaves.
pub fn finished_campaign(reader: &mut Reader<'_>) -> Result<String, Failure> {
    let campaign = Versioned::<FinishedCampaign>::from_member(reader).map_err(|error| error.to_string())?;
    lines(|view| campaign.show(view))
}

/// One line for each value, with its path.
fn lines(show: impl FnOnce(&mut dyn View)) -> Result<String, Failure> {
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
                Sort::Sometimes => " (not always set)",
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
    show(&mut lines);
    lines.result.map(|()| lines.text)
}
