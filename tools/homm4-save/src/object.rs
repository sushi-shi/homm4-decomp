//! The objects of the map with what has happened to them.
//!
//! ```text
//! object   row(4) column(4) level(4) on bridge(1)  version(2)  number(4)
//!          1(1)  Army
//!          0(1)  picture(text)  kind(version 0, 3 x number(2) and word)  what the kind needs
//! ```

use homm4_map::{ArtifactKind, Colour, CreatureKind, Skill, Spell};
use homm4_read::{Full, Reader, Writer};

use crate::part::{record, Less, Of};
use crate::script::LAST;
use crate::view::inside;
use crate::{
    Action, Army, Artifact, As, Boolean, CreatureArray, Each, Error, Fixed, GarrisonEvents, Hero, Id, Key, Known,
    Label, Listed, Material, Maybe, Name, Nothing, ObjectKind, Part, Place, Point, Set, Skills, Sort, Text, Town,
    TriggerableEvents, Versioned, View, Why,
};

/// Something that stands or walks on the map; `t_adventure_map::write_adventure_object` at `0x004d35f0`, read at
/// `0x004d3820`.
#[derive(Clone, Copy, Debug)]
pub struct Object<'a> {
    /// Where it is.
    pub place: Point,
    /// The version of its kind.
    pub version: u16,
    /// Its number, from version 21.
    pub id: Option<Id>,
    /// What it is.
    pub body: Body<'a>,
}

/// What an object is.
#[derive(Clone, Copy, Debug)]
pub enum Body<'a> {
    /// An army.
    Army(Army<'a>),
    /// Something that stays where it is.
    Thing(Model<'a>, Data<'a>),
}

record! {
    /// The picture and the kind of an object.
    pub struct Model<'a> {
        picture: Text<'a>,
        kind: Versioned<ObjectKind<'a>>,
    }
}

impl<'a> Body<'a> {
    /// Reads an object whose version is that of its place, or the last one.
    fn read(reader: &mut Reader<'a>, place: Place, version: Option<u16>) -> Result<Self, Error> {
        let known = |reader: &Reader<'_>, what, last| match version {
            Some(found) if found > last => {
                Err(Error::from(Why::Version { at: reader.at(), what, found: found.into() }))
            }
            _ => Ok(place.at_version(version.unwrap_or(last))),
        };
        if bool::read(reader, place)? {
            let place = known(reader, Army::WHAT, Army::LAST)?;
            return Ok(Self::Army(Army::read(reader, place)?));
        }
        let model = Model::read(reader, place)?;
        let kind = Class::of(&model.kind.part).ok_or(Why::Word { at: reader.at(), what: "object on a map in play" })?;
        let place = known(reader, "an object", kind.last())?;
        Ok(Self::Thing(model, Data::read(reader, place, kind)?))
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        match self {
            Self::Army(army) => {
                true.write(writer)?;
                army.write(writer)
            }
            Self::Thing(model, data) => {
                false.write(writer)?;
                model.write(writer)?;
                data.write(writer)
            }
        }
    }

    fn show(&self, view: &mut dyn View) {
        match self {
            Self::Army(army) => {
                view.value(Sort::Set, &"army");
                army.show(view);
            }
            Self::Thing(model, data) => {
                model.show(view);
                data.show(view);
            }
        }
    }
}

impl<'a> Part<'a> for Object<'a> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        let point = Point::read(reader, place)?;
        let version = reader.u16()?;
        let id = (place.version >= 21).then(|| Id::read(reader, place)).transpose()?;
        Ok(Self { place: point, version, id, body: Body::read(reader, place, Some(version))? })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.place.write(writer)?;
        writer.u16(self.version)?;
        self.id.map_or(Ok(()), |id| id.write(writer))?;
        self.body.write(writer)
    }

    fn show(&self, view: &mut dyn View) {
        inside(view, Name::Field("place"), |view| self.place.show(view));
        inside(view, Name::Field("version"), |view| view.value(Sort::Set, &self.version));
        self.body.show(view);
    }

    fn label(&self) -> Option<Label<'a>> {
        let kind = match self.body {
            Body::Army(_) => b"army",
            Body::Thing(model, _) => model.kind.part.word.0,
        };
        self.id.map(|id| Label::Object(id.0, kind))
    }
}

