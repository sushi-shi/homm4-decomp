#include "precompiled.h"
#include "dialog_booty.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "artifact.h"
#include "basic_dialog.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "creature_array.h"
#include "creature_array_window.h"
#include "creature_array_wrapper.h"
#include "external_string.h"
#include "format_string.h"
#include "handler.h"
#include "interface_help.h"
#include "minimum_maximum.h"
#include "network_manager.h"
#include "network_message.h"
#include "network_message_processor.h"
#include "player.h"
#include "report_combat_results.h"
#include "standard_fonts.h"
#include "streambuf_operators.h"
#include "text_window.h"
#include "turn_duration_timer.h"

#include "debug_message.h"
// Chosen for the match, not proven: the place of this line among the others.
#include <assert.h>

DATA_AT(0x00ab8060)
static t_button_cache k_item_frame("button.frame_44");

namespace
{
DATA_AT(0x00ab8070)
t_bitmap_group_cache k_bitmaps("dialog.booty");

// Keeps the dialog as long as an artifact hangs on the mouse.
class t_holding_drag_artifact : public t_drag_artifact
{
public:
	t_holding_drag_artifact(t_artifact const& artifact, t_drag_artifact_source* source, t_dialog_booty* dialog);

private:
	t_counted_ptr<t_dialog_booty> m_dialog;
}; // SIZE(t_holding_drag_artifact, 0x130)

// Evidence: an ordinary function in the debug build. It is expanded everywhere.
t_holding_drag_artifact::t_holding_drag_artifact(t_artifact const& artifact, t_drag_artifact_source* source, t_dialog_booty* dialog)
	: t_drag_artifact(artifact, source), m_dialog(dialog)
{
}

// Waits until a player at another computer has distributed the booty.
class t_booty_answer_listener : public t_network_message_processor
{
public:
	t_booty_answer_listener(t_adventure_map* map, t_player* player, t_adventure_frame* frame, t_creature_array* creatures);
	~t_booty_answer_listener();

	virtual bool process_message(t_counted_ptr<t_network_message> message);
	bool         wait_for_answer() // false if it did not come
	{
		if (m_dialog->is_open())
			m_dialog->run_modal();
		return !m_has_failed;
	}

private:
	t_adventure_map*                m_map;
	t_creature_array*               m_creatures;
	bool                            m_has_failed;
	unsigned long                   m_player_id;
	t_turn_duration_timer_suspender m_timer_suspender;
	t_counted_ptr<t_basic_dialog>   m_dialog;
};
}

VA(0x00674a00, 0x14d)
t_booty_answer_listener::t_booty_answer_listener(t_adventure_map* map, t_player* player, t_adventure_frame* frame,
                                                 t_creature_array* creatures)
	: m_map(map), m_creatures(creatures), m_has_failed(false), m_player_id(player->get_network_id()),
	  m_timer_suspender(frame->get_turn_duration_timer())
{
	get_network_manager()->add_message_processor(this);
	m_dialog = new t_basic_dialog(frame);
	m_dialog->set_text(k_waiting_for_remote_player);
	m_dialog->open();
}

VA(0x00674c40, 0xf0)
t_booty_answer_listener::~t_booty_answer_listener()
{
	get_network_manager()->remove_message_processor(this);
	if (m_dialog->is_open())
		m_dialog->close();
}

VA(0x00674d30, 0x154)
bool t_booty_answer_listener::process_message(t_counted_ptr<t_network_message> message)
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
	case k_message_booty_distributed:
		if (!m_creatures->read(*message))
			m_has_failed = true;
		else
			m_creatures->read_postplacement(*m_map);
		m_dialog->close();
		return true;
	}
	return false;
}

// Which places are used for a number of artifacts:
//
//     1  . . # . .
//     2  . # . # .
//     3  . # # # .
//     4  . # # # #
//     5  # # # # #
DATA_AT(0x00985bd0)
static bool const k_place_used[t_dialog_booty::k_max_display][t_dialog_booty::k_max_display] = {
	{ false, false, true, false, false }, { false, true, false, true, false }, { false, true, true, true, false },
	{ false, true, true, true, true },    { true, true, true, true, true }
};

