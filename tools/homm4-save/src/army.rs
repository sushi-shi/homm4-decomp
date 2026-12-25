//! Armies on the map.

use crate::names::keys;
use crate::part::record;
use crate::{ArmyEvents, As, Clock, CreatureArray, Importance, Maybe, Of, RawPoint, TownKind, Versioned};

keys! {
    /// One of the eight directions of the map.
    Direction, "a direction", &[
        "northeast", "east", "southeast", "south", "southwest", "west", "northwest", "north",
    ];
    /// What the picture of something that moves does.
    ActorAction, "an action of a picture", &[
        "wait", "wait_and_base", "fidget", "prewalk", "walk", "postwalk", "full_walk", "base_frame", "attack",
    ];
}

record! {
    /// A place on the screen or a distance there.
    pub struct ScreenPoint {
        x: i32,
        y: i32,
    }
}

record! {
    /// A cell of the map without the choice between a bridge and what lies under it.
    pub struct LevelPoint {
        row: i32,
        column: i32,
        level: i32,
    }
}

record! {
    /// The picture of something that moves over the map; `t_actor::read` at `0x0041b490`, `write_object` at
    /// `0x0041b310`. The byte in front, which tells it from what stands still, belongs to the object.
    pub struct Actor {
        old_nothing: i32 [..1],
        action_began: Clock,
        /// Milliseconds from one frame to the next.
        frame_delay: i32,
        frame_count: u16,
        frame: u16,
        /// How far the picture stands beside its cell.
        frame_offset: ScreenPoint,
        old_nothing_2: ScreenPoint [..1],
        direction: As<i32, Direction>,
        action: As<i32, ActorAction>,
    }
}

record! {
    /// An army; `t_army::read` at `0x00523640`, `write_object` at `0x005232e0`.
    pub struct Army<'a>: "an army", 9 {
        actor: Actor,
        /// The number of the player in the list of the players, -1 for nobody.
        owner: i8,
        /// The kind of its ship; nothing on land.
        ship: Maybe<i8, TownKind> [2..],
        oldest_stacks: Of<0, CreatureArray<'a>> [..5],
        old_stacks: Of<1, CreatureArray<'a>> [5..9],
        stacks: Versioned<CreatureArray<'a>> [9..],
        old_destination: LevelPoint [..3],
        /// Where a player has sent it; row -1 for nowhere.
        destination: RawPoint [3..],
        events: Versioned<ArmyEvents<'a>> [4..],
        /// What an army that nobody owns is made of when it comes back after some weeks.
        alignment_at_start: Maybe<i8, TownKind> [5..],
        creature_experience_at_start: i32 [5..],
        growth_at_start: i32 [5..],
        hero_experience_at_start: i32 [5..],
        /// Where the computer lets it wander.
        wander_direction: Maybe<i8, Direction> [6..],
        importance_at_start: As<u8, Importance> [8..],
    }
}
