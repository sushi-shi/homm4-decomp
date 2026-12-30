#include "precompiled.h"

#include "prompt_for_file_name.h"

#include <filesystem>

#include "dialogs/Dialog.h"
#include "dialogs/FileDialog.h"
#include "platform/file.h"

namespace fs = std::filesystem;

std::string editor::get_maps_folder()
{
	return fs::path(platform::file_to_write("Maps/Untitled.h4c")).parent_path().string();
}

bool editor::prompt_for_file_name(std::string const& default_name, std::string const& filter_name, std::string const& extension,
                                  bool is_open, std::string& path, std::string const& title)
{
	dialogs::FileQuestion question;
	std::string installed = platform::installed_maps();
	bool        has_installed = fs::is_directory(installed);

	question.purpose = is_open ? dialogs::FileQuestion::Purpose::Open : dialogs::FileQuestion::Purpose::Save;
	question.title = !title.empty() ? title : is_open ? "Open" : "Save As";
	question.filters = { { filter_name, extension.substr(1) }, { "All Files (*.*)", "" } };
	question.folder = is_open && extension == ".h4c" && has_installed ? installed : get_maps_folder();
	question.name = default_name;
	question.places.push_back({ "My maps", get_maps_folder() });
	if (has_installed)
		question.places.push_back({ "Installed maps", installed });

	auto answer = dialogs::askForFile(question);

	if (!answer)
		return false;
	if (!is_open && platform::belongs_to_installation(*answer))
	{
		dialogs::messageBox("Choose a location outside the installed game to keep its original maps intact.", question.title,
		                    dialogs::Buttons::OK, dialogs::Sign::Warning);
		return false;
	}
	path = *answer;
	return true;
}
