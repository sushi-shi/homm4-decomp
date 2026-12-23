//! The fields of the small kinds.

use homm4_read::Reader;
use homm4_resource::{
    Action, AdvActor, Battlefield, Castle, CastleItem, CombatActor, Encoding, Error, HighScores, MapPoint, Model,
    Obstacle, ObstacleTable, Passability, Score, ScreenPoint, Sound, Steps, StringTable, Table,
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

    pub fn adv_actor(&mut self, reader: &mut Reader<'_>) -> Result<(), Error> {
        let actor = AdvActor::read(reader)?;
        self.number("version", actor.version);
        self.number("footprint", actor.footprint);
        self.steps(actor.steps);
        self.number("actions", actor.actions.len());
        actor.actions.iter().for_each(|action| self.shown(&action));
        self.offset("offset", actor.offset);
        self.offset("flag offset", actor.flag_offset);
        Ok(())
    }

    pub fn combat_actor(&mut self, reader: &mut Reader<'_>) -> Result<(), Error> {
        let actor = CombatActor::read(reader)?;
        self.number("version", actor.version);
        self.number("footprint", actor.footprint);
        self.number("height", actor.height);
        self.steps(actor.steps);
        for MapPoint { row, column, height } in actor.missile_origins.iter().flatten() {
            self.numbers("missile", [row, column, height]);
        }
        self.number("actions", actor.actions.len());
        actor.actions.iter().for_each(|action| self.shown(&action));
        self.offset("offset", actor.offset);
        Ok(())
    }

    fn steps(&mut self, steps: Option<Steps>) {
        let Some(Steps { prewalk, walk, postwalk }) = steps else { return };
        self.numbers("steps", [prewalk, walk, postwalk]);
    }

    fn shown(&mut self, action: &Action<'_>) {
        self.text("action", action.name);
        self.number("frames per second", action.frames_per_second);
        action.key_frame.iter().for_each(|frame| self.number("key frame", frame));
        action.sequences.iter().for_each(|sequence| self.text("sequence", sequence));
    }

    fn offset(&mut self, label: &str, ScreenPoint { x, y }: ScreenPoint) {
        self.numbers(label, [x, y]);
    }

    pub fn battlefield(&mut self, reader: &mut Reader<'_>) -> Result<(), Error> {
        let Battlefield { version, passability, layers } = Battlefield::read(reader)?;
        self.number("version", version);
        let Passability { unused, cell_height, picture: [width, height], shape, .. } = passability;
        self.number("unused", unused);
        self.numbers("shape", [shape.side, cell_height, width, height]);
        for (row, cells) in passability.rows() {
            self.number("row", row);
            self.numbers("cells", cells.iter().map(|cell| cell.cast_signed()));
        }
        self.bytes("layers", layers);
        Ok(())
    }

    pub fn castle(&mut self, reader: &mut Reader<'_>) -> Result<(), Error> {
        let Castle { version, items } = Castle::read(reader)?;
        self.number("version", version);
        self.number("items", items.len());
        for CastleItem { object, place } in items.iter() {
            self.text("object", object);
            self.numbers("place", place);
        }
        Ok(())
    }

    pub fn obstacles(&mut self, reader: &mut Reader<'_>) -> Result<(), Error> {
        let ObstacleTable { made, obstacles } = ObstacleTable::read(reader)?;
        self.numbers("made", [made.month, made.day, made.year, made.hour, made.minute]);
        self.number("obstacles", obstacles.len());
        for Obstacle { name, model } in obstacles.iter() {
            self.text("name", name);
            let Model { version, rows, columns, height, frames_per_second, underlay, behaviour } = model;
            self.number("version", version);
            self.numbers("size", [rows, columns, height]);
            self.number("frames per second", frames_per_second);
            self.flag("underlay", underlay);
            let Some(behaviour) = behaviour else { continue };
            self.flag("blocks movement", behaviour.blocks_movement);
            self.flag("can be destroyed", behaviour.can_be_destroyed);
            self.flag("can be summoned", behaviour.can_be_summoned);
            self.flag("hinders movement", behaviour.hinders_movement);
            self.flag("obscures vision", behaviour.obscures_vision);
            self.number("kind", behaviour.kind);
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
        self.text("encoding", if sound.encoding == Encoding::Pcm { b"pcm" } else { b"mp3" });
        self.number("bits per sample", sound.bits_per_sample);
        self.number("channels", sound.channels);
        self.number("samples per second", sound.samples_per_second);
        self.number("size", sound.size);
        self.number("unknown", sound.unknown);
        self.bytes("data", sound.data);
        Ok(())
    }
}
