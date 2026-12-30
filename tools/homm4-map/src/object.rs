//! What stands on the map.
//!
//! ```text
//! object   row(4) column(4) level(4)  is army(1)
//!          is army = 1   army
//!          is army = 0   model  kind  data of the kind
//!
//! kind     version(2)  { number(2) word } x 3     such as 95 "town", 1 "order", 0 "left"
//! ```

use homm4_read::{Full, Reader, Stored, Writer};

use crate::event::{owned_triggerable, Order};
use crate::{
    army, counted, flag, optional, version16, write_counted, write_optional, Army, Bits, Colour, Condition, Error,
    Events, ForOwners, Hero, Items, Script, Spell, SpellSet, Stack, Town, Triggerable, Why,
};

/// Something on the map.
///
/// Follows `read_objects` at `0x004ced20`.
#[derive(Clone, Copy, Debug)]
pub struct Object<'a> {
    /// Row of the cell it stands on. The game does not check the place here.
    pub row: i32,
    /// Column of the cell.
    pub column: i32,
    /// Level of the map.
    pub level: i32,
    /// What it is.
    pub body: Body<'a>,
}

/// An army, or a thing with a picture.
#[derive(Clone, Copy, Debug)]
pub enum Body<'a> {
    /// An army.
    Army(Army<'a>),
    /// Anything else.
    Thing {
        /// Name of the picture: the member `adv_object.` with this name. The game refuses the map if there is none, or
        /// if it is of another kind; that cannot be seen here.
        model: Model<'a>,
        /// Version of the data; 0 if there are none.
        version: u16,
        /// The data.
        data: Data<'a>,
    },
}

impl<'a> Object<'a> {
    pub(crate) fn read(reader: &mut Reader<'a>, (): ()) -> Result<Self, Error> {
        let (row, column, level) = (reader.i32()?, reader.i32()?, reader.i32()?);
        let body = if flag(reader)? { Body::Army(Army::read(reader)?) } else { Body::thing(reader)? };
        Ok(Self { row, column, level, body })
    }

    pub(crate) fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        [self.row, self.column, self.level].iter().try_for_each(|&number| writer.i32(number))?;
        self.body.write(writer)
    }
}

impl<'a> Body<'a> {
    pub(crate) fn thing(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let model = Model::read(reader)?;
        let at = reader.at();
        let version = reader.u16()?;
        let data = Data::read(reader, at, version, &model)?;
        Ok(Self::Thing { model, version, data })
    }

    /// Writes it with the byte in front that says whether it is an army.
    pub(crate) fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        match self {
            Self::Army(army) => {
                writer.u8(1)?;
                army.write(writer)
            }
            Self::Thing { model, version, data } => {
                writer.u8(0)?;
                model.write(writer)?;
                writer.u16(*version)?;
                data.write(writer, *version)
            }
        }
    }
}

/// The kind of an object, from 0 to 104.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Kind(u8);

