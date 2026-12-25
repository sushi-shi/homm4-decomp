#![no_std]
#![forbid(unsafe_code)]
//! Saved games of Heroes IV.
//!
//! Each class of the game that writes itself into a saved game has a type here. A type is made from one list of names and
//! types, in the order of the file; the list gives its reading, its writing and its names in the output:
//!
//! ```text
//! record!    a record: fields one after the other, some of them only in some versions
//! choice!    one of several records, with a word or a number in front that says which
//! keys!      a number with a word for each value
//! ```
//!
//! Reading checks everything once. The types borrow the bytes, and lists read their items again when asked.
//! [`Unset`] and [`Clock`] mark what can differ between two games that are the same.

mod ai;
mod army;
mod artifact;
mod buffer;
mod caravan;
mod carryover;
pub mod combat;
mod event;
mod game;
mod header;
mod hero;
mod land;
mod names;
mod object;
mod part;
mod player;
mod replay;
mod script;
mod stack;
mod town;
mod view;

pub use ai::{AdventureAi, MapValues};
pub use army::{Actor, ActorAction, Army, Direction, LevelPoint, ScreenPoint};
pub use artifact::{
    Ability, AlignedBonus, Artifact, ArtifactLevel, ArtifactOrNone, ArtifactSet, Artifacts, CreatureGrowth, Damage,
    Effect, Fragment, InCombat, Income, MagicWeapon, Movement, OneAbility, OneSkill, OneSpell, Properties, SizedSet,
    Slot, SpellCharges, SpellCost, SpellWithAttack, Spells, Strength, Target, Zero,
};
pub use buffer::{
    Buffer, CampaignState, CaravanState, Contents, ObjectState, Package, Packing, Shrouds, Tiles, WholeObject,
};
pub use caravan::{Caravan, CaravanCache, CaravanCaches, CaravanCopy, ObjectCache, SmallPlace};
pub use carryover::*;
pub use combat::SavedCombat;
pub use event::*;
pub use game::*;
pub use header::*;
pub use hero::{Diploma, Hero, HeroClass, SkillLevel};
pub use homm4_map::{Error, Why};
pub use land::*;
pub use names::{Building, Key, Material, Owner, TownKind};
pub use object::*;
pub use part::{
    As, Clock, Each, Fixed, Frame, Id, Inside, Known, Less, Listed, Maybe, Nothing, Number, Of, Optional, Part, Place,
    Point, RawPoint, SameVersion, Set, Sometimes, Stored, Text, Unset, Versioned,
};
pub use player::{ObeliskColour, Player};
pub use replay::*;
pub use script::*;
pub use stack::{
    CreatureArray, CreatureStack, Formation, Importance, ObjectKind, Patrol, SharedPart, ShortPoint, SpellSet, Stack,
    Stat, TemporaryBonus, TimedBonus,
};
pub use town::{GuildSpell, Prisoner, Town, TownBody, TownHead, TownTail, VisitNumbers};
pub use view::{Label, Name, Sort, View};
