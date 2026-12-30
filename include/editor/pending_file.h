// A failed write must leave the previous version of a file intact. So the new one is written in a private folder on the same
// volume, and the last step is a rename.
#ifndef EDITOR_PENDING_FILE_H
#define EDITOR_PENDING_FILE_H

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

#include "fixed_ints.h"
#include "platform/file.h"

namespace editor
{
	class t_pending_file
	{
	public:
		explicit t_pending_file(std::filesystem::path const& destination) : m_destination(destination)
		{
			for (u32 i = 0; i < 100; ++i)
			{
				m_folder = destination.parent_path() / (".h4editor-" + std::to_string(i));
				m_file = m_folder / "document";
				if (std::filesystem::create_directory(m_folder))
					return;
			}
			throw std::runtime_error("Cannot reserve a file for saving.");
		}

		~t_pending_file()
		{
			std::error_code error;

			std::filesystem::remove(m_file, error);
			std::filesystem::remove(m_folder, error);
		}

		t_pending_file(t_pending_file const&) = delete;
		t_pending_file& operator=(t_pending_file const&) = delete;

		std::filesystem::path const& path() const { return m_file; }
		// Puts the file, which is closed now, where it belongs.
		void finish() { std::filesystem::rename(m_file, m_destination); }

	private:
		std::filesystem::path m_destination;
		std::filesystem::path m_folder;
		std::filesystem::path m_file;
	};

	// The function gets a std::filebuf and says whether it could write. Throws std::runtime_error.
	template <class t_write>
	void write_file(std::string const& path, t_write write)
	{
		t_pending_file pending(path);
		std::filebuf output;

		if (!output.open(pending.path(), std::ios::out | std::ios::binary))
			throw std::runtime_error("Cannot write " + path);
		if (!write(output) || !output.close())
			throw std::runtime_error("Could not finish saving " + path);
		pending.finish();
	}

	// The same for a game path, in the player's folder.
	template <class t_write>
	void write_player_file(char const* path, t_write write)
	{
		write_file(platform::file_to_write(path), std::move(write));
	}
}

#endif