impl Kind {
    /// The words of the game, in their order.
    const WORDS: [&'static str; 105] = [
        "abandoned_mine",
        "abbey",
        "academy",
        "arena",
        "artifact",
        "artifact_pile",
        "blacksmith",
        "blattner_stone",
        "border_gate",
        "border_guard",
        "bridge",
        "buoy",
        "campfire",
        "carryover_hero",
        "cartographer",
        "chain",
        "clover_field",
        "coliseum",
        "conservatory",
        "corpse",
        "creature_bank",
        "creature_dwelling",
        "decorative",
        "deletion_marker",
        "dolphin_school",
        "event_trigger",
        "exhausted_mine",
        "eye_of_the_magi",
        "faerie_ring",
        "ferry",
        "flotsam",
        "fountain",
        "garrison",
        "gateway",
        "hut_of_the_magi",
        "idol_of_fortune",
        "kelp_beds",
        "keymaster_tent",
        "lighthouse",
        "magic_gem",
        "mana_recharger",
        "material_pile",
        "medicine_wagon",
        "mercenary_camp",
        "mine",
        "movement_booster",
        "nothing",
        "obelisk",
        "obelisk_marker",
        "ocean_bottle",
        "outpost",
        "oyster",
        "pandoras_box",
        "path_arrow",
        "pathfinder",
        "port",
        "prison",
        "quest_gate",
        "quest_guard",
        "rainbow",
        "random_artifact",
        "random_creature_dwelling",
        "random_conservatory",
        "random_material_pile",
        "random_monster",
        "random_potion",
        "random_random_monster",
        "random_shrine",
        "random_staff",
        "random_teacher",
        "random_temple",
        "random_tome",
        "random_town",
        "random_weekly_material_generator",
        "sacred_grove",
        "sanctuary",
        "school",
        "seers_hut",
        "selection_ring",
        "ship",
        "shipwreck_survivor",
        "shipyard",
        "shrine",
        "sign",
        "sphinx",
        "stagecoach",
        "subterranean_gate",
        "system_object",
        "tavern",
        "teacher",
        "teleporter_entrance",
        "teleporter_exit",
        "temple",
        "toll_gate",
        "tower",
        "town",
        "trading_post",
        "training_grounds",
        "treasure",
        "tree_of_knowledge",
        "vein",
        "victory_flag",
        "weekly_material_generator",
        "windmill",
        "whirlpool",
    ];

    /// The word of the game.
    #[must_use]
    pub const fn word(self) -> &'static str {
        Self::WORDS[self.0 as usize]
    }

    /// The word counts, whatever the case of its letters. Only when the game does not know it does the number count,
    /// and a number that is too large makes `nothing`.
    fn new(number: u16, word: &[u8]) -> Self {
        let known = Self::WORDS.iter().position(|known| known.as_bytes().eq_ignore_ascii_case(word));
        let nothing = Self::WORDS.iter().position(|&known| known == "nothing").unwrap_or(0);
        let number = known.unwrap_or(match usize::from(number) {
            number if number < Self::WORDS.len() => number,
            _ => nothing,
        });
        Self(u8::try_from(number).unwrap_or(0))
    }
}

/// The picture and the kind of an object.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Model<'a> {
    /// Name of the picture.
    pub name: &'a [u8],
    /// The kind.
    pub kind: Kind,
    /// Numbers and words as they are stored: of the kind, of its first and of its second subdivision.
    pub words: [(u16, &'a [u8]); 3],
}

impl<'a> Model<'a> {
    /// Follows `read` at `0x00465e50`.
    fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let name = reader.string16()?;
        version16(reader, "the kind of an object", 0)?;
        let mut words = [(0, &[][..]); 3];
        for word in &mut words {
            *word = (reader.u16()?, reader.string16()?);
        }
        let (number, word) = words[0];
        Ok(Self { name, kind: Kind::new(number, word), words })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.string16(self.name)?;
        writer.u16(0)?;
        self.words.iter().try_for_each(|(number, word)| {
            writer.u16(*number)?;
            writer.string16(word)
        })
    }

    /// Whether an artifact is one with a spell of its own.
    fn has_spell(&self) -> bool {
        let (_, word) = self.words[1];
        [&b"scroll"[..], b"parchment"].iter().any(|known| known.eq_ignore_ascii_case(word))
    }
}

