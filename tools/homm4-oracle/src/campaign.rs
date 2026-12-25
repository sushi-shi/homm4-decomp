//! Campaigns: unpacks the maps inside and reads them.

use std::collections::BTreeMap;
use std::io::Read;

use flate2::bufread::GzDecoder;
use homm4_map::{
    Body, Campaign, Colour, CutScene, Map, MapHeader, Memory, Player, Portrait, Position, PositionChoice, Row,
    Scenarios, Terrain, Tile,
};
use homm4_read::Reader;

use crate::archive::{latin1, Failure};

/// The file of a campaign out of a member `game_maps`.
pub fn member(reader: &mut Reader<'_>) -> Result<Vec<u8>, Failure> {
    let memory = Memory::read(reader).map_err(|error| error.to_string())?;
    Ok(memory.parts.iter().collect::<Vec<_>>().concat())
}

/// The streams of gzip with the maps of a campaign.
pub fn packed<'a>(campaign: &Campaign<'a>) -> Vec<&'a [u8]> {
    match campaign.scenarios {
        Scenarios::One(map) => vec![map],
        Scenarios::Story { maps, .. } => maps.iter().collect(),
    }
}

/// The unpacked maps of a campaign, whose streams of gzip must fill the file.
pub fn unpack(campaign: &Campaign<'_>) -> Result<Vec<Vec<u8>>, Failure> {
    let unpack = |(number, mut packed): (usize, &[u8])| {
        let size = packed.len();
        let mut map = Vec::new();
        GzDecoder::new(&mut packed).read_to_end(&mut map).map_err(|error| format!("map {number}: {error}"))?;
        match packed.len() {
            0 => Ok(map),
            left => Err(format!("map {number}: {} of {size} packed bytes used", size - left)),
        }
    };
    packed(campaign).into_iter().enumerate().map(unpack).collect()
}

/// Reads a campaign and every map in it to the last byte.
pub fn read(reader: &mut Reader<'_>) -> Result<(), Failure> {
    let campaign = Campaign::read(reader).map_err(|error| error.to_string())?;
    all_read(reader)?;
    for (number, map) in unpack(&campaign)?.iter().enumerate() {
        let mut reader = Reader::new(map);
        let result = Map::read(&mut reader).map_err(|error| error.to_string());
        result.and_then(|_| all_read(&reader)).map_err(|failure| format!("map {number}: {failure}"))?;
    }
    Ok(())
}

fn all_read(reader: &Reader<'_>) -> Result<(), Failure> {
    match reader.rest().len() {
        0 => Ok(()),
        left => Err(format!("{left} bytes not read after {:#x}", reader.at())),
    }
}

/// What a campaign says about itself and its maps, and what the maps look like from far above.
pub fn show(reader: &mut Reader<'_>) -> Result<String, Failure> {
    let campaign = Campaign::read(reader).map_err(|error| error.to_string())?;
    let mut lines = vec![format!("campaign version {}", campaign.version)];
    if let Scenarios::Story { name, description, requires, saves_heroes, choice, .. } = campaign.scenarios {
        lines.push(format!("name {}\ndescription {}", latin1(name), latin1(description)));
        let names: Option<Vec<String>> = requires.map(|names| names.iter().map(latin1).collect());
        lines.push(format!("requires {names:?}, saves heroes {saves_heroes}"));
        if let Some(PositionChoice { text, most, positions }) = choice {
            lines.push(format!("choose {most} of these: {}", latin1(text)));
            for (colour, position) in positions.iter().enumerate() {
                let Some(Position { portrait, portrait_text }) = position else { continue };
                let words = match portrait_text {
                    Portrait::Usual => "usual".to_owned(),
                    Portrait::Own { name, biography } => format!("{}: {}", latin1(name), latin1(biography)),
                };
                lines.push(format!("  colour {colour}: portrait {portrait}, {words}"));
            }
        }
    }
    for (number, map) in unpack(&campaign)?.iter().enumerate() {
        lines.push(format!("\nmap {number}, {} bytes", map.len()));
        let map = Map::read(&mut Reader::new(map)).map_err(|error| format!("map {number}: {error}"))?;
        header(&mut lines, &map.header);
        contents(&mut lines, &map);
    }
    lines.push(String::new());
    Ok(lines.join("\n"))
}

