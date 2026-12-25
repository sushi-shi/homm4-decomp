//! What every part of a saved game can do, and the parts that all others are made of.

use core::fmt::{self, Debug, Display};
use core::marker::PhantomData;

use homm4_map::{Quoted, DEPTH};
use homm4_read::{Full, List, Reader, Writer};

use crate::view::inside;
use crate::{Error, Key, Label, Name, Sort, View, Why};

/// What the reading of a part depends on.
#[derive(Clone, Copy, Debug)]
pub struct Place {
    /// The version of the part around it, or the last one that a [`Versioned`] part around it had in front.
    pub version: u16,
    /// The map, for the parts that say something about each cell.
    pub frame: Frame,
    /// How many choices it lies in; a script can nest without an end.
    depth: u8,
}

/// What the header says about the map and other parts need.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Frame {
    /// The version of the saved game.
    pub version: u16,
    /// Rows and columns.
    pub size: u16,
    /// The surface, or the surface and the ground below.
    pub levels: u8,
    /// How many maps of the campaign the player has finished.
    pub finished: u16,
}

impl Place {
    /// The place of a part that lies in no other.
    #[must_use]
    pub const fn top(frame: Frame) -> Self {
        Self { version: frame.version, frame, depth: 0 }
    }

    /// The place of a part with a version of its own.
    #[must_use]
    pub const fn at_version(self, version: u16) -> Self {
        Self { version, ..self }
    }

    /// The place of a part that can hold parts like itself.
    ///
    /// # Errors
    /// When there are too many inside each other.
    pub fn deeper(self, reader: &Reader<'_>) -> Result<Self, Error> {
        match self.depth {
            DEPTH.. => Err(Why::Deep { at: reader.at() }.into()),
            depth => Ok(Self { depth: depth + 1, ..self }),
        }
    }
}

/// A part of a saved game.
pub trait Part<'a>: Copy + Debug + 'a {
    /// Reads it and leaves the reader behind its last byte.
    ///
    /// # Errors
    /// When the game could not have written the bytes.
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error>;

    /// Writes the bytes that it was read from.
    ///
    /// # Errors
    /// When there is no room for them.
    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full>;

    /// Shows its value and the parts in it.
    fn show(&self, view: &mut dyn View);

    /// What tells it from the others in a list, if it has something like that.
    fn label(&self) -> Option<Label<'a>> {
        None
    }
}

/// A number as it lies in a file.
pub trait Number: for<'a> Part<'a> + Display {
    /// The number for a [`Key`] or a count.
    fn wide(self) -> i64;

    /// The number in this width, if it fits.
    fn narrow(wide: i64) -> Option<Self>;
}

macro_rules! numbers {
    ($($name:ident)*) => {$(
        impl<'a> Part<'a> for $name {
            fn read(reader: &mut Reader<'a>, _: Place) -> Result<Self, Error> {
                Ok(Self::from_le_bytes(reader.array()?))
            }

            fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
                writer.put(&self.to_le_bytes())
            }

            fn show(&self, view: &mut dyn View) {
                view.value(Sort::Set, self);
            }
        }
    )*};
}

numbers! { i8 u8 i16 u16 i32 u32 f32 }

macro_rules! whole {
    ($($name:ident)*) => {$(
        impl Number for $name {
            fn wide(self) -> i64 {
                self.into()
            }

            fn narrow(wide: i64) -> Option<Self> {
                wide.try_into().ok()
            }
        }
    )*};
}

whole! { i8 u8 i16 u16 i32 u32 }

/// One byte, 0 or 1.
impl<'a> Part<'a> for bool {
    fn read(reader: &mut Reader<'a>, _: Place) -> Result<Self, Error> {
        let at = reader.at();
        match reader.u8()? {
            0 => Ok(false),
            1 => Ok(true),
            found => Err(Why::Value { at, what: "yes or no", found: found.into() }.into()),
        }
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u8((*self).into())
    }

    fn show(&self, view: &mut dyn View) {
        view.value(Sort::Set, &if *self { "yes" } else { "no" });
    }
}

/// Characters with their number in two bytes in front.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Text<'a>(pub &'a [u8]);

