//! The events and quests of a map one by one, for the text form of scripts.
//!
//! ```text
//! map       timed, triggerable, continuous, placed events
//! object    built-in, timed, triggerable, continuous events, or a quest
//! hero      the same events as an army; in an army, a town, a mine, a garrison or a prison
//! ```
//!
//! The text form has one text for each of them, because a script says little without its message and without the
//! moment it runs. `Display` writes it and [`Source::compile`] turns it into the bytes again.

use homm4_read::Stored;

use crate::{
    Body, Continuous, Data, Discrete, Events, ForOwners, ForPlayers, GlobalPlaced, Hero, Items, Map, OwnedContinuous,
    Players, Quest, Stack, Timed, Triggerable,
};

/// An event or a quest, as its text form says it.
#[derive(Clone, Copy, Debug)]
pub enum Source<'a> {
    /// An event that happens by itself, with its number in [`Events::built_in`].
    BuiltIn(BuiltIn, Discrete<'a>, Players),
    /// One of the calendar.
    Timed(Timed<'a>, Players),
    /// One that a script calls; those of the whole map are for everybody.
    Triggerable(Triggerable<'a>, Option<Players>),
    /// One that is tried again and again.
    Continuous(Continuous<'a>, Option<Owned>),
    /// One of a place on the map.
    Placed(GlobalPlaced<'a>),
    /// A quest, of which each text and script is there or not by the kind and version of its object.
    Quest(Quest<'a>),
}

/// The events that happen by themselves, in the order of the file and with the names that the campaign editor has.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum BuiltIn {
    /// Before a combat.
    BeginCombat,
    /// After a lost combat; for a hero, when the hero fell in it.
    LoseCombat,
    /// After a combat won.
    WinCombat,
    /// An army comes to a town, a mine or a garrison of its owner.
    Entered,
}

impl BuiltIn {
    const ALL: [Self; 4] = [Self::BeginCombat, Self::LoseCombat, Self::WinCombat, Self::Entered];

    /// Its word in the text form.
    pub(crate) const fn word(self) -> &'static str {
        match self {
            Self::BeginCombat => "begin_combat",
            Self::LoseCombat => "lose_combat",
            Self::WinCombat => "win_combat",
            Self::Entered => "entered",
        }
    }
}

/// When the continuous event of an object is tried.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Owned {
    /// Whether only while it is its owner's turn.
    pub own_turn: bool,
    /// The owners.
    pub owners: Players,
}

/// What has an event or a quest.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Holder<'a> {
    /// The map.
    Map,
    /// An object, by its number.
    Object(usize),
    /// A hero of an object.
    Hero {
        /// The number of the object.
        object: usize,
        /// The name of the hero; empty for the usual one.
        name: &'a [u8],
    },
}

impl Source<'_> {
    /// Whether it is an event that every object of its sort has, and nobody has put anything into it.
    #[must_use]
    pub fn is_blank(&self) -> bool {
        matches!(self, Self::BuiltIn(_, event, _) if event.is_blank())
    }
}

impl<'a> Map<'a> {
    /// Shows every event and quest. Those of one holder come together, not always in the order of the file.
    pub fn sources(&self, mut visit: impl FnMut(Holder<'a>, Stored<'a, Source<'a>>)) {
        let mut own = |stored| visit(Holder::Map, stored);
        self.timed.stored().map(timed).for_each(&mut own);
        self.triggerable.stored().map(|stored| stored.map(|event| Source::Triggerable(event, None))).for_each(&mut own);
        self.continuous.stored().map(|stored| stored.map(|event| Source::Continuous(event, None))).for_each(&mut own);
        self.placed.stored().map(|stored| stored.map(Source::Placed)).for_each(&mut own);
        for (object, body) in self.objects.iter().map(|object| object.body).enumerate() {
            Of { object, visit: &mut visit }.body(&body);
        }
    }
}

fn timed<'a>(stored: Stored<'a, ForPlayers<'a>>) -> Stored<'a, Source<'a>> {
    stored.map(|ForPlayers { event, players }| Source::Timed(event, players))
}

/// Goes through the parts of an object that have events.
struct Of<'v, V> {
    object: usize,
    visit: &'v mut V,
}

impl<'a, V: FnMut(Holder<'a>, Stored<'a, Source<'a>>)> Of<'_, V> {
    fn body(&mut self, body: &Body<'a>) {
        let holder = Holder::Object(self.object);
        let data = match body {
            Body::Army(army) => {
                self.stacks(army.stacks.as_ref());
                return self.events(holder, army.events.as_ref());
            }
            Body::Thing { data, .. } => data,
        };
        match data {
            Data::Garrison { events, stacks, .. } => {
                self.events(holder, events.as_ref());
                self.stacks(stacks.as_ref());
            }
            Data::AbandonedMine { events, stacks } => {
                self.events(holder, Some(events));
                self.stacks(stacks.as_ref());
            }
            Data::Owned { events: Some(events), .. } => self.triggerable(holder, events),
            Data::CarryoverHero { more: Some((_, events)), .. } => self.events(holder, Some(events)),
            Data::Prison(hero) => self.hero(hero),
            Data::Quest(quest) => (self.visit)(holder, quest.map(Source::Quest)),
            Data::RandomMonster(monster) => self.events(holder, monster.events.as_ref()),
            Data::Town { town, .. } => {
                self.stacks(town.garrison.as_ref());
                self.events(holder, Some(&town.events));
            }
            _ => {}
        }
    }

    fn stacks(&mut self, stacks: Option<&Items<'a, Stack<'a>>>) {
        for stack in stacks.iter().flat_map(|stacks| stacks.iter()) {
            if let Stack::Hero(hero) = stack {
                self.hero(&hero);
            }
        }
    }

    fn hero(&mut self, hero: &Hero<'a>) {
        self.events(Holder::Hero { object: self.object, name: hero.name }, Some(&hero.events));
    }

    fn events(&mut self, holder: Holder<'a>, events: Option<&Events<'a>>) {
        let Some(events) = events else { return };
        for (which, stored) in BuiltIn::ALL.into_iter().zip(events.built_in.stored()) {
            (self.visit)(holder, stored.map(|ForOwners { event, owners }| Source::BuiltIn(which, event, owners)));
        }
        for stored in events.timed.stored() {
            (self.visit)(holder, stored.map(|ForOwners { event, owners }| Source::Timed(event, owners)));
        }
        self.triggerable(holder, &events.triggerable);
        for stored in events.continuous.stored() {
            (self.visit)(
                holder,
                stored.map(|OwnedContinuous { event, own_turn, owners }| {
                    Source::Continuous(event, Some(Owned { own_turn, owners }))
                }),
            );
        }
    }

    fn triggerable(&mut self, holder: Holder<'a>, events: &Items<'a, ForOwners<Triggerable<'a>>>) {
        for stored in events.stored() {
            (self.visit)(holder, stored.map(|ForOwners { event, owners }| Source::Triggerable(event, Some(owners))));
        }
    }
}
