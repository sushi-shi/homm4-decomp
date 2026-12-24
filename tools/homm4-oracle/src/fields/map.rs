//! The fields of campaigns, maps and the files of the editor.
//!
//! A list has its length in front, unless the file has none because it is always the same; a set is the numbers in it.
//! What is there or not has a flag in front, 0 or 1. Kinds of heroes, creatures and so on are their numbers in the
//! file; nobody and nothing are the number that the file has for them. A part of a script is a line with its word and
//! then a line for each argument.

use homm4_map::{
    Action, Army, Artifact, ArtifactTarget, Bits, Body, Boolean, Boxed, Brush, Brushes, Buildings, Campaign, Colour,
    Continuous, Creature, CutScene, Data, Discrete, Events, ForOwners, ForPlayers, GlobalPlaced, Group, Hero,
    HeroAttribute, HeroTarget, Importance, Item, Items, Layer, Linkage, Map, MapHeader, Memory, Model, Numeric,
    Obelisk, Object, OwnedContinuous, Page, Palette, Patrol, Pick, Player, PlayerLimit, PlayerTarget, Players,
    Portrait, Position, PositionChoice, Quest, RandomMonster, Reward, Road, Rules, Scenarios, Script, Side, Spell,
    SpellSet, Stack, Tile, Timed, Town, Transition, Triggerable,
};
use homm4_read::Reader;

use super::Fields;
use crate::archive::Failure;
use crate::campaign::unpack;

fn text<T>(result: Result<T, homm4_map::Error>) -> Result<T, Failure> {
    result.map_err(|error| error.to_string())
}

/// 6 is nobody.
fn owner(colour: Option<Colour>) -> u16 {
    colour.map_or(6, Colour::number)
}

fn side(side: Side) -> u8 {
    match side {
        Side::Own => 0,
        Side::Garrison => 1,
        Side::Other => 2,
    }
}

fn stack(stack: Option<Side>) -> u8 {
    stack.map_or(0, |of| side(of) + 1)
}

fn hero(hero: HeroTarget) -> u8 {
    let HeroTarget::Of(pick, of) = hero else { return 0 };
    let pick = match pick {
        Pick::Any => 0,
        Pick::Strongest => 1,
        Pick::Weakest => 2,
    };
    1 + 3 * pick + side(of)
}

/// As scripts of version 2 number them.
fn player(player: PlayerTarget) -> u16 {
    match player {
        PlayerTarget::Owner => 0,
        PlayerTarget::Current => 1,
        PlayerTarget::Other => 2,
        PlayerTarget::Colour(colour) => 3 + colour.number(),
    }
}

impl Fields {
    /// The buffer of a member and the campaign inside.
    pub fn member(&mut self, reader: &mut Reader<'_>) -> Result<(), Failure> {
        let memory = text(Memory::read(reader))?;
        self.number("unused", memory.unused);
        self.number("parts", memory.parts.len());
        self.number("part size", memory.part_size);
        memory.parts.iter().for_each(|part| self.number("length", part.len()));
        let file = memory.parts.iter().collect::<Vec<_>>().concat();
        self.campaign(&mut Reader::new(&file))
    }

    /// What the game keeps of a campaign in a member before it opens a map.
    pub fn member_headers(&mut self, reader: &mut Reader<'_>) -> Result<(), Failure> {
        let file = text(Memory::read(reader))?.parts.iter().collect::<Vec<_>>().concat();
        self.headers(&mut Reader::new(&file))
    }

    /// What the game keeps of a campaign before it opens a map.
    pub fn headers(&mut self, reader: &mut Reader<'_>) -> Result<(), Failure> {
        let campaign = text(Campaign::read(reader))?;
        let maps = unpack(&campaign)?;
        let header = |bytes: &[u8], fields: &mut Self| {
            text(MapHeader::read(&mut Reader::new(bytes))).map(|header| fields.kept_header(&header))
        };
        match &campaign.scenarios {
            Scenarios::One(_) => {
                self.flag("campaign", false);
                maps.iter().try_for_each(|bytes| header(bytes, self))
            }
            Scenarios::Story { name, description, requires, saves_heroes, choice, maps: packed } => {
                self.flag("campaign", true);
                self.text("name", name);
                self.text("description", description);
                self.flag("takes from campaigns", requires.is_some());
                self.number("campaigns", requires.map_or(0, |names| names.len()));
                requires.iter().flat_map(|names| names.iter()).for_each(|name| self.text("campaign name", name));
                self.flag("gives to campaigns", *saves_heroes);
                self.kept_choice(choice.as_ref());
                self.number("maps", maps.len());
                for (packed, bytes) in packed.iter().zip(&maps) {
                    self.number("length", packed.len());
                    header(bytes, self)?;
                }
                Ok(())
            }
        }
    }

