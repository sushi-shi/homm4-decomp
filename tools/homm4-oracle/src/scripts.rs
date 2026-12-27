//! The scripts of campaigns as text, and campaigns with the scripts of a text.
//!
//! ```text
//! # map 0 "The Bridge"
//! # object 214, town "Stonecastle", row 31, column 40, level 0
//! at 0 0x00012f3a
//! timed "Tribute" day 8 every 7 for everybody humans
//! { give_material(owner, gold 500) }
//! ```
//!
//! What stands behind `at` is the text form of one event or quest, see [`Source`]. The two numbers say where its bytes
//! lie: in which map of the campaign, and at which offset of the unpacked map. Texts for some of the events are enough;
//! the others stay as they are.

use std::collections::BTreeMap;
use std::ops::Range;

use homm4_map::{Body, Campaign, Holder, Map, Object, Quoted, Source};
use homm4_read::{Reader, Stored, Writer};

use crate::archive::Failure;
use crate::campaign::{packed, unpack};
use crate::repack;

type Sources<'a> = Vec<(Holder<'a>, Stored<'a, Source<'a>>)>;

fn read(file: &[u8]) -> Result<Campaign<'_>, Failure> {
    Campaign::read(&mut Reader::new(file)).map_err(|error| error.to_string())
}

/// A map with its events and quests in the order of their bytes.
fn sources(number: usize, bytes: &[u8]) -> Result<(Map<'_>, Sources<'_>), Failure> {
    let map = Map::read(&mut Reader::new(bytes)).map_err(|error| format!("map {number}: {error}"))?;
    let mut sources = Vec::new();
    map.sources(|holder, source| sources.push((holder, source)));
    sources.sort_by_key(|(_, source)| source.at);
    Ok((map, sources))
}

/// The scripts of a campaign, without the events that every object of a sort has and nobody has put anything into.
pub fn show(file: &[u8]) -> Result<String, Failure> {
    let mut lines = Vec::new();
    for (number, bytes) in unpack(&read(file)?)?.iter().enumerate() {
        let (map, mut sources) = sources(number, bytes)?;
        let all = sources.len();
        sources.retain(|(_, source)| !source.item.is_blank());
        let blank = all - sources.len();
        lines.push(format!("# map {number} {}, {blank} events without anything in them", Quoted(map.header.name)));
        let objects: Vec<Object<'_>> = map.objects.iter().collect();
        let mut before = Holder::Map;
        for (holder, source) in sources {
            if holder != before {
                lines.push(format!("\n# {}", describe(&holder, &objects)));
                before = holder;
            }
            lines.push(format!("\nat {number} {:#010x}\n{}", source.at, source.item));
        }
        lines.push(String::new());
    }
    Ok(lines.join("\n"))
}

/// What the text form writes in front of the name of something: an event, a hero, a town, a map or a variable.
const NAMES: [&str; 14] = [
    "timed ",
    "triggerable ",
    "continuous ",
    "placed ",
    "quest ",
    "has_hero(",
    "is_dead(",
    "is_imprisoned(",
    "owns_hero(",
    "owns_town(",
    "detonate(",
    "gosub(",
    "hero ",
    "$",
];

/// The text form without what the maker of the map wrote for the players. Only the names stay, because scripts find things
/// by them. All else between quotation marks becomes its length:
///
/// ```text
/// message "They work on it."      message <text, 16 letters>
/// has_hero(this_army, "Emilia")   has_hero(this_army, "Emilia")
/// ```
pub fn without_texts(text: &str) -> String {
    let mut new = String::with_capacity(text.len());
    for line in text.split_inclusive('\n') {
        let mut rest = line;
        while let Some(start) = rest.find('"') {
            let (before, quoted) = rest.split_at(start);
            let (letters, length) = quoted_length(quoted);
            new.push_str(before);
            if letters == 0 || is_name(before) || line.starts_with("# map ") {
                new.push_str(&quoted[..length]);
            } else {
                new.push_str(&format!("<text, {letters} letter{}>", if letters == 1 { "" } else { "s" }));
            }
            rest = &quoted[length..];
        }
        new.push_str(rest);
    }
    new
}

/// Whether the text behind these words is a name: the last argument of a condition or action of [`NAMES`], or the word itself.
fn is_name(before: &str) -> bool {
    NAMES.iter().any(|word| {
        before.rfind(word).is_some_and(|at| {
            let (front, between) = (&before[..at], &before[at + word.len()..]);
            let whole = !front.ends_with(|letter: char| letter.is_ascii_alphanumeric() || letter == '_');
            // A player or an army can stand in between: `owns_town(red, "Stronghold")`.
            let argument = word.ends_with('(')
                && between.strip_suffix(", ").is_some_and(|one| !one.contains(['(', ')', ',', '"']));
            whole && (between.is_empty() || argument)
        })
    })
}