fn header(lines: &mut Vec<String>, header: &MapHeader<'_>) {
    let MapHeader { version, expansion, size, levels, terrain_seed, difficulty, standard_victory, multiplayer, .. } =
        header;
    lines.push(format!(
        "version {version}, expansion {expansion}, {size} x {size} x {levels}, seed of the terrain {terrain_seed:#x}"
    ));
    lines.push(format!("name {}\ndescription {}", latin1(header.name), latin1(header.description)));
    lines.push(format!(
        "difficulty {difficulty}, standard victory {standard_victory}, for several people {multiplayer}"
    ));
    for Player { colour, human, unused, towns } in header.players.iter() {
        let towns: Vec<u16> = towns.0.iter().collect();
        let mind = if human { "human" } else { "computer" };
        lines.push(format!("  colour {}: {mind} {unused}, towns {towns:?}", colour.number()));
    }
    for team in header.teams.iter() {
        lines.push(format!("  team {:?}", team.colours().map(Colour::number).collect::<Vec<_>>()));
    }
    for (what, text) in [("lost by", header.loss_condition), ("won by", header.victory_condition)] {
        lines.push(format!("{what} {}", text.map_or_else(|| "the usual".to_owned(), latin1)));
    }
    for (when, scene) in [("before", header.before), ("after", header.after)] {
        let Some(CutScene { text, picture, voice }) = scene else { continue };
        lines.push(format!("{when}: picture {}, voice {}: {}", latin1(picture), latin1(voice), latin1(text)));
    }
    lines.push(format!("carryover {}", latin1(header.carryover)));
}

/// Numbers of things, and one letter for each cell.
fn contents(lines: &mut Vec<String>, map: &Map<'_>) {
    let Map { timed, triggerable, continuous, placed, obelisks, limits, objects, tiles, heights, .. } = map;
    lines.push(format!(
        "events: {} timed, {} triggerable, {} continuous, {} placed",
        timed.len(),
        triggerable.len(),
        continuous.len(),
        placed.len()
    ));
    for (number, obelisk) in obelisks.iter().enumerate() {
        let Some(rewards) = obelisk.rewards else { continue };
        lines.push(format!("obelisk {number}: {} {:?}", obelisk.needed, rewards.iter().collect::<Vec<_>>()));
    }
    limits.iter().for_each(|limit| lines.push(format!("{limit:?}")));
    let mut kinds: BTreeMap<&str, usize> = BTreeMap::new();
    for object in objects.iter() {
        let kind = match object.body {
            Body::Army(_) => "army",
            Body::Thing { model, .. } => model.kind.word(),
        };
        *kinds.entry(kind).or_default() += 1;
    }
    lines.push(format!("{} objects: {kinds:?}", objects.len()));
    let corners = heights.corners();
    lines.push(format!("{} cells, {} corners", tiles.cells.len(), corners.len()));
    lines.push(format!("heights {:?} to {:?}", corners.iter().min(), corners.iter().max()));
    let mut cells = tiles.cells.iter();
    for level in 0..map.header.levels {
        lines.push(format!("level {level}"));
        for row in 0..tiles.shape.size() {
            let Row { first, end } = tiles.shape.cells(row);
            let before = usize::try_from(first).unwrap_or(0);
            let letters: String = (first..end).filter_map(|_| cells.next()).map(|tile| letter(&tile)).collect();
            lines.push(format!("{row:>4} {}{letters}", " ".repeat(before)));
        }
    }
}

fn letter(tile: &Tile<'_>) -> char {
    match tile {
        Tile { rock: 1.., .. } => '#',
        Tile { road: 1.., .. } => '=',
        tile => match tile.terrain {
            Terrain::Water => '~',
            Terrain::WaterRiver | Terrain::LavaRiver | Terrain::IceRiver => '|',
            Terrain::Grass => 'g',
            Terrain::Rough => 'r',
            Terrain::Swamp => 'w',
            Terrain::Volcanic => 'v',
            Terrain::Snow => 's',
            Terrain::Sand => '.',
            Terrain::Dirt => 'd',
            Terrain::Subterranean => 'u',
            _ => '*',
        },
    }
}
