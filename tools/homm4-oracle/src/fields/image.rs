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
    on_screen, sort, tile, tile::Mask, ActorSequence, AdvObject, Alpha, Animation, CombatObject, Edge, Error, Flatness,
    Font, Footprint, ImageSequence, Layer, Layering, Layers, Opacity, Palette, Part, Point, RawBitmap, Rect, Rgb,
    Surface, Terrain, Transitions,
};
use homm4_read::{Flag, Reader};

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
        "layers_drawn" => Layers::read(reader).map(|layers| fields.drawn_layers(&layers)),
        "terrain" => Terrain::read(reader).map(|terrain| fields.terrain(&terrain)),
        "transition" => Transitions::read(reader).map(|transitions| fields.transitions(&transitions)),
        _ => return None,
    };
    Some(result.is_ok())
}

/// The ground below everything that is drawn: 0x2d14 on a screen of 16 bits.
const GROUND: Rgb = [5, 40, 20];

/// The colours of a palette as the screen has them.
fn screen_colors(palette: Palette<'_>) -> Vec<u8> {
    let colors = (0..=u8::MAX).take(palette.len());
    colors.flat_map(|index| bytes(on_screen(palette.color(index)))).collect()
}

/// What the game draws of the tiles of a terrain: each one whole, and through a mask that is the next one each time.
///
/// `drawn` counts the tiles of all files.
pub fn drawn_terrain(fields: &mut Fields, reader: &mut Reader<'_>, masks: &[Vec<Mask<'_>>], drawn: &mut usize) -> bool {
    const WIDTH: usize = tile::WIDTH as usize;
    let (Ok(terrain), Some(first)) = (Terrain::read(reader), masks.first()) else { return false };
    let colors = screen_colors(terrain.palette);
    let mut terrain = terrain;
    terrain.palette = Palette::new(&colors);
    fields.number("tiles", terrain.tiles().count());
    for (_, tile) in terrain.tiles() {
        let number = *drawn % (masks.len() * first.len());
        *drawn += 1;
        let mask = &masks[number / first.len()][number % first.len()];
        for (label, mask) in [("row", None), ("masked row", Some(mask))] {
            if let Some(mask) = mask {
                fields.number("mask", number);
                fields.number("bits", if mask.is_soft() { 4 } else { 1 });
            }
            let mut pixels = [GROUND; WIDTH * 32];
            terrain.draw(&tile, mask, &mut Surface::new(&mut pixels, WIDTH), Point::default());
            fields.screen(label, &pixels, WIDTH);
        }
    }
    true
}

/// The masks of the resource `transition`, set by set.
pub fn masks(bytes: &[u8]) -> Result<Vec<Vec<Mask<'_>>>, Error> {
    let transitions = Transitions::read(&mut Reader::new(bytes))?;
    Ok(transitions.sets().map(|set| set.masks().collect()).collect())
}

/// Blue, green, red, as they lie in the file.
fn bytes(color: Rgb) -> [u8; 3] {
    let [red, green, blue] = color;
    [blue, green, red]
}

impl Fields {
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

    /// The rows of a drawing, as a screen of 16 bits has them.
    fn screen(&mut self, label: &str, pixels: &[Rgb], width: usize) {
        for row in pixels.chunks(width) {
            let row = row.iter().flat_map(|&[red, green, blue]| {
                (u16::from(red) << 11 | u16::from(green) << 5 | u16::from(blue)).to_le_bytes()
            });
            self.block(label, &row.collect::<Vec<u8>>());
        }
    }

    /// Each layer by itself, once as it is and once with an opacity of 7.
    fn drawn_layers(&mut self, layers: &Layers<'_>) {
        let mut layers: Vec<Layer<'_>> = layers.iter().collect();
        sort(&mut layers);
        self.number("layers", layers.len());
        for mut layer in layers {
            let Rect { left, top, right, bottom } = layer.rect;
            self.text("name", layer.name);
            self.numbers("size", [right.wrapping_sub(left), bottom.wrapping_sub(top)]);
            let colors = screen_colors(layer.palette);
            layer.palette = Palette::new(&colors);
            let (width, height) = (layer.rect.width() as usize, layer.rect.height() as usize);
            for (label, opacity) in [("row", 15), ("faint row", 7)] {
                let opacity = Opacity::new(opacity).unwrap_or(Opacity::FULL);
                let mut pixels = vec![GROUND; width * height];
                let surface = &mut Surface::new(&mut pixels, width);
                layer.draw(surface, layer.rect, Point::default(), opacity);
                self.screen(label, &pixels, width.max(1));
            }
        }
    }