VA(0x00674e90, 0x1054)
t_dialog_booty::t_dialog_booty(t_window* parent, t_adventure_frame* frame, t_creature_array& creatures,
                               t_artifact_list& artifacts, std::string const& title, std::string const& text)
	: t_window(k_invisible, parent), m_artifacts(&artifacts), m_creatures(&creatures)
{
	m_first = 0;
	m_dragged = -1;
	assert(m_artifacts->size() > 0);
	assert(!m_creatures->empty());
	m_bitmaps = k_bitmaps.get();

	t_help_block const&   help = get_help_block("booty");
	t_bitmap_layer const* layer = m_bitmaps->find("background");
	t_window*             background = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this);
	t_text_window*        text_window;

	layer = m_bitmaps->find("title");
	text_window = new t_text_window(get_font(20), layer->get_rect(), background, title, t_pixel_24(0, 0, 0));
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text_window->set_justification(k_justify_center);

	layer = m_bitmaps->find("text");
	text_window = new t_text_window(get_font(16), layer->get_rect(), background, text, t_pixel_24(0, 0, 0));
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text_window->set_justification(k_justify_center);

	t_button* button;

	layer = m_bitmaps->find("ok_button");
	button = new t_button(g_ok_button.get(), layer->get_rect().top_left(), background, "");
	button->set_click_handler(discard_argument<t_button*>(bound_handler(*this, &t_dialog_booty::ok_clicked)));
	button->add_hotkey(t_key_event(k_key_enter));
	set_help(button, help, "ok");

	layer = m_bitmaps->find("creature_rings");
	m_creature_window = new t_creature_array_window(layer->get_rect().top_left(), m_creatures,
	                                                t_creature_array_window::k_layout_single, 0, background, frame, true);
	m_creature_window->set_allow_drags(false);

	int                            count = minimum<int>(k_max_display, m_artifacts->size());
	t_cached_ptr<t_button_bitmaps> frame_bitmaps = k_item_frame.get();
	t_screen_rect                  icon_rect = frame_bitmaps->find("icon")->get_rect();
	t_bitmap_layer const*          released = frame_bitmaps->find("released");
	t_bitmap_layer const*          highlighted = frame_bitmaps->find("highlighted");

	for (int i = 0; i < k_max_display; i++)
	{
		if (k_place_used[count - 1][i])
		{
			std::string   name = format_string("icon_%i", i + 1);
			t_screen_rect rect = m_bitmaps->find(name)->get_rect();

			m_displays[i].m_frame = new t_bitmap_layer_window(released, rect.top_left(), background);
			m_displays[i].m_highlight = new t_bitmap_layer_window(highlighted, rect.top_left(), background);
			m_displays[i].m_source
				= new t_drag_artifact_source(rect + icon_rect.top_left(), k_artifact_slot_none, this, background);
		}
	}

	if (m_artifacts->size() > k_max_display)
	{
		m_left_button = create_button(m_bitmaps, "left", background, t_screen_point(0, 0));
		m_left_button->set_click_handler(discard_argument<t_button*>(bound_handler(*this, &t_dialog_booty::scroll_left)));
		set_help(m_left_button.get(), help, "scroll_left");
		m_right_button = create_button(m_bitmaps, "right", background, t_screen_point(0, 0));
		m_right_button->set_click_handler(discard_argument<t_button*>(bound_handler(*this, &t_dialog_booty::scroll_right)));
		// Retail bug: neither button has a help text. The table calls them "left" and "right", and
		// the name for the right button is given to the left one.
		set_help(m_left_button.get(), help, "scroll_right");
	}

	t_screen_rect rect = m_bitmaps->get_rect();

	rect += (get_parent()->get_client_rect().size() - rect.size()) / 2;
	init(rect);
	update_booty_display();
}

// Evidence: folded with t_army_dialog_base::on_close.
void t_dialog_booty::on_close()
{
	cancel_drag();
}

VA(0x006760d0, 0x47)
void t_dialog_booty::ok_clicked()
{
	if (m_artifacts->size() > 0)
		auto_distribute_booty(*m_creatures, *m_artifacts);
	close();
}

VA(0x00676120, 0x17)
void t_dialog_booty::scroll_left()
{
	if (m_first > 0)
	{
		m_first--;
		update_booty_display();
	}
}

VA(0x00676140, 0x41)
void t_dialog_booty::scroll_right()
{
	if (m_first + k_max_display < m_artifacts->size())
	{
		m_first++;
		update_booty_display();
	}
}

