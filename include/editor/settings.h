// What the editor remembers from one run to the next: the files opened last, its window with the bars, and the palette in
// front. The original has them in the registry; here they are lines "name=value" of a file in the player's folder.
#ifndef EDITOR_SETTINGS_H
#define EDITOR_SETTINGS_H

#include <string>
#include <vector>

#include "dialogs/WindowPainter.h"

namespace editor
{
	inline constexpr size_t k_recent_files = 4;

	struct t_settings
	{
		std::vector<std::string> recent_files; // the last one first
		dialogs::WindowSize window{ 1240, 820 };
		bool toolbar = true;
		bool status_bar = true;
		bool overview = true;
		bool tool_options = true;
		bool palettes = true;
		i32 palette_group = 0;
		i32 palette = 0;

		void add_recent_file(std::string const& path);
	};

	// The same for the whole program, as the registry is. The main window reads the file when it opens.
	t_settings& get_settings();
	void read_settings();
	// A folder that takes no files loses only what is written here.
	void write_settings();
}

#endif