    fn layer(&mut self, layer: &Layer<'_>) {
        self.palette(layer.palette);
        self.text("name", layer.name);
        let depth = match layer.alpha {
            Alpha::Solid => 0,
            Alpha::Keyed => 1,
            Alpha::Levels(_) => 4,
            Alpha::Undrawn(depth, _) => depth,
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
            self.flag(&format!("{label} is valid"), place.given().is_some());
            if let Some(place) = place.given() {
                self.number(label, place);
            }
        }
    }

    /// In the order of the game, eight in a byte, the first lowest.
    fn flags(&mut self, label: &str, flags: impl IntoIterator<Item = bool>) {
        let flags: Vec<bool> = flags.into_iter().collect();
        let bytes = flags.chunks(8).map(|eight| eight.iter().rev().fold(0, |byte, flag| byte << 1 | u8::from(*flag)));
        self.block(label, &bytes.collect::<Vec<u8>>());
    }

    /// The game calls x the row and y the column.
    fn footprint(&mut self, footprint: &Footprint<'_>) {
        let (width, height) = (footprint.width, footprint.height);
        let cells = (0..height).flat_map(|y| (0..width).map(move |x| (x, y)));
        let left = (0..=height).flat_map(|y| (0..width).map(move |x| (Edge::Left, x, y)));
        let right = (0..=width).flat_map(|x| (0..height).map(move |y| (Edge::Right, x, y)));
        let vertices = (0..=width).flat_map(|x| (0..=height).map(move |y| (x, y)));
        let is_trigger = |(edge, x, y)| footprint.is_trigger(edge, x, y).unwrap_or(false);
        let is_blocked = |(edge, x, y)| footprint.is_blocked(edge, x, y);

        self.number("rows", width);
        self.number("columns", height);
        self.flags("impassable cells", cells.map(|(x, y)| footprint.is_impassable(x, y)));
        self.flags("left edge triggers", left.clone().map(is_trigger));
        self.flags("right edge triggers", right.clone().map(is_trigger));
        self.flags("blocked left edges", left.flat_map(is_blocked));
        self.flags("blocked right edges", right.flat_map(is_blocked));
        self.block("vertex heights", &vertices.map(|(x, y)| footprint.vertex_height(x, y)).collect::<Vec<u8>>());
    }

    fn adv_object(&mut self, object: &AdvObject<'_>) {
        self.number("frames per second", object.frames_per_second);
        self.footprint(&object.footprint);
        // The game goes by the names. A type without subtypes has empty ones.
        for (label, named) in ["type", "major subtype", "minor subtype"].iter().zip(object.kind.into_iter().flatten()) {
            if !named.name.is_empty() {
                self.text(label, named.name);
            }
        }
        let flatness = match object.flatness {
            Flatness::None => 0,
            Flatness::Impassable => 1,
            Flatness::All => 2,
        };
        self.number("flatness", flatness);
        self.flag("has flag", object.flag.is_some());
        if let Some(flag) = object.flag {
            self.numbers("flag offset", [flag.x, flag.y]);
        }
        self.flag("is underlay", matches!(object.layering, Layering::Underlay));
        self.sequence(&object.image);
        if let Layering::Overlay(depths) = object.layering {
            self.number("image columns", depths.columns().count());
            self.numbers("depth offsets", depths.columns());
        }
    }

    fn combat_object(&mut self, object: &CombatObject<'_>) {
        self.numbers("footprint", [object.footprint.0, object.footprint.1]);
        self.number("height", object.height);
        self.number("frames per second", object.frames_per_second);
        self.flag("underlay", object.is_underlay);
        let answers = object.obstacle.map_or([false; 5], |obstacle| {
            [
                obstacle.blocks_movement,
                obstacle.can_be_destroyed,
                obstacle.can_be_summoned,
                obstacle.hinders_movement,
                obstacle.obscures_vision,
            ]
            .map(Flag::is_set)
        });
        let labels = ["blocks movement", "can be destroyed", "can be summoned", "hinders movement", "obscures vision"];
        labels.iter().zip(answers).for_each(|(label, answer)| self.flag(label, answer));
        // A file of version 0 has no type, and the game takes the last one.
        self.text("type", object.obstacle.map_or(b"special", |obstacle| obstacle.kind.name));
        self.sequence(&object.image);
    }

    fn font(&mut self, font: &Font<'_>) {
        self.number("first character", font.first);
        self.number("height", font.height);
        self.number("unknown 10", font.unknown);
        self.number("base line", font.base_line);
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
    /// The tiles as they lie in the file. That their runs are read rightly is seen only when a tile is drawn.
    fn terrain(&mut self, terrain: &Terrain<'_>) {
        self.number("tiles", terrain.tiles().count());
        for (_, tile) in terrain.tiles() {
            self.number("size", tile.bytes().len());
            self.block("runs", tile.bytes());
            self.numbers("columns", tile.starts());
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
