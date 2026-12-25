//! What is different in two saved games, by names.
//!
//! ```text
//! bytes -> SavedGame -> tree of names and values --+
//!                                                  +--> one line for each difference
//! bytes -> SavedGame -> tree of names and values --+
//! ```
//!
//! The parts that lie packed in both games as the same bytes are left out of the trees: the tiles and the shroud stand
//! there once for each player.

use std::collections::hash_map::DefaultHasher;
use std::collections::{BTreeMap, HashMap};
use std::fmt::{self, Display};
use std::hash::{Hash, Hasher};

use homm4_save::{Name, Package, SavedGame, Sort, View};

use super::{read, unpack, Path, Title};
use crate::archive::Failure;

/// A part with everything that it says.
struct Node {
    title: Title,
    values: Vec<(Sort, Box<str>)>,
    parts: Vec<Node>,
}

impl Node {
    fn new(title: Title) -> Self {
        Self { title, values: Vec::new(), parts: Vec::new() }
    }

    /// How much it says that the part is there at all.
    fn sort(&self) -> Sort {
        match self.values[..] {
            [(sort, _)] if self.parts.is_empty() => sort,
            _ => Sort::Set,
        }
    }

    /// The same for two parts that are the same but for what the game does not set and for clocks.
    fn hash(&self) -> u64 {
        let mut hasher = DefaultHasher::new();
        self.add(&mut hasher);
        hasher.finish()
    }

    fn add(&self, hasher: &mut DefaultHasher) {
        for (sort, value) in &self.values {
            if *sort == Sort::Set {
                value.hash(hasher);
            }
        }
        for part in self.parts.iter().filter(|part| part.sort() == Sort::Set) {
            // The number of an item is its place, not what it is.
            if !matches!(part.title, Title::Number(_)) {
                part.title.hash(hasher);
            }
            part.add(hasher);
        }
        // The end of the parts: what follows belongs to the part around them.
        0xffu8.hash(hasher);
    }
}

/// The values one behind the other, or how many parts there are instead.
impl Display for Node {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match &self.values[..] {
            [] => write!(f, "{} parts", self.parts.len()),
            [(_, first), rest @ ..] => {
                f.write_str(first)?;
                rest.iter().try_for_each(|(_, value)| write!(f, " {value}"))
            }
        }
    }
}

/// How a packed part lies in the file, and what is in it.
struct Packed {
    block_size: u32,
    blocks: Vec<Vec<u8>>,
    unpacked: Vec<u8>,
}

/// All packed parts of a game with their paths.
fn packed(game: &SavedGame<'_>) -> Result<HashMap<String, Packed>, Failure> {
    struct Find {
        path: Path,
        found: Result<HashMap<String, Packed>, Failure>,
    }

    impl View for Find {
        fn open(&mut self, name: Name<'_>) {
            self.path.open(name);
        }

        fn value(&mut self, _: Sort, _: &dyn Display) {}

        fn package(&mut self, package: &dyn Package) {
            let Ok(found) = &mut self.found else { return };
            let mut blocks = Vec::new();
            package.blocks(&mut |block| blocks.push(block.to_vec()));
            match unpack(package) {
                Ok(unpacked) => {
                    let packed = Packed { block_size: package.block_size(), blocks, unpacked };
                    found.insert(self.path.text.clone(), packed);
                }
                Err(failure) => self.found = Err(format!("{}: {failure}", self.path.text)),
            }
        }

        fn close(&mut self) {
            self.path.close();
        }
    }

    let mut find = Find { path: Path::default(), found: Ok(HashMap::new()) };
    game.show(&mut find);
    find.found
}

