//! What a map says about itself: the text and numbers shown before a game begins.

use homm4_read::{Full, Reader, Writer};

use crate::{
    below, flag, optional, version16, write_all, write_optional, write_string16, Bits, Colour, Error, Items, Why,
};

/// The first part of a map.
///
/// ```text
/// version(2)  from 28: expansion(2)
/// size(2)  levels(1)  terrain seed(4)
/// players(1)  { colour(1) human(1) unused(1) town kinds }...
/// name  difficulty(1)  description
/// team version(2)  teams(1)  { colours(1) }...
/// flag(1) { text of the loss condition }  flag(1) { text of the victory condition }
/// from 25: standard victory(1)
/// from 24: flag(1) { cut scene before }  flag(1) { cut scene after }
/// from 27: carryover  from 29: several people(1)
/// ```
///
/// Follows `read` at `0x0077a420`.
#[derive(Clone, Copy, Debug)]
pub struct MapHeader<'a> {
    /// Version of the map, 20 to 29. Many later parts depend on it.
    pub version: u16,
    /// The game it was made for: 0 for the first one, 1 and 2 for the expansions. The map keeps it, and it chooses the
    /// picture in the list of maps.
    pub expansion: u16,
    /// Rows and columns of the square that holds the map.
    pub size: u16,
    /// Levels of the map: 1, or 2 with an underworld.
    pub levels: u8,
    /// The start of the random numbers that choose the pictures of the ground.
    pub terrain_seed: u32,
    /// One to six players, at least one of them open to a human.
    pub players: Items<'a, Player<'a>>,
    /// Name of the map.
    pub name: &'a [u8],
    /// Difficulty, from 0 to 4.
    pub difficulty: u8,
    /// Description of the map.
    pub description: &'a [u8],
    /// The teams. Every player is in one of them.
    pub teams: Items<'a, Team>,
    /// How the map is lost; the usual words if the map has none.
    pub loss_condition: Option<&'a [u8]>,
    /// How it is won; the usual words if the map has none.
    pub victory_condition: Option<&'a [u8]>,
    /// The standard victory condition: whether the last player left, or a team that owns all towns, wins. Maps before version
    /// 25 always work like this.
    pub standard_victory: bool,
    /// Shown before the map; from version 24.
    pub before: Option<CutScene<'a>>,
    /// Shown when it is won; from version 24.
    pub after: Option<CutScene<'a>>,
    /// What goes on to the next map, for the dialog of the campaign; from version 27.
    pub carryover: &'a [u8],
    /// Whether the map is meant for several people; from version 29. It chooses the picture in the list of maps.
    pub multiplayer: bool,
}

