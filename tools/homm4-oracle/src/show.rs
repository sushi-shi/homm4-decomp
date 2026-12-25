//! Prints what a reader found, as text.

mod image;

use std::fmt::Write;

use homm4_read::Reader;
use homm4_resource::{
    Action, AdvActor, Battlefield, Behaviour, Castle, Cells, CombatActor, HighScores, Model, ObstacleTable, Score,
    Sound, StringTable, Table,
};

use crate::archive::{latin1, Failure};
use crate::{campaign, palette, saved};

/// A file of a kind as text, or nothing if there is no text for the kind.
pub fn show(kind: &str, bytes: &[u8]) -> Option<Result<String, Failure>> {
    let mut reader = Reader::new(bytes);
    let reader = &mut reader;
    let mut text = String::new();
    let out = &mut text;
    let result = match kind {
        "adv_actor" => AdvActor::read(reader).map(|actor| adv_actor(out, &actor)),
        "battlefield_preset_map" => Battlefield::read(reader).map(|field| battlefield(out, &field)),
        "castle" => Castle::read(reader).map(|castle| {
            for item in castle.items.iter() {
                line(out, format_args!("{:?}\t{}", item.place, latin1(item.object)));
            }
        }),
        "combat_actor" => CombatActor::read(reader).map(|actor| combat_actor(out, &actor)),
        "combat_header_table_cache" => ObstacleTable::read(reader).map(|table| {
            line(out, format_args!("{:?}", table.made));
            for obstacle in table.obstacles.iter() {
                let Model { rows, columns, height, frames_per_second, underlay, behaviour, .. } = obstacle.model;
                let place = if underlay { "below" } else { "stands" };
                line(
                    out,
                    format_args!(
                        "{}\t{rows} x {columns}, height {height}, {frames_per_second}/s, {place}\t{}",
                        latin1(obstacle.name),
                        behaviour.map_or_else(String::new, behaves)
                    ),
                );
            }
        }),
        "high_scores" => HighScores::read(reader).map(|scores| {
            line(out, format_args!("maps"));
            scores.maps.iter().for_each(|result| score(out, result));
            line(out, format_args!("campaigns"));
            scores.campaigns.iter().for_each(|result| score(out, result));
        }),
        "sound" => Sound::read(reader).map(|sound| {
            let Sound { channels, bits_per_sample, samples_per_second, size, unknown, encoding, data } = sound;
            line(
                out,
                format_args!(
                    "{encoding:?} {samples_per_second} Hz {bits_per_sample} bits {channels} channels, \
                     {size} bytes unpacked, {} stored, {unknown}",
                    data.len()
                ),
            );
        }),
        "strings" => StringTable::read(reader).map(|strings| {
            strings.table.rows.iter().for_each(|cells| row(out, cells));
            line(out, format_args!("order {:?}", strings.order.iter().collect::<Vec<_>>()));
        }),
        "table" => Table::read(reader).map(|table| table.rows.iter().for_each(|cells| row(out, cells))),
        "game_maps" => {
            return Some(campaign::member(reader).and_then(|file| campaign::show(&mut Reader::new(&file))));
        }
        "h4c" => return Some(campaign::show(reader)),
        "cross_campaign_carryover" => return Some(saved::finished_campaign(reader)),
        "saved_game" => return Some(saved::game(bytes)),
        "palette" => return Some(palette::palette(reader)),
        "brushes" => return Some(palette::brushes(reader)),
        _ => return image::image(out, kind, reader).map(|result| result.map(|()| text)),
    };
    Some(result.map(|()| text).map_err(|error| error.to_string()))
}

fn line(out: &mut String, arguments: std::fmt::Arguments<'_>) {
    writeln!(out, "{arguments}").expect("a string takes everything");
}

/// Cells with tabs between them; breaks inside a cell as `\n`.
fn row(out: &mut String, cells: Cells<'_>) {
    let cells: Vec<String> = cells.iter().map(|cell| latin1(cell).replace('\r', "").replace('\n', "\\n")).collect();
    line(out, format_args!("{}", cells.join("\t")));
}

fn score(out: &mut String, score: &Score<'_>) {
    let [days, points, player, title] = [score.days, score.points, score.player, score.title].map(latin1);
    line(out, format_args!("{points}\t{days}\t{player}\t{title}\tcreature {}", score.creature));
}

fn adv_actor(out: &mut String, actor: &AdvActor<'_>) {
    let AdvActor { version, footprint, steps, offset, flag_offset, .. } = actor;
    line(out, format_args!("version {version} footprint {footprint} {steps:?} {offset:?} flag {flag_offset:?}"));
    actor.actions.iter().for_each(|shown| action(out, &shown));
}

fn combat_actor(out: &mut String, actor: &CombatActor<'_>) {
    let CombatActor { version, footprint, height, steps, missile_origins, offset, .. } = actor;
    line(out, format_args!("version {version} footprint {footprint} height {height} {steps:?} {offset:?}"));
    line(out, format_args!("missiles {missile_origins:?}"));
    actor.actions.iter().for_each(|shown| action(out, &shown));
}

fn action(out: &mut String, action: &Action<'_>) {
    let sequences = action.sequences.map(latin1).join(" ");
    let Action { frames_per_second, key_frame, .. } = action;
    line(out, format_args!("{}\t{frames_per_second}/s key {key_frame:?}\t{sequences}", latin1(action.name)));
}

fn behaves(behaviour: Behaviour<'_>) -> String {
    let mut words = vec![latin1(behaviour.keyword)];
    let flags = [
        (behaviour.blocks_movement, "blocks"),
        (behaviour.can_be_destroyed, "destroyable"),
        (behaviour.can_be_summoned, "summonable"),
        (behaviour.hinders_movement, "hinders"),
        (behaviour.obscures_vision, "obscures"),
    ];
    words.extend(flags.iter().filter(|(flag, _)| flag.is_set()).map(|&(_, word)| word.to_owned()));
    words.join(" ")
}

/// The cells as they lie on the screen, one line for each row of the map.
fn battlefield(out: &mut String, field: &Battlefield<'_>) {
    line(out, format_args!("version {} {:?}", field.version, field.passability.shape));
    line(out, format_args!("layers {} bytes", field.layers.len()));
    let mut rows: Vec<_> = field.passability.rows().collect();
    rows.reverse();
    for (number, cells) in rows {
        let before = usize::try_from(field.passability.shape.row(number).first).unwrap_or(0);
        let cells: String = cells
            .iter()
            .map(|&cell| match cell.cast_signed() {
                -1 => '#',
                0 => '.',
                1 => '~',
                2 => '=',
                _ => '?',
            })
            .collect();
        line(out, format_args!("{number:>4} {}{cells}", " ".repeat(before)));
    }
}
