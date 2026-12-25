//! Files of the game outside the archives.

use std::fs;
use std::io::Read;
use std::path::{Path, PathBuf};

use flate2::read::GzDecoder;

use crate::archive::Failure;

/// A file whose name says what it holds.
pub struct File {
    path: PathBuf,
    /// Kind of the file, as for the members of archives.
    pub kind: &'static str,
    packed: bool,
}

impl File {
    /// Recognises a file by its name; nothing for the files the game does not read itself.
    pub fn new(path: &Path) -> Option<Self> {
        let name = path.file_name()?.to_string_lossy().to_lowercase();
        let (kind, packed) = match name.rsplit_once('.')? {
            ("high_scores", "dat") => ("high_scores", true),
            ("default", "pbg") => ("brushes", true),
            (_, "aop") => ("palette", false),
            (_, "h4c") => ("h4c", false),
            (_, "h4s") => ("saved_game", true),
            _ => return None,
        };
        Some(Self { path: path.to_owned(), kind, packed })
    }

    /// Where the file lies.
    pub fn path(&self) -> &Path {
        &self.path
    }

    /// The name with its folders.
    pub fn name(&self) -> String {
        self.path.display().to_string()
    }

    /// Whether the file is one stream of gzip.
    pub fn is_packed(&self) -> bool {
        self.packed
    }

    /// The bytes on the disk.
    pub fn as_stored(&self) -> Result<Vec<u8>, Failure> {
        fs::read(&self.path).map_err(|error| format!("{}: {error}", self.name()))
    }

    /// The bytes its reader takes.
    pub fn bytes(&self) -> Result<Vec<u8>, Failure> {
        let fail = |error: std::io::Error| format!("{}: {error}", self.name());
        let bytes = self.as_stored()?;
        if !self.packed {
            return Ok(bytes);
        }
        let mut unpacked = Vec::new();
        GzDecoder::new(&bytes[..]).read_to_end(&mut unpacked).map_err(fail)?;
        Ok(unpacked)
    }
}
