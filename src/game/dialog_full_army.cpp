#include "precompiled.h"
#include "dialog_full_army.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "army.h"
#include "basic_dialog.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "creature_array.h"
#include "creature_array_window.h"
#include "creature_array_wrapper.h"
#include "dialog_garrison.h"
#include "drag_creature.h"
#include "external_string.h"
#include "handler.h"
#include "interface_help.h"
#include "network_manager.h"
#include "network_message.h"
#include "network_message_processor.h"
#include "player.h"
#include "standard_fonts.h"
#include "streambuf_operators.h"
#include "text_window.h"
#include "turn_duration_timer.h"

#include "debug_message.h"

static bool can_create_army(t_creature_array& army, t_adv_map_point& position);

namespace
{
class t_dialog_full_army : public t_window
{
public:
	t_dialog_full_army(t_window* parent, t_adventure_frame* frame, t_creature_array& army, t_creature_array& creatures);
	// For the army of a player at another computer.
	t_dialog_full_army(t_window* parent, t_adventure_frame* frame, bool can_create, t_creature_array* army,
	                   t_creature_array* creatures);

	void init_dialog();

private:
	void check_drag_drop(t_creature_array_window::t_drag_drop_validate_data const& data, bool& valid);
	void close_click(t_button* button);
	void create_full_army_window();

	t_adventure_frame*           m_frame;
	t_cached_ptr<t_bitmap_group> m_bitmaps;
	bool                         m_can_create_army;
	int                          m_unknown_d4; // Dead in retail (never used): neither the debug build nor Complete names it
	t_creature_array*            m_army;
	t_creature_array_window*     m_army_window;
	bool                         m_is_remote;
	t_creature_array*            m_creatures; // those that found no place
	t_creature_array_window*     m_creature_window;
}; // SIZE(t_dialog_full_army, 0xec)

// Waits until a player at another computer has chosen.
class t_full_army_listener : public t_network_message_processor
{
public:
	t_full_army_listener(t_player* player, t_adventure_frame* frame, t_creature_array* army, t_creature_array* creatures);
	~t_full_army_listener();

	bool wait_for_answer() // false if it did not come
	{
		if (m_dialog->is_open())
			m_dialog->run_modal();
		return !m_has_failed;
	}

	virtual bool process_message(t_counted_ptr<t_network_message> message);

private:
	unsigned long                   m_player_id;
	bool                            m_has_failed;
	t_creature_array*               m_army;
	t_turn_duration_timer_suspender m_timer_suspender;
	t_creature_array*               m_creatures;
	t_counted_ptr<t_basic_dialog>   m_dialog;
};
} // namespace

t_dialog_full_army::t_dialog_full_army(t_window* parent, t_adventure_frame* frame, t_creature_array& army,
                                       t_creature_array& creatures)
	: t_window(k_invisible, parent), m_frame(frame), m_army(&army), m_is_remote(false), m_creatures(&creatures)
{
	t_adv_map_point position;

	m_can_create_army = can_create_army(army, position);
}

t_dialog_full_army::t_dialog_full_army(t_window* parent, t_adventure_frame* frame, bool can_create, t_creature_array* army,
                                       t_creature_array* creatures)
	: t_window(k_invisible, parent), m_frame(frame), m_can_create_army(can_create), m_army(army), m_is_remote(true),
	  m_creatures(creatures)
{
}

DATA_AT(0x00ab91e0)
static t_external_string const k_text_title("title.full_army");
DATA_AT(0x00ab91c8)
static t_external_string const k_text_description("description.full_army");
DATA_AT(0x00ab91b0)
static t_external_string const k_text_new_army_allowed("new_army_allowed.full_army");

