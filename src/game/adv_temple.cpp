#include "precompiled.h"

#include "adv_temple.h"

#include "adventure_frame.h"
#include "adventure_sounds.h"
#include "alignment_relationship.h"
#include "army.h"
#include "basic_dialog.h"
#include "creature_ability.h"
#include "creature_array.h"
#include "creature_icon_window.h"
#include "creature_stack.h"
#include "external_string.h"
#include "format_string.h"
#include "mana_source.h"
#include "morale_icon_window.h"
#include "mouse_event.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "random.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"
#include "standard_fonts.h"
#include "streambuf_operators.h"
#include "text_window.h"
#include "va.h"

#include <assert.h>

enum t_temple_result
{
	k_temple_negative, // nobody can pray here
	k_temple_empty,    // all have done it
	k_temple_some,     // the army also has creatures that cannot
	k_temple_positive
};

namespace
{
	int const k_random_map_version = 1;

	DATA(0x00a4f9a4)
	char const* k_model_name[] =
	{
		"moral-luck boosters.Temple of Light",
		"moral-luck boosters.Temple of Order",
		"moral-luck boosters.Temple of Darkness",
		"moral-luck boosters.Temple of Chaos",
		"moral-luck boosters.Temple of Nature"
	};

	t_object_registration<t_adv_temple>    k_registration(k_adv_object_temple);
	t_object_registration<t_random_temple> k_random_registration(k_adv_object_random_temple);
}

static void            show_bonus(t_creature_stack& stack, int amount, t_qualified_adv_object_type const& type, t_basic_dialog* dialog);
static t_temple_result get_result(t_army const* army, t_town_type alignment, t_qualified_adv_object_type const& type);

VA(0x00472490, 0x111)
t_adv_temple::t_adv_temple(std::string const& model_name)
	: t_stationary_adventure_object(model_name)
{
}

VA(0x00472640, 0x19f)
t_adv_temple::t_adv_temple(t_town_type alignment)
	: t_stationary_adventure_object(k_model_name[alignment])
{
}

VA(0x004727e0, 0x584)
void t_adv_temple::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                    t_adventure_frame* frame)
{
	bool              has_effect = false;
	bool              is_refused = true;
	bool              has_unaffected = false; // Dead in retail (never read)
	t_creature_array& creatures = army->get_creatures();
	std::string       text;
	t_basic_dialog*   dialog = new t_basic_dialog(0); // Retail bug: for an army of the computer it is never deleted
	int               i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		if (creatures[i].get_number() == 0)
			continue;
		if (creatures[i].is_dead())
			continue;

		t_alignment_relationship relationship = get_alignment_relationship(creatures[i].get_alignment(), get_alignment());

		if (!creatures[i].has_temporary_bonus(get_type()) && !creatures[i].has_ability(k_ability_mechanical)
		    && !creatures[i].has_ability(k_ability_undead))
		{
			switch (relationship)
			{
			case k_alignment_same:
				show_bonus(creatures[i], 2, get_type(), dialog);
				has_effect = true;
				break;
			case k_alignment_adjacent:
				show_bonus(creatures[i], 1, get_type(), dialog);
				has_effect = true;
				break;
			}
		}
		if (relationship <= k_alignment_adjacent)
			is_refused = false;
	}
	if (!army->get_owner()->is_computer())
	{
		if (is_refused)
			text = get_text("pray.negative");
		else if (!has_effect)
			text = get_text("pray.empty");
		else
			text = get_text("pray.positive");
		dialog->set_text(text, k_justify_center);
		dialog->add_ok_button();
		dialog->set_title(get_name());
		dialog->open(get_dialog_bottom(point), true, k_align_bottom, false);

		t_sound_cache music = get_music_playing();

		stop_music();
		get_dialog_sound(k_dialog_sound_morale)->play(get_sound_volume(), false, false);
		dialog->run_modal(false);
		play_music(music);
	}
}

VA(0x00472d70, 0x3f2)
static void show_bonus(t_creature_stack& stack, int amount, t_qualified_adv_object_type const& type, t_basic_dialog* dialog)
{
	t_screen_rect  rect;
	t_screen_point center;

	stack.add_bonus(k_stat_morale, amount, type);

	t_window*              window = new t_window(t_screen_rect(0, 0, 0, 0), t_window::k_invisible, dialog);
	t_morale_icon_display* icon = new t_morale_icon_display(t_screen_rect(0, 0, 34, 34), window, 0);

	icon->set_value(amount);

	center.x = icon->get_width() / 2;
	center.y = icon->get_height() + 5;

	int const     k_text_width = 34;
	int const     k_text_height = 18;
	std::string   text;
	t_screen_rect text_rect(-k_text_width / 2, 0, k_text_width / 2, k_text_height);

	text_rect += center;

	text = format_string("+%i", amount);

	t_text_window* text_window =
		new t_text_window(get_font(text_rect.height()), text_rect, window, text, t_pixel_24(0, 0, 0), false, false);

	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal(true);
	center.y = text_rect.bottom + 5;

	rect = t_screen_rect(0, 0, 52, 52);

	t_creature_icon_window* portrait = new t_creature_icon_window(rect, window, &stack, false);

	rect = portrait->get_client_rect();
	rect -= t_screen_point(rect.width() / 2, 0);
	rect += center;
	portrait->move(rect, true);
	window->set_size_from_children();
	dialog->add_display_window(window, stack.get_name(false, -1));
}