/// How many letters stand between the quotation marks at the start of a text, and how long they are with them.
fn quoted_length(text: &str) -> (usize, usize) {
    let (mut letters, mut at) = (0, 1);
    let bytes = text.as_bytes();
    while let Some(&byte) = bytes.get(at) {
        at += match (byte, bytes.get(at + 1)) {
            (b'"', _) => return (letters, at + 1),
            (b'\\', Some(b'x')) => 4,
            (b'\\', _) => 2,
            _ => 1,
        };
        letters += 1;
    }
    (letters, text.len())
}

fn describe(holder: &Holder<'_>, objects: &[Object<'_>]) -> String {
    let (number, hero) = match holder {
        Holder::Map => return "the map".to_owned(),
        Holder::Object(object) => (*object, None),
        Holder::Hero { object, name } => (*object, Some(*name)),
    };
    let hero = match hero {
        None => String::new(),
        Some(b"") => "a hero of ".to_owned(),
        Some(name) => format!("hero {} of ", Quoted(name)),
    };
    let Object { row, column, level, body } = objects[number];
    let kind = match body {
        Body::Army(_) => "army",
        Body::Thing { model, .. } => model.kind.word(),
    };
    format!("{hero}object {number}, {kind}, row {row}, column {column}, level {level}")
}

/// Bytes for the place of others.
type Changes = BTreeMap<usize, (Range<usize>, Vec<u8>)>;

/// The file of a campaign with the scripts of a text.
pub fn build(file: &[u8], text: &str) -> Result<Vec<u8>, Failure> {
    let campaign = read(file)?;
    let maps = unpack(&campaign)?;
    let maps: Vec<(&[u8], Sources<'_>)> = maps
        .iter()
        .enumerate()
        .map(|(number, bytes)| Ok::<_, Failure>((&bytes[..], sources(number, bytes)?.1)))
        .collect::<Result<_, _>>()?;
    let mut changes: Vec<Changes> = maps.iter().map(|_| Changes::new()).collect();
    for Part { line, map, at, text } in parts(text)? {
        let fail = |what: String| format!("line {line}: {what}");
        let (_, sources) = maps.get(map).ok_or_else(|| fail(format!("there is no map {map}")))?;
        let source = sources
            .iter()
            .find_map(|(_, source)| (source.at == at).then_some(source))
            .ok_or_else(|| fail(format!("nothing in map {map} begins at {at:#x}")))?;
        let bytes = compile(&source.item, text).map_err(|(inside, what)| format!("line {}: {what}", line + inside))?;
        let change = (at..at + source.bytes.len(), bytes);
        if changes[map].insert(at, change).is_some() {
            return Err(fail(format!("a second text for {at:#x}")));
        }
    }
    let maps = maps.iter().zip(&changes).enumerate().map(|(number, ((bytes, before), changes))| {
        let map = change(bytes, changes);
        let mut reader = Reader::new(&map);
        Map::read(&mut reader).map_err(|error| format!("the new map {number}: {error}"))?;
        let (_, after) = sources(number, &map)?;
        if !reader.rest().is_empty() || after.len() != before.len() {
            return Err(format!("the new map {number} would be read in another way"));
        }
        Ok((!changes.is_empty()).then_some(map))
    });
    pack(file, &campaign, maps.collect::<Result<_, _>>()?)
}

/// A map that has only empty places for its events of the calendar, its placed ones and its quests gets their texts, in the
/// order of the file.
pub fn fill(map: &[u8], texts: impl Iterator<Item = &'static str>) -> Result<Vec<u8>, Failure> {
    let (_, sources) = sources(0, map)?;
    let mut places = sources
        .iter()
        .map(|(_, source)| source)
        .filter(|source| matches!(source.item, Source::Timed(..) | Source::Placed(_) | Source::Quest(_)));
    let mut changes = Changes::new();
    for text in texts {
        let source = places.next().ok_or_else(|| format!("no place for {text}"))?;
        let bytes = compile(&source.item, text).map_err(|(line, what)| format!("line {line}: {what} in {text}"))?;
        changes.insert(source.at, (source.at..source.at + source.bytes.len(), bytes));
    }
    if let Some(source) = places.next() {
        return Err(format!("no text for {}", source.item));
    }
    Ok(change(map, &changes))
}

fn change(map: &[u8], changes: &Changes) -> Vec<u8> {
    let mut new = Vec::with_capacity(map.len());
    let mut at = 0;
    for (range, bytes) in changes.values() {
        new.extend_from_slice(&map[at..range.start]);
        new.extend_from_slice(bytes);
        at = range.end;
    }
    new.extend_from_slice(&map[at..]);
    new
}

/// Puts maps into the file of a campaign, packed as the game packs them. Those that have not changed stay as they were.
fn pack(file: &[u8], campaign: &Campaign<'_>, maps: Vec<Option<Vec<u8>>>) -> Result<Vec<u8>, Failure> {
    let old = packed(campaign);
    let mut packer = repack::packer();
    let new =
        old.iter().zip(maps).map(|(old, new)| new.map_or_else(|| old.to_vec(), |map| repack::pack(&mut packer, &map)));
    let maps: Vec<Vec<u8>> = new.collect();
    let maps: Vec<&[u8]> = maps.iter().map(Vec::as_slice).collect();
    let mut new = vec![0; file.len() + maps.iter().map(|map| map.len()).sum::<usize>()];
    let mut writer = Writer::new(&mut new);
    campaign.write(&maps, &mut writer).map_err(|error| error.to_string())?;
    let size = writer.at();
    new.truncate(size);
    Ok(new)
}

/// The text for one place.
struct Part<'t> {
    /// The line of its `at`, from 1.
    line: usize,
    map: usize,
    at: usize,
    text: &'t str,
}

