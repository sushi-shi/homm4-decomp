//! Images as text: what stands around the pixels. `homm4-oracle dump` draws them.

use homm4_image::{
    sort, ActorSequence, AdvObject, Alpha, Animation, CombatObject, Edge, Font, Footprint, ImageSequence, Layering,
    Layers, Named, Part, RawBitmap, Rect, Terrain, Transitions,
};
use homm4_read::Reader;

use super::line;
use crate::archive::{latin1, Failure};

/// Adds an image as text, or nothing if the kind is not one.
pub fn image(out: &mut String, kind: &str, reader: &mut Reader<'_>) -> Option<Result<(), Failure>> {
    let result = match kind {
        "actor_sequence" => ActorSequence::read(reader).map(|actor| {
            for (name, uses) in actor.owners() {
                line(out, format_args!("used {uses} times by {}", latin1(name)));
            }
            sequence(out, &actor.image);
        }),
        "adv_object" => AdvObject::read(reader).map(|object| adv_object(out, &object)),
        "animation" => Animation::read(reader).map(|animation| {
            let Animation { version, delay, base, .. } = animation;
            let base = (base.0.given(), base.1.given());
            line(out, format_args!("version {version}, {delay} ms for each frame, base {base:?}"));
            line(out, format_args!("order {:?}", animation.order().collect::<Vec<_>>()));
            layers(out, &animation.layers);
        }),
        "bitmap_raw" => {
            RawBitmap::read(reader).map(|bitmap| line(out, format_args!("{} x {}", bitmap.width, bitmap.height)))
        }
        "combat_object" => CombatObject::read(reader).map(|object| {
            let CombatObject { version, footprint: (x, y), height, frames_per_second, is_underlay, .. } = object;
            let place = if is_underlay { "below" } else { "stands" };
            line(out, format_args!("version {version}, {x} x {y}, height {height}, {frames_per_second}/s, {place}"));
            if let Some(obstacle) = object.obstacle {
                let words = [
                    (obstacle.blocks_movement, "blocks"),
                    (obstacle.can_be_destroyed, "destroyable"),
                    (obstacle.can_be_summoned, "summonable"),
                    (obstacle.hinders_movement, "hinders"),
                    (obstacle.obscures_vision, "obscures"),
                ];
                let words: Vec<_> = words.iter().filter(|(flag, _)| flag.is_set()).map(|(_, word)| *word).collect();
                let Named { number, name } = obstacle.kind;
                line(out, format_args!("type {number} {}\t{}", latin1(name), words.join(" ")));
            }
            sequence(out, &object.image);
        }),
        "font" => Font::read(reader).map(|font| {
            let Font { version, first, height, unknown, .. } = font;
            line(out, format_args!("version {version}, height {height}, unknown {unknown:?}"));
            for (character, glyph) in (u32::from(first)..).zip(font.glyphs()) {
                let letter = char::from_u32(character).unwrap_or(' ').escape_default();
                line(out, format_args!("{letter}\t{} + {} + {}", glyph.leading, glyph.width, glyph.trailing));
            }
        }),
        "layers" => Layers::read(reader).map(|all| layers(out, &all)),
        "terrain" => Terrain::read(reader).map(|terrain| {
            line(out, format_args!("{} tiles, {} colours", terrain.tiles().count(), terrain.palette.len()))
        }),
        "transition" => Transitions::read(reader).map(|transitions| {
            for set in transitions.sets() {
                let codes: Vec<u32> = set.masks().map(|mask| mask.code).collect();
                line(out, format_args!("{}\t{codes:x?}", latin1(set.name)));
            }
        }),
        _ => return None,
    };
    Some(result.map_err(|error| error.to_string()))
}

fn place(rect: Rect) -> String {
    format!("{} x {} at {}, {}", rect.width(), rect.height(), rect.left, rect.top)
}

/// The layers in the order of the game, with the numbers by which frames name them.
fn layers(out: &mut String, layers: &Layers<'_>) {
    let mut layers: Vec<_> = layers.iter().collect();
    sort(&mut layers);
    for (number, layer) in layers.iter().enumerate() {
        let alpha = match layer.alpha {
            Alpha::Solid => "solid",
            Alpha::Keyed => "colour 0 not seen",
            Alpha::Levels(_) => "alpha",
            Alpha::Undrawn(..) => "never drawn",
        };
        let (name, colors) = (latin1(layer.name), layer.palette.len());
        line(out, format_args!("{number}\t{name}\t{}\t{colors} colours, {alpha}", place(layer.rect)));
    }
}

fn sequence(out: &mut String, sequence: &ImageSequence<'_>) {
    let [image, shadow] = [Part::Image, Part::Shadow].map(|part| place(sequence.rect(part)));
    let (frames, offset) = (sequence.frame_count(), sequence.offset);
    line(out, format_args!("{frames} frames, {image}, shadow {shadow}, moved by {}, {}", offset.x, offset.y));
    layers(out, &sequence.layers);
}

fn adv_object(out: &mut String, object: &AdvObject<'_>) {
    let AdvObject { version, frames_per_second, footprint, flatness, flag, .. } = object;
    line(out, format_args!("version {version}, {frames_per_second}/s, flat {flatness:?}, flag {flag:?}"));
    for named in object.kind.iter().flatten() {
        line(out, format_args!("type {} {}", named.number, latin1(named.name)));
    }
    cells(out, footprint);
    if let Layering::Overlay(depths) = object.layering {
        line(out, format_args!("depths {:?}", depths.columns().collect::<Vec<_>>()));
    } else {
        line(out, format_args!("underlay"));
    }
    sequence(out, &object.image);
}

/// The footprint with x to the right and y down: `#` cannot be entered, `|` and `-` are edges that trigger the object.
///
/// ```text
///   +-+ +     an edge above a cell is its left one on the map, an edge on its left side its right one
///   |#.
///   + + +
/// ```
fn cells(out: &mut String, footprint: &Footprint<'_>) {
    let (width, height) = (footprint.width, footprint.height);
    let edge = |edge, x, y, sign| if footprint.is_trigger(edge, x, y) == Some(true) { sign } else { ' ' };
    for y in 0..=height {
        let above: String = (0..width).flat_map(|x| ['+', edge(Edge::Left, x, y, '-')]).collect();
        line(out, format_args!("  {above}+"));
        if y < height {
            let cell = |x| {
                if x < width {
                    if footprint.is_impassable(x, y) {
                        "#"
                    } else {
                        "."
                    }
                } else {
                    ""
                }
            };
            let row: String = (0..=width).map(|x| format!("{}{}", edge(Edge::Right, x, y, '|'), cell(x))).collect();
            line(out, format_args!("  {row}"));
        }
    }
}