impl<'a> Part<'a> for Text<'a> {
    fn read(reader: &mut Reader<'a>, _: Place) -> Result<Self, Error> {
        Ok(Self(reader.string16()?))
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.string16(self.0)
    }

    fn show(&self, view: &mut dyn View) {
        view.value(Sort::Set, &Quoted(self.0));
    }

    fn label(&self) -> Option<Label<'a>> {
        Some(Label::Text(self.0))
    }
}

/// A [`Key`] that is stored as a number of the width `N`.
#[derive(Clone, Copy, PartialEq, Eq)]
pub struct As<N, K>(pub K, PhantomData<N>);

impl<N, K: Debug> Debug for As<N, K> {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        self.0.fmt(f)
    }
}

/// Reads a number that has to name something, or be `none`.
fn key<K: Key, N: Number>(reader: &mut Reader<'_>, place: Place, none: Option<i64>) -> Result<Option<K>, Error> {
    let at = reader.at();
    let found = N::read(reader, place)?.wide();
    if none == Some(found) {
        return Ok(None);
    }
    match u16::try_from(found).ok().and_then(K::new) {
        Some(key) => Ok(Some(key)),
        None => Err(Why::Value { at, what: K::WHAT, found }.into()),
    }
}

fn write_wide<N: Number>(writer: &mut Writer<'_>, wide: i64) -> Result<(), Full> {
    N::narrow(wide).ok_or(Full)?.write(writer)
}

impl<'a, N: Number, K: Key + Debug + 'a> Part<'a> for As<N, K> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        let at = reader.at();
        match key::<K, N>(reader, place, None)? {
            Some(key) => Ok(Self(key, PhantomData)),
            None => Err(Why::Value { at, what: K::WHAT, found: -1 }.into()),
        }
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        write_wide::<N>(writer, self.0.number().into())
    }

    fn show(&self, view: &mut dyn View) {
        view.value(Sort::Set, &self.0);
    }
}

/// The same, with a number that stands for nothing.
#[derive(Clone, Copy, PartialEq, Eq)]
pub struct Maybe<N, K, const NONE: i64 = -1>(pub Option<K>, PhantomData<N>);

impl<N, K: Debug, const NONE: i64> Debug for Maybe<N, K, NONE> {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        self.0.fmt(f)
    }
}

impl<'a, N: Number, K: Key + Debug + 'a, const NONE: i64> Part<'a> for Maybe<N, K, NONE> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        Ok(Self(key::<K, N>(reader, place, Some(NONE))?, PhantomData))
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        write_wide::<N>(writer, self.0.map_or(NONE, |key| key.number().into()))
    }

    fn show(&self, view: &mut dyn View) {
        match &self.0 {
            Some(key) => view.value(Sort::Set, key),
            None => view.value(Sort::Set, &"none"),
        }
    }
}

/// Bytes that the game writes without setting them.
///
/// They hold what lay in its memory: rests of other calls, and addresses. They say nothing, and two games that are the
/// same can differ in them, so they compare as equal.
#[derive(Clone, Copy, Debug)]
pub struct Unset<const N: usize>(pub [u8; N]);

impl<const N: usize> PartialEq for Unset<N> {
    fn eq(&self, _: &Self) -> bool {
        true
    }
}

impl<const N: usize> Eq for Unset<N> {}

impl<'a, const N: usize> Part<'a> for Unset<N> {
    fn read(reader: &mut Reader<'a>, _: Place) -> Result<Self, Error> {
        Ok(Self(reader.array()?))
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.put(&self.0)
    }

    fn show(&self, view: &mut dyn View) {
        view.value(Sort::Unset, &Hex(&self.0));
    }
}

/// A number that the game sets in some cases only. In the others it says as little as [`Unset`].
#[derive(Clone, Copy, Debug)]
pub struct Sometimes<T>(pub T);

impl<'a, T: Part<'a>> Part<'a> for Sometimes<T> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        T::read(reader, place).map(Self)
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.0.write(writer)
    }

    fn show(&self, view: &mut dyn View) {
        view.value(Sort::Sometimes, &format_args!("{:?}", self.0));
    }
}

/// Milliseconds since the computer was started, as `timeGetTime` tells them.
#[derive(Clone, Copy, Debug)]
pub struct Clock(pub u32);

impl<'a> Part<'a> for Clock {
    fn read(reader: &mut Reader<'a>, _: Place) -> Result<Self, Error> {
        Ok(Self(reader.u32()?))
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u32(self.0)
    }