/// Cuts a text at the lines that begin with `at`. No other line does: texts of the game have no ends of lines in them.
fn parts(text: &str) -> Result<Vec<Part<'_>>, Failure> {
    let mut starts = Vec::new();
    let mut offset = 0;
    for (number, line) in text.split_inclusive('\n').enumerate() {
        if let Some(place) = line.strip_prefix("at ") {
            starts.push((number + 1, place, offset, offset + line.len()));
        }
        offset += line.len();
    }
    let ends = starts.iter().skip(1).map(|&(_, _, start, _)| start).chain([text.len()]);
    let part = |(&(line, place, _, start), end): (&(usize, _, _, _), usize)| {
        let place: &str = place;
        let numbers = place.trim_end().split_once(" 0x");
        let numbers = numbers.and_then(|(map, at)| Some((map.parse().ok()?, usize::from_str_radix(at, 16).ok()?)));
        let (map, at) = numbers.ok_or_else(|| format!("line {line}: a map and an offset must follow"))?;
        Ok(Part { line, map, at, text: &text[start..end] })
    };
    starts.iter().zip(ends).map(part).collect()
}

/// The bytes of a text, or how many lines behind its first one it has a mistake.
fn compile(place: &Source<'_>, text: &str) -> Result<Vec<u8>, (usize, String)> {
    let mut bytes = vec![0; 10 * text.len() + 100];
    match place.compile(text, &mut bytes) {
        Ok(length) => {
            bytes.truncate(length);
            Ok(bytes)
        }
        Err(mistake) => Err((1 + text[..mistake.at].matches('\n').count(), format!("expected {}", mistake.expected))),
    }
}

/// What came out of turning scripts into text and back.
#[derive(Default)]
pub struct Counts {
    maps: usize,
    events: usize,
    scripts: usize,
    /// Events that do not come back as the same bytes, and why or where; and campaigns that do not.
    pub different: Vec<String>,
}

impl std::ops::AddAssign for Counts {
    fn add_assign(&mut self, other: Self) {
        self.maps += other.maps;
        self.events += other.events;
        self.scripts += other.scripts;
        self.different.extend(other.different);
    }
}

impl std::fmt::Display for Counts {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        let Self { maps, events, scripts, different } = self;
        write!(f, "{maps} maps, {events} events and quests with {scripts} scripts, {} different", different.len())
    }
}

/// Turns every event and quest of a campaign into text and the text into bytes, and then the whole campaign.
pub fn check(name: &str, file: &[u8]) -> Result<Counts, Failure> {
    let mut counts = Counts::default();
    for (number, bytes) in unpack(&read(file)?)?.iter().enumerate() {
        let (_, sources) = sources(number, bytes)?;
        counts.maps += 1;
        counts.events += sources.len();
        for (_, source) in sources {
            counts.scripts += match source.item {
                Source::Quest(quest) => 1 + usize::from(quest.completion.is_some()),
                _ => 1,
            };
            let what = match compile(&source.item, &source.item.to_string()) {
                Ok(bytes) if bytes == source.bytes => continue,
                Ok(bytes) => {
                    let same = bytes.iter().zip(source.bytes).take_while(|(new, old)| new == old).count();
                    format!("the bytes differ from {:#x}", source.at + same)
                }
                Err((line, what)) => format!("line {line} of its text: {what}"),
            };
            counts.different.push(format!("{name}, map {number}, {:#x}: {what}", source.at));
        }
    }
    if build(file, &show(file)?)? != file {
        counts.different.push(format!("{name}: the campaign built from its text is another file"));
    }
    Ok(counts)
}