    fn kept_choice(&mut self, choice: Option<&PositionChoice<'_>>) {
        self.flag("choice of a position", choice.is_some());
        let Some(choice) = choice else { return };
        self.text("question", choice.text);
        self.number("positions to choose", choice.most);
        for position in &choice.positions {
            self.flag("can be chosen", position.is_some());
            let Some(Position { portrait, portrait_text }) = position else { continue };
            self.number("portrait", portrait);
            let own =
                if let Portrait::Own { name, biography } = portrait_text { Some((biography, name)) } else { None };
            self.flag("own text", own.is_some());
            let (biography, name) = own.map_or((&b""[..], &b""[..]), |(biography, name)| (*biography, *name));
            self.text("biography", biography);
            self.text("hero name", name);
        }
    }

    /// The header of a map as the game keeps it: by colour, with the defaults for what the file lacks.
    fn kept_header(&mut self, header: &MapHeader<'_>) {
        let is_human = |colour: Colour| header.players.iter().any(|player| player.colour == colour && player.human);
        let human_teams = header.teams.iter().filter(|team| team.colours().any(is_human)).count();
        self.text("map name", header.name);
        self.text("map description", header.description);
        self.number("map version", header.version);
        self.number("expansion", header.expansion);
        self.number("size", header.size);
        self.number("levels", header.levels);
        self.number("unknown 30", header.number);
        self.number("players", header.players.len());
        self.number("human players", header.players.iter().filter(|player| player.human).count());
        self.number("human teams", human_teams);
        self.number("difficulty", header.difficulty);
        self.text("victory condition", header.victory_condition.unwrap_or(b"default_victory_condition"));
        self.text("loss condition", header.loss_condition.unwrap_or(b"default_loss_condition"));
        self.flag("unknown 64", header.towns_win);
        for colour in (0..6).filter_map(Colour::new) {
            // The last one counts if a colour is there twice.
            let player = header.players.iter().filter(|player| player.colour == colour).last();
            let team = header.teams.iter().position(|team| team.colours().any(|other| other == colour));
            self.number("color", colour.number());
            self.flag("present", player.is_some());
            self.flag("can be human", player.is_some_and(|player| player.human));
            self.number(
                "alignments",
                player.map_or(0, |player| player.towns.0.iter().map(|town| 1 << town).sum::<u32>()),
            );
            self.number("team", team.unwrap_or(255));
        }
        for scene in [&header.before, &header.after] {
            let scene = scene.unwrap_or(CutScene { text: b"", picture: b"", voice: b"" });
            self.text("text", scene.text);
            self.text("picture", scene.picture);
            self.text("voice", scene.voice);
        }
        self.text("carryover description", header.text);
        self.flag("unknown d4", header.multiplayer);
    }

    /// A campaign, and each map in it with the bytes that are left behind it.
    pub fn campaign(&mut self, reader: &mut Reader<'_>) -> Result<(), Failure> {
        let campaign = text(Campaign::read(reader))?;
        self.number("campaign version", campaign.version);
        let story = matches!(campaign.scenarios, Scenarios::Story { .. });
        self.flag("several", story);
        if let Scenarios::Story { name, description, requires, saves_heroes, choice, maps } = &campaign.scenarios {
            self.text("name", name);
            self.text("description", description);
            self.flag("has required", requires.is_some());
            if let Some(names) = requires {
                self.number("required", names.len());
                names.iter().for_each(|name| self.text("campaign", name));
            }
            self.flag("saves heroes", *saves_heroes);
            self.flag("has choice", choice.is_some());
            choice.iter().for_each(|choice| self.choice(choice));
            self.number("maps", maps.iter().count());
            maps.iter().for_each(|map| self.number("packed", map.len()));
        }
        if let Scenarios::One(map) = campaign.scenarios {
            self.number("packed", map.len());
        }
        for bytes in unpack(&campaign)? {
            let mut reader = Reader::new(&bytes);
            let map = text(Map::read(&mut reader))?;
            self.map(&map);
            self.number("map rest", reader.rest().len());
        }
        Ok(())
    }

    fn choice(&mut self, choice: &PositionChoice<'_>) {
        self.text("text", choice.text);
        self.number("most", choice.most);
        for position in &choice.positions {
            self.flag("has position", position.is_some());
            let Some(Position { portrait, portrait_text }) = position else { continue };
            self.number("portrait", portrait);
            self.flag("own text", *portrait_text != Portrait::Usual);
            if let Portrait::Own { name, biography } = portrait_text {
                self.text("name", name);
                self.text("biography", biography);
            }
        }
    }

