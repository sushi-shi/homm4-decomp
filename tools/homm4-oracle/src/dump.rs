//! Draws a member on a sheet, to look at.
//!
//! ```text
//!  +------+ +------+ +---+      cells from the left, a new row when the sheet is full
//!  |      | |      | |   |      each cell is a checkerboard, so that alpha and shadow can be seen
//!  +------+ |      | +---+
//!           +------+
//!  +-----------+
//! ```

use std::fs::File;
use std::io::BufWriter;
use std::path::Path;

use homm4_image::{
    tile, ActorSequence, AdvObject, Animation, CombatObject, Edge, Font, ImageSequence, Layer, Layers, Opacity, Part,
    Point, RawBitmap, Rect, Rgb, Surface, Terrain, Transitions,
};
use homm4_read::Reader;

use crate::archive::Failure;

/// Width of a sheet, if no cell is wider.
const SHEET: u32 = 1400;

/// Pixels between two cells.
const GAP: u32 = 4;

/// A picture that is drawn into its own rectangle.
struct Cell<'a> {
    rect: Rect,
    draw: Box<dyn Fn(&mut Surface<'_>) + 'a>,
}

/// A finished sheet.
pub struct Picture {
    pixels: Vec<Rgb>,
    width: u32,
    height: u32,
}

impl Picture {
    /// Writes it as PNG.
    pub fn write(&self, file: &Path) -> Result<(), Failure> {
        let file = File::create(file).map_err(|e| e.to_string())?;
        let mut encoder = png::Encoder::new(BufWriter::new(file), self.width, self.height);
        encoder.set_color(png::ColorType::Rgb);
        let mut writer = encoder.write_header().map_err(|e| e.to_string())?;
        writer.write_image_data(self.pixels.as_flattened()).map_err(|e| e.to_string())
    }

    fn sheet(cells: &[Cell<'_>]) -> Self {
        let width = cells.iter().map(|cell| cell.rect.width()).max().unwrap_or(0).max(SHEET);
        let (mut x, mut y, mut bottom) = (0, 0, 0);
        let mut places = Vec::new();
        for cell in cells {
            if x > 0 && x + cell.rect.width() > width {
                (x, y) = (0, bottom + GAP);
            }
            places.push((x, y));
            x += cell.rect.width() + GAP;
            bottom = bottom.max(y + cell.rect.height());
        }
        let height = bottom.max(1);
        let mut pixels = vec![[24; 3]; width as usize * height as usize];
        for (cell, (x, y)) in cells.iter().zip(places) {
            // A cell has a surface of its own, so that a picture that leaves its rectangle is cut off.
            let size = cell.rect.width() as usize;
            let checker =
                |n: usize| if (n % size / 8 + n / size / 8) % 2 == 0 { [104, 152, 104] } else { [88, 132, 88] };
            let mut inside: Vec<Rgb> = (0..size * cell.rect.height() as usize).map(checker).collect();
            (cell.draw)(&mut Surface::new(&mut inside, size));
            for (row, line) in inside.chunks_exact(size.max(1)).enumerate() {
                let start = (y as usize + row) * width as usize + x as usize;
                pixels[start..start + size].copy_from_slice(line);
            }
        }
        Self { pixels, width, height }
    }
}

/// Draws a member of a kind.
pub fn draw(kind: &str, bytes: &[u8]) -> Result<Picture, Failure> {
    let reader = &mut Reader::new(bytes);
    let fail = |error: homm4_image::Error| error.to_string();
    let cells = match kind {
        "actor_sequence" => sequence(&ActorSequence::read(reader).map_err(fail)?.image),
        "adv_object" => adv_object(&AdvObject::read(reader).map_err(fail)?),
        "animation" => {
            let animation = Animation::read(reader).map_err(fail)?;
            (0..animation.frame_count()).filter_map(|number| animation.frame(number)).map(layer).collect()
        }
        "bitmap_raw" => {
            let bitmap = RawBitmap::read(reader).map_err(fail)?;
            vec![cell(bitmap.width, bitmap.height, move |surface| bitmap.draw(surface, Point::default()))]
        }
        "combat_object" => sequence(&CombatObject::read(reader).map_err(fail)?.image),
        "font" => font(Font::read(reader).map_err(fail)?),
        "layers" => Layers::read(reader).map_err(fail)?.iter().map(layer).collect(),
        "terrain" => terrain(Terrain::read(reader).map_err(fail)?),
        "transition" => transitions(&Transitions::read(reader).map_err(fail)?),
        _ => return Err(format!("{kind} is not a picture")),
    };
    Ok(Picture::sheet(&cells))
}

fn cell<'a>(width: u32, height: u32, draw: impl Fn(&mut Surface<'_>) + 'a) -> Cell<'a> {
    let side = |length| i32::try_from(length).unwrap_or(i32::MAX);
    Cell { rect: Rect { left: 0, top: 0, right: side(width), bottom: side(height) }, draw: Box::new(draw) }
}

