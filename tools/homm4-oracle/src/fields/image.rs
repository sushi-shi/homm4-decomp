//! The fields of images.
//!
//! ```text
//! file.LABEL        a value of the file that the game reads and does not keep, or that it replaces
//! pixels #n crc     a row: blue, green, red of each pixel, through the palette
//! alpha #n crc      a row: a byte of 0 to 15 for each pixel
//! ```
//!
//! Layers stand in the order that they have in the game, which is that of their names; `image`, `shadow`, `order` and
//! the bases count in it, from 0. Everything else stands in the order of the file.
//!
//! Left out are values that the game reads and drops and that nothing here keeps: the three numbers of an image
//! sequence of version 3, and whether the blocks are stored if a layer has no levels.

use homm4_image::{
    sort, tile, ActorSequence, AdvObject, Alpha, Animation, CombatObject, Edge, Error, Flatness, Font, Footprint,
    ImageSequence, Layer, Layering, Layers, Palette, Part, Point, RawBitmap, Rect, Rgb, Terrain, Transitions,
};
use homm4_read::Reader;

use super::Fields;

/// Adds the fields of an image, or nothing if the kind is not one. False if the reader refuses it.
pub fn image(fields: &mut Fields, kind: &str, reader: &mut Reader<'_>) -> Option<bool> {
    let result: Result<(), Error> = match kind {
        "actor_sequence" => ActorSequence::read(reader).map(|actor| {
            fields.sequence(&actor.image);
            // The game has them in the order of their names, small and capital letters alike, and the first of two.
            let mut owners: Vec<_> = actor.owners().collect();
            owners.sort_by_key(|(name, _)| name.to_ascii_lowercase());
            owners.dedup_by(|(name, _), (before, _)| name.eq_ignore_ascii_case(before));
            fields.number("owners", owners.len());
            for (name, uses) in owners {
                fields.text("owner", name);
                fields.number("uses", uses);
            }
        }),
        "adv_object" => AdvObject::read(reader).map(|object| fields.adv_object(&object)),
        "animation" => Animation::read(reader).map(|animation| fields.animation(&animation)),
        "bitmap_raw" => RawBitmap::read(reader).map(|bitmap| {
            fields.number("height", bitmap.height);
            fields.number("width", bitmap.width);
            bitmap.rows().for_each(|row| fields.block("row", row));
        }),
        "combat_object" => CombatObject::read(reader).map(|object| fields.combat_object(&object)),
        "font" => Font::read(reader).map(|font| fields.font(&font)),
        "layers" => Layers::read(reader).map(|layers| drop(fields.layers(&layers))),
        "terrain" => Terrain::read(reader).map(|terrain| fields.terrain(&terrain)),
        "transition" => Transitions::read(reader).map(|transitions| fields.transitions(&transitions)),
        _ => return None,
    };
    Some(result.is_ok())
}

/// Blue, green, red, as they lie in the file.
fn bytes(color: Rgb) -> [u8; 3] {
    let [red, green, blue] = color;
    [blue, green, red]
}

impl Fields {
    fn point(&mut self, label: &str, point: Point) {
        self.number(&format!("{label}.x"), point.x);
        self.number(&format!("{label}.y"), point.y);
    }

    fn rect(&mut self, label: &str, rect: Rect) {
        self.point(label, Point { x: rect.left, y: rect.top });
        self.point(&format!("{label}.end"), Point { x: rect.right, y: rect.bottom });
    }

    fn palette(&mut self, palette: Palette<'_>) {
        let colors: Vec<u8> = (0..=u8::MAX).take(palette.len()).flat_map(|index| bytes(palette.color(index))).collect();
        self.number("colors", palette.len());
        self.block("palette", &colors);
    }

