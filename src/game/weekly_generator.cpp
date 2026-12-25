#include "precompiled.h"

#include "weekly_generator.h"

#include "adventure_ai.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "army.h"
#include "basic_dialog.h"
#include "mouse_event.h"
#include "object_registration.h"
#include "player.h"
#include "random.h"
#include "replace_keywords.h"
#include "simple_dialog.h"
#include "streambuf_operators.h"
#include "va.h"

namespace
{
	int const k_map_version = 2;
	int const k_version = 1;
	int const k_gold_instead = 500; // in a week that brings gold instead, which has an even chance
	int const k_daily_income = 75;  // that the materials other than gold count for

	t_register_with_type<t_weekly_generator>         k_registration(k_adv_object_weekly_material_generator);
	t_object_registration<t_random_weekly_generator> k_random_registration(k_adv_object_random_weekly_material_generator);

	DATA(0x00997ff0)
	int const k_production[k_material_count] = { 1000, 10, 10, 5, 5, 5, 5 };

	DATA(0x00a874fc)
	static char const* k_model_names[k_material_count] =
	{
		"",
		"mine.weekly.woodcutters_cottage",
		"mine.weekly.miner's guilds",
		"mine.weekly.crystal pool",
		"mine.weekly.imp pit",
		"mine.weekly.apprentice's lab",
		"mine.weekly.leprechaun"
	};

	inline int to_base_class_save_format_version(int version)
	{
		if (version == 0)
			return 1;
		return 2;
	}

	inline int to_base_class_map_format_version(int version)
	{
		return version;
	}

	inline int random_to_base_class_map_format_version(int version)
	{
		return version;
	}
}

VA(0x008cbd10, 0x1c9)
t_weekly_generator::t_weekly_generator(t_material material, t_player_color color)
	: t_owned_scriptable_adv_object(k_model_names[material])
{
	set_player_color(color);
	m_days_left = 0;
	reset(material);
}

VA(0x008cbfb0, 0x177)
t_weekly_generator::t_weekly_generator(std::string const& model_name, t_qualified_adv_object_type const& type)
	: t_owned_scriptable_adv_object(model_name)
{
	m_days_left = 0;
	reset(static_cast<t_material>(type.major_subtype()));
}

void t_weekly_generator::reset(t_material material)
{
	m_production.material = material;
	m_production.amount = get_production(m_production.material);
	if (m_production.material != k_gold && random(0, 1) == 0)
	{
		m_production.amount = k_gold_instead;
		m_production.material = k_gold;
	}
}

VA(0x008cc130, 0x801)
void t_weekly_generator::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                          t_adventure_frame* frame)
{
	if (!same_team(army->get_owner(), get_owner()))
	{
		if (army->get_living_hero_count() == 0)
		{
			if (army->is_local_human())
				ok_dialog(get_text("no_heroes"));
			return;
		}
		set_owner(army->get_owner_number());
	}
	if (get_owner() == 0)
		return;
	if (m_days_left == 0)
		get_owner()->gain(m_production.material, m_production.amount);
	if (army->get_owner() != 0 && !army->get_owner()->is_computer())
	{
		std::string     text;
		std::string     name = get_name();
		std::string     title; // Dead in retail (never used)
		t_basic_dialog* dialog = new t_basic_dialog(0);

		frame->update();
		if (is_ally(army->get_owner(), get_owner()))
			text = get_text("refused_ally");
		else if (m_days_left == 0)
		{
			dialog->add_material(m_production.material, m_production.amount, true, false);
			text = get_text("initial");
		}
		else
			text = get_text("empty");
		text = replace_keywords(text, m_production.amount, m_production.material);
		text = replace_keywords(text, "%object_name", name);
		dialog->set_text(text);
		dialog->add_ok_button();
		dialog->set_title(get_name());
		dialog->open(get_dialog_bottom(point));
		dialog->run_modal();
	}
	if (m_days_left == 0)
		m_days_left = k_days_in_week;
}

// Retail bug: get_production() and get_material() do not belong together in a week that brings gold
// instead: the amount is that of the gold, the name that of the usual material. No player can see
// it, because the help texts of the game have no amount in them.
VA(0x008cc940, 0x236)
void t_weekly_generator::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	std::string text = get_text("help");

	text = replace_keywords(text, "%object_name", get_name());
	text = replace_keywords(text, get_production(), get_material());
	show_popup_text(text, event.screen_point);
}

int t_weekly_generator::get_production(t_material material)
{
	return k_production[material];
}

VA(0x008ccb80, 0x56)
void t_weekly_generator::place(t_adventure_map& map, t_adv_map_point const& point)
{
	int income;

	t_owned_scriptable_adv_object::place(map, point);
	if (get_major_subtype() == k_gold)
		income = get_production(k_gold) / k_days_in_week;
	else
		income = k_daily_income;
	map.add_to_total_income(income);
}

VA(0x008ccbe0, 0xb6)
void t_weekly_generator::process_new_day()
{
	if (m_days_left > 0)
		m_days_left--;
	if (m_days_left == 0 && get_owner_number() >= 0)
	{
		get_owner()->gain(m_production.material, m_production.amount);
		reset(get_material());
		m_days_left = k_days_in_week;
	}
}

VA(0x008ccca0, 0xd)
void t_weekly_generator::set_owner(int player_number)
{
	t_owned_scriptable_adv_object::set_owner(player_number);
}

int t_weekly_generator::get_version() const
{
	return k_version;
}

VA(0x008cccb0, 0x65)
bool t_weekly_generator::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	t_owned_scriptable_adv_object::read(stream, type, to_base_class_save_format_version(version));
	m_days_left = get<unsigned char>(stream);
	return true;
}

// Retail bug: what the place gives next is not saved. A loaded game draws it again.
VA(0x008ccd20, 0x4d)
bool t_weekly_generator::write(std::streambuf& stream) const
{
	t_owned_scriptable_adv_object::write(stream);
	put<unsigned char>(stream, m_days_left);
	return true;
}

VA(0x008ccd70, 0x6b)
bool t_weekly_generator::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_map_version)
		return false;
	if (!t_owned_scriptable_adv_object::read_from_map(stream, handler, to_base_class_map_format_version(version)))
		return false;
	return true;
}

VA(0x008ccde0, 0x68)
float t_weekly_generator::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	if (army.get_living_hero_count() == 0)
		return 0.0f;

	t_player*                player = army.get_owner();
	t_material_values const& values = player->get_material_values();

	return values[m_production.material] * m_production.amount * 1.2f * ai.scale_for_aggression(player, get_owner());
}

VA(0x008cce50, 0x166)
t_random_weekly_generator::t_random_weekly_generator(std::string const& model_name)
	: t_owned_scriptable_adv_object(model_name)
{
}

VA(0x008cd090, 0xfb)
void t_random_weekly_generator::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_counted_ptr<t_weekly_generator> generator;
	t_material                        material = random(k_wood, k_gems);

	generator = new t_weekly_generator(material, get_player_color());
	copy_events(*generator, *this);
	generator->place(map, point);
}

// Evidence: folded with t_weekly_generator::read_from_map.
bool t_random_weekly_generator::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_map_version)
		return false;
	if (!t_owned_scriptable_adv_object::read_from_map(stream, handler, random_to_base_class_map_format_version(version)))
		return false;
	return true;
}
