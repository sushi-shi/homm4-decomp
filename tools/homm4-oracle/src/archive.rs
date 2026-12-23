//! Archives on disk: the index in memory, members read when asked for.

use std::fs::File;
use std::io::Read;
use std::os::unix::fs::FileExt;
use std::path::{Path, PathBuf};

use flate2::read::GzDecoder;
use homm4_h4r::{Content, Directory, Entry, Extent, Header, HEADER_SIZE};

/// A failure with the archive and member it belongs to.
pub type Failure = String;

/// An open archive.
pub struct Archive {
    path: PathBuf,
    file: File,
    size: u64,
    header: Header,
    directory: Vec<u8>,
}

impl Archive {
    /// Opens an archive and reads its directory.
    pub fn open(path: &Path) -> Result<Self, Failure> {
        let fail = |error: &dyn std::fmt::Display| format!("{}: {error}", path.display());
        let file = File::open(path).map_err(|e| fail(&e))?;
        let size = file.metadata().map_err(|e| fail(&e))?.len();
        let mut start = [0; HEADER_SIZE];
        file.read_exact_at(&mut start, 0).map_err(|e| fail(&e))?;
        let header = Header::parse(&start).map_err(|e| fail(&e))?;
        // Its length is not stored. The largest directory of the game is 2 MB, so read in steps of 4 MB.
        let mut directory = Vec::new();
        let mut at = u64::from(header.directory);
        loop {
            let step = size.saturating_sub(at).min(4 << 20);
            let old = directory.len();
            directory.resize(old + usize::try_from(step).expect("at most 4 MB"), 0);
            file.read_exact_at(&mut directory[old..], at).map_err(|e| fail(&e))?;
            at += step;
            match Directory::parse(header, &directory, size) {
                Ok(_) => return Ok(Self { path: path.to_owned(), file, size, header, directory }),
                Err(homm4_h4r::Error::DirectoryEnds(_)) if at < size => {}
                Err(error) => return Err(fail(&error)),
            }
        }
    }

    /// File name of the archive.
    pub fn name(&self) -> String {
        self.path.file_name().map_or_else(String::new, |name| name.to_string_lossy().into_owned())
    }

    /// Where the archive lies.
    pub fn path(&self) -> &Path {
        &self.path
    }

    /// Version of the format.
    pub fn version(&self) -> u8 {
        self.header.version as u8
    }

    /// Where the directory starts.
    pub fn directory(&self) -> u32 {
        self.header.directory
    }

    /// The records in the order of the file.
    pub fn entries(&self) -> Vec<Entry<'_>> {
        Directory::parse(self.header, &self.directory, self.size).expect("checked when opened").entries().collect()
    }

    /// The bytes of a member as they stand in the archive; none for an alias.
    pub fn packed(&self, entry: &Entry<'_>) -> Result<Vec<u8>, Failure> {
        let Extent { offset, size } = extent(entry).unwrap_or(Extent { offset: 0, size: 0 });
        let mut bytes = vec![0; size as usize];
        match self.file.read_exact_at(&mut bytes, u64::from(offset)) {
            Ok(()) => Ok(bytes),
            Err(error) => Err(format!("{} {}: {error}", self.name(), latin1(entry.name))),
        }
    }

    /// Unpacks what [`Self::packed`] read; nothing for an alias.
    pub fn unpack(&self, entry: &Entry<'_>, packed: Vec<u8>) -> Result<Option<Vec<u8>>, Failure> {
        let fail = |error: &dyn std::fmt::Display| format!("{} {}: {error}", self.name(), latin1(entry.name));
        match entry.content {
            Content::Alias(_) => Ok(None),
            Content::Stored(_) => Ok(Some(packed)),
            Content::Gzip { unpacked, .. } => {
                let mut bytes = Vec::new();
                GzDecoder::new(&packed[..]).read_to_end(&mut bytes).map_err(|e| fail(&e))?;
                match unpacked {
                    Some(size) if size as usize != bytes.len() => {
                        Err(fail(&format!("unpacks to {} bytes, the directory says {size}", bytes.len())))
                    }
                    _ => Ok(Some(bytes)),
                }
            }
        }
    }
}

/// Where a member lies; nothing for an alias.
pub fn extent(entry: &Entry<'_>) -> Option<Extent> {
    match entry.content {
        Content::Alias(_) => None,
        Content::Stored(extent) | Content::Gzip { extent, .. } => Some(extent),
    }
}

/// Names and texts of the English game are in code page 1252; its characters below 0x80 and from 0xA0 are Latin-1.
pub fn latin1(text: &[u8]) -> String {
    text.iter().copied().map(char::from).collect()
}