    fn show(&self, view: &mut dyn View) {
        view.value(Sort::Clock, &self.0);
    }
}

/// Bytes as numbers of two digits.
pub(crate) struct Hex<'a>(pub &'a [u8]);

impl Display for Hex<'_> {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        self.0.iter().try_for_each(|byte| write!(f, "{byte:02x}"))
    }
}

/// A list with the number of its items in front, in the width `N`.
#[derive(Clone, Copy)]
pub struct Listed<'a, N, T> {
    /// The items.
    pub items: List<'a, T, Error, Place>,
    width: PhantomData<N>,
}

impl<'a, N, T: Debug + 'a> Debug for Listed<'a, N, T> {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        self.items.fmt(f)
    }
}

/// The number of items of a list.
fn count<N: Number>(reader: &mut Reader<'_>, place: Place) -> Result<usize, Error> {
    let at = reader.at();
    let found = N::read(reader, place)?.wide();
    Ok(found.try_into().map_err(|_| Why::Value { at, what: "a number of items", found })?)
}

fn show_items<'a, T: Part<'a>>(items: &List<'a, T, Error, Place>, view: &mut dyn View) {
    for (number, item) in items.iter().enumerate() {
        let label = item.label();
        let name = label.as_ref().map_or(Name::Number(number), |label| Name::Label(label));
        inside(view, name, |view| item.show(view));
    }
}

impl<'a, N: Number, T: Part<'a>> Part<'a> for Listed<'a, N, T> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        let count = count::<N>(reader, place)?;
        Ok(Self { items: List::read(reader, count, place, T::read)?, width: PhantomData })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        write_wide::<N>(writer, self.items.len().try_into().map_err(|_| Full)?)?;
        self.items.iter().try_for_each(|item| item.write(writer))
    }

    fn show(&self, view: &mut dyn View) {
        show_items(&self.items, view);
    }
}

/// Always `N` items.
#[derive(Clone, Copy)]
pub struct Fixed<'a, T, const N: usize>(pub List<'a, T, Error, Place>);

impl<'a, T: Debug + 'a, const N: usize> Debug for Fixed<'a, T, N> {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        self.0.fmt(f)
    }
}

impl<'a, T: Part<'a>, const N: usize> Part<'a> for Fixed<'a, T, N> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        Ok(Self(List::read(reader, N, place, T::read)?))
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.0.iter().try_for_each(|item| item.write(writer))
    }

    fn show(&self, view: &mut dyn View) {
        show_items(&self.0, view);
    }
}

/// One item for each colour, material or whatever else `K` names.
#[derive(Clone, Copy)]
pub struct Each<'a, K, T> {
    /// The items in the order of the numbers of `K`.
    pub items: List<'a, T, Error, Place>,
    keys: PhantomData<K>,
}

impl<'a, K, T: Debug + 'a> Debug for Each<'a, K, T> {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        self.items.fmt(f)
    }
}

impl<'a, K: Key + 'a, T: Part<'a>> Part<'a> for Each<'a, K, T> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        Ok(Self { items: List::read(reader, K::COUNT.into(), place, T::read)?, keys: PhantomData })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.items.iter().try_for_each(|item| item.write(writer))
    }

    fn show(&self, view: &mut dyn View) {
        for (key, item) in (0..K::COUNT).filter_map(K::new).zip(self.items.iter()) {
            inside(view, Name::Label(&key), |view| item.show(view));
        }
    }
}

/// A set of things that `K` names: one bit for each, the lowest bit of the first byte for the first one.
///
/// The game writes no other bits. It reads those behind the last one and forgets them; here they are shown by their number.
#[derive(Clone, Copy)]
pub struct Set<'a, K> {
    bytes: &'a [u8],
    keys: PhantomData<K>,
}

impl<K: Key> Set<'_, K> {
    /// What is in the set.
    pub fn iter(&self) -> impl Iterator<Item = K> + '_ {
        (0..K::COUNT).filter(|&number| self.bytes[usize::from(number / 8)] >> (number % 8) & 1 != 0).filter_map(K::new)
    }
}

impl<K: Key> Debug for Set<'_, K> {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.debug_set().entries(self.iter().map(K::number)).finish()
    }
}