/// Makes the tree of a game. `mine` and `other` are the packed parts of this game and of the other one.
fn tree(
    game: &SavedGame<'_>,
    mine: &HashMap<String, Packed>,
    other: &HashMap<String, Packed>,
) -> Result<Node, Failure> {
    struct Build<'p> {
        path: Path,
        mine: &'p HashMap<String, Packed>,
        other: &'p HashMap<String, Packed>,
        /// The parts that are open, the first one for the game itself.
        open: Vec<Node>,
        result: Result<(), Failure>,
    }

    impl View for Build<'_> {
        fn open(&mut self, name: Name<'_>) {
            let title = self.path.open(name);
            self.open.push(Node::new(title));
        }

        fn value(&mut self, sort: Sort, value: &dyn Display) {
            if let Some(node) = self.open.last_mut() {
                node.values.push((sort, value.to_string().into()));
            }
        }

        fn package(&mut self, package: &dyn Package) {
            let Some(mine) = self.mine.get(&self.path.text) else { return };
            match self.other.get(&self.path.text) {
                Some(other) if other.unpacked == mine.unpacked => {
                    if (other.block_size, &other.blocks) != (mine.block_size, &mine.blocks) {
                        let (size, blocks) = (mine.blocks.iter().map(Vec::len).sum::<usize>(), mine.blocks.len());
                        self.value(Sort::Set, &format_args!("the same, packed as {size} bytes in {blocks} blocks"));
                    }
                }
                _ => {
                    if let Err(error) = package.show(&mine.unpacked, self) {
                        self.result = Err(format!("{}: {error}", self.path.text));
                    }
                }
            }
        }

        fn close(&mut self) {
            self.path.close();
            if let (Some(node), Some(around)) = (self.open.pop(), self.open.last_mut()) {
                around.parts.push(node);
            }
        }
    }

    let whole = Node::new(Title::Field(""));
    let mut build = Build { path: Path::default(), mine, other, open: vec![whole], result: Ok(()) };
    game.show(&mut build);
    build.result?;
    build.open.pop().ok_or_else(|| "nothing in it".to_owned())
}

/// What was found to be different.
#[derive(Default)]
struct Differences {
    /// The path of the parts that are looked at.
    path: String,
    /// What the game sets.
    lines: Vec<String>,
    /// What it does not set, and clocks.
    others: Vec<String>,
    /// How many of the others there are of each kind.
    kinds: BTreeMap<String, usize>,
}

