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

mod artifact;
mod names;
mod part;
mod view;

pub use artifact::{
    Ability, AlignedBonus, Artifact, ArtifactLevel, ArtifactOrNone, ArtifactSet, Artifacts, CreatureGrowth, Damage,
    Effect, Fragment, InCombat, Income, MagicWeapon, Movement, OneAbility, OneSkill, OneSpell, Properties, Slot,
    SpellCharges, SpellCost, SpellWithAttack, Spells, Strength, Target, Zero,
};
pub use homm4_map::{Error, Why};
pub use names::{Building, Key, Material, Owner, TownKind};
pub use part::{
    As, Clock, Each, Fixed, Id, Inside, Known, Listed, Maybe, Nothing, Number, Optional, Part, Place, Point, RawPoint,
    Set, Text, Unset, Versioned,
};
pub use view::{Label, Name, Sort, View};