VA(0x006b4c30, 0x808)
void t_dialog_full_army::init_dialog()
{
	t_screen_point origin(0, 0);
	t_screen_rect  rect;

	m_bitmaps = k_garrison_bitmaps.get();

	t_bitmap_layer* layer = m_bitmaps->find("background");

	new t_bitmap_layer_window(layer, origin, this);
	create_full_army_window();
	rect = m_bitmaps->find("title")->get_rect() + origin;

	t_text_window* window = new t_text_window(get_font(20), rect, this, k_text_title, t_pixel_24(0, 0, 0));

	window->set_center_horizontal();
	window->set_drop_shadow(false, t_pixel_24(0, 0, 0));

	std::string text;

	if (m_can_create_army)
		text = k_text_new_army_allowed;
	else
		text = k_text_description;
	rect = m_bitmaps->find("text")->get_rect() + origin;
	window = new t_text_window(get_font(18), rect, this, text, t_pixel_24(0, 0, 0));
	window->set_center_horizontal();
	window->set_drop_shadow(false, t_pixel_24(0, 0, 0));

	t_help_block const& help = get_help_block("shared");

	rect = m_bitmaps->find("ok_button")->get_rect();

	t_button* button = new t_button(g_ok_button.get(), rect.top_left(), this, "");

	button->set_click_handler(bound_handler(*this, &t_dialog_full_army::close_click));
	button->add_hotkey(t_key_event(k_key_enter));
	set_help(button, help, "ok");

	t_screen_rect parent_rect = get_parent()->get_client_rect();

	rect = m_bitmaps->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);
}

VA(0x006b5440, 0x1fe)
void t_dialog_full_army::create_full_army_window()
{
	t_screen_point position(0, 0);
	t_screen_rect  rect = m_bitmaps->find("garrison_rings")->get_rect();

	position = rect.top_left();
	position.y += 72; // the other creatures stand above it
	m_army_window = new t_creature_array_window(position, m_army, t_creature_array_window::k_layout_lower, 0, this,
	                                            m_frame, true);
	m_army_window->set_split_can_be_interrupted(false);
	m_creature_window = new t_creature_array_window(rect.top_left(), m_creatures,
	                                                t_creature_array_window::k_layout_upper, 0, this, m_frame, true);
	m_creature_window->set_split_can_be_interrupted(false);
	m_army_window->link_selection(m_creature_window);
	m_creature_window->set_drag_validate_handler(bound_handler(*this, &t_dialog_full_army::check_drag_drop));
	m_army_window->set_drag_validate_handler(bound_handler(*this, &t_dialog_full_army::check_drag_drop));
	m_army_window->select_first();
}

// While no new army can be made, no hero can leave the army for the row of those that found no
// place, also not in exchange; the other way is open.
VA(0x006b5640, 0xbd)
void t_dialog_full_army::check_drag_drop(t_creature_array_window::t_drag_drop_validate_data const& data, bool& valid)
{
	if (m_can_create_army)
	{
		valid = true;
		return;
	}

	t_drag_creature* drag = dynamic_cast<t_drag_creature*>(data.object);

	if (drag != NULL)
	{
		if (drag->get_source_window() == data.window)
		{
			valid = true;
			return;
		}
		if (drag->get_drag_source() == m_army_window)
		{
			if (drag->get_data()->get_hero() != NULL)
				valid = false;
		}
		else
		{
			if ((*data.window->get_army())[data.slot].get_hero() != NULL)
				valid = false;
		}
	}
	else
		valid = true;
}

VA(0x006b5700, 0x160)
void t_dialog_full_army::close_click(t_button* button)
{
	if (m_can_create_army)
	{
		if (!m_is_remote && !m_creatures->empty())
			create_army(*m_army, *m_creatures);
	}
	else
	{
		for (int i = 0; i < t_creature_array::k_size; i++)
		{
			t_artifact_list artifacts;

			(*m_creatures)[i].redistribute_artifacts(*m_army, artifacts);
		}
	}
	close();
}

VA(0x006b5860, 0x19e)
bool create_army(t_creature_array& army, t_creature_array& creatures)
{
	t_adv_map_point position;

	if (!can_create_army(army, position))
		return false;

	t_adventure_map* map = army.get_map();

	if (map == NULL)
		return false;

	t_counted_ptr<t_army> new_army = new t_army(&creatures);

	new_army->set_owner(army.get_owner_number());
	new_army->update_state();
	new_army->place(*map, position);
	return true;
}

