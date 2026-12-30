#include "precompiled.h"

#include "dialog_necromancy.h"

#include "adventure_map.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "button_cache.h"
#include "creature_array.h"
#include "creature_array_wrapper.h"
#include "creature_icon_window.h"
#include "creature_select_window.h"
#include "external_string.h"
#include "format_string.h"
#include "hero.h"
#include "interface_help.h"
#include "key_event.h"
#include "network_manager.h"
#include "network_message.h"
#include "player.h"
#include "replace_keywords.h"
#include "skill.h"
#include "skill_button.h"
#include "skill_properties.h"
#include "standard_fonts.h"
#include "streambuf_operators.h"
#include "text_window.h"

#include "debug_message.h"

DATA_AT(0x00ab9418)
static t_bitmap_group_cache const k_bitmaps("dialog.necromancy");

VA(0x006c6b10, 0x13d)
t_dialog_necromancy::t_dialog_necromancy(t_window* parent)
	: t_dialog_box(parent)
{
	m_bitmaps = k_bitmaps.get();
	m_skill_frames = k_skill_frames.get();
	m_necromancer = NULL;
	m_healer = NULL;
	m_resurrected = NULL;
}

VA(0x006c6dc0, 0x496)
void t_dialog_necromancy::open()
{
	t_screen_point position(0, 0); // Dead in retail (never read)
	t_screen_rect  rect;
	t_screen_rect  button_rect;
	t_screen_rect  extent(0, 0, 0, 0); // Dead in retail (never read)
	std::string    name;

	if (m_necromancer != NULL)
		name = "necromancy";
	if (m_healer != NULL)
	{
		if (!name.empty())
			name += "_and_";
		name += "resurrection";
	}

	rect = m_bitmaps->find(name)->get_rect();
	// The sign is missing here. It does no harm: both pictures with a resurrection begin at 0, 0.
	if (m_healer != NULL)
		create_resurrection(rect.top_left());
	if (m_necromancer != NULL)
		create_necromancy(-rect.top_left());

	t_screen_rect text_rect; // Dead in retail (never used)

	t_help_block const& help = get_help_block("shared");

	button_rect = m_bitmaps->find("ok_button_" + name)->get_rect() - rect.top_left();

	t_button* button = new t_button(g_ok_button.get(), button_rect.top_left(), this, "");

	set_help(button, help, "ok");
	add_close_button(button, k_result_cancel); // the only button: Escape presses it, too
	button->add_hotkey(t_key_event(k_key_enter));
	rect -= rect.top_left();
	rect += (get_parent()->get_client_rect().size() - rect.size()) / 2;
	open_around(rect);
}

VA(0x006c7260, 0x3d)
void t_dialog_necromancy::set_necromancy(t_hero* hero, t_creature_stack* creatures)
{
	m_necromancer = hero;
	m_undead = creatures;
}

VA(0x006c72a0, 0x17)
void t_dialog_necromancy::set_resurrection(t_hero* hero, t_creature_array const& creatures)
{
	m_healer = hero;
	m_resurrected = &creatures;
}

VA(0x006c72c0, 0x57b)
void t_dialog_necromancy::create_item(t_screen_point const& origin, std::string const& name, t_skill_type skill_type,
                                      t_hero const* hero, std::string const& text)
{
	t_screen_rect rect;
	t_skill       skill;

	rect = m_bitmaps->find(name + "_skill_frame")->get_rect();
	skill.type = skill_type;
	skill.mastery = hero->get_skill(skill_type);
	if (skill.mastery < k_mastery_basic)
		skill.mastery = k_mastery_basic;
	create_framed_skill(skill, rect.top_left() + origin, m_skill_frames, this);

	t_bitmap_layer const* layer = m_bitmaps->find(name + "_skill_background");
	// the parent keeps each of them
	t_window*             window = new t_bitmap_layer_window(layer, origin, this);
	t_text_window*        text_window;

	rect = m_bitmaps->find(name + "_skill_text")->get_rect() + origin;
	text_window = new t_text_window(get_font(rect.height() / 2), rect, this, get_name(skill), t_pixel_24(0, 0, 0));
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text_window->set_justification(k_justify_center);

	std::string window_text;

	layer = m_bitmaps->find(name + "_text_background");
	window = new t_bitmap_layer_window(layer, origin, this);
	window_text = text;
	window_text = replace_keywords(window_text, hero);
	rect = m_bitmaps->find(name + "_text")->get_rect() + origin;
	text_window = new t_text_window(get_font(20), rect, this, window_text, t_pixel_24(0, 0, 0));
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text_window->set_justification(k_justify_center);
}