    /// Gives the layers back in the order in which they were written.
    pub(super) fn layers<'a>(&mut self, layers: &Layers<'a>) -> Vec<Layer<'a>> {
        let mut layers: Vec<Layer<'a>> = layers.iter().collect();
        sort(&mut layers);
        self.number("layers", layers.len());
        layers.iter().for_each(|layer| self.layer(layer));
        layers
    }

    fn layer(&mut self, layer: &Layer<'_>) {
        self.palette(layer.palette);
        self.text("name", layer.name);
        let depth = match layer.alpha {
            Alpha::Solid => 0,
            Alpha::Keyed => 1,
            Alpha::Levels(_) => 4,
            Alpha::Undrawn(depth) => depth,
        };
        self.number("alpha depth", depth);
        let Rect { left, top, right, bottom } = layer.rect;
        self.numbers("rectangle", [left, top, right, bottom]);
        if layer.records().is_empty() {
            return;
        }
        self.block("rows", layer.records());
        self.block("pixels", layer.indices());
        if let Alpha::Levels(levels) = layer.alpha {
            self.block("alpha", levels.bytes());
            // Two bits for each 32 pixels, the first ones lowest: 0 clear, 1 solid, 2 keyed, 3 mixed.
            let blocks: Vec<u8> = layer.blocks().map(|block| block as u8).collect();
            let packed = blocks.chunks(4).map(|four| four.iter().rev().fold(0, |byte, block| byte << 2 | block));
            self.block("block alpha", &packed.collect::<Vec<u8>>());
        }
    }

    fn sequence(&mut self, sequence: &ImageSequence<'_>) {
        let mut layers: Vec<Layer<'_>> = sequence.layers.iter().collect();
        sort(&mut layers);
        layers.retain(ImageSequence::is_used);
        // Two layers can have the same name, but not the same place in the file.
        let place = |layer: Option<Layer<'_>>| {
            let place =
                layer.and_then(|layer| layers.iter().position(|other| other.name.as_ptr() == layer.name.as_ptr()));
            place.map_or_else(|| "-1".to_owned(), |place| place.to_string())
        };
        let bases = [sequence.base(Part::Image), sequence.base(Part::Shadow)];
        self.number("sequence type", if bases.iter().any(Option::is_some) { 2 } else { 1 });
        self.number("base frame", place(bases[0]));
        self.number("base shadow", place(bases[1]));
        self.number("layers", layers.len());
        layers.iter().for_each(|layer| self.layer(layer));
        self.numbers("offset", [sequence.offset.x, sequence.offset.y]);
        self.number("frames", sequence.frame_count());
        for number in 0..sequence.frame_count() {
            self.number("frame", place(sequence.frame(Part::Image, number)));
            self.number("shadow", place(sequence.frame(Part::Shadow, number)));
        }
        for (label, part) in [("frame extent", Part::Image), ("shadow extent", Part::Shadow)] {
            let Rect { left, top, right, bottom } = sequence.rect(part);
            self.numbers(label, [left, top, right, bottom]);
        }
    }

    fn animation(&mut self, animation: &Animation<'_>) {
        self.layers(&animation.layers);
        self.number("frame delay", animation.delay);
        self.number("frames", animation.frame_count());
        self.numbers("order", animation.order());
        // Some files have a number that they say is not given. The game keeps it and does not use it.
        for (label, place) in [("base x", animation.base.0), ("base y", animation.base.1)] {
            self.flag(&format!("{label} is valid"), place.is_some());
            if let Some(place) = place {
                self.number(label, place);
            }
        }
    }

    fn footprint(&mut self, footprint: &Footprint<'_>) {
        let (width, height) = (footprint.width, footprint.height);
        self.number("footprint.x", width);
        self.number("footprint.y", height);
        let cells = (0..height).flat_map(|y| (0..width).map(move |x| (x, y)));
        let left = (0..=height).flat_map(|y| (0..width).map(move |x| (Edge::Left, x, y)));
        let right = (0..=width).flat_map(|x| (0..height).map(move |y| (Edge::Right, x, y)));
        let vertices = (0..=width).flat_map(|x| (0..=height).map(move |y| (x, y)));

        let cells: Vec<u8> = cells.map(|(x, y)| footprint.is_impassable(x, y).into()).collect();
        self.block("impassable", &cells);
        let edges = [("left", left.collect::<Vec<_>>()), ("right", right.collect())];
        for (label, edges) in &edges {
            let triggers = edges.iter().map(|&(edge, x, y)| footprint.is_trigger(edge, x, y).map(u8::from));
            if let Some(triggers) = triggers.collect::<Option<Vec<u8>>>() {
                self.block(&format!("{label}_triggers"), &triggers);
            }
        }
        for (label, edges) in &edges {
            let blocked = edges.iter().flat_map(|&(edge, x, y)| footprint.is_blocked(edge, x, y).map(u8::from));
            self.block(&format!("{label}_blocked"), &blocked.collect::<Vec<u8>>());
        }
        let heights: Vec<u8> = vertices.map(|(x, y)| footprint.vertex_height(x, y)).collect();
        self.block("heights", &heights);
    }

    fn adv_object(&mut self, object: &AdvObject<'_>) {
        self.number("file.version", object.version);
        self.number("frames_per_second", object.frames_per_second);
        self.footprint(&object.footprint);
        for named in object.kind.into_iter().flatten() {
            self.number("file.type", named.number);
            self.text("type", named.name);
        }
        let flatness = match object.flatness {
            Flatness::None => 0,
            Flatness::Impassable => 1,
            Flatness::All => 2,
        };
        self.number("flatness", flatness);
        self.number("has_flag", u8::from(object.flag.is_some()));
        if let Some(flag) = object.flag {
            self.point("flag", flag);
        }
        self.number("underlay", u8::from(matches!(object.layering, Layering::Underlay)));
        self.sequence(&object.image);
        if let Layering::Overlay(depths) = object.layering {
            self.number("depths", depths.columns().count());
            depths.columns().for_each(|depth| self.number("depth", depth));
        }
    }

    fn combat_object(&mut self, object: &CombatObject<'_>) {
        self.number("file.version", object.version);
        self.number("footprint.x", object.footprint.0);
        self.number("footprint.y", object.footprint.1);
        self.number("height", object.height);
        self.number("frames_per_second", object.frames_per_second);
        self.number("underlay", u8::from(object.is_underlay));
        let answers = object.obstacle.map_or([false; 5], |obstacle| {
            [
                obstacle.blocks_movement,
                obstacle.can_be_destroyed,
                obstacle.can_be_summoned,
                obstacle.hinders_movement,
                obstacle.obscures_vision,
            ]
        });
        let labels = ["blocks_movement", "can_be_destroyed", "can_be_summoned", "hinders_movement", "obscures_vision"];
        labels.iter().zip(answers).for_each(|(label, answer)| self.number(label, u8::from(answer)));
        if let Some(obstacle) = object.obstacle {
            self.number("file.type", obstacle.kind.number);
            self.text("type", obstacle.kind.name);
        }
        self.sequence(&object.image);
    }

    fn font(&mut self, font: &Font<'_>) {
        let [unknown_10, unknown_4] = font.unknown;
        self.number("first character", font.first);
        self.number("height", font.height);
        self.number("unknown 10", unknown_10);
        self.number("unknown 4", unknown_4);
        self.number("characters", font.glyphs().count());
        for glyph in font.glyphs() {
            self.number("width", glyph.width);
            self.number("height", glyph.height);
            self.number("leading space", glyph.leading);
            self.number("trailing space", glyph.trailing);
            let pixels = glyph.rows().flatten().map(|(letter, shadow)| letter.level() << 4 | shadow.level());
            self.block("pixels", &pixels.collect::<Vec<u8>>());
        }
    }

    /// The pixels stand in columns here, as in the file.
    fn terrain(&mut self, terrain: &Terrain<'_>) {
        for ((x, y), tile) in terrain.tiles() {
            self.number("tile.x", x);
            self.number("tile.y", y);
            for x in 0..tile::WIDTH {
                // Four bytes for each pixel of the column: its colour and 1, or zeros if it is left out.
                let (top, rows) = tile::column(x);
                let mut pixels = vec![[0; 4]; rows.into()];
                for run in tile.column(x) {
                    for (pixel, index) in pixels[usize::from(run.top - top)..].iter_mut().zip(run.indices) {
                        let [blue, green, red] = bytes(terrain.palette.color(*index));
                        *pixel = [blue, green, red, 1];
                    }
                }
                self.block("pixels", pixels.as_flattened());
            }
        }
        self.palette(terrain.palette);
    }

    /// The masks are packed again as they lie in the file: columns, each from a new byte on, the first pixel lowest.
    fn transitions(&mut self, transitions: &Transitions<'_>) {
        self.number("sets", transitions.sets().count());
        for set in transitions.sets() {
            self.text("name", set.name);
            self.number("masks", set.masks().count());
            for mask in set.masks() {
                let bits = if mask.is_soft() { 4 } else { 1 };
                self.number("code", mask.code);
                self.number("bits", bits);
                let columns = (0..tile::WIDTH).flat_map(|x| {
                    let (top, rows) = tile::column(x);
                    let levels: Vec<u8> = (top..top + rows).map(|y| mask.opacity(x, y).level()).collect();
                    let pack = |byte, level: &u8| byte << bits | level & ((1 << bits) - 1);
                    levels.chunks(8 / bits).map(|pixels| pixels.iter().rev().fold(0, pack)).collect::<Vec<u8>>()
                });
                self.block("pixels", &columns.collect::<Vec<u8>>());
            }
        }
    }
}