impl<'a> MapHeader<'a> {
    /// Reads the first part of a map.
    ///
    /// # Errors
    /// When the data ends early or the game refuses it.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let at = reader.at();
        let version = reader.u16()?;
        if !(20..=29).contains(&version) {
            return Err(Why::Version { at, what: "a map", found: version.into() }.into());
        }
        let expansion = if version >= 28 { reader.u16()? } else { 0 };
        let size = reader.u16()?;
        let levels = reader.u8()?;
        let terrain_seed = reader.u32()?;
        let players = Self::players(reader)?;
        let name = reader.string16()?;
        let difficulty = below(reader, "a difficulty", 5)?;
        let description = reader.string16()?;
        let teams = Self::teams(reader, &players)?;
        let loss_condition = optional(reader, |reader| Ok(reader.string16()?))?;
        let victory_condition = optional(reader, |reader| Ok(reader.string16()?))?;
        let standard_victory = version < 25 || flag(reader)?;
        let (before, after) = if version >= 24 {
            (optional(reader, CutScene::read)?, optional(reader, CutScene::read)?)
        } else {
            (None, None)
        };
        let carryover = if version >= 27 { reader.string16()? } else { b"" };
        let multiplayer = version >= 29 && flag(reader)?;
        Ok(Self {
            version,
            expansion,
            size,
            levels,
            terrain_seed,
            players,
            name,
            difficulty,
            description,
            teams,
            loss_condition,
            victory_condition,
            standard_victory,
            before,
            after,
            carryover,
            multiplayer,
        })
    }

    pub(crate) fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(self.version)?;
        if self.version >= 28 {
            writer.u16(self.expansion)?;
        }
        writer.u16(self.size)?;
        writer.u8(self.levels)?;
        writer.u32(self.terrain_seed)?;
        writer.count8(self.players.len())?;
        write_all(writer, &self.players, Player::write)?;
        writer.string16(self.name)?;
        writer.u8(self.difficulty)?;
        writer.string16(self.description)?;
        writer.u16(0)?;
        writer.count8(self.teams.len())?;
        write_all(writer, &self.teams, |Team(colours), writer| writer.u8(*colours))?;
        write_optional(writer, self.loss_condition.as_ref(), write_string16)?;
        write_optional(writer, self.victory_condition.as_ref(), write_string16)?;
        if self.version >= 25 {
            writer.u8(self.standard_victory.into())?;
        }
        if self.version >= 24 {
            write_optional(writer, self.before.as_ref(), CutScene::write)?;
            write_optional(writer, self.after.as_ref(), CutScene::write)?;
        }
        if self.version >= 27 {
            writer.string16(self.carryover)?;
        }
        if self.version >= 29 {
            writer.u8(self.multiplayer.into())?;
        }
        Ok(())
    }

    /// A colour can be there twice: then the last one counts.
    fn players(reader: &mut Reader<'a>) -> Result<Items<'a, Player<'a>>, Error> {
        let at = reader.at();
        let what = "the number of players";
        let count = reader.u8()?;
        if !(1..=6).contains(&count) {
            return Err(Why::Value { at, what, found: count.into() }.into());
        }
        let players = Items::read(reader, count.into(), (), |reader, ()| {
            let colour = Colour::read(reader, ())?;
            let human = flag(reader)?;
            let unused = reader.u8()?;
            Ok(Player { colour, human, unused, towns: TownKinds::read(reader)? })
        })?;
        if !players.iter().any(|player| player.human) {
            return Err(Why::Value { at, what: "the number of players for humans", found: 0 }.into());
        }
        Ok(players)
    }

    fn teams(reader: &mut Reader<'a>, players: &Items<'a, Player<'a>>) -> Result<Items<'a, Team>, Error> {
        version16(reader, "the teams", 0)?;
        let at = reader.at();
        let count = reader.u8()?;
        let teams = Items::read(reader, count.into(), (), |reader, ()| Ok(Team(reader.u8()? & 0x3f)))?;
        // Each colour that plays is in one team, the others are in none.
        let (mut seen, mut playing) = (0, 0);
        for player in players.iter() {
            playing |= 1 << player.colour.number();
        }
        for Team(colours) in teams.iter() {
            if seen & colours != 0 {
                return Err(Why::Value { at, what: "teams with a common colour", found: colours.into() }.into());
            }
            seen |= colours;
        }
        if seen != playing {
            return Err(Why::Value { at, what: "the colours in the teams", found: seen.into() }.into());
        }
        Ok(teams)
    }
}

/// A player of the map.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Player<'a> {
    /// The colour.
    pub colour: Colour,
    /// Whether a human can take it.
    pub human: bool,
    /// The game reads this byte and does not use it.
    pub unused: u8,
    /// The kinds of town the player can choose.
    pub towns: TownKinds<'a>,
}

impl Player<'_> {
    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.colour.write8(writer)?;
        writer.put(&[self.human.into(), self.unused])?;
        let TownKinds(towns) = &self.towns;
        writer.u8(0)?;
        towns.write(writer)
    }
}

/// A set of the six kinds of town.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct TownKinds<'a>(pub Bits<'a>);

impl<'a> TownKinds<'a> {
    /// Follows `t_town_type_set::read` at `0x008a9c50`.
    fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let at = reader.at();
        match reader.u8()? {
            0 => Bits::read(reader, 6).map(Self),
            found => Err(Why::Version { at, what: "a set of town kinds", found: found.into() }.into()),
        }
    }
}

/// Players that win together, one bit for each colour.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Team(u8);

impl Team {
    /// The colours in the team.
    pub fn colours(self) -> impl Iterator<Item = Colour> {
        (0..6).filter(move |colour| self.0 >> colour & 1 != 0).filter_map(Colour::new)
    }
}

/// A picture with a text and a voice, before or after a map.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct CutScene<'a> {
    /// The text.
    pub text: &'a [u8],
    /// Name of the picture. The game knows 74 of them and shows none for another name.
    pub picture: &'a [u8],
    /// Name of the voice. The game knows 72 of them and plays none for another name.
    pub voice: &'a [u8],
}

impl<'a> CutScene<'a> {
    /// Follows `t_scenario_cut_scene_info::read` at `0x00816970`.
    pub(crate) fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        version16(reader, "a cut scene", 0)?;
        Ok(Self { text: reader.string16()?, picture: reader.string16()?, voice: reader.string16()? })
    }

    pub(crate) fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(0)?;
        [self.text, self.picture, self.voice].iter().try_for_each(|text| writer.string16(text))
    }
}
