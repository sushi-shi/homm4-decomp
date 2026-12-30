#include "precompiled.h"

#include "settings.h"

#include <charconv>
#include <fstream>
#include <iostream>
#include <map>

#include "pending_file.h"
#include "platform/file.h"

namespace
{
	char const k_file[] = "campaign_editor.settings";
	char const* const k_recent_names[editor::k_recent_files] = { "file1", "file2", "file3", "file4" };

	struct t_flag
	{
		char const* name;
		bool editor::t_settings::* value;
	};

	struct t_number
	{
		char const* name;
		i32 editor::t_settings::* value;
	};

	t_flag const k_flags[] = {
		{ "toolbar", &editor::t_settings::toolbar },           { "status_bar", &editor::t_settings::status_bar },
		{ "overview", &editor::t_settings::overview },         { "tool_options", &editor::t_settings::tool_options },
		{ "palettes", &editor::t_settings::palettes },
	};

	t_number const k_numbers[] = {
		{ "palette_group", &editor::t_settings::palette_group },
		{ "palette", &editor::t_settings::palette },
	};

	using t_lines = std::map<std::string, std::string>;

	// A number that somebody has spoiled counts as missing.
	i32 number(t_lines const& lines, char const* name, i32 otherwise, i32 lowest, i32 highest)
	{
		auto line = lines.find(name);
		i32 value = 0;

		if (line == lines.end())
			return otherwise;
		auto const& text = line->second;
		auto result = std::from_chars(text.data(), text.data() + text.size(), value);

		return result.ec == std::errc() && value >= lowest && value <= highest ? value : otherwise;
	}
}

void editor::t_settings::add_recent_file(std::string const& path)
{
	std::erase(recent_files, path);
	recent_files.insert(recent_files.begin(), path);
	if (recent_files.size() > k_recent_files)
		recent_files.pop_back();
}

editor::t_settings& editor::get_settings()
{
	static t_settings settings;

	return settings;
}

void editor::read_settings()
{
	t_settings settings;
	t_lines lines;
	std::ifstream file(platform::file_to_read(k_file));

	for (std::string line; std::getline(file, line);)
		if (auto sign = line.find('='); sign != std::string::npos)
			lines[line.substr(0, sign)] = line.substr(sign + 1);
	for (char const* name : k_recent_names)
		if (auto line = lines.find(name); line != lines.end() && !line->second.empty())
			settings.recent_files.push_back(line->second);
	for (auto const& flag : k_flags)
		settings.*flag.value = number(lines, flag.name, settings.*flag.value, 0, 1) != 0;
	for (auto const& item : k_numbers)
		settings.*item.value = number(lines, item.name, settings.*item.value, 0, 1'000);
	settings.window.width = number(lines, "window_width", settings.window.width, 100, 20'000);
	settings.window.height = number(lines, "window_height", settings.window.height, 100, 20'000);
	settings.window.maximized = number(lines, "window_maximized", 0, 0, 1) != 0;
	if (lines.count("window_x") && lines.count("window_y"))
		settings.window.place = dialogs::Point{ number(lines, "window_x", 0, -100'000, 100'000),
			                                    number(lines, "window_y", 0, -100'000, 100'000) };
	get_settings() = settings;
}

void editor::write_settings()
{
	auto const& settings = get_settings();

	try
	{
		write_player_file(k_file, [&](std::filebuf& output) {
			std::ostream file(&output);

			for (size_t i = 0; i < settings.recent_files.size(); ++i)
				file << k_recent_names[i] << '=' << settings.recent_files[i] << '\n';
			for (auto const& flag : k_flags)
				file << flag.name << '=' << settings.*flag.value << '\n';
			for (auto const& item : k_numbers)
				file << item.name << '=' << settings.*item.value << '\n';
			file << "window_width=" << settings.window.width << "\nwindow_height=" << settings.window.height
			     << "\nwindow_maximized=" << settings.window.maximized << '\n';
			if (settings.window.place)
				file << "window_x=" << settings.window.place->x << "\nwindow_y=" << settings.window.place->y << '\n';
			return bool(file);
		});
	}
	catch (std::exception const& error)
	{
		std::cerr << error.what() << '\n';
	}
}