impl<'a, K: Key + 'a> Part<'a> for Set<'a, K> {
    fn read(reader: &mut Reader<'a>, _: Place) -> Result<Self, Error> {
        Ok(Self { bytes: reader.take(usize::from(K::COUNT).div_ceil(8))?, keys: PhantomData })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.put(self.bytes)
    }

    fn show(&self, view: &mut dyn View) {
        for key in self.iter() {
            inside(view, Name::Label(&key), |view| view.value(Sort::Set, &"yes"));
        }
        for bit in (usize::from(K::COUNT)..8 * self.bytes.len()).filter(|bit| self.bytes[bit / 8] >> (bit % 8) & 1 != 0)
        {
            inside(view, Name::Number(bit), |view| view.value(Sort::Set, &"yes"));
        }
    }
}

/// A byte that says whether there is something, and then the thing.
#[derive(Clone, Copy, Debug)]
pub struct Optional<T>(pub Option<T>);

impl<'a, T: Part<'a>> Part<'a> for Optional<T> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        Ok(Self(bool::read(reader, place)?.then(|| T::read(reader, place)).transpose()?))
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.0.is_some().write(writer)?;
        self.0.as_ref().map_or(Ok(()), |part| part.write(writer))
    }

    fn show(&self, view: &mut dyn View) {
        match &self.0 {
            Some(part) => part.show(view),
            None => view.value(Sort::Set, &"none"),
        }
    }
}

/// The same with a number of four bytes, 0 or 1. In the first games it was the size of the thing.
#[derive(Clone, Copy, Debug)]
pub struct Stored<T>(pub Option<T>);

impl<'a, T: Part<'a>> Part<'a> for Stored<T> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        let at = reader.at();
        match reader.u32()? {
            0 => Ok(Self(None)),
            1 => Ok(Self(Some(T::read(reader, place)?))),
            found => Err(Why::Value { at, what: "whether there is something", found: found.into() }.into()),
        }
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u32(self.0.is_some().into())?;
        self.0.as_ref().map_or(Ok(()), |part| part.write(writer))
    }

    fn show(&self, view: &mut dyn View) {
        match &self.0 {
            Some(part) => part.show(view),
            None => view.value(Sort::Set, &"none"),
        }
    }
}

/// A part whose layout has changed over the time; the first layout has the version 0.
pub trait Known {
    /// What it is, for errors.
    const WHAT: &'static str;
    /// The last version, the one that the game writes.
    const LAST: u16;
}

/// A version that the game knows.
pub(crate) fn version<T: Known>(reader: &mut Reader<'_>) -> Result<u16, Error> {
    let at = reader.at();
    let version = reader.u16()?;
    if version > T::LAST {
        return Err(Why::Version { at, what: T::WHAT, found: version.into() }.into());
    }
    Ok(version)
}

/// A part with its version in two bytes in front.
#[derive(Clone, Copy, Debug)]
pub struct Versioned<T> {
    /// The version.
    pub version: u16,
    /// The part.
    pub part: T,
}

impl<'a, T: Part<'a> + Known> Part<'a> for Versioned<T> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        let version = version::<T>(reader)?;
        Ok(Self { version, part: T::read(reader, place.at_version(version))? })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u16(self.version)?;
        self.part.write(writer)
    }

    fn show(&self, view: &mut dyn View) {
        if self.version != T::LAST {
            inside(view, Name::Field("version"), |view| view.value(Sort::Set, &self.version));
        }
        self.part.show(view);
    }

    fn label(&self) -> Option<Label<'a>> {
        self.part.label()
    }
}

/// A part that is read as if it had the version `V` in front, where the files have none.
#[derive(Clone, Copy, Debug)]
pub struct Of<const V: u16, T>(pub T);

impl<'a, const V: u16, T: Part<'a>> Part<'a> for Of<V, T> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        T::read(reader, place.at_version(V)).map(Self)
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.0.write(writer)
    }

    fn show(&self, view: &mut dyn View) {
        self.0.show(view);
    }

    fn label(&self) -> Option<Label<'a>> {
        self.0.label()
    }
}

/// A part whose version is that of the part around it less `BY`.
#[derive(Clone, Copy, Debug)]
pub struct Less<const BY: u16, T>(pub T);

