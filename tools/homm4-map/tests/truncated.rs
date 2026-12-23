//! A map or campaign that is cut off must give an error, never a panic. The game has no such file.

use homm4_map::{Body, Brushes, Campaign, Data, Error, Map, Palette, Scenarios};
use homm4_read::Reader;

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

    fn u32(self, number: u32) -> Self {
        self.bytes(&number.to_le_bytes())
    }

    fn text(self, text: &str) -> Self {
        self.u16(text.len().try_into().unwrap()).bytes(text.as_bytes())
    }

    fn zeros(self, count: usize) -> Self {
        (0..count).fold(self, |file, _| file.bytes(&[0]))
    }

    /// A script that does nothing, a text and no materials.
    fn discrete(self) -> Self {
        self.u16(2).text("seq").u16(0).text("text").zeros(28)
    }

    /// The events of an army: the first of them has a longer script.
    fn events(self) -> Self {
        let first = self.u16(0).u16(2).text("if").text("==").text("day").text("lit").u32(7);
        let first = first.text("win").bytes(&[1]).text("seq").u16(0).text("text").zeros(28).bytes(&[0x7f, 3]);
        (0..2).fold(first, |file, _| file.u16(0).discrete().bytes(&[0x7f, 3])).zeros(6)
    }

    fn place(self) -> Self {
        self.u32(0).u32(0).u32(0)
    }

    fn thing(self, kind: u16, word: &str, version: u16) -> Self {
        self.bytes(&[0]).text("model").u16(0).u16(kind).text(word).u16(0).text("").u16(0).text("").u16(version)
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
fn cut_maps_are_refused() {
    let header = File::default().u16(29).u16(2).u16(1).bytes(&[1]).u32(5);
    let header = header.bytes(&[1, 1, 1, 0, 0, 0x3f]).text("name").bytes(&[1]).text("description");
    let header = header.u16(0).bytes(&[1, 2, 0, 0, 0, 0, 0]).text("").bytes(&[0]);
    let events = header.zeros(8);
    let obelisks = events.u16(0).bytes(&[1]).u16(2).u16(1).u16(0).text("material").bytes(&[1]).u32(9);
    let obelisks = (0..11).fold(obelisks, |file, _| file.u16(0).bytes(&[0]).u16(0xffff));
    let rules = obelisks.bytes(&[1, 1]).u16(20).bytes(&[0]).zeros(4);
    let rules = (0..2).fold(rules, |file, _| file.u16(0).u16(9).zeros(2)).zeros(12).u32(5);
    let hero = rules.u32(0).u32(0).u32(0).bytes(&[1]).u16(9).bytes(&[1]).u16(0).bytes(&[1]).u16(10);
    let hero = hero.u16(3).bytes(&[0xff; 2]).bytes(&[1, 0, 0, 0, 0]).text("hero").text("").bytes(&[0]);
    let hero = hero.bytes(&[1]).zeros(24).zeros(14).zeros(2).events().bytes(&[0]).bytes(&[0]).u16(1).u16(2).u16(3);
    let army = hero.u16(1).u16(9).bytes(&[0xff; 5]).bytes(&[1, 0, 3]).events().bytes(&[0xff, 0, 0]);
    let objects = army.place().thing(22, "decorative", 0).place().thing(0, "Sign", 1).text("text");
    let objects =
        objects.place().thing(64, "random_monster", 4).bytes(&[0]).events().u16(0).text("town").text("a").u32(1).u32(2);
    let objects =
        objects.place().thing(58, "quest_guard", 2).text("a").text("b").text("c").text("d").u16(2).text("seq").u16(0);
    let objects = objects.u16(2).text("true").text("e").u16(2).text("seq").u16(0);
    let tile = objects.zeros(9).bytes(&[1, 1, 0, 0, 0, 1, 1, 2, 0, 3, 4]).bytes(&[1, 2, 3, 4]);
    tile.check(|reader| {
        let map = Map::read(reader)?;
        assert_eq!(map.objects.len(), 5);
        let sign = map.objects.iter().nth(2).unwrap().body;
        assert!(matches!(sign, Body::Thing { version: 1, data: Data::Text(b"text"), .. }));
        Ok(())
    });
}

#[test]
fn cut_campaigns_are_refused() {
    let story = File::default().bytes(b"H4CAMPAIGN").u32(22).bytes(&[1]).u16(3).text("name").text("description");
    let story = story.bytes(&[1]).u16(1).text("before").bytes(&[1]);
    let story = story.u16(1).bytes(&[1]).text("who").bytes(&[1, 1]).u32(4).bytes(&[1]).text("a").text("b").zeros(5);
    story.u16(2).u32(1).u32(2).bytes(&[1, 2, 3]).check(|reader| {
        let Scenarios::Story { maps, .. } = Campaign::read(reader)?.scenarios else { panic!("one map") };
        assert_eq!(maps.iter().collect::<Vec<_>>(), [&[1][..], &[2, 3]]);
        Ok(())
    });
}

#[test]
fn cut_files_of_the_editor_are_refused() {
    let sign = || File::default().thing(83, "sign", 1).text("text").0;
    let army = File::default().bytes(&[1]).u16(1).bytes(&[0]).u16(0).bytes(&[0xff; 7]).0;
    let group = File::default().u16(1).bytes(&[2]).u16(1).u16(0).text("page").u16(1).u16(3).text("group").u16(2);
    let palette = [sign(), army].iter().fold(group, |file, entry| file.u16(entry.len() as u16).bytes(entry));
    palette.check(|reader| {
        let group = Palette::read(reader)?.pages.iter().next().unwrap().groups.iter().next().unwrap();
        assert!(group.entries.iter().all(|entry| entry.unread.is_empty()));
        Ok(())
    });
    let brush = File::default().zeros(8).u32(3).u32(1).text("brush").text("").u16(1).bytes(&[1]).u16(2).bytes(&[50]);
    brush.u32(1).bytes(&sign()).u32(100).check(|reader| Brushes::read(reader).map(drop));
}
