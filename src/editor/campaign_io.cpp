// The document header changed at version 21. Earlier files contain one map in
// the same stream. A current file has a campaign flag and a compressed stream per map.
#include "precompiled.h"

#include "campaign_io.h"

#include <cstring>
#include <stdexcept>
#include <variant>

#include "campaign_editor_strings.h"
#include "compressed_filter.h"
#include "editor_campaign.h"
#include "expansion_version.h"
#include "external_string.h"
#include "format_string.h"
#include "replace_keywords.h"
#include "streambuf_operators.h"
#include "transition_calculator.h"

namespace
{
	i32 const k_first_file_version = 3;
	i32 const k_file_version_with_campaigns = 21;
	i32 const k_file_version = 22;
	char const k_signature[] = "H4CAMPAIGN";

	t_external_string const k_gathering_storm_required_str("gathering_storm_required_error");
	t_external_string const k_x2_required_str("x2_required_error");

	using t_fault = editor::t_campaign_file_error::t_fault;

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

	using t_single = std::unique_ptr<t_editor_single_scenario_campaign>;

	// What follows the header: the only map of an old file, or the kind of the campaign.
	struct t_kind
	{
		i32 version;
		bool multiple;
	};

	std::variant<t_single, t_kind> read_beginning(std::streambuf& stream, std::string const& name)
	{
		i32 version;

		{
			t_inflate_filter header(stream);
			char signature[sizeof(k_signature) - 1];

			if (header.sgetn(signature, sizeof(signature)) != sizeof(signature)
			    || std::memcmp(signature, k_signature, sizeof(signature)) != 0)
				throw editor::t_campaign_file_error(t_fault::invalid);
			version = get<i32>(header);
			if (version < k_first_file_version || version > k_file_version)
				throw editor::t_campaign_file_error(t_fault::version, version);
			if (version < k_file_version_with_campaigns)
			{
				t_editor_adventure_map map(header, version, name);

				return std::make_unique<t_editor_single_scenario_campaign>(map);
			}
		}
		return t_kind{ version, get<u8>(stream) != 0 };
	}

	template <class t_campaign>
	std::unique_ptr<t_campaign> read_maps(std::streambuf& stream, i32 version)
	{
		auto campaign = std::make_unique<t_campaign>(stream);

		if (version < k_file_version)
			for (i32 i = 0; i < campaign->get_map_count(); ++i)
				update_transitions(campaign->get_map(campaign->get_map_id(i)));
		return campaign;
	}

	// The classes below the campaign have many ways to say that a file ends early or makes no sense.
	template <class t_read>
	auto checked(t_read read)
	{
		try
		{
			return read();
		}
		catch (t_editor_adventure_map::t_unsupported_campaign_version const& failure)
		{
			throw editor::t_campaign_file_error(failure.get_version() == k_gathering_storm ? t_fault::needs_gathering_storm
			                                                                               : t_fault::needs_winds_of_war);
		}
		catch (t_editor_adventure_map::t_load_failure const&)
		{
		}
		catch (t_editor_multi_scenario_campaign::t_load_failure const&)
		{
		}
		catch (t_editor_single_scenario_campaign::t_load_failure const&)
		{
		}
		catch (t_streambuf_read_failure const&)
		{
		}
		catch (t_inflate_filter::t_data_error const&)
		{
		}
		throw editor::t_campaign_file_error(t_fault::invalid);
	}
}

editor::t_campaign_file_error::t_campaign_file_error(t_fault fault, i32 version)
	: m_fault(fault), m_version(version), m_text(k_failed_to_load_campaign_file_str.get())
{
}

std::string editor::t_campaign_file_error::text(std::string const& path) const
{
	switch (m_fault)
	{
	case t_fault::version:
		return format_string(k_incorrect_campaign_version_str.get(), path.c_str(), k_file_version, m_version);
	case t_fault::needs_gathering_storm: return k_gathering_storm_required_str;
	case t_fault::needs_winds_of_war: return k_x2_required_str;
	case t_fault::several_scenarios: return replace_keywords(k_file_is_not_single_scenario_fmt_str, "%file_name", path);
	case t_fault::invalid: break;
	}
	return format_string(k_campaign_file_invalid_fmt_str.get(), path.c_str());
}

std::unique_ptr<t_editor_campaign> editor::read_campaign(std::streambuf& stream, std::string const& name)
{
	return checked([&]() -> std::unique_ptr<t_editor_campaign> {
		auto beginning = read_beginning(stream, name);

		if (auto* map = std::get_if<t_single>(&beginning))
			return std::move(*map);
		auto kind = std::get<t_kind>(beginning);

		if (kind.multiple)
			return read_maps<t_editor_multi_scenario_campaign>(stream, kind.version);
		return read_maps<t_editor_single_scenario_campaign>(stream, kind.version);
	});
}

// Retail bug: a scenario that was saved between versions 21 and 22 gets no new transitions of its ground here, as it does
// when it is opened.
std::unique_ptr<t_editor_single_scenario_campaign> editor::read_scenario(std::streambuf& stream, std::string const& name)
{
	return checked([&] {
		auto beginning = read_beginning(stream, name);

		if (auto* map = std::get_if<t_single>(&beginning))
			return std::move(*map);
		if (std::get<t_kind>(beginning).multiple)
			throw t_campaign_file_error(t_fault::several_scenarios);
		return std::make_unique<t_editor_single_scenario_campaign>(stream);
	});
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