    fn map(&mut self, map: &Map<'_>) {
        self.header(&map.header);
        self.number("timed", map.timed.len());
        for ForPlayers { event, players } in map.timed.iter() {
            self.timed(&event);
            self.players(players);
        }
        self.number("triggerable", map.triggerable.len());
        map.triggerable.iter().for_each(|event| self.triggerable(&event));
        self.number("continuous", map.continuous.len());
        map.continuous.iter().for_each(|event| self.continuous(&event));
        self.number("placed", map.placed.len());
        for GlobalPlaced { event, players, name } in map.placed.iter() {
            self.discrete(&event);
            self.players(players);
            self.text("name", name);
        }
        for Obelisk { needed, rewards } in map.obelisks.iter() {
            self.flag("has rewards", rewards.is_some());
            self.number("needed", needed);
            let Some(rewards) = rewards else { continue };
            self.number("rewards", rewards.len());
            for reward in rewards.iter() {
                let count = match reward {
                    Reward::Artifact(artifact, count) => {
                        self.artifact(artifact);
                        count
                    }
                    Reward::Material(material, count) => {
                        self.number("material", material);
                        count
                    }
                };
                self.number("count", count);
            }
        }
        for PlayerLimit { colour, level, unknown } in map.limits.iter() {
            self.number("colour", colour.number());
            self.flag("has level", level.is_some());
            level.iter().for_each(|level| self.number("level", level));
            self.number("player unknown", unknown);
        }
        self.rules(&map.rules);
        self.number("objects", map.objects.len());
        for Object { row, column, level, body } in map.objects.iter() {
            self.numbers("place", [row, column, level]);
            self.body(&body);
        }
        self.number("tiles", map.tiles.cells.len());
        for Tile { terrain, variant, road, rock, unknown, seen, transitions, roads } in map.tiles.cells.iter() {
            let ground = [terrain as u32, variant.into(), road.into(), rock.into(), unknown.into(), seen];
            let over = [transitions.len(), roads.len()].map(|count| u32::try_from(count).unwrap_or(u32::MAX));
            self.numbers("tile", ground.into_iter().chain(over));
            for Transition { terrain, variant, image, set } in transitions.iter() {
                self.numbers("transition", [terrain as u16, variant.into(), image, set.into()]);
            }
            for Road { kind, image, set } in roads.iter() {
                self.numbers("road", [kind.into(), image, set.into()]);
            }
        }
        let mut heights = map.heights.corners();
        for _ in 0..map.header.levels {
            for row in 0..=map.heights.shape.size() {
                let (now, rest) = heights.split_at(map.heights.shape.corners(row).len());
                self.numbers("heights", now);
                heights = rest;
            }
        }
    }

    fn header(&mut self, header: &MapHeader<'_>) {
        self.number("map version", header.version);
        self.number("expansion", header.expansion);
        self.number("size", header.size);
        self.number("levels", header.levels);
        self.number("number", header.number);
        self.number("players", header.players.len());
        for Player { colour, human, unused, towns } in header.players.iter() {
            self.number("colour", colour.number());
            self.flag("human", human);
            self.number("unused", unused);
            self.bits("towns", &towns.0);
        }
        self.text("name", header.name);
        self.number("difficulty", header.difficulty);
        self.text("description", header.description);
        self.number("teams", header.teams.len());
        header.teams.iter().for_each(|team| self.numbers("team", team.colours().map(Colour::number)));
        for (label, words) in [("loss", header.loss_condition), ("victory", header.victory_condition)] {
            self.flag("has condition", words.is_some());
            words.iter().for_each(|words| self.text(label, words));
        }
        self.flag("towns win", header.towns_win);
        self.scene(header.before.as_ref());
        self.scene(header.after.as_ref());
        self.text("text", header.text);
        self.flag("multiplayer", header.multiplayer);
    }

    fn scene(&mut self, scene: Option<&CutScene<'_>>) {
        self.flag("has scene", scene.is_some());
        let Some(CutScene { text, picture, voice }) = scene else { return };
        self.text("text", text);
        self.text("picture", picture);
        self.text("voice", voice);
    }

    fn rules(&mut self, rules: &Rules<'_>) {
        self.flag("has artifacts", rules.artifacts.is_some());
        rules.artifacts.iter().for_each(|set| self.sized("artifacts", set));
        self.flag("has heroes", rules.heroes.is_some());
        rules.heroes.iter().for_each(|heroes| self.numbers("heroes", heroes.iter().map(u8::from)));
        self.flag("has skills", rules.skills.is_some());
        rules.skills.iter().for_each(|set| self.bits("skills", set));
        self.flag("has spells", rules.spells.is_some());
        rules.spells.iter().for_each(|set| self.sized("spells", set));
        rules.scenes.iter().for_each(|scene| self.scene(scene.as_ref()));
        rules.more_artifacts.iter().flatten().for_each(|set| self.sized("more artifacts", set));
        let Some(importances) = &rules.importances else { return };
        self.number("artifact importances", importances.artifacts.len());
        for Importance { what, importance } in importances.artifacts.iter() {
            self.numbers("importance", [what.number(), importance.into()]);
        }
        for spells in [&importances.spells, &importances.more_spells] {
            self.number("spell importances", spells.len());
            for Importance { what, importance } in spells.iter() {
                self.numbers("importance", [what.number(), importance.into()]);
            }
        }
    }

