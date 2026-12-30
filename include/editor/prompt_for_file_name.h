// The question for a file to open or to save.
#ifndef EDITOR_PROMPT_FOR_FILE_NAME_H
#define EDITOR_PROMPT_FOR_FILE_NAME_H

#include <string>

namespace editor
{
	// The player's own folder for maps, where all files of the editor go at first.
	std::string get_maps_folder();

	// The extension has its dot. Campaigns are looked for among the installed maps, and nothing is written there. False if
	// the player gave up.
	bool prompt_for_file_name(std::string const& default_name, std::string const& filter_name, std::string const& extension,
	                          bool is_open, std::string& path, std::string const& title = {});
}

#endif
