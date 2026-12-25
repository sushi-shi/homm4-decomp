//! `table` and `strings`: tables of text.
//!
//! ```text
//! table     count(4)  row...                       row = count(2)  string16...
//! strings   count(4)  row...  count(4)  number(4)...
//! ```

use homm4_read::{Full, Reader, Writer};

use crate::{string16, Error, Items};

/// The cells of a row.
pub type Cells<'a> = Items<'a, &'a [u8]>;

/// A table of text cells. Rows can have different lengths.
///
/// Follows `t_table::read` at `0x0087d820`.
#[derive(Clone, Copy, Debug)]
pub struct Table<'a> {
    /// The rows in the order of the file.
    pub rows: Items<'a, Cells<'a>>,
}

impl<'a> Table<'a> {
    /// Reads a table.
    ///
    /// # Errors
    /// When the data ends early.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let count = reader.u32()?;
        Ok(Self { rows: Items::read(reader, count as usize, (), cells)? })
    }

    /// Writes the table as it was read.
    ///
    /// # Errors
    /// When there is no room for the bytes.
    pub fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        writer.count32(self.rows.len())?;
        self.rows.iter().try_for_each(|cells| {
            writer.count16(cells.len())?;
            cells.iter().try_for_each(|cell| writer.string16(cell))
        })
    }
}

fn cells<'a>(reader: &mut Reader<'a>, (): ()) -> Result<Cells<'a>, Error> {
    let count = reader.u16()?;
    Items::read(reader, count.into(), (), string16)
}

/// A table of texts with keys.
///
/// The game takes the first cell of a row as the key, the second as the text, and does not look at the others.
/// Follows `t_string_table::read` at `0x008796e0`.
#[derive(Clone, Copy, Debug)]
pub struct StringTable<'a> {
    /// All rows, also headings and comments, which have no key.
    pub table: Table<'a>,
    /// Row numbers, each below the number of rows. The game goes through the texts in this order, which is that of
    /// the keys, and never sees a row that is not named here.
    pub order: Items<'a, u32, usize>,
}

impl<'a> StringTable<'a> {
    /// Reads a string table.
    ///
    /// # Errors
    /// When the data ends early. Also when a row number is too large: the game accepts that, and reads outside its
    /// memory when it comes to the row.
    pub fn read(reader: &mut Reader<'a>) -> Result<Self, Error> {
        let table = Table::read(reader)?;
        let count = reader.u32()?;
        let order = Items::read(reader, count as usize, table.rows.len(), row_number)?;
        Ok(Self { table, order })
    }

    /// Writes the string table as it was read.
    ///
    /// # Errors
    /// When there is no room for the bytes.
    pub fn write(&self, writer: &mut Writer<'_>) -> Result<(), Full> {
        self.table.write(writer)?;
        writer.count32(self.order.len())?;
        self.order.iter().try_for_each(|row| writer.u32(row))
    }
}

fn row_number(reader: &mut Reader<'_>, rows: usize) -> Result<u32, Error> {
    let at = reader.at();
    let number = reader.u32()?;
    if number as usize >= rows {
        return Err(Error::Value { at, what: "a row number", found: number.cast_signed() });
    }
    Ok(number)
}