    fn body(&mut self, body: &Body<'_>) {
        self.flag("army", matches!(body, Body::Army(_)));
        match body {
            Body::Army(army) => self.army(army),
            Body::Thing { model: Model { name, kind, words }, version, data } => {
                self.text("model", name);
                for (number, word) in words {
                    self.number("subtype", number);
                    self.text("word", word);
                }
                self.text("kind", kind.word().as_bytes());
                self.number("version", version);
                self.data(data);
            }
        }
    }

    fn data(&mut self, data: &Data<'_>) {
        match data {
            Data::Nothing => {}
            Data::Named(name) => self.text("name", name),
            Data::Text(words) => self.text("text", words),
            Data::Spell(spell) => self.number("spell", spell.number()),
            Data::Garrison { owner: colour, removable, events, stacks } => {
                self.number("owner", owner(*colour));
                removable.iter().for_each(|&removable| self.flag("removable", removable));
                events.iter().for_each(|events| self.events(events, true));
                self.stacks(stacks.as_ref());
            }
            Data::AbandonedMine { events, stacks } => {
                self.events(events, true);
                self.stacks(stacks.as_ref());
            }
            Data::Owned { owner: colour, events, linkage } => {
                self.number("owner", owner(*colour));
                if let Some(events) = events {
                    self.owned_triggerable(events);
                }
                linkage.iter().for_each(|linkage| self.linkage(linkage));
            }
            Data::Outpost(colour) => self.number("owner", owner(*colour)),
            Data::CarryoverHero { owner: colour, name, more } => {
                self.number("owner", owner(*colour));
                self.text("name", name);
                if let Some((patrol, events)) = more {
                    self.patrol(*patrol);
                    self.events(events, false);
                }
            }
            Data::Conservatory(sets) => sets.iter().for_each(|set| self.spells(set)),
            Data::RandomConservatory(sets, linkage) => {
                sets.iter().flatten().for_each(|set| self.spells(set));
                self.linkage(linkage);
            }
            Data::Shrine(set, linkage) => {
                self.spells(set);
                linkage.iter().for_each(|linkage| self.linkage(linkage));
            }
            Data::Skills(sets) => sets.iter().for_each(|set| self.bits("skills", set)),
            Data::RandomTeacher(skills, linkage) => {
                self.number("skills", skills);
                self.linkage(linkage);
            }
            Data::RandomTemple(linkage) => self.linkage(linkage),
            Data::ObeliskMarker(distance) => self.number("distance", distance),
            Data::Prison(hero) => self.hero(hero),
            Data::Quest(quest) => self.quest(quest),
            Data::RandomMonster(RandomMonster { patrol, events, linkage, count }) => {
                self.patrol(*patrol);
                events.iter().for_each(|events| self.events(events, false));
                self.linkage(linkage);
                let (least, most) = count.unwrap_or_default();
                self.number("least", least);
                self.number("most", most);
            }
            Data::Town { linkage, spells, town } => {
                linkage.iter().for_each(|linkage| self.linkage(linkage));
                spells.iter().flatten().for_each(|set| self.spells(set));
                self.town(town);
            }
        }
    }

    fn quest(&mut self, quest: &Quest<'_>) {
        self.text("name", quest.name);
        self.text("log", quest.log);
        self.text("first", quest.first);
        self.text("again", quest.again);
        self.script(&quest.visit);
        self.boolean(&quest.condition);
        quest.thanks.iter().for_each(|words| self.text("thanks", words));
        quest.reward.iter().for_each(|script| self.script(script));
        quest.after.iter().for_each(|words| self.text("after", words));
    }

    fn town(&mut self, town: &Town<'_>) {
        self.number("town version", town.version);
        self.number("owner", owner(town.owner));
        self.text("name", town.name);
        self.stacks(town.garrison.as_ref());
        self.flag("own buildings", matches!(town.buildings, Buildings::Own { .. }));
        match &town.buildings {
            Buildings::Usual { fort } => self.flag("fort", *fort),
            Buildings::Own { built, allowed } => {
                self.bits("built", built);
                self.bits("allowed", allowed);
            }
        }
        self.events(&town.events, false);
        self.flag("has skills", town.skills.is_some());
        town.skills.iter().flatten().for_each(|set| self.bits("skills", set));
        self.number("town unknown", town.unknown);
    }

    fn linkage(&mut self, linkage: &Linkage<'_>) {
        match linkage {
            Linkage::Any => self.number("link", 0),
            Linkage::Player(colour) => self.numbers("link", [1, *colour]),
            Linkage::Town(name) => {
                self.number("link", 2);
                self.text("town", name);
            }
        }
    }