impl<'a, const BY: u16, T: Part<'a>> Part<'a> for Less<BY, T> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        T::read(reader, place.at_version(place.version.saturating_sub(BY))).map(Self)
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.0.write(writer)
    }

    fn show(&self, view: &mut dyn View) {
        self.0.show(view);
    }
}

/// A list with one version for all items, and that only if there are any.
///
/// ```text
/// number of items (N)  version(2) if the number is not 0  items
/// ```
#[derive(Clone, Copy)]
pub struct SameVersion<'a, N, T> {
    /// The version, or the last one for an empty list.
    pub version: u16,
    /// The items.
    pub items: List<'a, T, Error, Place>,
    width: PhantomData<N>,
}

impl<'a, N, T: Debug + 'a> Debug for SameVersion<'a, N, T> {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        self.items.fmt(f)
    }
}

impl<'a, N: Number, T: Part<'a> + Known> Part<'a> for SameVersion<'a, N, T> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        let count = count::<N>(reader, place)?;
        let version = if count == 0 { T::LAST } else { version::<T>(reader)? };
        let items = List::read(reader, count, place.at_version(version), T::read)?;
        Ok(Self { version, items, width: PhantomData })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        write_wide::<N>(writer, self.items.len().try_into().map_err(|_| Full)?)?;
        if !self.items.is_empty() {
            writer.u16(self.version)?;
        }
        self.items.iter().try_for_each(|item| item.write(writer))
    }

    fn show(&self, view: &mut dyn View) {
        if self.version != T::LAST {
            inside(view, Name::Field("version"), |view| view.value(Sort::Set, &self.version));
        }
        show_items(&self.items, view);
    }
}

