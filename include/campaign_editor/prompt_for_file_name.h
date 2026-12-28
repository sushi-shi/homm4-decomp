// Asks the user for the name of a file to open or to save.
//
// Evidence: all names are ours. The object stands at 0x006186b0, between profile and
// random_monster_experience, where the alphabet puts it. campaign_doc and
// obstacle_brush_customize_page call it.
#ifndef PROMPT_FOR_FILE_NAME_H
#define PROMPT_FOR_FILE_NAME_H

#include <string>

// The dialog starts with the given name, if it is short enough. The extension has its dot. Returns
// false if the user cancels.
bool prompt_for_file_name(std::string const& default_name, std::string const& filter_name,
                          std::string const& extension, bool is_open, std::string& path);

#endif