VA(0x00473170, 0x423)
void t_adv_temple::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	t_army*     army = frame->get_selected_army();
	std::string text;

	if (army == 0)
		text = get_text("help.pray.some");
	else
	{
		t_temple_result result = get_result(army, get_alignment(), get_type());

		switch (result)
		{
		case k_temple_negative:
			text = get_text("help.pray.negative");
			break;
		case k_temple_empty:
			text = get_text("help.pray.empty");
			break;
		case k_temple_some:
			text = get_text("help.pray.some");
			break;
		default:
			text = get_text("help.pray.positive");
			break;
		}
	}
	show_popup_text(text, event.screen_point);
}

VA(0x004735a0, 0xce)
static t_temple_result get_result(t_army const* army, t_town_type alignment, t_qualified_adv_object_type const& type)
{
	bool                    has_effect = false;
	bool                    is_refused = true;
	bool                    has_unaffected = false;
	t_creature_array const& creatures = army->get_creatures();
	int                     i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		if (creatures[i].get_number() == 0)
			continue;

		t_alignment_relationship relationship = get_alignment_relationship(creatures[i].get_alignment(), alignment);

		if (relationship < k_alignment_might)
		{
			is_refused = false;
			if (!creatures[i].has_temporary_bonus(type) && !creatures[i].has_ability(k_ability_mechanical)
			    && !creatures[i].has_ability(k_ability_undead))
				has_effect = true;
		}
		else
			has_unaffected = true;
	}
	if (is_refused)
		return k_temple_negative;
	if (!has_effect)
		return k_temple_empty;
	if (has_unaffected)
		return k_temple_some;
	return k_temple_positive;
}

VA(0x00473670, 0x23d)
std::string t_adv_temple::get_balloon_help() const
{
	t_adventure_frame* frame = get_adventure_frame();
	t_army*            army = frame->get_selected_army();
	std::string        text;

	text = get_name();
	if (army == 0)
		return text;

	t_temple_result result = get_result(army, get_alignment(), get_type());

	if (result == k_temple_empty || result == k_temple_negative)
	{
		text += "\n";
		text += k_text_no_benefit;
	}
	return text;
}

VA(0x004738b0, 0x12a)
t_random_temple::t_random_temple(std::string const& model_name)
	: t_stationary_adventure_object(model_name), m_alignment(k_town_life), m_linkage_data(true)
{
}

VA(0x00473aa0, 0x73)
bool t_random_temple::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_random_map_version)
		return false;
	if (version > 0)
	{
		if (!m_linkage_data.read_from_map(stream))
			return false;
	}
	else
		m_linkage_data.reset();
	return true;
}

VA(0x00473b20, 0xe0)
bool t_random_temple::preplacement(t_adventure_map& map, int pass)
{
	if (t_stationary_adventure_object::preplacement(map, pass))
		return true;
	switch (m_linkage_data.get_link_alignment(map, pass))
	{
	case t_linkage_data::k_link_life:
		m_alignment = k_town_life;
		return false;
	case t_linkage_data::k_link_order:
		m_alignment = k_town_order;
		return false;
	case t_linkage_data::k_link_death:
		m_alignment = k_town_death;
		return false;
	case t_linkage_data::k_link_chaos:
		m_alignment = k_town_chaos;
		return false;
	case t_linkage_data::k_link_nature:
		m_alignment = k_town_nature;
		return false;
	case t_linkage_data::k_link_not_ready:
		return true;
	default:
		// k_link_random, the answer for every object without a link, comes here too, so a debug build stops at every
		// ordinary random temple. That is odd, but the build of 2002 does not decide it: `case k_link_random:` behind
		// the assertion has the same size and the same calls.
		assert(false);
		m_alignment = random(k_town_might);
		break;
	}
	return false;
}

VA(0x00473c00, 0x6f)
void t_random_temple::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_adv_temple* temple = new t_adv_temple(m_alignment);

	temple->place(map, point);
}
