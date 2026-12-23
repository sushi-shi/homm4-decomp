//! The files of the campaign editor as text.

use std::fmt::Write;

use homm4_map::{Body, Brush, Brushes, Group, Items, Layer, Page, Palette, Stack};
use homm4_read::Reader;

use crate::archive::{latin1, Failure};

/// One line for each object that the editor offers.
pub fn palette(reader: &mut Reader<'_>) -> Result<String, Failure> {
    let palette = Palette::read(reader).map_err(|error| error.to_string())?;
    let mut text = format!("level {}\n", palette.level);
    for Page { name: page, groups } in palette.pages.iter() {
        for Group { name, entries } in groups.iter() {
            let _ = writeln!(text, "{}, {}", latin1(page), latin1(name));
            entries.iter().for_each(|entry| text.push_str(&object(&entry.body)));
        }
    }
    Ok(text)
}

/// The brushes, their layers, and one line for each object.
pub fn brushes(reader: &mut Reader<'_>) -> Result<String, Failure> {
    let brushes = Brushes::read(reader).map_err(|error| error.to_string())?.brushes;
    let mut text = String::new();
    for Brush { name, description, layers } in brushes.iter() {
        let _ = writeln!(text, "{}: {}", latin1(name), latin1(description));
        for Layer { distance, width, density, items } in layers.iter() {
            let _ = writeln!(text, "  layer of width {width}, {density}% filled, distance {distance}");
            items.iter().for_each(|item| {
                let _ = write!(text, "  {:>5}{}", item.weight, object(&item.body));
            });
        }
    }
    Ok(text)
}

fn object(body: &Body<'_>) -> String {
    match body {
        Body::Army(army) => {
            let stacks = army.stacks.iter().flat_map(Items::iter).filter_map(|stack| match stack {
                Stack::Empty => None,
                Stack::Creature(creature) => Some(format!("{:?} x {}", creature.kind, creature.count)),
                Stack::Hero(hero) => Some(format!("{:?} {}", hero.kind, latin1(hero.name))),
            });
            format!("  army {}\n", stacks.collect::<Vec<_>>().join(", "))
        }
        Body::Thing { model, version, .. } => {
            let [_, first, second] = model.words.map(|(_, word)| latin1(word));
            format!("  {} {first} {second}: {}, data version {version}\n", model.kind.word(), latin1(model.name))
        }
    }
}
