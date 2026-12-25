//! `high_scores.dat`: the ten best results of maps and of campaigns. The file is packed with gzip.
//!
//! ```text
//! version(2)  score x 10  score x 10      score = creature(4)  string16 x 4
//! ```

use homm4_read::{Full, Reader, Writer};

use crate::{version16, Error};

/// Number of results in each table.
pub const SCORES: usize = 10;

/// The best results.
///
/// Follows `read_high_scores_file` at `0x007433a0`. The game accepts a file that ends inside a string and keeps its
/// own results from there on; for a version other than 0 it keeps all of them.
#[derive(Clone, Copy, Debug)]
pub struct HighScores<'a> {
    /// Results of single maps.
    pub maps: [Score<'a>; SCORES],
    /// Results of campaigns.
    pub campaigns: [Score<'a>; SCORES],
}

/// One result.
#[derive(Clone, Copy, Debug, PartialEq, Eq, Default)]
pub struct Score<'a> {
    /// Creature shown for the rank; the game takes a number outside -1 to 73 as -1, which is none.
    pub creature: i32,
    /// The days needed, as text.
    pub days: &'a [u8],
    /// The points, as text.
    pub points: &'a [u8],
    /// Name of the player.
    pub player: &'a [u8],
    /// Name of the map or campaign.
    pub title: &'a [u8],
}

impl<'a> HighScores<'a> {
    /// Reads the unpacked file.
    ///
    /// # Errors
    /// When the version is unknown or the data ends early.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        version16(reader, 0)?;
        Ok(Self { maps: scores(reader)?, campaigns: scores(reader)? })
    }

    /// Writes the unpacked file as it was read.
    ///
    /// # Errors
    /// When there is no room for the bytes.
    pub fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(0)?;
        self.maps.iter().chain(&self.campaigns).try_for_each(|score| {
            writer.i32(score.creature)?;
            [score.days, score.points, score.player, score.title].iter().try_for_each(|text| writer.string16(text))
        })
    }
}

fn scores<'a>(reader: &mut Reader<'a>) -> Result<[Score<'a>; SCORES], Error> {
    let mut scores = [Score::default(); SCORES];
    for score in &mut scores {
        *score = Score {
            creature: reader.i32()?,
            days: reader.string16()?,
            points: reader.string16()?,
            player: reader.string16()?,
            title: reader.string16()?,
        };
    }
    Ok(scores)
}