/// An object without its place, as the game keeps it to play the last turn again; `write_object` of the classes. It has the
/// last version.
#[derive(Clone, Copy, Debug)]
pub struct State<'a>(pub Body<'a>);

impl<'a> Part<'a> for State<'a> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        Ok(Self(Body::read(reader, place, None)?))
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.0.write(writer)
    }

    fn show(&self, view: &mut dyn View) {
        self.0.show(view);
    }
}

/// Makes [`Class`] and [`Data`] from the words of the kinds, a number for the first subdivision where it decides, and the
/// last version.
macro_rules! things {
    ($($(#[$about:meta])* $($word:literal $(/ $subtype:literal)?)|+ => $variant:ident($type:ty), $last:literal;)*) => {
        /// The class of the game that a kind of object belongs to.
        #[derive(Clone, Copy, Debug, PartialEq, Eq)]
        enum Class {
            Nothing,
            $($variant,)*
        }

        impl Class {
            /// The game makes something else of the random kinds when a map begins, so they have none.
            fn of(kind: &ObjectKind<'_>) -> Option<Self> {
                let word = kind.word.0;
                $(if $((word == $word.as_bytes() $(&& kind.subtype == $subtype)?))||+ {
                    return Some(Self::$variant);
                })*
                (!word.starts_with(b"random_")).then_some(Self::Nothing)
            }

            /// The last version of its data.
            const fn last(self) -> u16 {
                match self {
                    Self::Nothing => 0,
                    $(Self::$variant => $last,)*
                }
            }
        }

        /// What an object has besides its place and its kind.
        #[derive(Clone, Copy, Debug)]
        pub enum Data<'a> {
            /// Nothing: a decoration, or something that only gives or lets through.
            Nothing(Nothing),
            $($(#[$about])* #[allow(missing_docs)] $variant($type),)*
        }

        impl<'a> Data<'a> {
            fn read(reader: &mut Reader<'a>, place: Place, class: Class) -> Result<Self, Error> {
                Ok(match class {
                    Class::Nothing => Self::Nothing(Part::read(reader, place)?),
                    $(Class::$variant => Self::$variant(Part::read(reader, place)?),)*
                })
            }

            fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
                match self {
                    Self::Nothing(part) => part.write(writer),
                    $(Self::$variant(part) => part.write(writer),)*
                }
            }

            fn show(&self, view: &mut dyn View) {
                match self {
                    Self::Nothing(part) => part.show(view),
                    $(Self::$variant(part) => part.show(view),)*
                }
            }
        }
    };
}

things! {
    "abandoned_mine" => AbandonedMine(AbandonedMine<'a>), 4;
    "teacher" => Teacher(Teacher), 0;
    "artifact" => Artifact(OnGround<'a>), 0;
    "artifact_pile" => ArtifactPile(ArtifactPile<'a>), 0;
    "blacksmith" | "conservatory" => Shop(Shop<'a>), 2;
    "border_gate" | "border_guard" => Border(Border), 0;
    "creature_dwelling" => Dwelling(Dwelling<'a>), 6;
    "garrison" => Garrison(Garrison<'a>), 6;
    "mine" => Mine(Mine<'a>), 5;
    "treasure" / 0 | "treasure" / 1 | "corpse" => OneArtifact(OneArtifact), 0;
    "shipwreck_survivor" => ShipwreckSurvivor(Survivor), 1;
    "treasure" / 2 | "treasure" / 3 => ArtifactOrGold(ArtifactOrGold), 0;
    "magic_gem" => MagicGem(MagicGem), 0;
    "mana_recharger" / 5 => ManaVortex(ManaVortex), 1;
    "medicine_wagon" => MedicineWagon(MedicineWagon<'a>), 0;
    "obelisk" => Obelisk(Obelisk<'a>), 1;
    "prison" => Prison(Prison<'a>), 1;
    "shrine" => Shrine(Shrine<'a>), 1;
    "sign" | "ocean_bottle" => Sign(Sign<'a>), 2;
    "subterranean_gate" => SubterraneanGate(SubterraneanGate<'a>), 2;
    "ferry" | "gateway" | "teleporter_entrance" | "teleporter_exit" | "whirlpool" => Gateway(Gateway<'a>), 1;
    "event_trigger" | "pandoras_box" => EventTrigger(EventTrigger<'a>), 1;
    "tavern" => Tavern(Tavern), 0;
    "tree_of_knowledge" => TreeOfKnowledge(TreeOfKnowledge<'a>), 1;
    "windmill" => Windmill(Windmill<'a>), 1;
    "weekly_material_generator" => WeeklyGenerator(WeeklyGenerator<'a>), 1;
    "lighthouse" | "shipyard" => Owned(Owned<'a>), 2;
    "outpost" => Outpost(Outpost), 1;
    "school" / 0 | "school" / 1 => University(University<'a>), 2;
    "school" / 2 | "school" / 3 => School(School<'a>), 2;
    "school" / 4 | "school" / 5 => Library(Library<'a>), 1;
    "school" / 6 | "school" / 7 => Hut(Hut<'a>), 1;
    "campfire" => Campfire(Campfire), 0;
    "creature_bank" => CreatureBank(CreatureBank<'a>), 4;
    "flotsam" => Flotsam(Flotsam), 0;
    "oyster" | "clover_field" | "dolphin_school" | "faerie_ring" | "fountain" / 4 | "rainbow" | "buoy" | "fountain" / 5
        | "blattner_stone" | "idol_of_fortune" => Luck(Luck), 1;
    "material_pile" => MaterialPile(Amount), 0;
    "quest_gate" => QuestGate(QuestGate<'a>), 2;
    "quest_guard" => QuestGuard(QuestGuard<'a>), 3;
    "seers_hut" => SeersHut(SeersHut<'a>), 3;
    "sanctuary" | "port" => Sanctuary(Sanctuary<'a>), 3;
    "cartographer" | "hut_of_the_magi" | "tower" => ShroudRemover(ShroudRemover<'a>), 1;
    "academy" | "arena" | "coliseum" | "keymaster_tent" | "mercenary_camp" | "sacred_grove" | "sphinx"
        | "training_grounds" => SingleUse(SingleUse), 0;
    "town" => Town(Town<'a>), 19;
}

/// Who has been here: one byte for each player.
type Visited<'a> = Listed<'a, u16, bool>;

record! {
    /// A mine that is not used, and who guards it; `t_adv_abandoned_mine::write` at `0x00425a00`.
    pub struct AbandonedMine<'a> {
        old_material: As<i32, Material> [1..2],
        oldest_guards: Of<0, CreatureArray<'a>> [..3],
        older_guards: Of<1, CreatureArray<'a>> [3..4],
        guards: Versioned<CreatureArray<'a>> [4..],
        old_visited: u8 [..1],
        visited: Visited<'a> [1..],
        events: Versioned<GarrisonEvents<'a>> [2..],
    }
}

record! {
    /// An altar or another place that teaches one skill.
    pub struct Teacher {
        skill: Maybe<i32, Skill>,
    }
}

record! {
    /// An artifact that lies there.
    pub struct OnGround<'a> {
        artifact: Artifact<'a>,
    }
}

record! {
    /// What a hero left behind.
    pub struct ArtifactPile<'a> {
        artifacts: Listed<'a, u16, Artifact<'a>>,
        /// By team.
        visible_to: Visited<'a>,
    }
}

record! {
    /// What a blacksmith or a conservatory sells.
    pub struct Shop<'a> {
        single_use: i32 [1..],
        old_artifacts: Fixed<'a, As<u32, ArtifactKind>, 9> [1..2],
        potions: Fixed<'a, Artifact<'a>, 5> [2..],
        items: Fixed<'a, Artifact<'a>, 3> [2..],
        weapon: Artifact<'a> [2..],
        visited: Visited<'a> [1..],
    }
}

record! {
    /// A gate or a guard of the border.
    pub struct Border {
        /// The game writes 0 and forgets what it reads.
        zero: i32,
    }
}

record! {
    /// An object with an owner.
    pub struct Owned<'a> {
        owner: i8 [1..],
        events: Versioned<TriggerableEvents<'a>> [2..],
    }
}

record! {
    /// An object with an owner and no events.
    pub struct Outpost {
        owner: i8 [1..],
    }
}

record! {
    /// A dwelling; `t_adv_dwelling::read`.
    pub struct Dwelling<'a> {
        owner: i8 [1..],
        events: Versioned<TriggerableEvents<'a>> [3..],
        old_creature: i16 [2..4],
        old_creature_count: i32 [2..4],
        old_guards: ShortVersioned<CreatureArray<'a>> [4..6],
        guards: Versioned<CreatureArray<'a>> [6..],
        /// How many creatures there are to buy, in parts of one.
        population: i32 [2..],
    }
}

/// A part with its version in one byte in front.
#[derive(Clone, Copy, Debug)]
pub struct ShortVersioned<T> {
    version: u8,
    part: T,
}

impl<'a, T: Part<'a> + Known> Part<'a> for ShortVersioned<T> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        let at = reader.at();
        let version = reader.u8()?;
        if u16::from(version) > T::LAST {
            return Err(Why::Version { at, what: T::WHAT, found: version.into() }.into());
        }
        Ok(Self { version, part: T::read(reader, place.at_version(version.into()))? })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u8(self.version)?;
        self.part.write(writer)
    }

    fn show(&self, view: &mut dyn View) {
        inside(view, Name::Field("version"), |view| view.value(Sort::Set, &self.version));
        self.part.show(view);
    }
}

record! {
    /// A mine; from version 5 the part that it has in common with garrisons has a version of its own.
    pub struct Mine<'a> {
        old_guarded: Guarded<'a> [..5],
        guarded: Versioned<Guarded<'a>> [5..],
    }
}

record! {
    /// A garrison; before version 6 its versions run one ahead of those of the common part.
    pub struct Garrison<'a> {
        old_guarded: Less<1, Guarded<'a>> [1..6],
        guarded: Versioned<Guarded<'a>> [6..],
    }
}

record! {
    /// Something with an owner and with creatures that defend it; `t_ownable_garrisonable_adv_object::read_version` at
    /// `0x007d4850`.
    pub struct Guarded<'a>: "an object with a garrison", 5 {
        owner: i8,
        oldest_guards: Of<0, CreatureArray<'a>> [1..4],
        older_guards: Of<1, CreatureArray<'a>> [4..5],
        guards: Versioned<CreatureArray<'a>> [5..],
        events: Versioned<GarrisonEvents<'a>> [2..],
        /// Whether the owner can take the creatures out.
        is_removable: bool [3..],
    }
}

record! {
    /// A chest, a corpse or something else with an artifact.
    pub struct OneArtifact {
        artifact: Maybe<i32, ArtifactKind>,
    }
}

record! {
    /// The survivor of a shipwreck and what he gives.
    pub struct Survivor {
        artifact: Maybe<i32, ArtifactKind> [1..],
    }
}

record! {
    /// A chest with an artifact or gold.
    pub struct ArtifactOrGold {
        artifact: Maybe<i32, ArtifactKind>,
        gold: i32,
    }
}

record! {
    /// A gem that makes a skill better.
    pub struct MagicGem {
        kind: i32,
    }
}

record! {
    /// A mana vortex and the days until it is full again.
    pub struct ManaVortex {
        days_left: u8 [1..],
    }
}

record! {
    /// The potions of a medicine wagon.
    pub struct MedicineWagon<'a> {
        potions: Listed<'a, u8, Maybe<i32, ArtifactKind>>,
    }
}

record! {
    /// An obelisk.
    pub struct Obelisk<'a> {
        visited: Listed<'a, i32, bool> [1..],
    }
}

record! {
    /// A prison and who sits there.
    pub struct Prison<'a> {
        hero: Versioned<Hero<'a>> [1..],
    }
}

record! {
    /// A shrine and the spell that it teaches.
    pub struct Shrine<'a> {
        spell: Maybe<i32, Spell>,
        visited: Visited<'a> [1..],
    }
}

record! {
    /// A sign or a bottle.
    pub struct Sign<'a> {
        text: Text<'a> [1..],
        was_read: Visited<'a> [2..],
    }
}

record! {
    /// A gate to the other level.
    pub struct SubterraneanGate<'a> {
        name: Text<'a> [1..],
        exit: Id [2..],
    }
}

record! {
    /// A way to all others with the same name.
    pub struct Gateway<'a> {
        name: Text<'a> [1..],
    }
}

record! {
    /// A place or a box where an event of the map waits.
    pub struct EventTrigger<'a> {
        event: Text<'a> [1..],
    }
}

record! {
    /// A tavern.
    pub struct Tavern {
        is_empty: bool,
        days: u8,
    }
}

record! {
    /// A tree that gives a level for gold or gems.
    pub struct TreeOfKnowledge<'a> {
        single_use: i32 [1..],
        /// 0 for gold, 1 for gems.
        cost: u8 [1..],
        /// Nothing in the game sets them.
        flags: Visited<'a> [1..],
    }
}

record! {
    /// A windmill and what it gives next.
    pub struct Windmill<'a> {
        owner: i8,
        events: Versioned<TriggerableEvents<'a>> [1..],
        material: As<u8, Material> [1..],
        amount: u8 [1..],
        days_left: u8 [1..],
    }
}

record! {
    /// Something that gives materials each week.
    pub struct WeeklyGenerator<'a> {
        owner: i8,
        events: Versioned<TriggerableEvents<'a>> [1..],
        days_left: u8,
    }
}

record! {
    /// A university or a war college.
    pub struct University<'a> {
        old_count: i32 [1..2],
        skills: Fixed<'a, Maybe<u8, Skill, 0xff>, 4> [1..],
        visited: Visited<'a> [1..],
    }
}

record! {
    /// A school of magic or of war.
    pub struct School<'a> {
        single_use_version: i32 [2..],
        single_use: i32 [1..],
        first_skill: Maybe<u8, Skill, 0xff> [1..],
        second_skill: Maybe<u8, Skill, 0xff> [1..],
        visited: Visited<'a> [1..],
    }
}

record! {
    /// A library or a war institute.
    pub struct Library<'a> {
        single_use_version: i32 [1..],
        allowed: Skills<'a> [1..],
        preferred: Skills<'a> [1..],
        single_use: i32,
    }
}

record! {
    /// The hut of a witch or of a beastmaster.
    pub struct Hut<'a> {
        skill: Maybe<u8, Skill, 0xff> [1..],
        visited: Visited<'a> [1..],
    }
}

record! {
    /// Some of a material.
    pub struct Amount {
        material: As<i32, Material>,
        amount: i32,
    }
}

record! {
    /// A campfire.
    pub struct Campfire {
        gold: i32,
        more: Amount,
    }
}

record! {
    /// Something that drifts in the sea.
    pub struct Flotsam {
        gold: i32,
        wood: i32,
    }
}

crate::names::keys! {
    /// The banks of creatures.
    Bank, "a bank of creatures", &[
        "pirate_islands", "dragon_city", "keep", "griffin_nest", "graveyard", "pyramid", "ivory_tower",
        "dwarven_mines", "minotaurs_maze", "temple_of_light", "faerie_ring", "bandit_camp", "imp_cache", "magic_lamp",
        "shipwreck", "ruins", "forest_glenn", "lair", "derelict_ship", "crypt", "harpy_nest",
    ];
}

record! {
    /// Creatures that guard a treasure.
    pub struct CreatureBank<'a> {
        kind: As<i32, Bank>,
        oldest_guards: Of<0, CreatureArray<'a>> [1..3],
        older_guards: Of<1, CreatureArray<'a>> [3..4],
        guards: Versioned<CreatureArray<'a>> [4..],
        growth: Listed<'a, u8, Growth>,
        value: u32 [2..],
        visited: Listed<'a, u8, bool> [2..],
        materials: Each<'a, Material, i32>,
        artifacts: Listed<'a, u8, Artifact<'a>>,
        empty_days: u8,
    }
}

record! {
    /// How many creatures come to the guards of a bank.
    pub struct Growth {
        creature: As<i32, CreatureKind>,
        amount: i32,
    }
}

record! {
    /// Something that gives luck or morale.
    pub struct Luck {
        bonus: u8 [1..],
    }
}

record! {
    /// A place where an army is safe from others, for gold.
    pub struct Sanctuary<'a> {
        owner: i8 [1..],
        /// Today.
        paid: Each<'a, Colour, bool> [1..],
        oldest_guards: Of<0, CreatureArray<'a>> [1..2],
        older_guards: Of<1, CreatureArray<'a>> [2..3],
        guards: Versioned<CreatureArray<'a>> [3..],
    }
}

record! {
    /// Something that shows a part of the map.
    pub struct ShroudRemover<'a> {
        visited: Set<'a, Colour> [1..],
    }
}

record! {
    /// Something that each hero can use once. Heroes remember the number.
    pub struct SingleUse {
        single_use: i32,
    }
}

/// Players as the bits of a number of two bytes.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Players(u16);

impl<'a> Part<'a> for Players {
    fn read(reader: &mut Reader<'a>, _: Place) -> Result<Self, Error> {
        let at = reader.at();
        match reader.u16()? {
            players @ 0..=0x3f => Ok(Self(players)),
            found => Err(Why::Value { at, what: "a set of players", found: found.into() }.into()),
        }
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(self.0)
    }

    fn show(&self, view: &mut dyn View) {
        for colour in (0..<Colour as Key>::COUNT).filter(|bit| self.0 >> bit & 1 != 0).filter_map(Colour::new) {
            inside(view, Name::Label(&colour), |view| view.value(Sort::Set, &"yes"));
        }
    }
}

record! {
    /// A task for a player; `t_quest_origin_site::read_version` at `0x007ed680`.
    pub struct Quest<'a>: "a quest", 3 {
        name: Text<'a> [1..],
        log_entry: Text<'a> [1..],
        proposal: Text<'a> [1..],
        progress: Text<'a> [1..],
        visited: Players [2..],
        completed: Players [3..],
        scripts: Versioned<QuestScripts<'a>> [1..],
    }
}

record! {
    /// What the first visit does, and what a player has to reach.
    pub struct QuestScripts<'a>: "the scripts of a quest", LAST {
        first_visit: Action<'a>,
        condition: Boolean<'a>,
    }
}

record! {
    /// A gate that opens when a task is done.
    pub struct QuestGate<'a> {
        old_quest: Quest<'a> [..2],
        quest: Versioned<Quest<'a>> [2..],
    }
}

