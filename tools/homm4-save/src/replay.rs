//! What has happened on the map since each player's last turn, for the players who want to see it.
//!
//! ```text
//! number of events(4)
//! kind(4)  what the kind needs  the object(4)  the player(4)  when(4)
//! ```

use crate::buffer::{CaravanState, ObjectState, WholeObject};
use crate::part::{choice, record};
use crate::{
    ActorAction, As, Buffer, Direction, Id, LevelPoint, Listed, Maybe, Point, RawPoint, Sometimes, Stored, Unset,
    Versioned,
};

crate::names::keys! {
    /// How an army moves on a cell.
    Going, "a way to move", &["on_land", "1", "at_sea", "3", "keep", "by_terrain"];
    /// What a spell shows at an army.
    SpellEffect, "an effect of a spell", &["none", "magic_resistance", "mire"];
}

choice! {
    /// An event; `t_adventure_map::write_replay_events` at `0x004d3760`, read at `0x004d5d60`.
    pub enum ReplayEvent<'a> by u32, "an event to play again" {
        1 "move" => Move(Moved<'a>),
        2 "place" => Place(Placed<'a>),
        3 "remove" => Remove(Removed<'a>),
        4 "teleport" => Teleport(Teleported),
        5 "update" => Update(Updated<'a>),
        6 "visibility" => Visibility(Uncovered),
        7 "set_action" => SetAction(NewAction),
        8 "set_owner" => SetOwner(NewOwner),
        9 "spell_effect" => SpellEffect(ShownEffect),
        10 "look_trigger" => LookTrigger(Looked),
        11 "create_caravan" => CreateCaravan(CaravanEvent<'a>),
        12 "destroy_caravan" => DestroyCaravan(CaravanEvent<'a>),
        13 "update_caravan" => UpdateCaravan(UpdatedCaravan<'a>),
    }
}

record! {
    /// What each event has; `t_adventure_event_base::write`.
    pub struct Happened[object] {
        object: Id,
        player: i32,
        /// Counted by the map.
        tick: u32 [27..],
    }
}

record! {
    /// Something moves; `t_adventure_event_mover::write` at `0x0049b1c0`.
    pub struct Moved<'a>[event] {
        old_start: LevelPoint [..30],
        old_destination: LevelPoint [..30],
        start: Point [30..],
        destination: Point [30..],
        first_direction: Maybe<i32, Direction>,
        direction: Maybe<i32, Direction>,
        old_path: Listed<'a, i32, OldStep> [..42],
        path: Versioned<Path<'a>> [42..],
        event: Happened,
    }
}

record! {
    /// The way of an army from its destination back; `t_adventure_path::write` at `0x00500d90`.
    pub struct Path<'a>: "a way over the map", 0 {
        steps: Listed<'a, i32, Versioned<Step>>,
    }
}

record! {
    /// A cell of a way; `t_adventure_path_point::write` at `0x005008c0`.
    pub struct Step: "a step of a way", 0 {
        place: RawPoint,
        search: Versioned<Search>,
    }
}

record! {
    /// What the search for the way found out about the cell; `write_path_data` at `0x004fd680`.
    pub struct Search: "what a search knows of a cell", 0 {
        direction: i32,
        enemy_direction: i32,
        visible_enemy_direction: i32,
        previous: RawPoint,
        going: As<i32, Going>,
        /// Only the search for a computer player sets these three.
        barrier: Sometimes<f32>,
        danger: Sometimes<f32>,
        value: Sometimes<f32>,
        is_reached: u32,
        blocked_by_enemy: u32,
        was_visited: u32,
        enemy_near: u32,
        enemy_distance: u32,
        visible_enemy_can_attack: u32,
        is_dangerous: u32,
        visible_enemy_near: u32,
        visible_enemy_distance: u32,
        adjusted_move_cost: u32,
        move_cost: u32,
        movement_left: u32,
        step_count: u32,
    }
}

record! {
    /// The same as it lay in the memory of the game before version 42; `t_adventure_path_point_old`.
    pub struct OldStep {
        /// What [`Search`] has as numbers of 0 or 1 and as directions.
        bits: u32,
        adjusted_move_cost: u32,
        barrier: Sometimes<f32>,
        /// The address of the creatures that have to be fought.
        enemy: Unset<4>,
        danger: Sometimes<f32>,
        previous: RawPoint,
        move_cost: u32,
        movement_left: u32,
        going: As<i32, Going>,
        value: Sometimes<f32>,
        place: RawPoint,
    }
}

record! {
    /// Something appears.
    pub struct Placed<'a>[event] {
        object: Stored<Buffer<'a, WholeObject>>,
        event: Happened,
    }
}

record! {
    /// Something goes away.
    pub struct Removed<'a>[event] {
        object: Stored<Buffer<'a, WholeObject>>,
        /// As it was before the events.
        state: Stored<Buffer<'a, ObjectState>> [28..],
        has_state: bool [28..],
        event: Happened,
    }
}

record! {
    /// An army comes out somewhere else.
    pub struct Teleported[event] {
        old_from: LevelPoint [..30],
        from: Point [30..],
        to: LevelPoint,
        event: Happened,
    }
}

record! {
    /// Something changes.
    pub struct Updated<'a>[event] {
        old_state: Stored<Buffer<'a, ObjectState>>,
        new_state: Stored<Buffer<'a, ObjectState>>,
        has_new_picture: bool [55..],
        event: Happened,
    }
}

record! {
    /// Somebody sees more of the map.
    pub struct Uncovered[event] {
        direction: Maybe<i32, Direction>,
        place: Point,
        by: Id,
        event: Happened,
    }
}

record! {
    /// A picture does something else.
    pub struct NewAction[event] {
        action: As<i32, ActorAction>,
        event: Happened,
    }
}

record! {
    /// Something gets another owner.
    pub struct NewOwner[event] {
        /// 1 for an army, 2 for anything else.
        kind: i32,
        new_owner: i32,
        old_owner: i32,
        event: Happened,
    }
}

record! {
    /// A spell is seen at an army.
    pub struct ShownEffect[event] {
        army: Id,
        effect: As<i32, SpellEffect>,
        run_modal: bool,
        event: Happened,
    }
}

record! {
    /// An army looks at what it comes to.
    pub struct Looked[event] {
        direction: Maybe<i32, Direction>,
        event: Happened,
    }
}

record! {
    /// A caravan leaves, or it is no more.
    pub struct CaravanEvent<'a>[event] {
        caravan: Buffer<'a, CaravanState>,
        id: Id,
        version: u16,
        event: Happened,
    }
}

record! {
    /// A caravan changes.
    pub struct UpdatedCaravan<'a>[event] {
        new_state: Buffer<'a, CaravanState>,
        old_state: Buffer<'a, CaravanState>,
        id: Id,
        new_version: u16,
        old_version: u16,
        event: Happened,
    }
}
