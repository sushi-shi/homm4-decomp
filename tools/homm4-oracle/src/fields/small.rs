//! The fields of the small kinds.

use homm4_image::Layers;
use homm4_read::Reader;
use homm4_resource::{
    Action, AdvAction, AdvActor, Battlefield, Castle, CastleItem, CombatAction, CombatActor, Encoding, Error,
    HighScores, MapPoint, Model, Obstacle, ObstacleTable, Passability, Score, ScreenPoint, Sound, Steps, StringTable,
    Table, DIRECTIONS,
};

use super::Fields;

impl Fields {
    pub fn strings(&mut self, reader: &mut Reader<'_>) -> Result<(), Error> {
        let strings = StringTable::read(reader)?;
        self.rows(&strings.table);
        self.number("order", strings.order.len());
        strings.order.iter().for_each(|row| self.number("row", row));
        Ok(())
    }

    pub fn table(&mut self, reader: &mut Reader<'_>) -> Result<(), Error> {
        self.rows(&Table::read(reader)?);
        Ok(())
    }

    fn rows(&mut self, table: &Table<'_>) {
        self.number("rows", table.rows.len());
        for cells in table.rows.iter() {
            self.number("cells", cells.len());
            cells.iter().for_each(|cell| self.text("cell", cell));
        }
    }

    // The game keeps the actions in an order of its own. It drops a record with an unknown name, and an action
    // without a record has 10 frames in a second and no sequences.
    pub fn adv_actor(&mut self, reader: &mut Reader<'_>) -> Result<(), Error> {
        let actor = AdvActor::read(reader)?;
        self.number("footprint", actor.footprint);
        self.steps(actor.steps.unwrap_or(Steps { prewalk: 16, walk: 32, postwalk: 16 }));
        for (name, action) in AdvAction::ALL {
            self.text("action", name.as_bytes());
            self.shown(actor.actions.iter().filter(|record| AdvAction::named(record.name) == Some(action)).last());
        }
        self.offset("offset", actor.offset);
        self.offset("flag offset", actor.flag_offset);
        Ok(())
    }

    pub fn combat_actor(&mut self, reader: &mut Reader<'_>) -> Result<(), Error> {
        let actor = CombatActor::read(reader)?;
        self.number("footprint", if actor.version == 0 { 0 } else { actor.footprint });
        self.number("height", actor.height);
        self.steps(actor.steps.unwrap_or(Steps { prewalk: 16, walk: 64, postwalk: 16 }));
        let [side, height] = [actor.footprint, actor.height].map(|size| i32::from(size) / 2);
        let origins = actor.missile_origins.unwrap_or([MapPoint { row: side, column: side, height }; DIRECTIONS]);
        for MapPoint { row, column, height } in origins {
            self.numbers("missile origin", [row, column, height]);
        }
        let record =
            |action| actor.actions.iter().filter(|record| CombatAction::named(record.name) == Some(action)).last();
        for (name, action) in CombatAction::ALL {
            self.text("action", name.as_bytes());
            if let Some((source_name, source)) = action.copy_of() {
                self.number("key frame", 0);
                self.frames(record(source));
                for sequence in sequences(record(source)) {
                    self.text("sequence", &replace(sequence, source_name.as_bytes(), name.as_bytes()));
                }
            } else {
                self.number("key frame", record(action).and_then(|action| action.key_frame).unwrap_or(0));
                self.shown(record(action));
            }
        }
        self.offset("offset", actor.offset);
        Ok(())
    }

    fn steps(&mut self, Steps { prewalk, walk, postwalk }: Steps) {
        self.number("prewalk length", prewalk);
        self.number("walk length", walk);
        self.number("postwalk length", postwalk);
    }

    fn shown(&mut self, action: Option<Action<'_>>) {
        self.frames(action);
        sequences(action).iter().for_each(|sequence| self.text("sequence", sequence));
    }

