//! Parts that lie in a saved game as bytes, most of them packed.
//!
//! The game packs an object as it is before something happens to it, and shows it so when it plays the last turn again.

use core::fmt::{self, Debug};
use core::marker::PhantomData;

use homm4_read::{Full, List, Reader, Writer};

use crate::view::inside;
use crate::{
    Caravan, Carryover, Cells, Error, Name, Object, Of, Part, Place, Shroud, Sort, State, Tile, Versioned, View, Why,
};

/// What a [`Buffer`] holds.
pub trait Contents: Copy + 'static {
    /// The part in it. Its version is that of the saved game, if it does not know better.
    type Part<'b>: Part<'b>;
    /// How it lies there.
    const PACKING: Packing;
}

/// How the bytes of a [`Buffer`] are stored.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Packing {
    /// As one file of gzip.
    Deflated,
    /// As they are.
    Plain,
}

macro_rules! contents {
    ($($(#[$doc:meta])* $name:ident: $part:ty, $packing:ident;)*) => {$(
        $(#[$doc])*
        #[derive(Clone, Copy, Debug)]
        pub struct $name;

        impl Contents for $name {
            type Part<'b> = $part;
            const PACKING: Packing = Packing::$packing;
        }
    )*};
}

contents! {
    /// An object with its place, for one that comes or goes.
    WholeObject: Object<'b>, Deflated;
    /// An object that stays where it is.
    ObjectState: State<'b>, Deflated;
    /// All tiles of the map.
    Tiles: Cells<'b, Tile<'b>>, Deflated;
    /// The edges of what the teams have not seen.
    Shrouds: Shroud<'b>, Deflated;
    /// A caravan. Every game that keeps some writes the version 3.
    CaravanState: Of<3, Caravan<'b>>, Plain;
    /// What a campaign keeps.
    CampaignState: Versioned<Carryover<'b>>, Plain;
}

/// Bytes that the game keeps in blocks; `t_memory_buffer::read` and `write`.
///
/// ```text
/// number of blocks(4)  size of a block(4)  blocks { size(4)  bytes }
/// ```
///
/// The bytes of all blocks together are [`Contents`].
#[derive(Clone, Copy)]
pub struct Buffer<'a, C> {
    /// The size at which the game begins another block.
    pub block_size: u32,
    /// The bytes. The game compacts each buffer before it saves it; one that is not would have its last block, with
    /// bytes behind its end, in front of the others.
    pub blocks: List<'a, &'a [u8], Error>,
    place: Place,
    contents: PhantomData<C>,
}

impl<C> Debug for Buffer<'_, C> {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.debug_list().entries(self.blocks.iter().map(<[u8]>::len)).finish()
    }
}

impl<'a, C: Contents> Part<'a> for Buffer<'a, C> {
    fn read(reader: &mut Reader<'a>, place: Place) -> Result<Self, Error> {
        let count = reader.u32()?;
        let block_size = reader.u32()?;
        let blocks = List::read(reader, count as usize, (), |reader, ()| {
            let size = reader.u32()?;
            Ok(reader.take(size as usize)?)
        })?;
        Ok(Self { block_size, blocks, place: Place::top(place.frame), contents: PhantomData })
    }

    fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.count32(self.blocks.len())?;
        writer.u32(self.block_size)?;
        self.blocks.iter().try_for_each(|block| {
            writer.count32(block.len())?;
            writer.put(block)
        })
    }

    /// An empty buffer is the same as none. The game has one for each state that a removal does not have, once it has read
    /// the removal from a file; so a game that was loaded before it was saved has more of them.
    fn show(&self, view: &mut dyn View) {
        if self.blocks.is_empty() {
            view.value(Sort::Set, &"none");
            inside(view, Name::Field("empty_buffer"), |view| view.value(Sort::Unset, &"yes"));
        } else {
            view.package(self);
        }
    }
}

/// A [`Buffer`] for who can put its blocks together and unpack them, which needs more memory than this crate has.
pub trait Package {
    /// Whether the bytes are packed.
    fn packing(&self) -> Packing;

    /// The size at which the game begins another block.
    fn block_size(&self) -> u32;

    /// Gives the blocks one after the other.
    fn blocks(&self, take: &mut dyn FnMut(&[u8]));

    /// Shows the part that the unpacked bytes hold.
    ///
    /// # Errors
    /// When the game could not have written the bytes.
    fn show(&self, unpacked: &[u8], view: &mut dyn View) -> Result<(), Error>;

    /// Reads the part from the unpacked bytes and writes it again.
    ///
    /// # Errors
    /// When the game could not have written the bytes, or, inside, when there is no room for them.
    fn rewrite(&self, unpacked: &[u8], writer: &mut Writer<'_>) -> Result<Result<(), Full>, Error>;
}

impl<C: Contents> Buffer<'_, C> {
    fn part<'b>(&self, unpacked: &'b [u8]) -> Result<C::Part<'b>, Error> {
        let mut reader = Reader::new(unpacked);
        let part = Part::read(&mut reader, self.place)?;
        match reader.rest().len() {
            0 => Ok(part),
            rest => {
                let found = i64::try_from(rest).unwrap_or(i64::MAX);
                Err(Why::Value { at: reader.at(), what: "the bytes behind a packed part", found }.into())
            }
        }
    }
}

impl<C: Contents> Package for Buffer<'_, C> {
    fn packing(&self) -> Packing {
        C::PACKING
    }

    fn block_size(&self) -> u32 {
        self.block_size
    }

    fn blocks(&self, take: &mut dyn FnMut(&[u8])) {
        self.blocks.iter().for_each(take);
    }

    fn show(&self, unpacked: &[u8], view: &mut dyn View) -> Result<(), Error> {
        self.part(unpacked)?.show(view);
        Ok(())
    }

    fn rewrite(&self, unpacked: &[u8], writer: &mut Writer<'_>) -> Result<Result<(), Full>, Error> {
        Ok(self.part(unpacked)?.write(writer))
    }
}