VA(0x00676190, 0x2bd)
void t_dialog_booty::update_booty_display()
{
	if (m_artifacts->empty())
	{
		close();
		return;
	}
	m_first = minimum(m_first, maximum<int>(m_artifacts->size() - k_max_display, 0));

	int index = m_first;

	for (int i = 0; i < k_max_display; i++)
	{
		if (m_displays[i].m_source)
		{
			bool is_dragged = false;

			if (index >= m_artifacts->size() || index == m_dragged)
			{
				m_displays[i].m_source->set(t_artifact(), 0, 0);
				if (index >= m_artifacts->size())
					m_displays[i].m_index = -1;
				else
				{
					is_dragged = true;
					m_displays[i].m_index = m_dragged;
				}
			}
			else
			{
				m_displays[i].m_source->set((*m_artifacts)[index], 0, 0);
				m_displays[i].m_index = index;
			}
			m_displays[i].m_frame->set_visible(!is_dragged);
			m_displays[i].m_highlight->set_visible(is_dragged);
			index++;
		}
	}
	if (m_left_button != 0)
		m_left_button->set_visible(m_artifacts->size() > k_max_display);
	if (m_right_button != 0)
		m_right_button->set_visible(m_artifacts->size() > k_max_display);
}

void t_dialog_booty::accept_artifact_drag(t_drag_artifact* drag, t_drag_artifact_source* source)
{
}

VA(0x00676450, 0xca)
void t_dialog_booty::begin_artifact_drag(t_drag_artifact_source* source)
{
	int i = 0;

	while (i < k_max_display && source != m_displays[i].m_source)
		i++;
	if (i == k_max_display)
	{
		assert(false);
		return;
	}
	m_dragged = m_displays[i].m_index;

	t_drag_artifact* drag = new t_holding_drag_artifact((*m_artifacts)[m_dragged], source, this);

	begin_drag(drag);
	update_booty_display();
}

VA(0x00676520, 0x15)
void t_dialog_booty::restore(t_drag_artifact_source* source)
{
	m_dragged = -1;
	update_booty_display();
}

VA(0x00676540, 0xb)
void t_dialog_booty::update_artifacts()
{
	update_booty_display();
}

VA(0x00676550, 0x102)
void t_dialog_booty::artifact_accepted(t_drag_artifact_source* source, t_window* window)
{
	if (m_dragged >= 0)
	{
		m_artifacts->erase(m_artifacts->begin() + m_dragged);
		m_dragged = -1;
		update_booty_display();
	}
}

VA(0x00676660, 0x3bf)
bool send_booty(t_player* player, t_creature_array& creatures, t_artifact_list& artifacts, t_adventure_frame* frame)
{
	try
	{
		t_booty_answer_listener          listener(frame->get_map(), player, frame, &creatures);
		t_counted_ptr<t_network_message> message = new t_network_message(k_message_booty);

		if (!creatures.write(*message))
			return false;
		put<unsigned short>(*message, artifacts.size());
		for (t_artifact_list::iterator artifact = artifacts.begin(); artifact != artifacts.end(); artifact++)
		{
			if (!artifact->write(*message))
				return false;
		}
		if (!get_network_manager()->send(player->get_network_id(), message))
			return false;
		if (!listener.wait_for_answer())
			return false;
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
		return false;
	}
	return true;
}

// Retail bug: a hero who governs a town by Nobility is no longer its governor after this. The
// number of the town is read, but nobody looks for the town, so the answer goes back without it.
//
// Evidence: only t_hero::read_postplacement (0x00732aa0) makes the town out of its number.
VA(0x00676a30, 0x44b)
void receive_booty(t_adventure_frame* frame, t_adventure_map* map, t_network_message* message)
{
	try
	{
		t_counted_ptr<t_creature_array_wrapper> creatures
			= new t_creature_array_wrapper(map, map->get_local_player_number(), k_creature_array_wrapper_movement);

		if (!creatures->read(*message))
			return;

		t_artifact_list artifacts;
		unsigned short  count = get<unsigned short>(*message);

		while (count != 0)
		{
			t_artifact artifact;

			if (!artifact.read(*message))
				return;
			artifacts.push_back(artifact);
			count--;
		}

		std::string text;

		if (artifacts.size() == 1)
			text = k_text_booty_singular;
		else
			text = k_text_booty_plural;

		t_counted_ptr<t_dialog_booty> dialog
			= new t_dialog_booty(frame, frame, *creatures, artifacts, k_text_booty_title, text);

		dialog->run_modal();

		t_counted_ptr<t_network_message> answer = new t_network_message(k_message_booty_distributed);

		creatures->write(*answer);
		get_network_manager()->send(message->get_sender_id(), answer);
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
	}
}
