//! A file that is cut off must give an error, never a panic. The game has no such file.

use homm4_read::Reader;
use homm4_resource::{
    AdvActor, Battlefield, Castle, CombatActor, Error, HighScores, ObstacleTable, Sound, StringTable,
};

/// Builds a file number by number.
#[derive(Default)]
struct File(Vec<u8>);

impl File {
    fn bytes(mut self, bytes: &[u8]) -> Self {
        self.0.extend_from_slice(bytes);
        self
    }

    fn u16(self, number: u16) -> Self {
        self.bytes(&number.to_le_bytes())
    }

    fn i32s(self, numbers: &[i32]) -> Self {
        numbers.iter().fold(self, |file, number| file.bytes(&number.to_le_bytes()))
    }

    fn text(self, text: &str) -> Self {
        self.u16(text.len().try_into().unwrap()).bytes(text.as_bytes())
    }

    fn texts(self, text: &str, count: usize) -> Self {
        (0..count).fold(self, |file, _| file.text(text))
    }

    /// The whole file is read to its end, and every shorter one is refused.
    fn check(self, read: impl Fn(&mut Reader<'_>) -> Result<(), Error>) {
        for length in 0..self.0.len() {
            assert!(read(&mut Reader::new(&self.0[..length])).is_err(), "{length} bytes are accepted");
        }
        let mut reader = Reader::new(&self.0);
        assert_eq!(read(&mut reader), Ok(()));
        assert_eq!(reader.rest(), []);
    }
}

#[test]
fn cut_files_are_refused() {
    File::default()
        .i32s(&[2])
        .u16(2)
        .text("key")
        .text("text")
        .u16(0)
        .i32s(&[1, 0])
        .check(|reader| StringTable::read(reader).map(drop));
    File::default()
        .u16(3)
        .bytes(&[1, 4, 0, 32, 0, 4, 0])
        .u16(1)
        .text("walk")
        .bytes(&[10])
        .texts("a", 8)
        .i32s(&[1, 2, 3, 4])
        .check(|reader| AdvActor::read(reader).map(drop));
    File::default()
        .u16(6)
        .bytes(&[1, 9, 4, 0, 32, 0, 4, 0])
        .i32s(&[7; 24])
        .u16(1)
        .text("melee")
        .bytes(&[10, 3])
        .texts("a", 8)
        .i32s(&[1, 2])
        .check(|reader| CombatActor::read(reader).map(drop));
    File::default().bytes(&[0]).u16(1).text("combat_object.gate.h4d").i32s(&[1, 2]).check(|reader| {
        let castle = Castle::read(reader)?;
        assert_eq!(castle.items.iter().next().unwrap().object, b"gate");
        Ok(())
    });
    File::default()
        .i32s(&[3, 1, 2002, 10, 45, 1, 4])
        .bytes(b"tree")
        .u16(2)
        .bytes(&[2, 3, 50, 10, 0, 1, 1, 0, 0, 1])
        .u16(0)
        .text("tree")
        .check(|reader| ObstacleTable::read(reader).map(drop));
    File::default()
        .bytes(&[1])
        .u16(0)
        .bytes(&[16, 2])
        .i32s(&[44100, 1000])
        .u16(1)
        .i32s(&[3])
        .bytes(b"mp3")
        .check(|reader| Sound::read(reader).map(drop));
    let scores = (0..20).fold(File::default().u16(0), |file, _| file.i32s(&[-1]).texts("7", 4));
    scores.check(|reader| HighScores::read(reader).map(drop));
}

#[test]
fn a_battlefield_that_is_cut_off_or_impossible_is_refused() {
    // Four rows of cells of 4 by 2 pixels under a picture as large as the whole square: 16 by 8 pixels.
    let shape = |side, cell, width, height| File::default().i32s(&[1, 0, side, cell, width, height]);
    let layer = |file: File| {
        file.u16(1)
            .u16(1)
            .u16(1)
            .bytes(&[1, 2, 3])
            .text("ground")
            .bytes(&[4])
            .i32s(&[0, 0, 5, 2])
            .bytes(&[0, 0, 5, 0, 0, 0, 0, 0])
            .bytes(&[1, 0, 4, 0, 5, 0, 0, 0])
            .bytes(&[0; 8 + 4 + 1])
    };
    layer(shape(4, 2, 16, 8).bytes(&[0; 16])).check(|reader| Battlefield::read(reader).map(drop));
    for [side, cell, width, height] in [[0, 2, 16, 8], [4, 0, 16, 8], [4, -2, 16, 8], [i32::MAX, i32::MAX, 1, 1]] {
        assert!(Battlefield::read(&mut Reader::new(&shape(side, cell, width, height).0)).is_err());
    }
}