fn layer(layer: Layer<'_>) -> Cell<'_> {
    let draw = move |surface: &mut Surface<'_>| layer.draw(surface, layer.rect, Point::default(), Opacity::FULL);
    cell(layer.rect.width(), layer.rect.height(), draw)
}

/// Each frame over its shadow.
fn sequence<'a>(image: &ImageSequence<'a>) -> Vec<Cell<'a>> {
    let image = *image;
    let rect = around(&image);
    let frame = |number| {
        cell(rect.width(), rect.height(), move |surface| {
            for part in [Part::Shadow, Part::Image] {
                image.draw(part, number, surface, rect, Point::default(), Opacity::FULL);
            }
        })
    };
    (0..image.frame_count()).map(frame).collect()
}

fn around(image: &ImageSequence<'_>) -> Rect {
    let [picture, shadow] = [Part::Image, Part::Shadow].map(|part| image.rect(part));
    match shadow.width() {
        0 => picture,
        _ => picture.around(&shadow),
    }
}

/// The footprint, then the frames. A cell that cannot be entered is red, an edge that triggers the object yellow and a
/// blocked edge blue. The cross is the point where the object stands.
fn adv_object<'a>(object: &AdvObject<'a>) -> Vec<Cell<'a>> {
    let (image, footprint) = (object.image, object.footprint);
    let (w, h) = (i32::from(footprint.width), i32::from(footprint.height));
    let ground = Rect { left: -32 * w - 2, top: -2, right: 32 * h + 2, bottom: 16 * (w + h) + 2 };
    let plan = cell(ground.width(), ground.height(), move |surface| {
        let mut dot = |x: i32, y: i32, color: Rgb| {
            if let Some(pixel) = surface.pixel(Point { x: x - ground.left, y: y - ground.top }) {
                *pixel = color;
            }
        };
        for x in 0..=footprint.width {
            for y in 0..=footprint.height {
                let top = Point { x: 32 * (i32::from(y) - i32::from(x)), y: 16 * (i32::from(x) + i32::from(y)) };
                for row in 1..32 {
                    let half = 2 * (16 - i32::abs(row - 16));
                    if footprint.is_impassable(x, y) {
                        (-half..half).for_each(|column| dot(top.x + column, top.y + row, [176, 48, 48]));
                    }
                }
                for (edge, direction) in [(Edge::Left, -1), (Edge::Right, 1)] {
                    let color = match (footprint.is_trigger(edge, x, y), footprint.is_blocked(edge, x, y)) {
                        (Some(true), _) => [255, 240, 0],
                        (_, [false, false]) => continue,
                        _ => [32, 64, 255],
                    };
                    (0..32).for_each(|step| dot(top.x + step * direction, top.y + step / 2, color));
                }
            }
        }
        for step in -4..=4 {
            dot(step, 0, [255; 3]);
            dot(0, step, [255; 3]);
        }
    });
    let mut cells = vec![plan];
    cells.extend(sequence(&image));
    cells
}

/// A line of text, then every letter in rows of 32 characters.
fn font(font: Font<'_>) -> Vec<Cell<'_>> {
    let line = |text: Vec<u8>, shadow: Option<Rgb>| {
        cell(SHEET, u32::from(font.height) + 2, move |surface| {
            font.draw(&text, surface, Point { x: 1, y: 1 }, [255, 240, 200], shadow);
        })
    };
    let sample = b"The quick brown fox jumps over the lazy dog, 0123456789!".to_vec();
    let mut cells = vec![line(sample.clone(), Some([0; 3])), line(sample, None)];
    let last = usize::from(font.first) + font.glyphs().count();
    let all: Vec<u8> = (usize::from(font.first)..last).filter_map(|character| u8::try_from(character).ok()).collect();
    cells.extend(all.chunks(32).map(|text| line(text.to_vec(), Some([0; 3]))));
    cells
}

/// The 10 by 10 tiles where they belong. Two tiles that are neighbours share no pixel and leave none free.
fn terrain(terrain: Terrain<'_>) -> Vec<Cell<'_>> {
    let side = u32::from(tile::SIDE);
    vec![cell(side * 64, side * 32, move |surface| {
        for ((x, y), tile) in terrain.tiles() {
            let (x, y) = (i32::from(x), i32::from(y));
            let at = Point { x: 32 * (y - x + i32::from(tile::SIDE) - 1), y: 16 * (x + y) };
            terrain.draw(&tile, None, surface, at);
        }
    })]
}

/// Each mask in white, the sets one after the other.
fn transitions<'a>(transitions: &Transitions<'a>) -> Vec<Cell<'a>> {
    let mask = |mask: tile::Mask<'a>| {
        cell(tile::WIDTH.into(), tile::HEIGHT.into(), move |surface| {
            for (x, y) in (0..tile::WIDTH).flat_map(|x| (0..tile::HEIGHT).map(move |y| (x, y))) {
                if let Some(pixel) = surface.pixel(Point { x: x.into(), y: y.into() }) {
                    *pixel = mask.opacity(x, y).mix(*pixel, [255; 3]);
                }
            }
        })
    };
    transitions.sets().flat_map(|set| set.masks()).map(mask).collect()
}