/// Two parts of the same place, or one that the other game does not have.
enum Pair<'n> {
    Both(&'n Node, &'n Node),
    First(&'n Node),
    Second(&'n Node),
}

impl Differences {
    fn add(&mut self, sort: Sort, first: &dyn Display, second: &dyn Display) {
        let line = format!("{}: {first} | {second}", self.path);
        let what = match sort {
            Sort::Set => return self.lines.push(line),
            Sort::Unset => "not set by the game",
            Sort::Sometimes => "not always set by the game",
            Sort::Clock => "a time of the clock",
        };
        self.others.push(line);
        *self.kinds.entry(format!("{}: {what}", kind(&self.path))).or_default() += 1;
    }

    /// Looks at two parts of the same place and everything in them.
    fn node(&mut self, first: &Node, second: &Node) {
        let before = self.lines.len();
        if first.values.iter().map(|(sort, _)| sort).eq(second.values.iter().map(|(sort, _)| sort)) {
            for ((sort, one), (_, other)) in first.values.iter().zip(&second.values) {
                if one != other {
                    self.add(*sort, one, other);
                }
            }
        } else {
            self.add(Sort::Set, first, second);
        }
        // Where something else stands it is clear that it has other parts.
        let is_the_same = self.lines.len() == before;
        let pairs = pairs(&first.parts, &second.parts);
        for pair in &pairs {
            let before = self.path.len();
            match pair {
                Pair::Both(first, second) => {
                    match (&first.title, &second.title) {
                        (Title::Number(one), Title::Number(other)) if one != other => {
                            self.path.push_str(&format!("[{one}|{other}]"));
                        }
                        (title, _) => title.add_to(&mut self.path),
                    }
                    self.node(first, second);
                }
                Pair::First(node) if is_the_same => {
                    node.title.add_to(&mut self.path);
                    self.add(node.sort(), node, &"(not there)");
                }
                Pair::Second(node) if is_the_same => {
                    node.title.add_to(&mut self.path);
                    self.add(node.sort(), &"(not there)", node);
                }
                Pair::First(_) | Pair::Second(_) => {}
            }
            self.path.truncate(before);
        }
        let places = pairs.iter().filter_map(|pair| match pair {
            Pair::Both(_, second) => Some(std::ptr::from_ref::<Node>(second)),
            _ => None,
        });
        if !places.is_sorted() {
            self.add(Sort::Set, &"one order of the parts", &"another order");
        }
    }
}

/// The path without what tells the items of a list apart: `map.objects[].place.row`.
fn kind(path: &str) -> String {
    let mut depth = 0u32;
    let mut kind = String::new();
    for letter in path.chars() {
        if letter == ']' {
            depth = depth.saturating_sub(1);
        }
        if depth == 0 {
            kind.push(letter);
        }
        if letter == '[' {
            depth += 1;
        }
    }
    kind
}

/// Finds for each part the one of the other game: by its name or label, or by what is in it if a list without labels has
/// become longer or shorter.
fn pairs<'n>(first: &'n [Node], second: &'n [Node]) -> Vec<Pair<'n>> {
    if first.iter().map(|node| &node.title).eq(second.iter().map(|node| &node.title)) {
        return first.iter().zip(second).map(|(first, second)| Pair::Both(first, second)).collect();
    }
    if first.iter().chain(second).all(|node| matches!(node.title, Title::Number(_))) {
        return by_contents(first, second);
    }
    let mut places: HashMap<&Title, &Node> = second.iter().map(|node| (&node.title, node)).collect();
    let mut pairs: Vec<_> = first
        .iter()
        .map(|node| places.remove(&node.title).map_or(Pair::First(node), |other| Pair::Both(node, other)))
        .collect();
    pairs.extend(second.iter().filter(|node| places.contains_key(&node.title)).map(Pair::Second));
    pairs
}

/// Pairs the items of the longest row that both lists have in the same order; what lies between two of them is paired from
/// the front.
///
/// ```text
/// first   a b c d e
/// second  a x d e      a-a b-x c-(not there) d-d e-e
/// ```
fn by_contents<'n>(first: &'n [Node], second: &'n [Node]) -> Vec<Pair<'n>> {
    let mut pairs = Vec::new();
    let mut from = (0, 0);
    for to in common_row(first, second).into_iter().map(Some).chain([None]) {
        let (row, column) = to.unwrap_or((first.len(), second.len()));
        let (before, after) = (&first[from.0..row], &second[from.1..column]);
        let shared = before.len().min(after.len());
        pairs.extend(before.iter().zip(after).map(|(first, second)| Pair::Both(first, second)));
        pairs.extend(before[shared..].iter().map(Pair::First));
        pairs.extend(after[shared..].iter().map(Pair::Second));
        if to.is_some() {
            pairs.push(Pair::Both(&first[row], &second[column]));
        }
        from = (row + 1, column + 1);
    }
    pairs
}

/// The places of the longest row of items that both lists have in the same order. Nothing for lists so long that it would
/// take minutes.
fn common_row(first: &[Node], second: &[Node]) -> Vec<(usize, usize)> {
    const LIMIT: usize = 1 << 24;

    let (rows, columns) = (first.len(), second.len());
    if rows.saturating_mul(columns) > LIMIT {
        return Vec::new();
    }
    let hashes = |nodes: &[Node]| nodes.iter().map(Node::hash).collect::<Vec<_>>();
    let (first, second) = (hashes(first), hashes(second));
    // How many items the rests of the two lists have in common, from a row and a column on.
    let mut common = vec![vec![0u32; columns + 1]; rows + 1];
    for row in (0..rows).rev() {
        for column in (0..columns).rev() {
            common[row][column] = if first[row] == second[column] {
                common[row + 1][column + 1] + 1
            } else {
                common[row + 1][column].max(common[row][column + 1])
            };
        }
    }
    let mut found = Vec::new();
    let (mut row, mut column) = (0, 0);
    while row < rows && column < columns {
        if first[row] == second[column] {
            found.push((row, column));
            (row, column) = (row + 1, column + 1);
        } else if common[row + 1][column] >= common[row][column + 1] {
            row += 1;
        } else {
            column += 1;
        }
    }
    found
}

/// One line for each value that is different, `path: first | second`. At the end it says how many values of each kind are
/// different that the game does not set, or that are times of the clock; with `all` they have lines, too.
///
/// Also whether the games are the same, but for those.
pub fn compare(first: &[u8], second: &[u8], all: bool) -> Result<(String, bool), Failure> {
    let in_first = |failure: Failure| format!("the first game: {failure}");
    let in_second = |failure: Failure| format!("the second game: {failure}");
    let one = read(first).map_err(in_first)?;
    let other = read(second).map_err(in_second)?;
    let one_packed = packed(&one).map_err(in_first)?;
    let other_packed = packed(&other).map_err(in_second)?;
    let mut found = Differences::default();
    found.node(
        &tree(&one, &one_packed, &other_packed).map_err(in_first)?,
        &tree(&other, &other_packed, &one_packed).map_err(in_second)?,
    );
    let count = format!("{} values are different, and {} that say nothing", found.lines.len(), found.others.len());
    let has_no_name = first != second && found.lines.is_empty() && found.others.is_empty();
    let is_the_same = found.lines.is_empty() && !has_no_name;
    let mut lines = found.lines;
    if all {
        lines.extend(found.others);
    }
    lines.extend(found.kinds.iter().map(|(kind, count)| format!("{count} x {kind}")));
    if has_no_name {
        lines.push("the bytes are different, but nothing that has a name".to_owned());
    }
    lines.push(count);
    Ok((lines.join("\n") + "\n", is_the_same))
}
