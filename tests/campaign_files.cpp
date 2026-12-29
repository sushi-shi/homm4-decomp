// Exercise the real map reader and writer, without a window or a write to the installed game.
#include "precompiled.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <vector>

#include "bad_type_dialog.h"
#include "campaign_io.h"
#include "editor_campaign.h"
#include "editor_resources.h"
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

	for (auto const& entry : fs::recursive_directory_iterator(platform::file_to_read("Maps")))
		if (entry.is_regular_file() && is_campaign(entry.path()))
			maps.push_back(entry.path());
	std::sort(maps.begin(), maps.end());
	i32 failures = 0;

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