/// Makes a record from the list of its fields, in the order of the file.
///
/// ```text
/// record! {
///     /// A creature.
///     pub struct Creature: "a creature", 2 {        // the last version, for Versioned<Creature>
///         kind: As<i32, CreatureKind>,
///         number: i32,
///         fraction: u16 [2..],                      // only from version 2 of the record: an Option
///     }
/// }
/// ```
///
/// A record with borrowed parts is a `struct Name<'a>`. `[name]` behind the word `struct` and the name of the record gives
/// the field that is its label in a list. The names of the fields are the names in the output.
macro_rules! record {
    ($(#[$doc:meta])* pub struct $name:ident $([$label:ident])? $(: $what:literal, $last:tt)? {
        $($(#[$about:meta])* $field:ident: $type:ty $([$($range:tt)*])?,)*
    }) => {
        $(#[$doc])*
        #[derive(Clone, Copy, Debug)]
        pub struct $name {
            $($(#[$about])* #[allow(missing_docs)] pub $field: $crate::part::record!(@type $type $([$($range)*])?),)*
        }

        impl<'a> $crate::Part<'a> for $name {
            $crate::part::record! { @body 'a [$($label)?] $($field: $type $([$($range)*])?,)* }
        }

        $(impl $crate::Known for $name {
            const WHAT: &'static str = $what;
            const LAST: u16 = $last;
        })?
    };

    ($(#[$doc:meta])* pub struct $name:ident<$life:lifetime> $([$label:ident])? $(: $what:literal, $last:tt)? {
        $($(#[$about:meta])* $field:ident: $type:ty $([$($range:tt)*])?,)*
    }) => {
        $(#[$doc])*
        #[derive(Clone, Copy, Debug)]
        pub struct $name<$life> {
            $($(#[$about])* #[allow(missing_docs)] pub $field: $crate::part::record!(@type $type $([$($range)*])?),)*
        }

        impl<$life> $crate::Part<$life> for $name<$life> {
            $crate::part::record! { @body $life [$($label)?] $($field: $type $([$($range)*])?,)* }
        }

        $(impl $crate::Known for $name<'_> {
            const WHAT: &'static str = $what;
            const LAST: u16 = $last;
        })?
    };

    (@type $type:ty) => { $type };
    (@type $type:ty [$($range:tt)*]) => { Option<$type> };

    (@body $life:lifetime [$($label:ident)?] $($field:ident: $type:ty $([$($range:tt)*])?,)*) => {
        #[allow(unused_variables)]
        fn read(reader: &mut homm4_read::Reader<$life>, place: $crate::Place) -> Result<Self, $crate::Error> {
            $(let $field = $crate::part::record!(@read reader place $type $([$($range)*])?);)*
            Ok(Self { $($field,)* })
        }

        #[allow(unused_variables)]
        fn write(&self, writer: &mut homm4_read::Writer<'_>) -> Result<(), homm4_read::Full> {
            $($crate::part::record!(@write self writer $field $([$($range)*])?);)*
            Ok(())
        }

        #[allow(unused_variables)]
        fn show(&self, view: &mut dyn $crate::View) {
            $($crate::part::record!(@show self view $field $([$($range)*])?);)*
        }

        $(fn label(&self) -> Option<$crate::Label<$life>> {
            $crate::Part::label(&self.$label)
        })?
    };

    (@read $reader:ident $place:ident $type:ty) => { <$type as $crate::Part>::read($reader, $place)? };
    (@read $reader:ident $place:ident $type:ty [$($range:tt)*]) => {
        if ($($range)*).contains(&$place.version) {
            Some(<$type as $crate::Part>::read($reader, $place)?)
        } else {
            None
        }
    };

    (@write $self:ident $writer:ident $field:ident) => { $crate::Part::write(&$self.$field, $writer)? };
    (@write $self:ident $writer:ident $field:ident [$($range:tt)*]) => {
        if let Some(field) = &$self.$field {
            $crate::Part::write(field, $writer)?;
        }
    };

    (@show $self:ident $view:ident $field:ident) => {
        $crate::view::inside($view, $crate::Name::Field(stringify!($field)), |view| $crate::Part::show(&$self.$field, view));
    };
    (@show $self:ident $view:ident $field:ident [$($range:tt)*]) => {
        if let Some(field) = &$self.$field {
            $crate::view::inside($view, $crate::Name::Field(stringify!($field)), |view| $crate::Part::show(field, view));
        }
    };
}
pub(crate) use record;

/// The number of an object, a town or an army for as long as it exists; 0 stands for none.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Id(pub u32);

impl<'a> Part<'a> for Id {
    fn read(reader: &mut Reader<'a>, _: Place) -> Result<Self, Error> {
        Ok(Self(reader.u32()?))
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.u32(self.0)
    }

    fn show(&self, view: &mut dyn View) {
        view.value(Sort::Set, &Label::Id(self.0));
    }

    fn label(&self) -> Option<Label<'a>> {
        Some(Label::Id(self.0))
    }
}

record! {
    /// A place of the map as the game keeps it in a file of its own.
    pub struct Point {
        row: i32,
        column: i32,
        level: i32,
        on_bridge: bool,
    }
}

record! {
    /// A place of the map as it lies in the memory of the game: the last three bytes are nobody's.
    pub struct RawPoint {
        row: i32,
        column: i32,
        level: i32,
        on_bridge: bool,
        filler: Unset<3>,
    }
}

/// One part that can hold parts like the one around it. It is read again when asked, as the items of a list are.
#[derive(Clone, Copy)]
pub struct Inside<'a, T>(List<'a, T, Error, Place>);

impl<'a, T: Part<'a>> Inside<'a, T> {
    /// The part.
    pub fn part(&self) -> Option<T> {
        self.0.iter().next()
    }
}

impl<'a, T: Debug + 'a> Debug for Inside<'a, T> {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        self.0.fmt(f)
    }
}

impl<'a, T: Part<'a>> Part<'a> for Inside<'a, T> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        Ok(Self(List::read(reader, 1, place, T::read)?))
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.part().map_or(Ok(()), |part| part.write(writer))
    }

    fn show(&self, view: &mut dyn View) {
        if let Some(part) = self.part() {
            part.show(view);
        }
    }
}

record! {
    /// No bytes at all.
    pub struct Nothing {}
}

/// Makes one of several parts, with a word or a number in front that says which.
///
/// ```text
/// choice! {
///     /// An effect of an artifact.
///     pub enum Effect<'a> by u8, "an effect of an artifact" {
///         0 "movement" => Movement(Movement),
///         1 "scroll" => Scroll(Scroll<'a>),
///     }
/// }
/// choice! {
///     /// What a script does.
///     pub enum Action<'a> by word, "an action" {
///         "seq" => Sequence(Listed<'a, u16, Action<'a>>),
///     }
/// }
/// ```
///
/// A variant without further bytes holds [`Nothing`]. A variant that can hold the choice itself does so in a list or in
/// [`Inside`].
macro_rules! choice {
    ($(#[$doc:meta])* pub enum $name:ident<$life:lifetime> by word, $what:literal {
        $($(#[$about:meta])* $word:literal => $variant:ident($type:ty),)*
    }) => {
        $crate::part::choice! { @type $(#[$doc])* $name [<$life>] $($(#[$about])* $variant($type),)* }

        impl<$life> $crate::Part<$life> for $name<$life> {
            fn read(reader: &mut homm4_read::Reader<$life>, place: $crate::Place) -> Result<Self, $crate::Error> {
                let place = place.deeper(reader)?;
                let at = reader.at();
                let word = reader.string16()?;
                $(if word == $word.as_bytes() {
                    return Ok(Self::$variant(<$type as $crate::Part>::read(reader, place)?));
                })*
                Err($crate::Why::Word { at, what: $what }.into())
            }

            fn write(&self, writer: &mut homm4_read::Writer<'_>) -> Result<(), homm4_read::Full> {
                match self {
                    $(Self::$variant(part) => {
                        writer.string16($word.as_bytes())?;
                        $crate::Part::write(part, writer)
                    })*
                }
            }

            $crate::part::choice! { @show $life $($word $variant)* }
        }
    };

    ($(#[$doc:meta])* pub enum $name:ident by $width:ident, $what:literal {
        $($(#[$about:meta])* $number:literal $word:literal => $variant:ident($type:ty),)*
    }) => {
        $crate::part::choice! { @type $(#[$doc])* $name [] $($(#[$about])* $variant($type),)* }

        impl<'a> $crate::Part<'a> for $name {
            $crate::part::choice! { @numbered 'a $width $what $($number $variant($type))* }
            $crate::part::choice! { @show 'a $($word $variant)* }
        }
    };

    ($(#[$doc:meta])* pub enum $name:ident<$life:lifetime> by $width:ident, $what:literal {
        $($(#[$about:meta])* $number:literal $word:literal => $variant:ident($type:ty),)*
    }) => {
        $crate::part::choice! { @type $(#[$doc])* $name [<$life>] $($(#[$about])* $variant($type),)* }

        impl<$life> $crate::Part<$life> for $name<$life> {
            $crate::part::choice! { @numbered $life $width $what $($number $variant($type))* }
            $crate::part::choice! { @show $life $($word $variant)* }
        }
    };

    (@type $(#[$doc:meta])* $name:ident [$($generics:tt)*] $($(#[$about:meta])* $variant:ident($type:ty),)*) => {
        $(#[$doc])*
        #[derive(Clone, Copy, Debug)]
        pub enum $name $($generics)* {
            $($(#[$about])* #[allow(missing_docs)] $variant($type),)*
        }
    };

    (@numbered $life:lifetime $width:ident $what:literal $($number:literal $variant:ident($type:ty))*) => {
        fn read(reader: &mut homm4_read::Reader<$life>, place: $crate::Place) -> Result<Self, $crate::Error> {
            let place = place.deeper(reader)?;
            let at = reader.at();
            Ok(match <$width as $crate::Part>::read(reader, place)? {
                $($number => Self::$variant(<$type as $crate::Part>::read(reader, place)?),)*
                found => return Err($crate::Why::Value { at, what: $what, found: found.into() }.into()),
            })
        }

        fn write(&self, writer: &mut homm4_read::Writer<'_>) -> Result<(), homm4_read::Full> {
            match self {
                $(Self::$variant(part) => {
                    let number: $width = $number;
                    $crate::Part::write(&number, writer)?;
                    $crate::Part::write(part, writer)
                })*
            }
        }
    };

    (@show $life:lifetime $($word:literal $variant:ident)*) => {
        fn show(&self, view: &mut dyn $crate::View) {
            match self {
                $(Self::$variant(part) => {
                    view.value($crate::Sort::Set, &$word);
                    $crate::Part::show(part, view);
                })*
            }
        }

        fn label(&self) -> Option<$crate::Label<$life>> {
            match self {
                $(Self::$variant(part) => $crate::Part::label(part),)*
            }
        }
    };
}
pub(crate) use choice;
