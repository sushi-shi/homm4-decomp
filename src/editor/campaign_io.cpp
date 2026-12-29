// The document header changed at version 21. Earlier files contain one map in
// the same stream. A current file has a campaign flag and a compressed stream per map.
#include "precompiled.h"

#include "campaign_io.h"

#include <cstring>
#include <stdexcept>

#include "compressed_filter.h"
#include "editor_campaign.h"
#include "streambuf_operators.h"
#include "transition_calculator.h"

namespace
{
	i32 const k_first_file_version = 3;
	i32 const k_file_version = 22;
	char const k_signature[] = "H4CAMPAIGN";

	void update_transitions(t_editor_adventure_map& map)
	{
		t_transition_calculator calculator;
		i32 size = map.get_size();
		i32 levels = map.get_num_levels();
		t_level_map_point_2d point;

		for (point.level = 0; point.level < levels; ++point.level)
		{
			for (point.row = 0; point.row < size; ++point.row)
			{
				i32 start = map.get_row_start(point.row);
				i32 end = map.get_row_end(point.row);

				for (point.column = start; point.column < end; ++point.column)
					calculator.set_transitions(map, point);
			}
		}
	}
}

std::unique_ptr<t_editor_campaign> editor::read_campaign(std::streambuf& stream, std::string const& name)
{
	i32 version;
	std::unique_ptr<t_editor_campaign> campaign;

	{
		t_inflate_filter header(stream);
		char signature[sizeof(k_signature) - 1];

		if (header.sgetn(signature, sizeof(signature)) != sizeof(signature)
		    || std::memcmp(signature, k_signature, sizeof(signature)) != 0)
			throw std::runtime_error("This file is not a Heroes IV campaign or scenario.");
		version = get<i32>(header);
		if (version < k_first_file_version || version > k_file_version)
			throw std::runtime_error("Unsupported campaign version " + std::to_string(version));
		if (version < 21)
		{
			t_editor_adventure_map map(header, version, name);

			return std::make_unique<t_editor_single_scenario_campaign>(map);
		}
	}
	if (get<u8>(stream))
		campaign = std::make_unique<t_editor_multi_scenario_campaign>(stream);
	else
		campaign = std::make_unique<t_editor_single_scenario_campaign>(stream);
	if (campaign->get_map_count() == 0)
		throw std::runtime_error("The campaign has no scenarios.");
	if (version < 22)
	{
		for (i32 i = 0; i < campaign->get_map_count(); ++i)
			update_transitions(campaign->get_map(campaign->get_map_id(i)));
	}
	return campaign;
}

void editor::write_campaign(std::streambuf& stream, t_editor_campaign& campaign, std::string const& name)
{
	if (stream.sputn(k_signature, sizeof(k_signature) - 1) != sizeof(k_signature) - 1)
		throw std::runtime_error("Could not write the campaign signature.");
	stream << k_file_version;
	if (auto* multiple = dynamic_cast<t_editor_multi_scenario_campaign*>(&campaign))
	{
		if (!multiple->is_name_set())
			multiple->set_name(name, true);
		stream << true;
		if (!multiple->write(stream))
			throw std::runtime_error("Could not write all the scenarios in the campaign.");
	}
	else
	{
		auto& single = dynamic_cast<t_editor_single_scenario_campaign&>(campaign);

		if (!single.get_map().is_map_name_set())
			single.get_map().set_map_name(name);
		stream << false;
		if (!single.write(stream))
			throw std::runtime_error("Could not write the scenario.");
	}
}