/// A task with a question at its end and a script; `t_quest_site::read_version` at `0x007ef4d0`.
///
/// ```text
/// version 0     nothing
/// version 1, 2  Quest of version 1       question  from 2: script
/// version 3     Quest with its version   question  script
/// ```
///
/// The script at the end has the version of those in the quest.
#[derive(Clone, Copy, Debug)]
pub struct Errand<'a> {
    quest: ErrandQuest<'a>,
    question: Option<Text<'a>>,
    completion: Option<Action<'a>>,
}

#[derive(Clone, Copy, Debug)]
enum ErrandQuest<'a> {
    Of(Quest<'a>),
    Versioned(Versioned<Quest<'a>>),
}

impl ErrandQuest<'_> {
    fn script_version(&self) -> u16 {
        let (Self::Of(quest) | Self::Versioned(Versioned { part: quest, .. })) = self;
        quest.scripts.map_or(0, |scripts| scripts.version)
    }
}

impl Known for Errand<'_> {
    const WHAT: &'static str = "a quest with a question";
    const LAST: u16 = 3;
}

impl<'a> Part<'a> for Errand<'a> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        let quest = match place.version {
            0..=2 => ErrandQuest::Of(Quest::read(reader, place.at_version(place.version.min(1)))?),
            _ => ErrandQuest::Versioned(Part::read(reader, place)?),
        };
        let question = (place.version >= 1).then(|| Text::read(reader, place)).transpose()?;
        let scripts = place.at_version(quest.script_version());
        let completion = (place.version >= 2).then(|| Action::read(reader, scripts)).transpose()?;
        Ok(Self { quest, question, completion })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        match &self.quest {
            ErrandQuest::Of(quest) => quest.write(writer)?,
            ErrandQuest::Versioned(quest) => quest.write(writer)?,
        }
        self.question.map_or(Ok(()), |question| question.write(writer))?;
        self.completion.map_or(Ok(()), |script| script.write(writer))
    }

    fn show(&self, view: &mut dyn View) {
        let (ErrandQuest::Of(quest) | ErrandQuest::Versioned(Versioned { part: quest, .. })) = &self.quest;
        quest.show(view);
        if let Some(question) = &self.question {
            inside(view, Name::Field("question"), |view| question.show(view));
        }
        if let Some(script) = &self.completion {
            inside(view, Name::Field("completion"), |view| script.show(view));
        }
    }
}

