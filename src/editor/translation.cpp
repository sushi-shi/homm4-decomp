#include "precompiled.h"

#include "translation.h"

#include <iostream>
#include <stdexcept>
#include <string>

#include "editor_campaign.h"
#include "enum_operators.h"
#include "string_import_export.h"
#include "text_tag.h"

namespace
{
	t_text_tag carryin_tag(i32 index, t_text_tag parent)
	{
		return make_text_tag("campaign_carryin_name_" + std::to_string(index), parent);
	}

	void write_multi(std::ostream& out, t_editor_multi_scenario_campaign const& campaign, t_text_tag tag)
	{
		if (campaign.is_name_set() && !campaign.get_name().empty())
		{
			write_text_tag(out, make_text_tag("campaign_name", tag));
			export_text(out, campaign.get_name());
		}
		if (!campaign.get_description().empty())
		{
			write_text_tag(out, make_text_tag("campaign_description", tag));
			export_text(out, campaign.get_description());
		}
		if (campaign.has_carryin())
		{
			i32 index = 0;

			for (auto const& name : campaign.get_carryin_campaigns())
			{
				write_text_tag(out, carryin_tag(index++, tag));
				export_text(out, name);
			}
		}
		auto const& choice = campaign.get_choice();

		if (choice.is_enabled())
		{
			auto checkpoint = make_text_tag("campaign_position_choice_text_checkpoint", tag);

			write_text_tag(out, checkpoint);
			export_text(out, choice.get_text());
			for (t_player_color color = k_player_red; color < k_player_gray; enum_incr(color))
				if (choice.has_custom_help(color))
				{
					write_text_tag(out, checkpoint + color);
					export_text(out, choice.get_help_balloon_text(color));
					export_text(out, choice.get_right_click_text(color));
				}
		}
		for (i32 i = 0; i < campaign.get_map_count(); ++i)
			campaign.get_map(campaign.get_map_id(i)).export_text(out, make_text_tag(std::to_string(i), tag));
	}

	void read_multi(std::istream& in, t_editor_multi_scenario_campaign& campaign, t_text_tag tag)
	{
		if (campaign.is_name_set() && !campaign.get_name().empty())
		{
			read_text_tag(in, make_text_tag("campaign_name", tag));
			campaign.set_name(import_text(in), true);
		}
		if (!campaign.get_description().empty())
		{
			read_text_tag(in, make_text_tag("campaign_description", tag));
			campaign.set_description(import_text(in));
		}
		if (campaign.has_carryin())
		{
			auto names = campaign.get_carryin_campaigns();
			i32 index = 0;

			for (auto& name : names)
			{
				read_text_tag(in, carryin_tag(index++, tag));
				name = import_text(in);
			}
			campaign.set_carryin(names);
		}
		auto choice = campaign.get_choice();

		if (choice.is_enabled())
		{
			auto checkpoint = make_text_tag("campaign_position_choice_text_checkpoint", tag);

			read_text_tag(in, checkpoint);
			choice.set_text(import_text(in));
			for (t_player_color color = k_player_red; color < k_player_gray; enum_incr(color))
				if (choice.has_custom_help(color))
				{
					read_text_tag(in, checkpoint + color);
					auto name = import_text(in);
					auto biography = import_text(in);

					choice.set_custom_help(color, name, biography);
				}
			campaign.set_choice(choice);
		}
		for (i32 i = 0; i < campaign.get_map_count(); ++i)
			campaign.get_map(campaign.get_map_id(i)).import_text(in, make_text_tag(std::to_string(i), tag));
	}
}

void editor::write_translation(std::ostream& out, t_editor_campaign const& campaign)
{
	auto* multiple = dynamic_cast<t_editor_multi_scenario_campaign const*>(&campaign);
	auto tag = make_text_tag(multiple ? "multi" : "single");

	write_text_tag(out, make_text_tag("begin", tag));
	if (multiple)
		write_multi(out, *multiple, tag);
	else
		campaign.get_map(campaign.get_map_id(0)).export_text(out, tag);
	write_text_tag(out, make_text_tag("end", tag));
}

void editor::read_translation(std::istream& in, t_editor_campaign& copy)
{
	auto* multiple = dynamic_cast<t_editor_multi_scenario_campaign*>(&copy);
	auto tag = make_text_tag(multiple ? "multi" : "single");

	try
	{
		read_text_tag(in, make_text_tag("begin", tag));
		if (multiple)
			read_multi(in, *multiple, tag);
		else
			copy.get_map(copy.get_map_id(0)).import_text(in, tag);
		read_text_tag(in, make_text_tag("end", tag));
	}
	catch (t_import_text_error const&)
	{
		throw std::runtime_error("This text file is incomplete or belongs to a different campaign.");
	}
}