VA(0x006b5a00, 0x14d)
t_full_army_listener::t_full_army_listener(t_player* player, t_adventure_frame* frame, t_creature_array* army,
                                           t_creature_array* creatures)
	: m_player_id(player->get_network_id()), m_has_failed(false), m_army(army),
	  m_timer_suspender(frame->get_turn_duration_timer()), m_creatures(creatures)
{
	get_network_manager()->add_message_processor(this);
	m_dialog = new t_basic_dialog(frame);
	m_dialog->set_text(k_waiting_for_remote_player);
	m_dialog->open();
}

VA(0x006b5b50, 0xf0)
t_full_army_listener::~t_full_army_listener()
{
	get_network_manager()->remove_message_processor(this);
	if (m_dialog->is_open())
		m_dialog->close();
}

VA(0x006b5c40, 0x17e)
bool t_full_army_listener::process_message(t_counted_ptr<t_network_message> message)
{
	switch (message->get_type())
	{
	case k_message_player_left:
		if (get<unsigned long>(*message) == m_player_id)
		{
			m_has_failed = true;
			m_dialog->close();
		}
		return false;
	case k_message_army_reduced:
		try
		{
			if (!m_army->read(*message) || !m_creatures->read(*message))
				m_has_failed = true;
		}
		catch (...)
		{
			m_has_failed = true;
		}
		m_dialog->close();
		return true;
	}
	return false;
}

VA(0x006b5dc0, 0x418)
void run_full_army_dialog(t_player* player, t_adventure_frame* frame, t_creature_array& army, t_creature_array& creatures)
{
	if (player == NULL)
		return;
	if (player->is_computer())
		create_army(army, creatures);
	else if (player->is_local())
	{
		t_counted_ptr<t_dialog_full_army> dialog;

		dialog = new t_dialog_full_army(frame, frame, army, creatures);
		dialog->init_dialog();
		dialog->run_modal();
	}
	else
	{
		bool failed = false;

		try
		{
			t_full_army_listener             listener(player, frame, &army, &creatures);
			t_counted_ptr<t_network_message> message = new t_network_message(k_message_full_army);
			t_adv_map_point                  position;

			put<bool>(*message, can_create_army(army, position));
			// Retail bug: the last condition lacks its `!`. After the answer of the other
			// player a new army is made even if no creature is left for it, and after a
			// failure only if one is left.
			if (!army.write(*message) || !creatures.write(*message)
			    || !get_network_manager()->send(player->get_network_id(), message) || listener.wait_for_answer())
				failed = true;
			else if (!creatures.empty())
				create_army(army, creatures);
		}
		catch (std::exception& error)
		{
			DEBUG_MESSAGE(error.what());
			failed = true;
		}
		if (failed)
			create_army(army, creatures);
	}
}

VA(0x006b61e0, 0x6f)
static bool can_create_army(t_creature_array& army, t_adv_map_point& position)
{
	if (army.get_owner() == NULL)
		return false;
	if (!army.get_owner()->can_create_army())
		return false;

	t_adventure_object* object = army.get_adventure_object();

	if (object == NULL)
		return false;
	return object->find_adjacent_space(position, army, false);
}

// Retail bug: a hero who governs a town by Nobility loses it here, as in receive_booty().
VA(0x006b6250, 0x40d)
void receive_full_army(t_adventure_frame* frame, t_adventure_map* map, t_network_message* message)
{
	try
	{
		int player_number = map->get_local_player_number();

		t_counted_ptr<t_creature_array_wrapper> army
			= new t_creature_array_wrapper(map, player_number, k_creature_array_wrapper_movement);
		t_counted_ptr<t_creature_array_wrapper> creatures
			= new t_creature_array_wrapper(map, player_number, k_creature_array_wrapper_movement);
		bool                                    can_create = get<bool>(*message);

		if (!army->read(*message) || !creatures->read(*message))
			return;

		t_counted_ptr<t_dialog_full_army> dialog;

		dialog = new t_dialog_full_army(frame, frame, can_create, army.get(), creatures.get());
		dialog->init_dialog();
		dialog->run_modal();

		t_counted_ptr<t_network_message> answer = new t_network_message(k_message_army_reduced);

		if (!army->write(*answer) || !creatures->write(*answer))
			return;
		get_network_manager()->send(message->get_sender_id(), answer);
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
	}
}