/// What the map says about an object, besides its picture and kind.
#[derive(Clone, Copy, Debug)]
pub enum Data<'a> {
    /// Nothing. Most kinds have no more, and every kind but towns, armies and heroes can be stored like this.
    Nothing,
    /// The name of the event or of the pair it belongs to: event triggers, pandora's boxes, ferries, gateways,
    /// subterranean gates, teleporters, whirlpools, and marks for things that a script removes.
    Named(&'a [u8]),
    /// The text of a sign or an ocean bottle.
    Text(&'a [u8]),
    /// The spell of a scroll or parchment.
    Spell(Spell),
    /// A mine or a garrison.
    Garrison {
        /// Who has it.
        owner: Option<Colour>,
        /// Whether the owner can take the creatures out; nothing if there is no owner.
        removable: Option<bool>,
        /// Its events; from version 2.
        events: Option<Events<'a>>,
        /// Who guards it.
        stacks: Option<Items<'a, Stack<'a>>>,
    },
    /// An abandoned mine.
    AbandonedMine {
        /// Its events.
        events: Events<'a>,
        /// Who guards it.
        stacks: Option<Items<'a, Stack<'a>>>,
    },
    /// Dwellings, lighthouses, shipyards, windmills and what gives materials every week.
    Owned {
        /// Who has it.
        owner: Option<Colour>,
        /// Events that scripts call; from version 2.
        events: Option<Items<'a, ForOwners<Triggerable<'a>>>>,
        /// For a random dwelling, whose creatures it has; from version 2.
        linkage: Option<Linkage<'a>>,
    },
    /// An outpost and who has it.
    Outpost(Option<Colour>),
    /// A hero of the map before this one.
    CarryoverHero {
        /// Who gets the hero.
        owner: Option<Colour>,
        /// Name of the hero.
        name: &'a [u8],
        /// The rest of version 2: how far the hero goes, if there is a flag, and the events.
        more: Option<(Option<(i8, i8)>, Events<'a>)>,
    },
    /// A conservatory: spells it can have, and spells it has for sure.
    Conservatory([SpellSet<'a>; 2]),
    /// A conservatory of a kind that the game chooses; the sets from version 2.
    RandomConservatory(Option<[SpellSet<'a>; 2]>, Linkage<'a>),
    /// The spells of a shrine; for a random one also its kind, from version 3.
    Shrine(SpellSet<'a>, Option<Linkage<'a>>),
    /// A university or school: skills it can teach, and skills it teaches for sure.
    Skills([Bits<'a>; 2]),
    /// A random teacher: one bit for each of the first nine skills, set if it can teach that one, and the kind.
    RandomTeacher(u16, Linkage<'a>),
    /// The kind of a random temple.
    RandomTemple(Linkage<'a>),
    /// How far from this mark, in cells, the reward of the obelisks can lie.
    ObeliskMarker(u16),
    /// Who sits in the prison.
    Prison(Hero<'a>),
    /// A quest gate, a quest guard or a seer's hut.
    Quest(Stored<'a, Quest<'a>>),
    /// A monster that the game chooses.
    RandomMonster(RandomMonster<'a>),
    /// A town.
    Town {
        /// For a random town, whose kind it has.
        linkage: Option<Linkage<'a>>,
        /// The spells its mage guild has for sure, and those it can have beside them; not for random towns. A
        /// conservatory has the two the other way round.
        spells: Option<[SpellSet<'a>; 2]>,
        /// The town.
        town: Town<'a>,
    },
}

impl<'a> Data<'a> {
    /// Reads what follows the version, which was read at `at`.
    fn read(reader: &mut Reader<'a>, at: usize, version: u16, model: &Model<'a>) -> Result<Self, Error> {
        let what = "an object";
        let last = |last| match version {
            _ if version > last => Err(Error::from(Why::Version { at, what, found: version.into() })),
            _ => Ok(()),
        };
        let sets = |reader: &mut Reader<'a>| Ok::<_, Error>([SpellSet::read(reader)?, SpellSet::read(reader)?]);
        let kind = model.kind.word();
        match kind {
            // The game lets the older versions of towns begin, but their data are always refused.
            "town" => {
                last(4)?;
                let spells = if version >= 4 { Some(sets(reader)?) } else { None };
                return Ok(Self::Town { linkage: None, spells, town: Town::read(reader)? });
            }
            "random_town" => {
                last(7)?;
                return Self::random_town(reader, at, version);
            }
            _ => {}
        }
        if version == 0 {
            return Ok(Self::Nothing);
        }
        Ok(match kind {
            "abandoned_mine" => {
                last(1)?;
                Self::AbandonedMine {
                    events: Events::read(reader, Order::Garrison)?,
                    stacks: optional(reader, army::stacks)?,
                }
            }
            "artifact" if model.has_spell() => {
                last(1)?;
                let at = reader.at();
                Self::Spell(Spell::check(at, reader.u32()?)?)
            }
            "carryover_hero" => {
                last(2)?;
                let (owner, name) = (Colour::owner(reader)?, reader.string16()?);
                let more =
                    (version >= 2).then(|| Ok::<_, Error>((stance(reader)?, Events::read(reader, Order::Army)?)));
                Self::CarryoverHero { owner, name, more: more.transpose()? }
            }
            "conservatory" => {
                last(1)?;
                Self::Conservatory(sets(reader)?)
            }
            "random_conservatory" => {
                last(2)?;
                let sets = if version >= 2 { Some(sets(reader)?) } else { None };
                Self::RandomConservatory(sets, Linkage::read(reader)?)
            }
            "creature_dwelling"
            | "lighthouse"
            | "shipyard"
            | "windmill"
            | "weekly_material_generator"
            | "random_weekly_material_generator" => {
                last(2)?;
                let owner = Colour::owner(reader)?;
                let events = (version >= 2).then(|| counted(reader, (), owned_triggerable)).transpose()?;
                Self::Owned { owner, events, linkage: None }
            }
            "random_creature_dwelling" => {
                last(3)?;
                let owner = Colour::owner(reader)?;
                let events = (version >= 3).then(|| counted(reader, (), owned_triggerable)).transpose()?;
                let linkage = (version >= 2).then(|| Linkage::read(reader)).transpose()?;
                Self::Owned { owner, events, linkage }
            }
            "deletion_marker"
            | "event_trigger"
            | "ferry"
            | "gateway"
            | "pandoras_box"
            | "subterranean_gate"
            | "teleporter_entrance"
            | "teleporter_exit"
            | "whirlpool" => {
                last(1)?;
                Self::Named(reader.string16()?)
            }
            "ocean_bottle" | "sign" => {
                last(1)?;
                Self::Text(reader.string16()?)
            }
            "garrison" | "mine" => {
                last(2)?;
                Self::garrison(reader, version)?
            }
            "obelisk_marker" => {
                last(1)?;
                Self::ObeliskMarker(reader.u16()?)
            }
            "outpost" => {
                last(1)?;
                Self::Outpost(Colour::owner(reader)?)
            }
            "prison" => {
                last(1)?;
                Self::Prison(Hero::read(reader)?)
            }
            "quest_gate" => {
                last(1)?;
                Self::Quest(Stored::read(reader, |reader| Quest::read(reader, version))?)
            }
            "quest_guard" => {
                last(2)?;
                Self::Quest(Stored::read(reader, |reader| Quest::guard(reader, version))?)
            }
            "seers_hut" => {
                last(2)?;
                Self::Quest(Stored::read(reader, |reader| Quest::hut(reader, version))?)
            }
            "random_monster" | "random_random_monster" => {
                last(4)?;
                Self::RandomMonster(RandomMonster::read(reader, version)?)
            }
            "shrine" => {
                last(2)?;
                Self::Shrine(if version >= 2 { SpellSet::read(reader)? } else { SpellSet::old(reader)? }, None)
            }
            "random_shrine" => {
                last(3)?;
                let spells = if version >= 2 { SpellSet::read(reader)? } else { SpellSet::old(reader)? };
                Self::Shrine(spells, (version >= 3).then(|| Linkage::read(reader)).transpose()?)
            }
            "random_teacher" => {
                last(1)?;
                Self::RandomTeacher(reader.u16()?, Linkage::read(reader)?)
            }
            "random_temple" => {
                last(1)?;
                Self::RandomTemple(Linkage::read(reader)?)
            }
            "school" => {
                last(1)?;
                Self::Skills([Bits::skills(reader)?, Bits::skills(reader)?])
            }
            _ => return Err(Why::Version { at, what, found: version.into() }.into()),
        })
    }

    /// Follows `0x007d3fb0`.
    fn garrison(reader: &mut Reader<'a>, version: u16) -> Result<Self, Error> {
        let owner = Colour::owner(reader)?;
        if version < 2 {
            return Ok(Self::Garrison { owner, removable: None, events: None, stacks: None });
        }
        let removable = owner.map(|_| flag(reader)).transpose()?;
        let events = Some(Events::read(reader, Order::Garrison)?);
        Ok(Self::Garrison { owner, removable, events, stacks: optional(reader, army::stacks)? })
    }

    /// Version 6 has the data of a town of version 6 without a version of its own; the older ones are always refused.
    fn random_town(reader: &mut Reader<'a>, at: usize, version: u16) -> Result<Self, Error> {
        if version < 6 {
            return Err(Why::Version { at, what: "a random town", found: version.into() }.into());
        }
        if version == 6 {
            return Ok(Self::Town { linkage: None, spells: None, town: Town::body(reader, 6)? });
        }
        let at = reader.at();
        let linkage = Linkage::read(reader)?;
        if let Linkage::Town(_) = linkage {
            return Err(Why::Value { at, what: "the link of a random town", found: 2 }.into());
        }
        Ok(Self::Town { linkage: Some(linkage), spells: None, town: Town::read(reader)? })
    }

    /// Writes what follows the version of the object.
    fn write(&self, writer: &mut Writer<'_>, version: u16) -> Result<(), Full> {
        let both =
            |sets: &[SpellSet<'a>; 2], writer: &mut Writer<'_>| sets.iter().try_for_each(|set| set.write(writer));
        let link = |linkage: &Option<Linkage<'a>>, writer: &mut Writer<'_>| {
            linkage.map_or(Ok(()), |linkage| linkage.write(writer))
        };
        match self {
            Self::Nothing => Ok(()),
            Self::Named(text) | Self::Text(text) => writer.string16(text),
            Self::Spell(spell) => writer.u32(spell.number().into()),
            Self::Garrison { owner, removable, events, stacks } => {
                Colour::write_owner(*owner, writer)?;
                removable.map_or(Ok(()), |removable| writer.u8(removable.into()))?;
                let Some(events) = events else { return Ok(()) };
                events.write(writer, Order::Garrison)?;
                write_optional(writer, stacks.as_ref(), army::write_stacks)
            }
            Self::AbandonedMine { events, stacks } => {
                events.write(writer, Order::Garrison)?;
                write_optional(writer, stacks.as_ref(), army::write_stacks)
            }
            Self::Owned { owner, events, linkage } => {
                Colour::write_owner(*owner, writer)?;
                if let Some(events) = events {
                    write_counted(writer, events, ForOwners::write_triggerable)?;
                }
                link(linkage, writer)
            }
            Self::Outpost(owner) => Colour::write_owner(*owner, writer),
            Self::CarryoverHero { owner, name, more } => {
                Colour::write_owner(*owner, writer)?;
                writer.string16(name)?;
                let Some((patrol, events)) = more else { return Ok(()) };
                write_stance(*patrol, writer)?;
                events.write(writer, Order::Army)
            }
            Self::Conservatory(sets) => both(sets, writer),
            Self::RandomConservatory(sets, linkage) => {
                sets.as_ref().map_or(Ok(()), |sets| both(sets, writer))?;
                linkage.write(writer)
            }
            Self::Shrine(spells, linkage) => {
                if version >= 2 {
                    spells.write(writer)?;
                } else {
                    spells.write_old(writer)?;
                }
                link(linkage, writer)
            }
            Self::Skills(sets) => sets.iter().try_for_each(|set| set.write_skills(writer)),
            Self::RandomTeacher(skills, linkage) => {
                writer.u16(*skills)?;
                linkage.write(writer)
            }
            Self::RandomTemple(linkage) => linkage.write(writer),
            Self::ObeliskMarker(distance) => writer.u16(*distance),
            Self::Prison(hero) => hero.write(writer),
            Self::Quest(quest) => quest.item.write(writer),
            Self::RandomMonster(monster) => monster.write(writer, version),
            Self::Town { linkage, spells, town } => {
                link(linkage, writer)?;
                spells.as_ref().map_or(Ok(()), |spells| both(spells, writer))?;
                // Only a random town can have this version, and then the town has none of its own.
                if version == 6 {
                    town.write_body(writer)
                } else {
                    town.write(writer)
                }
            }
        }
    }
}

/// Stance and radius, as in [`Patrol`](crate::Patrol), if there is a flag in front.
fn stance(reader: &mut Reader<'_>) -> Result<Option<(i8, i8)>, Error> {
    optional(reader, |reader| Ok((reader.u8()?.cast_signed(), reader.u8()?.cast_signed())))
}

fn write_stance(patrol: Option<(i8, i8)>, writer: &mut Writer<'_>) -> Result<(), Full> {
    write_optional(writer, patrol.as_ref(), |(stance, radius), writer| {
        writer.put(&[stance.cast_unsigned(), radius.cast_unsigned()])
    })
}

/// Whose kind of town a random object takes over, so that both fit together.
///
/// Follows `t_linkage_data::read_from_map` at `0x0075cae0`.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Linkage<'a> {
    /// Any kind. The word is `none`, or one that the game does not know.
    Any,
    /// The kind of a player. The game does not check the colour here.
    Player(u8),
    /// The kind of the town with this name.
    Town(&'a [u8]),
}

impl<'a> Linkage<'a> {
    fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        version16(reader, "a link", 0)?;
        let word = reader.string16()?;
        Ok(if word.eq_ignore_ascii_case(b"player") {
            Self::Player(reader.u8()?)
        } else if word.eq_ignore_ascii_case(b"town") {
            Self::Town(reader.string16()?)
        } else {
            Self::Any
        })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(0)?;
        match self {
            Self::Any => writer.string16(b"none"),
            Self::Player(colour) => {
                writer.string16(b"player")?;
                writer.u8(*colour)
            }
            Self::Town(name) => {
                writer.string16(b"town")?;
                writer.string16(name)
            }
        }
    }
}

/// A quest.
///
/// Follows `t_quest_origin_site::read_from_map_impl` at `0x007ed980`.
#[derive(Clone, Copy, Debug)]
pub struct Quest<'a> {
    /// The version of the object. In version 1 of a hut the last text lies in front of the last script.
    pub version: u16,
    /// Name of the place.
    pub name: &'a [u8],
    /// Its line in the list of quests.
    pub log: &'a [u8],
    /// Shown at the first visit.
    pub proposal: &'a [u8],
    /// Shown at later visits, until it is fulfilled.
    pub progress: &'a [u8],
    /// Happens at every visit, before the condition is looked at.
    pub triggered: Script<'a>,
    /// When it is fulfilled.
    pub condition: Condition<'a>,
    /// Asked when it is fulfilled, unless it is empty: no leaves it open. Computers are not asked. Not for gates.
    pub question: Option<&'a [u8]>,
    /// Happens when it is fulfilled; not for gates.
    pub completion: Option<Script<'a>>,
    /// Shown at the visits after that; for huts only.
    pub completed: Option<&'a [u8]>,
}

/// What a quest has behind its name.
pub(crate) enum QuestPart<'a> {
    Text(&'a [u8]),
    Script(Script<'a>),
    Condition(Condition<'a>),
}

impl<'a> Quest<'a> {
    /// What follows the name, in the order of the file and with the words of the text form.
    pub(crate) fn parts(&self) -> impl Iterator<Item = (&'static str, QuestPart<'a>)> {
        let completion = self.completion.map(|script| ("completion", QuestPart::Script(script)));
        let completed = self.completed.map(|text| ("completed", QuestPart::Text(text)));
        let last = if self.version < 2 { [completed, completion] } else { [completion, completed] };
        let first = [
            ("log", QuestPart::Text(self.log)),
            ("proposal", QuestPart::Text(self.proposal)),
            ("progress", QuestPart::Text(self.progress)),
            ("triggered", QuestPart::Script(self.triggered)),
            ("condition", QuestPart::Condition(self.condition)),
        ];
        let question = self.question.map(|text| ("question", QuestPart::Text(text)));
        first.into_iter().chain(question).chain(last.into_iter().flatten())
    }

    fn read(reader: &mut Reader<'a>, version: u16) -> Result<Self, Error> {
        Ok(Self {
            version,
            name: reader.string16()?,
            log: reader.string16()?,
            proposal: reader.string16()?,
            progress: reader.string16()?,
            triggered: Script::read(reader)?,
            condition: Condition::read(reader)?,
            question: None,
            completion: None,
            completed: None,
        })
    }

    /// Follows `t_quest_guard::read_from_map` at `0x007ef7e0`.
    fn guard(reader: &mut Reader<'a>, version: u16) -> Result<Self, Error> {
        let quest = Self::read(reader, version)?;
        let question = Some(reader.string16()?);
        let completion = (version >= 2).then(|| Script::read(reader)).transpose()?;
        Ok(Self { question, completion, ..quest })
    }

    /// Follows `t_seers_hut::read_from_map` at `0x007efac0`.
    fn hut(reader: &mut Reader<'a>, version: u16) -> Result<Self, Error> {
        let quest = Self::read(reader, version)?;
        let question = Some(reader.string16()?);
        let (completion, completed) = if version >= 2 {
            (Script::read(reader)?, reader.string16()?)
        } else {
            let completed = reader.string16()?;
            (Script::read(reader)?, completed)
        };
        Ok(Self { question, completion: Some(completion), completed: Some(completed), ..quest })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.string16(self.name)?;
        self.parts().try_for_each(|(_, part)| match part {
            QuestPart::Text(text) => writer.string16(text),
            QuestPart::Script(script) => script.write(writer),
            QuestPart::Condition(condition) => condition.write(writer),
        })
    }
}

/// A monster that the game chooses.
///
/// Follows `t_random_monster_base::read_from_map`.
#[derive(Clone, Copy, Debug)]
pub struct RandomMonster<'a> {
    /// Stance and radius, as in [`Patrol`](crate::Patrol); from version 3.
    pub patrol: Option<(i8, i8)>,
    /// The events of its army; from version 2.
    pub events: Option<Events<'a>>,
    /// Whose kind it has.
    pub linkage: Linkage<'a>,
    /// The least and the greatest strength, as a number of peasants: the game takes other creatures that are together
    /// worth the experience of so many. Nothing if the game chooses the strength, too. From version 4.
    pub count: Option<(i32, i32)>,
}

impl<'a> RandomMonster<'a> {
    fn read(reader: &mut Reader<'a>, version: u16) -> Result<Self, Error> {
        let patrol = if version >= 3 { stance(reader)? } else { None };
        let events = (version >= 2).then(|| Events::read(reader, Order::Army)).transpose()?;
        let linkage = Linkage::read(reader)?;
        let count = if version >= 4 {
            let at = reader.at();
            match (reader.i32()?, reader.i32()?) {
                (0, 0) => None,
                (least @ 1.., most) if most >= least => Some((least, most)),
                (least, _) => {
                    return Err(Why::Value { at, what: "the least number of monsters", found: least.into() }.into());
                }
            }
        } else {
            None
        };
        Ok(Self { patrol, events, linkage, count })
    }

    fn write(&self, writer: &mut Writer<'_>, version: u16) -> Result<(), Full> {
        if version >= 3 {
            write_stance(self.patrol, writer)?;
        }
        self.events.as_ref().map_or(Ok(()), |events| events.write(writer, Order::Army))?;
        self.linkage.write(writer)?;
        if version >= 4 {
            let (least, most) = self.count.unwrap_or_default();
            writer.i32(least)?;
            writer.i32(most)?;
        }
        Ok(())
    }
}
