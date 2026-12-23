//! Members that are cut off or damaged, which no archive of the game has: a reader refuses them and does not panic.

use homm4_image::{
    ActorSequence, AdvObject, Animation, CombatObject, Error, Font, ImageSequence, Layers, Opacity, Part, Point,
    RawBitmap, Rect, Surface, Terrain, Transitions,
};
use homm4_read::Reader;

const EVERYWHERE: Rect = Rect { left: -50, top: -50, right: 50, bottom: 50 };

fn words(numbers: &[u16]) -> Vec<u8> {
    numbers.iter().flat_map(|number| number.to_le_bytes()).collect()
}

fn longs(numbers: &[i32]) -> Vec<u8> {
    numbers.iter().flat_map(|number| number.to_le_bytes()).collect()
}

fn string(text: &str) -> Vec<u8> {
    [&u16::try_from(text.len()).unwrap().to_le_bytes(), text.as_bytes()].concat()
}

/// Two colours, two rows of three and two pixels, stored blocks for alpha 4.
fn layer(name: &str, depth: u8) -> Vec<u8> {
    let rows = [words(&[0, 3]), longs(&[0]), words(&[1, 3]), longs(&[3])].concat();
    let alpha: &[u8] = if depth >= 4 { &[0xf0, 0x7f, 0x0f, 3] } else { &[] };
    let head = [words(&[2, 1]), vec![1, 2, 3, 4, 5, 6], string(name), vec![depth], longs(&[-1, 0, 2, 2])].concat();
    [&head, &rows, &[0, 1, 1, 0, 1][..], alpha].concat()
}

fn layers(names: [&str; 3]) -> Vec<u8> {
    [words(&[3]), layer(names[0], 4), layer(names[1], 1), layer(names[2], 0)].concat()
}

fn sequence() -> Vec<u8> {
    [words(&[3, 0, 0, 0]), layers(["base_frame", "frame 1 2", "shadow 1"]), longs(&[5, -40])].concat()
}

/// Reads every shorter part of a member, and the member with each byte changed.
fn check(member: &[u8], read: impl Fn(&mut Reader<'_>) -> Result<(), Error>) {
    let mut reader = Reader::new(member);
    assert_eq!(read(&mut reader), Ok(()));
    assert_eq!(reader.at(), member.len());
    let step = member.len() / 1000 + 1;
    for end in (0..member.len()).step_by(step) {
        assert!(read(&mut Reader::new(&member[..end])).is_err(), "{end} of {} bytes", member.len());
    }
    for place in (0..member.len()).step_by(step) {
        for wrong in [0, 0x7f, 0xff] {
            let mut damaged = member.to_vec();
            damaged[place] = wrong;
            let _ = read(&mut Reader::new(&damaged));
        }
    }
}

fn draw(image: &ImageSequence<'_>) {
    let mut pixels = [[0; 3]; 100];
    for part in [Part::Shadow, Part::Image] {
        image.draw(part, 0, &mut Surface::new(&mut pixels, 10), EVERYWHERE, Point { x: -45, y: -50 }, Opacity::FULL);
    }
}

#[test]
fn sequences() {
    check(&layers(["b", "A", "c"]), |reader| {
        let layers = Layers::read(reader)?;
        assert!((0..layers.len()).all(|place| layers.by_name(place).is_some()));
        Ok(())
    });
    let end = [words(&[2, 100]), longs(&[2, 2, 0]), vec![1, 1], longs(&[7, 9])].concat();
    check(&[layers(["1", "2", "3"]), end].concat(), |reader| Animation::read(reader).map(drop));
    check(&[words(&[2]), sequence(), words(&[1]), string("Elf"), words(&[1])].concat(), |reader| {
        ActorSequence::read(reader).map(|actor| draw(&actor.image))
    });
}

#[test]
fn objects() {
    // One cell of width 1 and height 2.
    let footprint = [words(&[1, 1, 2]), vec![1, 7, 3, 0, 0], vec![0; 6]].concat();
    let kind = [words(&[0, 1]), string("tree"), words(&[0]), string("pine"), words(&[0]), string("")].concat();
    let end = [vec![1, 1], longs(&[3, 4]), vec![0], words(&[2, 1]), sequence(), longs(&[1]), words(&[8])].concat();
    check(&[words(&[6]), vec![10], footprint, kind, end].concat(), |reader| {
        AdvObject::read(reader).map(|object| draw(&object.image))
    });
    let head = [words(&[2]), vec![1, 1, 30, 10, 0, 1, 1, 0, 0, 1], words(&[3]), string("shrub")].concat();
    check(&[head, sequence()].concat(), |reader| CombatObject::read(reader).map(|object| draw(&object.image)));
}

#[test]
fn others() {
    check(&[longs(&[1, 2, 1, 6]), vec![9; 6]].concat(), |reader| {
        RawBitmap::read(reader).map(|raw| raw.draw(&mut Surface::new(&mut [[0; 3]; 4], 2), Point { x: -1, y: 1 }))
    });
    let glyph = [longs(&[2, 2, 1, 1]), vec![0xf0, 0x0f, 0, 0x77]].concat();
    check(&[words(&[1]), vec![65, 2, 3, 2, 2], glyph.clone(), glyph].concat(), |reader| {
        let font = Font::read(reader)?;
        font.draw(b"AB?", &mut Surface::new(&mut [[0; 3]; 4], 2), Point::default(), [255; 3], Some([1; 3]));
        Ok(())
    });
    // Every column starts at 0: nothing left out, 31 pixels.
    let tile = [longs(&[33]), vec![0, 31], vec![1; 31], longs(&[0; 64])].concat();
    check(&[tile.repeat(100), longs(&[2]), vec![0; 6]].concat(), |reader| {
        let terrain = Terrain::read(reader)?;
        let mut pixels = [[0; 3]; 64];
        terrain
            .tiles()
            .for_each(|(_, tile)| terrain.draw(&tile, None, &mut Surface::new(&mut pixels, 8), Point::default()));
        Ok(())
    });
    let masks = [longs(&[0x21]), vec![1], vec![0xff; 160], longs(&[0xc9]), vec![4], vec![0x5a; 544]].concat();
    check(&[vec![1], string("land 1"), longs(&[2]), masks].concat(), |reader| {
        let transitions = Transitions::read(reader)?;
        for mask in transitions.sets().flat_map(|set| set.masks()) {
            (0..=255).for_each(|x| assert!(mask.opacity(x, x / 2).level() <= 15));
        }
        Ok(())
    });
}