record! {
    /// Guards who let through who has done a task.
    pub struct QuestGuard<'a> {
        old_errand: Errand<'a> [..3],
        errand: Versioned<Errand<'a>> [3..],
    }
}

/// A seer who has a task and says thanks; `t_seers_hut::read`.
///
/// ```text
/// Errand  text at the end  only in version 1: the script that the errand has later
/// ```
#[derive(Clone, Copy, Debug)]
pub struct SeersHut<'a> {
    guard: QuestGuard<'a>,
    thanks: Option<Text<'a>>,
    old_completion: Option<Action<'a>>,
}

impl<'a> Part<'a> for SeersHut<'a> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        let guard = QuestGuard::read(reader, place)?;
        let thanks = (place.version >= 1).then(|| Text::read(reader, place)).transpose()?;
        let scripts = place.at_version(guard.old_errand.map_or(0, |errand| errand.quest.script_version()));
        let old_completion = (place.version == 1).then(|| Action::read(reader, scripts)).transpose()?;
        Ok(Self { guard, thanks, old_completion })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.guard.write(writer)?;
        self.thanks.map_or(Ok(()), |thanks| thanks.write(writer))?;
        self.old_completion.map_or(Ok(()), |script| script.write(writer))
    }

    fn show(&self, view: &mut dyn View) {
        self.guard.show(view);
        if let Some(thanks) = &self.thanks {
            inside(view, Name::Field("thanks"), |view| thanks.show(view));
        }
        if let Some(script) = &self.old_completion {
            inside(view, Name::Field("completion"), |view| script.show(view));
        }
    }
}