VA(0x006c7840, 0x580)
void t_dialog_necromancy::create_item(t_screen_point const& origin, std::string const& name, t_skill_type skill_type,
                                      t_hero const* hero, t_creature_stack const* creatures, std::string const& text)
{
	t_screen_rect  rect;
	t_screen_rect  creature_rect;
	t_screen_point position; // Dead in retail (never used)

	creature_rect = m_bitmaps->find(name + "_creature")->get_rect() + origin;

	// the parent keeps each of them
	t_window*   window = new t_creature_icon_window(creature_rect, this, creatures, false);
	std::string item_text;
	std::string creature_text;

	creature_text = format_string("%i ", creatures->get_number());
	creature_text += creatures->get_name(false);

	t_bitmap_layer const* layer = m_bitmaps->find(name + "_creature_background");
	t_text_window*        text_window;

	window = new t_bitmap_layer_window(layer, origin, this);
	rect = m_bitmaps->find(name + "_creature_text")->get_rect() + origin;
	text_window = new t_text_window(get_font(rect.height() / 2), rect, this, creature_text, t_pixel_24(0, 0, 0));
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text_window->set_justification(k_justify_center);
	text_window->set_center_vertical();

	item_text = text;
	item_text = replace_keywords(item_text, "%creatures", creature_text);
	create_item(origin, name, skill_type, hero, item_text);
}

DATA_AT(0x00ab9400)
static t_external_string const k_text_necromancy("necromancy.misc");

void t_dialog_necromancy::create_necromancy(t_screen_point const& origin)
{
	create_item(origin, "necromancy", k_skill_necromancy, m_necromancer, m_undead.get(), k_text_necromancy);
}

DATA_AT(0x00ab93e8)
static t_external_string const k_text_resurrection("resurrection.misc");

VA(0x006c7fe0, 0x279)
void t_dialog_necromancy::create_resurrection(t_screen_point const& origin)
{
	assert(m_healer != NULL);
	create_item(origin, "resurrection", k_skill_resurrection, m_healer, k_text_resurrection);

	t_screen_rect rect;

	rect = m_bitmaps->find("resurrection_creatures")->get_rect() + origin;

	t_creature_select_window* window = new t_creature_select_window(rect.top_left(), false, this);

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_stack const& creatures = (*m_resurrected)[i];

		if (creatures.get_number() > 0)
		{
			int index = window->get_count();

			window->add(&creatures, false, false);
			window->set_help_text(index, creatures.get_name(false));
		}
	}
}

// Retail bug: if only one of the two skills had a result, the hero with the other one is sent, too.
// post_combat_victor() asks for that only at its own computer, so the other player reads "raises 0"
// beside an empty picture.
VA(0x006c8260, 0x2d8)
void send_necromancy_results(t_player* player, t_hero* healer, t_creature_array const& resurrected, t_hero* necromancer,
                             t_creature_array const& undead)
{
	try
	{
		t_counted_ptr<t_network_message> message = new t_network_message(k_message_necromancy_results);

		if (healer != NULL)
		{
			put<bool>(*message, true);
			if (!healer->write(*message) || !resurrected.write(*message))
				return;
		}
		else
			put<bool>(*message, false);
		if (necromancer != NULL)
		{
			put<bool>(*message, true);
			if (!necromancer->write(*message) || !undead.write(*message))
				return;
		}
		else
			put<bool>(*message, false);
		if (!get_network_manager()->send(player->get_network_id(), message))
			return;
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
	}
}

VA(0x006c8540, 0x439)
void receive_necromancy_results(t_window* window, t_adventure_map* map, std::streambuf& stream)
{
	try
	{
		t_counted_ptr<t_dialog_necromancy> dialog;

		dialog = new t_dialog_necromancy(window);

		int                                     player_number = map->get_local_player_number();
		t_counted_ptr<t_hero>                   healer;
		t_counted_ptr<t_hero>                   necromancer;
		t_counted_ptr<t_creature_array_wrapper> resurrected;
		t_counted_ptr<t_creature_array_wrapper> undead;

		if (get<bool>(stream))
		{
			healer = new t_hero;
			resurrected = new t_creature_array_wrapper(map, player_number, k_creature_array_wrapper_movement);
			if (!healer->read(stream) || !resurrected->read(stream))
				return;
			dialog->set_resurrection(healer.get(), *resurrected);
		}
		if (get<bool>(stream))
		{
			necromancer = new t_hero;
			undead = new t_creature_array_wrapper(map, player_number, k_creature_array_wrapper_movement);
			if (!necromancer->read(stream) || !undead->read(stream))
				return;
			dialog->set_necromancy(necromancer.get(), &(*undead)[0]);
		}
		dialog->open();
		dialog->run_modal();
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
	}
}
