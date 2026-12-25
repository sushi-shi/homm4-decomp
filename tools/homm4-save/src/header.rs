//! The first part of a saved game. The window that lists the saved games reads only this.

use homm4_map::Colour;
use homm4_read::{Full, Reader, Writer};

use crate::part::{choice, record};
use crate::view::inside;
use crate::{As, Each, Error, Key, Name, Part, Place, Sort, Text, TownKind, Versioned, View, Why};

crate::names::keys! {
    /// How hard a map or a game is.
    Difficulty, "a difficulty", &["novice", "intermediate", "advanced", "champion", "heroic"];
}

record! {
    /// What the header says; `write` at `0x006b2400`, `read` at `0x006b1b90`.
    pub struct Header<'a> {
        /// 0 for the first game, then the number of the expansion.
        expansion: i32 [57..],
        /// The state of the random numbers when the game was saved.
        random_seed: i32,
        campaign_file: Text<'a> [..30],
        campaign: Campaign<'a> [30..],
        scenario: u16 [30..],
        /// Whether the map is part of a campaign with several.
        has_more_scenarios: bool [31..],
        map_name: Text<'a>,
        size: u16,
        levels: u8,
        /// The random numbers that chose the textures of the ground.
        terrain_seed: i32,
        map_difficulty: As<u8, Difficulty>,
        description: Text<'a>,
        difficulty: As<u8, Difficulty> [22..],
        /// The game reads it and takes 0.
        old_turn_duration: u8 [23..51],
        turn_duration: u32 [51..],
        guards_can_move: bool [33..],
        is_network_game: bool [48..],
        players: Seats<'a> [48..],
        loss_condition: Text<'a> [49..],
        victory_condition: Text<'a> [49..],
        has_passwords: bool [56..],
    }
}

choice! {
    /// Where the map comes from; `t_campaign_file_ref::write` at `0x005ad490`.
    pub enum Campaign<'a> by u8, "where a map comes from" {
        /// Its file.
        0 "file" => File(Text<'a>),
        /// The word of a campaign of the game.
        1 "campaign" => Standard(Text<'a>),
    }
}

/// What the header says of the six colours.
///
/// ```text
/// 6(4)  6 x plays(1)  6 x can be human(1)  6 x is out(1)
/// from version 49:  6 x alignment(4)  6 x team(4)
/// ```
///
/// The game sets alignment and team only for colours that play. For the others it writes what lay on its stack.
#[derive(Clone, Copy, Debug)]
pub struct Seats<'a> {
    plays: Each<'a, Colour, bool>,
    can_be_human: Each<'a, Colour, bool>,
    is_out: Each<'a, Colour, bool>,
    sides: Option<Sides<'a>>,
}

record! {
    /// Alignment and team of each colour.
    pub struct Sides<'a> {
        alignments: Each<'a, Colour, i32>,
        teams: Each<'a, Colour, i32>,
    }
}

impl<'a> Part<'a> for Seats<'a> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        let at = reader.at();
        match reader.i32()? {
            6 => {}
            found => return Err(Why::Value { at, what: "the number of colours", found: found.into() }.into()),
        }
        Ok(Self {
            plays: Part::read(reader, place)?,
            can_be_human: Part::read(reader, place)?,
            is_out: Part::read(reader, place)?,
            sides: (place.version >= 49).then(|| Sides::read(reader, place)).transpose()?,
        })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.i32(6)?;
        self.plays.write(writer)?;
        self.can_be_human.write(writer)?;
        self.is_out.write(writer)?;
        self.sides.map_or(Ok(()), |sides| sides.write(writer))
    }

    fn show(&self, view: &mut dyn View) {
        self.plays.show(view);
        let mut field = |name, show: &dyn Fn(&mut dyn View)| inside(view, Name::Field(name), show);
        field("can_be_human", &|view| self.can_be_human.show(view));
        field("is_out", &|view| self.is_out.show(view));
        let Some(Sides { alignments, teams }) = &self.sides else { return };
        let each = |numbers: &Each<'a, Colour, i32>, view: &mut dyn View, show: &dyn Fn(&mut dyn View, i32)| {
            let numbers = numbers.items.iter().zip(self.plays.items.iter());
            for (colour, (number, plays)) in (0..Colour::COUNT).filter_map(Colour::new).zip(numbers) {
                inside(view, Name::Label(&colour), |view| match plays {
                    true => show(view, number),
                    false => view.value(Sort::Unset, &number),
                });
            }
        };
        field("alignments", &|view| {
            each(alignments, view, &|view, number| match u16::try_from(number).ok().and_then(TownKind::new) {
                Some(kind) => view.value(Sort::Set, &kind),
                None => view.value(Sort::Set, &number),
            });
        });
        field("teams", &|view| each(teams, view, &|view, number| view.value(Sort::Set, &number)));
    }
}

/// The text that the editor of a map gave to the beginning or the end of a map.
pub type CutScene<'a> = Versioned<Scene<'a>>;

record! {
    /// A picture with a text and a voice; `t_scenario_cut_scene_info::write` at `0x00816a10`.
    pub struct Scene<'a>: "a cut scene", 0 {
        text: Text<'a>,
        image: Text<'a>,
        voice: Text<'a>,
    }
}
