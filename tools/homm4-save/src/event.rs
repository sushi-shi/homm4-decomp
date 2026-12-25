//! Events: a script with what makes it run.

use crate::part::record;
use crate::script::LAST;
use crate::{Action, Each, ForOwners, Listed, Material, Optional, Text};

crate::names::keys! {
    /// The standard events of a hero.
    HeroEvent, "an event of a hero", &["begin_combat", "lose_combat", "win_combat"];
    /// The standard events of an army.
    ArmyEvent, "an event of an army", &["begin_combat", "lose_combat", "win_combat"];
    /// The standard events of a town.
    TownEvent, "an event of a town", &["begin_combat", "lose_combat", "win_combat", "entered"];
    /// The standard events of a mine or another object with a garrison.
    GarrisonEvent, "an event of a garrison", &["begin_combat", "lose_combat", "win_combat", "entered"];
}

record! {
    /// What each event has but the continuous ones.
    pub struct Discrete<'a> {
        script: Action<'a>,
        message: Text<'a>,
        materials: Each<'a, Material, i32>,
    }
}

record! {
    /// An event at certain days.
    pub struct Timed<'a> {
        event: Discrete<'a>,
        first_day: u16,
        interval: u16,
    }
}

record! {
    /// An event that a script starts.
    pub struct Triggerable<'a>[name] {
        event: Discrete<'a>,
        name: Text<'a>,
    }
}

record! {
    /// A standard event of an object that somebody can own.
    pub struct BuiltIn<'a> {
        event: Discrete<'a>,
        players: ForOwners<'a>,
    }
}

record! {
    /// An event of an object at certain days.
    pub struct OwnedTimed<'a> {
        event: Timed<'a>,
        players: ForOwners<'a>,
        has_run: bool,
    }
}

record! {
    /// An event of an object that a script starts.
    pub struct OwnedTriggerable<'a>[event] {
        event: Triggerable<'a>,
        players: ForOwners<'a>,
    }
}

record! {
    /// A script of an object that runs again and again.
    pub struct OwnedContinuous<'a> {
        script: Action<'a>,
        players: ForOwners<'a>,
        only_in_turn_of_owner: bool,
    }
}

record! {
    /// The events that the author of the map gave to an object.
    pub struct OwnedLists<'a> {
        timed: Listed<'a, u16, OwnedTimed<'a>>,
        triggerable: Listed<'a, u16, OwnedTriggerable<'a>>,
        continuous: Listed<'a, u16, OwnedContinuous<'a>>,
    }
}

record! {
    /// The events of a hero.
    pub struct HeroEvents<'a>: "the scripts of a hero", LAST {
        standard: Each<'a, HeroEvent, BuiltIn<'a>>,
        own: OwnedLists<'a>,
    }
}

record! {
    /// The events of an army.
    pub struct ArmyEvents<'a>: "the scripts of an army", LAST {
        standard: Each<'a, ArmyEvent, BuiltIn<'a>>,
        own: OwnedLists<'a>,
    }
}

record! {
    /// The events of a town.
    pub struct TownEvents<'a>: "the scripts of a town", LAST {
        standard: Each<'a, TownEvent, BuiltIn<'a>>,
        own: OwnedLists<'a>,
    }
}

record! {
    /// The events of an object with a garrison.
    pub struct GarrisonEvents<'a>: "the scripts of a garrison", LAST {
        standard: Each<'a, GarrisonEvent, BuiltIn<'a>>,
        own: OwnedLists<'a>,
    }
}

record! {
    /// The events of an object that only has some with a name.
    pub struct TriggerableEvents<'a>: "the scripts of an object", LAST {
        events: Listed<'a, u16, OwnedTriggerable<'a>>,
    }
}

record! {
    /// An event at certain days, before events had a text and players.
    pub struct OldTimed<'a> {
        first_day: u16,
        interval: u16,
        only_in_turn_of_owner: bool [1..],
        has_run: bool [1..],
        script: Action<'a>,
    }
}

record! {
    /// A continuous event, or one that a script starts, in the same versions.
    pub struct OldNamed<'a>[name] {
        name: Text<'a>,
        is_continuous: bool,
        only_in_turn_of_owner: bool,
        has_run: bool,
        script: Action<'a>,
    }
}

record! {
    /// The events that the author of the map gave to an object, in the same versions.
    pub struct OldLists<'a> {
        timed: Listed<'a, u16, OldTimed<'a>>,
        named: Listed<'a, u16, OldNamed<'a>>,
    }
}

record! {
    /// The events of a hero in the same versions.
    pub struct OldHeroEvents<'a>: "the scripts of a hero", LAST {
        standard: Each<'a, HeroEvent, Optional<Action<'a>>>,
        own: OldLists<'a>,
    }
}

record! {
    /// The events of a town in the same versions.
    pub struct OldTownEvents<'a>: "the scripts of a town", LAST {
        standard: Each<'a, TownEvent, Optional<Action<'a>>>,
        own: OldLists<'a>,
    }
}

record! {
    /// For whom an event of the map is.
    pub struct ForPlayers<'a> {
        colours: crate::Set<'a, homm4_map::Colour>,
        humans: bool,
        computers: bool,
    }
}

record! {
    /// An event of the map at certain days.
    pub struct GlobalTimed<'a> {
        event: Timed<'a>,
        players: ForPlayers<'a>,
    }
}

record! {
    /// An event that waits at places of the map; the objects there have its name.
    pub struct GlobalPlaced<'a>[name] {
        event: Discrete<'a>,
        players: ForPlayers<'a> [2..],
        name: Text<'a>,
    }
}

record! {
    /// The events of the map.
    pub struct MapEvents<'a>: "the scripts of the map", LAST {
        timed: Listed<'a, u16, GlobalTimed<'a>>,
        triggerable: Listed<'a, u16, Triggerable<'a>>,
        continuous: Listed<'a, u16, Action<'a>>,
        placed: Listed<'a, u16, GlobalPlaced<'a>>,
    }
}

record! {
    /// The events of the map before events could wait at a place.
    pub struct UnplacedMapEvents<'a>: "the scripts of the map", LAST {
        timed: Listed<'a, u16, GlobalTimed<'a>>,
        triggerable: Listed<'a, u16, Triggerable<'a>>,
        continuous: Listed<'a, u16, Action<'a>>,
    }
}