    fn patrol(&mut self, patrol: Option<(i8, i8)>) {
        self.flag("has patrol", patrol.is_some());
        patrol.iter().for_each(|&(stance, radius)| self.numbers("patrol", [stance, radius]));
    }

    fn army(&mut self, army: &Army<'_>) {
        self.number("owner", owner(army.owner));
        self.stacks(army.stacks.as_ref());
        match army.patrol {
            Patrol::Usual => self.text("patrol", b"usual"),
            Patrol::Free => self.text("patrol", b"free"),
            Patrol::Within { stance, radius } => self.numbers("patrol", [i16::from(stance), radius.into()]),
        }
        army.events.iter().for_each(|events| self.events(events, false));
        self.number("boat", army.boat.map_or(-1, i16::from));
        self.number("army unknown", army.unknown);
        self.flag("start creatures", army.start_creatures);
    }

    fn stacks<'a>(&mut self, stacks: Option<&Items<'a, Stack<'a>>>) {
        self.flag("has stacks", stacks.is_some());
        for stack in stacks.iter().flat_map(|stacks| stacks.iter()) {
            match stack {
                Stack::Empty => self.number("stack", -1),
                Stack::Creature(Creature { kind, count, backpack }) => {
                    self.number("stack", 0);
                    self.number("creature", kind.map_or(-1, |kind| i32::from(kind.number())));
                    self.number("count", count);
                    backpack.iter().for_each(|artifacts| self.artifacts(artifacts));
                }
                Stack::Hero(hero) => {
                    self.number("stack", 1);
                    self.hero(&hero);
                }
            }
        }
    }

    fn hero(&mut self, hero: &Hero<'_>) {
        self.number("hero version", hero.version);
        self.number("hero", hero.kind.map_or(-1, |kind| i32::from(kind.number())));
        self.number("class", hero.class.map_or(-1, i16::from));
        self.number("gender", hero.gender.map_or(-1, i16::from));
        self.number("level", hero.level);
        self.number("damage", hero.bonus.damage);
        self.number("hit points", hero.bonus.hit_points);
        self.number("speed", hero.bonus.speed);
        self.number("spell points", hero.bonus.spell_points);
        self.text("name", hero.name);
        self.text("biography", hero.biography);
        self.flag("has skills", hero.skills.is_some());
        if let Some(skills) = &hero.skills {
            self.numbers("masteries", skills.iter().map(|skill| skill.map_or(-1, |mastery| mastery.number().into())));
        }
        self.spells(&hero.spells);
        for artifact in hero.worn.iter() {
            self.flag("has artifact", artifact.is_some());
            artifact.iter().for_each(|&artifact| self.artifact(artifact));
        }
        self.artifacts(&hero.backpack);
        self.events(&hero.events, false);
        self.number("hero unknown", hero.unknown);
    }

    fn artifacts(&mut self, artifacts: &Items<'_, Artifact>) {
        self.number("artifacts", artifacts.len());
        artifacts.iter().for_each(|artifact| self.artifact(artifact));
    }

    fn artifact(&mut self, artifact: Artifact) {
        let spell = |spell: Option<Spell>| spell.map_or(Spell::COUNT, Spell::number);
        match artifact {
            Artifact::Plain(kind) => self.number("artifact", kind.number()),
            Artifact::Parchment(taught) => self.numbers("artifact", [0x7c, spell(taught)]),
            Artifact::Scroll(cast) => self.numbers("artifact", [0xa6, spell(cast)]),
            Artifact::BehindTheLast => self.number("artifact", 248),
        }
    }

    /// Mines and garrisons have the continuous events in front of the others.
    fn events(&mut self, events: &Events<'_>, continuous_first: bool) {
        for ForOwners { event, owners } in events.built_in.iter() {
            self.discrete(&event);
            self.players(owners);
        }
        if continuous_first {
            self.owned_continuous(&events.continuous);
        }
        self.number("timed", events.timed.len());
        for ForOwners { event, owners } in events.timed.iter() {
            self.timed(&event);
            self.players(owners);
        }
        self.owned_triggerable(&events.triggerable);
        if !continuous_first {
            self.owned_continuous(&events.continuous);
        }
    }

    fn owned_triggerable<'a>(&mut self, events: &Items<'a, ForOwners<Triggerable<'a>>>) {
        self.number("triggerable", events.len());
        for ForOwners { event, owners } in events.iter() {
            self.triggerable(&event);
            self.players(owners);
        }
    }

    fn owned_continuous<'a>(&mut self, events: &Items<'a, OwnedContinuous<'a>>) {
        self.number("continuous", events.len());
        for OwnedContinuous { event, flag, owners } in events.iter() {
            self.continuous(&event);
            self.flag("event flag", flag);
            self.players(owners);
        }
    }

    fn players(&mut self, players: Players) {
        let nobody = players.nobody().then_some(6);
        self.numbers("for", players.colours().map(Colour::number).chain(nobody));
        self.numbers("minds", [u8::from(players.humans()), players.computers().into()]);
    }

    fn discrete(&mut self, event: &Discrete<'_>) {
        self.script(&event.script);
        self.text("text", event.text);
        self.numbers("materials", event.materials);
    }

    fn timed(&mut self, event: &Timed<'_>) {
        self.discrete(&event.event);
        self.text("unused", event.unused);
        self.number("day", event.day);
        self.number("every", event.every);
    }

    fn triggerable(&mut self, event: &Triggerable<'_>) {
        self.discrete(&event.event);
        self.text("name", event.name);
    }

    fn continuous(&mut self, event: &Continuous<'_>) {
        self.script(&event.script);
        self.text("text", event.text);
    }

    fn script(&mut self, script: &Script<'_>) {
        self.number("script version", script.version);
        self.action(&script.action);
    }

    fn word(&mut self, word: &str) {
        self.text("part", word.as_bytes());
    }

    fn actions<'a, C: Copy + 'a>(&mut self, actions: &homm4_read::List<'a, Action<'a>, homm4_map::Error, C>) {
        self.number("actions", actions.len());
        actions.iter().for_each(|action| self.action(&action));
    }

    fn action(&mut self, action: &Action<'_>) {
        match action {
            Action::Ask(words, branches) => {
                self.word("ask");
                self.text("text", words);
                self.actions(branches);
            }
            Action::Build(building) => {
                self.word("build");
                self.number("building", building);
            }
            Action::ChangeOwner(colour) => {
                self.word("change_owner");
                self.number("owner", owner(*colour));
            }
            Action::ClearLossText(target) => self.word_player("clear_lc_text", *target),
            Action::ClearLossMessage(target) => self.word_player("clear_l_msg", *target),
            Action::ClearVictoryText(target) => self.word_player("clear_vc_text", *target),
            Action::ClearVictoryMessage(target) => self.word_player("clear_v_msg", *target),
            Action::Combat(against, creatures, branches) => {
                self.word("combat");
                self.number("side", side(*against));
                self.stacks(Some(creatures));
                self.actions(branches);
            }
            Action::If(condition, branches) => {
                self.word("if");
                self.boolean(condition);
                self.actions(branches);
            }
            Action::HeroAttribute { up, attribute, hero: target, by, lasting } => {
                self.word(match (up, attribute) {
                    (false, HeroAttribute::Damage) => "dec_damage",
                    (false, HeroAttribute::HitPoints) => "dec_max_hp",
                    (false, HeroAttribute::SpellPoints) => "dec_max_mana",
                    (false, HeroAttribute::Speed) => "dec_speed",
                    (true, HeroAttribute::Damage) => "inc_damage",
                    (true, HeroAttribute::HitPoints) => "inc_max_hp",
                    (true, HeroAttribute::SpellPoints) => "inc_max_mana",
                    (true, HeroAttribute::Speed) => "inc_speed",
                });
                self.number("hero", hero(*target));
                self.number("by", by);
                self.flag("lasting", *lasting);
            }
            Action::SpellPoints { up, hero: target, by } => {
                self.word(if *up { "inc_mana" } else { "dec_mana" });
                self.number("hero", hero(*target));
                self.number("by", by);
            }
            Action::Luck { up, stack: target, by } => {
                self.word(if *up { "inc_luck" } else { "dec_luck" });
                self.number("stack", stack(*target));
                self.number("by", by);
            }
            Action::Morale { up, stack: target, by } => {
                self.word(if *up { "inc_morale" } else { "dec_morale" });
                self.number("stack", stack(*target));
                self.number("by", by);
            }
            Action::Population { up, dwelling, by } => {
                self.word(if *up { "inc_pop" } else { "dec_pop" });
                self.number("dwelling", dwelling);
                self.number("by", by);
            }
            Action::Detonate(name) => self.word_text("detonate", name),
            Action::DisableVictory(target) => self.word_player("disable_vc", *target),
            Action::EnableVictory(target) => self.word_player("enable_vc", *target),
            Action::Text(words, shown) => {
                self.word_text("text", words);
                shown.iter().for_each(|shown| self.actions(shown));
            }
            Action::GiveArtifacts(target, artifacts) => {
                self.word("give_artifact");
                self.number("stack", stack(*target));
                self.artifacts(artifacts);
            }
            Action::TakeArtifacts(target, artifacts) => {
                self.word("rem_artifact");
                self.number("stack", stack(*target));
                self.artifacts(artifacts);
            }
            Action::GiveCreatures(target, kind, count) => {
                self.word("give_creature");
                self.numbers("creatures", [side(*target).into(), kind.number(), *count]);
            }
            Action::TakeCreatures(target, kind, count) => {
                self.word("take_creature");
                self.numbers("creatures", [side(*target).into(), kind.number(), *count]);
            }
            Action::GiveMaterials(target, amounts) => {
                self.word_player("give_material", *target);
                self.numbers("materials", amounts);
            }
            Action::TakeMaterials(target, amounts) => {
                self.word_player("take_material", *target);
                self.numbers("materials", amounts);
            }
            Action::GiveSkill(target, skill, mastery) => {
                self.word("give_skill");
                self.numbers("skill", [hero(*target).into(), skill.number(), mastery.number()]);
            }
            Action::RaiseSkill { hero: target, by, skill } => {
                self.word("inc_skill");
                self.numbers("skill", [hero(*target).into(), u16::from(*by), skill.number()]);
            }
            Action::GiveSpell(target, spell) => {
                self.word("give_spell");
                self.numbers("spell", [hero(*target).into(), spell.number()]);
            }
            Action::Movement(target, by) => {
                self.word("inc_move");
                self.numbers("move", [side(*target), *by]);
            }
            Action::Experience(target, by) => {
                self.word("inc_exp");
                self.numbers("experience", [hero(*target).into(), *by]);
            }
            Action::Levels(target, by) => {
                self.word("inc_level");
                self.numbers("levels", [hero(*target), *by]);
            }
            Action::Nothing => self.word("no_op"),
            Action::Win(target) => self.word_player("win", *target),
            Action::Lose(target) => self.word_player("lose", *target),
            Action::RemoveEvent => self.word("rem_event"),
            Action::RemoveThis => self.word("rem_this"),
            Action::Sequence(actions) => {
                self.word("seq");
                self.actions(actions);
            }
            Action::SetBoolean(name, value) => {
                self.word_text("set_bool", name);
                self.boolean(value);
            }
            Action::SetNumeric(name, value) => {
                self.word_text("set_num", name);
                self.numeric(value);
            }
            Action::SetLossText(target, words) => self.player_text("set_lc_text", *target, words),
            Action::SetLossMessage(target, words) => self.player_text("set_l_msg", *target, words),
            Action::SetVictoryText(target, words) => self.player_text("set_vc_text", *target, words),
            Action::SetVictoryMessage(target, words) => self.player_text("set_v_msg", *target, words),
            Action::Trigger(name) => self.word_text("gosub", name),
        }
    }

    fn word_player(&mut self, word: &str, target: PlayerTarget) {
        self.word(word);
        self.number("player", player(target));
    }

    fn word_text(&mut self, word: &str, words: &[u8]) {
        self.word(word);
        self.text("text", words);
    }

    fn player_text(&mut self, word: &str, target: PlayerTarget, words: &[u8]) {
        self.word_player(word, target);
        self.text("text", words);
    }

    fn boolean(&mut self, boolean: &Boolean<'_>) {
        let (word, booleans, numbers) = match boolean {
            Boolean::Not(parts) => ("not", Some(parts), None),
            Boolean::And(parts) => ("and", Some(parts), None),
            Boolean::Or(parts) => ("or", Some(parts), None),
            Boolean::Equal(parts) => ("==", None, Some(parts)),
            Boolean::Greater(parts) => (">", None, Some(parts)),
            Boolean::GreaterOrEqual(parts) => (">=", None, Some(parts)),
            Boolean::Less(parts) => ("<", None, Some(parts)),
            Boolean::LessOrEqual(parts) => ("<=", None, Some(parts)),
            Boolean::Literal(true) => ("true", None, None),
            Boolean::Literal(false) => ("false", None, None),
            Boolean::Variable(name) => return self.word_text("var", name),
            Boolean::ArmyHasAlignment(target, kind) => {
                self.word("has_alignment");
                return self.numbers("town kind", [side(*target), *kind]);
            }
            Boolean::ArmyHasHero(target, name) => {
                self.word("has_hero");
                self.number("side", side(*target));
                return self.text("text", name);
            }
            Boolean::CanLearn(target, skill, mastery) => {
                self.word("give_skill?");
                return self.numbers("skill", [hero(*target).into(), skill.number(), mastery.number()]);
            }
            Boolean::HasArtifact(target, artifact) => {
                self.word("has_artifact");
                match target {
                    ArtifactTarget::Player(target) => self.number("player", player(*target)),
                    ArtifactTarget::Stack(target) => self.number("stack", stack(*target)),
                }
                return self.artifact(*artifact);
            }
            Boolean::IsDead(name) => return self.word_text("is_dead", name),
            Boolean::IsImprisoned(name) => return self.word_text("is_imprisoned", name),
            Boolean::PlayerIsAlignment(target, kind) => {
                self.word_player("is_alignment", *target);
                return self.number("town kind", kind);
            }
            Boolean::PlayerIsColour(target, colour) => {
                self.word_player("is_color", *target);
                return self.number("colour", owner(*colour));
            }
            Boolean::PlayerIsComputer(target) => return self.word_player("is_computer", *target),
            Boolean::PlayerIsEliminated(target) => return self.word_player("is_eliminated", *target),
            Boolean::PlayerIsHuman(target) => return self.word_player("is_human", *target),
            Boolean::OwnsHero(target, name) => return self.player_text("owns_hero", *target, name),
            Boolean::OwnsTown(target, name) => return self.player_text("owns_town", *target, name),
        };
        self.word(word);
        booleans.iter().flat_map(|parts| parts.iter()).for_each(|part| self.boolean(&part));
        numbers.iter().flat_map(|parts| parts.iter()).for_each(|part| self.numeric(&part));
    }

    fn numeric(&mut self, numeric: &Numeric<'_>) {
        let (word, parts) = match numeric {
            Numeric::Negative(parts) => ("neg", Some(parts)),
            Numeric::Sum(parts) => ("+", Some(parts)),
            Numeric::Difference(parts) => ("-", Some(parts)),
            Numeric::Product(parts) => ("*", Some(parts)),
            Numeric::Quotient(parts) => ("/", Some(parts)),
            Numeric::Remainder(parts) => ("%", Some(parts)),
            Numeric::Day => ("day", None),
            Numeric::DayOfWeek => ("dow", None),
            Numeric::Week => ("week", None),
            Numeric::WeekOfMonth => ("wom", None),
            Numeric::Month => ("month", None),
            Numeric::Literal(number) => {
                self.word("lit");
                return self.number("value", number);
            }
            Numeric::Variable(name) => return self.word_text("var", name),
            Numeric::Random(first, last) => {
                self.word("rand");
                return self.numbers("value", [first, last]);
            }
            Numeric::Creatures(target, kind) => {
                self.word("creatures");
                return self.numbers("creatures", [side(*target).into(), kind.number()]);
            }
            Numeric::AllCreatures(target) => {
                self.word("total_creatures");
                return self.number("side", side(*target));
            }
            Numeric::AllHeroes(target) => {
                self.word("total_heroes");
                return self.number("side", side(*target));
            }
            Numeric::Level(target) => {
                self.word("exp_level");
                return self.number("hero", hero(*target));
            }
            Numeric::Mastery(target, skill) => {
                self.word("mastery");
                return self.numbers("skill", [hero(*target).into(), skill.number()]);
            }
            Numeric::Materials(target, material) => {
                self.word_player("materials", *target);
                return self.number("material", material);
            }
            Numeric::Player(target) => return self.word_player("player", *target),
        };
        self.word(word);
        parts.iter().flat_map(|parts| parts.iter()).for_each(|part| self.numeric(&part));
    }

    fn bits(&mut self, label: &str, bits: &Bits<'_>) {
        self.numbers(label, bits.iter());
    }

    /// A set with its size in front.
    fn sized(&mut self, label: &str, bits: &Bits<'_>) {
        self.number("size", bits.capacity());
        self.bits(label, bits);
    }

    fn spells(&mut self, spells: &SpellSet<'_>) {
        let (version, bits) = match spells {
            SpellSet::Old(bits) => (0, bits),
            SpellSet::First(bits) => (1, bits),
            SpellSet::All(bits) => (2, bits),
        };
        self.number("spell set", version);
        self.bits("spells", bits);
    }

    /// The objects the editor offers.
    pub fn editor_palette(&mut self, reader: &mut Reader<'_>) -> Result<(), Failure> {
        let Palette { level, pages } = text(Palette::read(reader))?;
        self.number("level", level);
        self.number("pages", pages.len());
        for Page { name, groups } in pages.iter() {
            self.text("page", name);
            self.number("groups", groups.len());
            for Group { name, entries } in groups.iter() {
                self.text("group", name);
                self.number("entries", entries.len());
                for Boxed { body, unread } in entries.iter() {
                    self.body(&body);
                    self.number("unread", unread.len());
                }
            }
        }
        Ok(())
    }

    /// The brushes of the editor.
    pub fn editor_brushes(&mut self, reader: &mut Reader<'_>) -> Result<(), Failure> {
        let Brushes { brushes } = text(Brushes::read(reader))?;
        self.number("brushes", brushes.len());
        for Brush { name, description, layers } in brushes.iter() {
            self.text("brush", name);
            self.text("description", description);
            self.number("layers", layers.len());
            for Layer { distance, width, density, items } in layers.iter() {
                self.number("distance", distance);
                self.number("width", width);
                self.number("density", density);
                self.number("items", items.len());
                for Item { body, weight } in items.iter() {
                    self.body(&body);
                    self.number("weight", weight);
                }
            }
        }
        Ok(())
    }
}
