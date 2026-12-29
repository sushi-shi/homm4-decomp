// Exercise the real map reader and writer, without a window or a write to the installed game.
#include "precompiled.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "bad_type_dialog.h"
#include "campaign_io.h"
#include "editor_campaign.h"
#include "editor_resources.h"
#include "map_size.h"
#include "translation.h"
#include "platform/file.h"
#include "platform/window.h"
#include "resource_directory.h"

t_bad_type_answer ask_bad_type(t_qualified_adv_object_type const&, t_qualified_adv_object_type const&,
                              std::string const& model_name, t_adv_object_source)
{
	throw std::runtime_error("This object has changed type: " + model_name);
}

namespace
{
	namespace fs = std::filesystem;

	void check(t_editor_campaign& campaign)
	{
		auto& first = campaign.get_map(campaign.get_map_id(0));

		first.set_map_name("A new name");
		first.set_map_description("Testing the campaign editor.");
		std::stringbuf stream;
		editor::write_campaign(stream, campaign, "A new campaign");
		// In a stand-alone scenario the gzip member follows the signature, version and campaign flag.
		if (dynamic_cast<t_editor_single_scenario_campaign*>(&campaign))
		{
			std::string_view const gzip_header("\x1f\x8b\x08\x00\x00\x00\x00\x00\x00\x0b", 10);

			if (stream.view().substr(15, gzip_header.size()) != gzip_header)
				throw std::runtime_error("The scenario's gzip header differs from Complete.");
		}
		auto copy = editor::read_campaign(stream, "A new campaign");

		if (campaign.get_map_count() != copy->get_map_count())
			throw std::runtime_error("The number of scenarios changed.");
		for (i32 i = 0; i < campaign.get_map_count(); ++i)
		{
			auto const& before = campaign.get_map(campaign.get_map_id(i));
			auto const& after = copy->get_map(copy->get_map_id(i));

			if (before.get_size() != after.get_size() || before.get_num_levels() != after.get_num_levels()
			    || before.get_map_name() != after.get_map_name()
			    || before.get_map_description() != after.get_map_description()
			    || before.get_map_difficulty() != after.get_map_difficulty())
				throw std::runtime_error("The scenario properties changed.");
		}
		std::stringstream text;

		editor::write_translation(text, *copy);
		editor::read_translation(text, *copy);
		std::ostringstream translated;

		editor::write_translation(translated, *copy);
		if (text.str() != translated.str())
			throw std::runtime_error("The second translation export differed from the first.");
		std::stringbuf again;
		editor::write_campaign(again, *copy, "A new campaign");
		if (again.str() != stream.str())
			throw std::runtime_error("The second save differed from the first.");
	}

	bool is_campaign(fs::path const& path)
	{
		std::string const ext = path.extension().string();

		return ext == ".h4c" || ext == ".H4C";
	}
}

i32 game_main(char const*)
{
	editor::load_resources();
	std::vector<fs::path> maps;

	for (auto const& entry : fs::recursive_directory_iterator(platform::installed_maps()))
		if (entry.is_regular_file() && is_campaign(entry.path()))
			maps.push_back(entry.path());
	std::sort(maps.begin(), maps.end());
	i32 failures = 0;

	try
	{
		t_editor_multi_scenario_campaign made(k_small_map_size, 1);

		made.insert_map(t_editor_adventure_map(k_small_map_size, 2), 1, made.allocate_map_id());
		made.set_name("Example", true);
		made.set_description("Chapter 1 and chapter 2");
		t_string_vector names;

		names.push_back("Introduction");
		made.set_carryin(names);
		check(made);
	}
	catch (std::exception const& error)
	{
		std::cerr << "New multi-scenario campaign failed: " << error.what() << '\n';
		++failures;
	}
	for (auto const& path : maps)
	{
		try
		{
			std::ifstream input(path, std::ios::binary);
			auto campaign = editor::read_campaign(*input.rdbuf(), path.stem().string());

			check(*campaign);
		}
		catch (std::exception const& error)
		{
			std::cerr << path << ": " << error.what() << '\n';
			++failures;
		}
	}
	std::cout << maps.size() << " installed maps, " << failures << " failures" << std::endl;
	close_resource_directory();
	return failures || maps.empty();
}