    fn frames(&mut self, action: Option<Action<'_>>) {
        self.number("frames per second", action.map_or(10, |action| action.frames_per_second));
    }

    fn offset(&mut self, label: &str, ScreenPoint { x, y }: ScreenPoint) {
        self.numbers(label, [x, y]);
    }

    /// The game drops the version and the number behind it. Nothing if it is refused.
    pub fn battlefield(&mut self, reader: &mut Reader<'_>) -> Option<()> {
        let Battlefield { passability, layers, .. } = Battlefield::read(reader).ok()?;
        let Passability { cell_height, picture: [width, height], shape, .. } = passability;
        self.number("size", shape.side);
        self.number("tile height", cell_height);
        self.numbers("view size", [width, height]);
        for (row, cells) in passability.rows() {
            self.number("row start", shape.row(row).first);
            self.block("row", cells);
        }
        let mut picture = Reader::new(layers);
        self.layers(&Layers::read(&mut picture).ok()?);
        (picture.at() == layers.len()).then_some(())
    }

    pub fn castle(&mut self, reader: &mut Reader<'_>) -> Result<(), Error> {
        let Castle { items, .. } = Castle::read(reader)?;
        self.number("items", items.len());
        for CastleItem { object, place } in items.iter() {
            self.text("model", object);
            self.numbers("position", place);
        }
        Ok(())
    }

    pub fn obstacles(&mut self, reader: &mut Reader<'_>) -> Result<(), Error> {
        let ObstacleTable { made, obstacles } = ObstacleTable::read(reader)?;
        self.numbers("made", [made.month, made.day, made.year, made.hour, made.minute]);
        self.number("obstacles", obstacles.len());
        for Obstacle { name, model } in obstacles.iter() {
            self.text("name", name);
            let Model { rows, columns, height, frames_per_second, underlay, behaviour, .. } = model;
            self.numbers("footprint", [rows, columns]);
            self.number("height", height);
            self.number("frames per second", frames_per_second);
            self.flag("underlay", underlay);
            let Some(behaviour) = behaviour else { continue };
            self.flag("blocks movement", behaviour.blocks_movement.is_set());
            self.flag("can be destroyed", behaviour.can_be_destroyed.is_set());
            self.flag("can be summoned", behaviour.can_be_summoned.is_set());
            self.flag("hinders movement", behaviour.hinders_movement.is_set());
            self.flag("obscures vision", behaviour.obscures_vision.is_set());
            self.number("type", behaviour.kind);
            self.text("keyword", behaviour.keyword);
        }
        Ok(())
    }

    pub fn high_scores(&mut self, reader: &mut Reader<'_>) -> Result<(), Error> {
        let scores = HighScores::read(reader)?;
        for Score { creature, days, points, player, title } in scores.maps.iter().chain(&scores.campaigns) {
            self.number("creature", creature);
            self.text("days", days);
            self.text("points", points);
            self.text("player", player);
            self.text("title", title);
        }
        Ok(())
    }

    pub fn sound(&mut self, reader: &mut Reader<'_>) -> Result<(), Error> {
        let sound = Sound::read(reader)?;
        self.flag("mp3", sound.encoding == Encoding::Mp3);
        self.number("bits per sample", sound.bits_per_sample);
        self.number("channels", sound.channels);
        self.number("samples per second", sound.samples_per_second);
        self.number("size", sound.size);
        self.number("unknown", sound.unknown);
        self.block("samples", sound.data);
        Ok(())
    }
}

fn sequences(action: Option<Action<'_>>) -> [&[u8]; DIRECTIONS] {
    action.map_or([&[]; DIRECTIONS], |action| action.sequences)
}

/// The text with another word at the first place that has `word`.
fn replace(text: &[u8], word: &[u8], with: &[u8]) -> Vec<u8> {
    match text.windows(word.len()).position(|part| part == word) {
        Some(at) => [&text[..at], with, &text[at + word.len()..]].concat(),
        None => text.to_vec(),
    }
}
