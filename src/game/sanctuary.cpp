#include "precompiled.h"

#include "sanctuary.h"

#include "adventure_frame.h"
#include "adventure_frame_listener.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "army.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "external_string.h"
#include "hero.h"
#include "key_event.h"
#include "mouse_event.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "resurrect_heroes.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"
#include "standard_fonts.h"
#include "text_window.h"

static int const k_version_with_creature_array_version = 3;
static int const k_version = k_version_with_creature_array_version;
static int const k_cost = 200; // in gold, for each day

// The results of the dialog, the names are ours. As values of an enumeration add_2nd_argument would
// not take them for the int of close_click.
static int const k_result_close = 0;
static int const k_result_enter = 1;

namespace
{
	t_object_registration<t_sanctuary>     k_registration(k_adv_object_sanctuary);
	t_object_registration<t_sea_sanctuary> k_sea_sanctuary_registration(k_adv_object_port);

	class t_dialog_sanctuary : public t_window, public t_adventure_frame_listener
	{
	public:
		t_dialog_sanctuary(t_adventure_frame* frame);

		virtual void close_dialog();

		void enable_entry(bool enabled);
		void set_text(std::string const& text);
		void set_title(std::string const& title);

	protected:
		void close_click(t_button* button, int result);

		t_cached_ptr<t_bitmap_group> m_bitmaps;
		t_button*                    m_enter_button;
		t_text_window*               m_text_window;
		t_text_window*               m_title_window;
	}; // SIZE(t_dialog_sanctuary, 0xe0)
}

VA(0x0080adb0, 0x19d)
t_sanctuary::t_sanctuary(std::string const& model_name)
	: t_owned_adv_object(model_name)
{
	memset(m_paid, 0, sizeof(m_paid));
}

static t_external_string const k_text_resurrects_heroes("sanctuary_resurrects_heroes.misc");

// Retail bug: t_player::build_creature_stack_set() does not look into the sanctuaries. So whoever
// is in one when a map of a campaign is won does not go along to the next, and is missing there.
//
// Retail bug: the text of the sea sanctuary does not say that it costs 200 gold a day. Only
// the one on land tells it.
VA(0x0080b120, 0x4eb)
void t_sanctuary::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_frame* frame)
{
	t_player*      player = army->get_owner();
	std::string    text;         // Dead in retail (never used)
	t_screen_point origin(0, 0); // Dead in retail (never used): the debug build constructs it

	resurrect_heroes(*army, k_text_resurrects_heroes, frame);

	t_dialog_sanctuary* dialog = new t_dialog_sanctuary(frame);

	if (!empty())
	{
		dialog->set_text(get_text("denied"));
		dialog->enable_entry(false);
	}
	else if (m_paid[army->get_owner_number()])
	{
		dialog->set_text(get_text("paid"));
		dialog->enable_entry(true);
	}
	else
	{
		dialog->set_text(get_text("initial"));
		dialog->enable_entry(player->get_funds()[k_gold] >= k_cost);
	}
	dialog->set_title(get_name());

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_sanctuary)->play(get_sound_volume());
	switch (dialog->run_modal())
	{
	case k_result_close:
		return;
	case k_result_enter:
		if (!m_paid[army->get_owner_number()])
		{
			player->spend(k_gold, k_cost);
			m_paid[army->get_owner_number()] = true;
		}
		set_owner(army->get_owner_number());
		swap(army->get_creatures());
		frame->destroy_army(army);
		break;
	}
	play_music(music);
}

bool t_sanctuary::is_triggered_by(t_creature_array const& army) const
{
	return !army.is_boat();
}

int t_sanctuary::get_version() const
{
	return k_version;
}

// Retail bug: on a new day this also selects the army of another human player who cannot pay. In a
// network game the computer that ended the day shows that army and its creatures during the turn of
// the opponent.
VA(0x0080b630, 0x187)
void t_sanctuary::dump_visitors()
{
	t_adv_map_point point;

	if (!find_adjacent_space(point, *this))
		return;

	t_counted_ptr<t_army> army;

	army = new t_army(this);
	army->set_owner(get_owner_number());
	army->place(*m_map, point);
	set_owner(k_no_player_number);
	get_adventure_frame()->select_army(army);
	get_adventure_frame()->update();
	army->trigger_events();
	update_state();
}

VA(0x0080b7c0, 0xc7)
void t_sanctuary::process_new_day()
{
	if (!empty() && !m_paid[get_owner_number()])
	{
		t_player* player = get_owner();

		if (player->get_funds()[k_gold] < k_cost)
			dump_visitors();
		else
			player->spend(k_gold, k_cost);
	}
	memset(m_paid, 0, sizeof(m_paid));
	if (empty())
		return;
	t_creature_array::process_new_day(false);
	t_owned_adv_object::process_new_day();
	for (int i = 0; i < k_size; i++)
	{
		t_hero* hero = (*this)[i].get_hero();

		if (hero == NULL)
			continue;
		if (!hero->is_dead())
			hero->set_wounds(0);
	}
}

// Retail bug: it does not ask can_act(). In the turn of another player of a network game it seems
// to work, and with the next map from that player all is as before.
VA(0x0080b890, 0x170)
void t_sanctuary::left_double_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	if (get_owner_number() != m_map->get_local_player_number())
		return;
	if (empty())
		return;
	if (!yes_no_dialog(get_text("exit"), false, false))
		return;
	dump_visitors();
}

VA(0x0080ba00, 0x73)
bool t_sanctuary::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	if (version < 1)
		return true;
	t_owned_adv_object::read(stream, type, version);
	::read(stream, m_paid, sizeof(m_paid));
	if (version <= 1)
		return t_creature_array::read_version(stream, 0);
	if (version < k_version_with_creature_array_version)
		return t_creature_array::read_version(stream, 1);
	return t_creature_array::read(stream);
}

VA(0x0080ba80, 0x1b3)
void t_sanctuary::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	if (!empty())
		show_popup_text(get_text("help_full"), event.screen_point);
	else
		show_popup_text(get_text("help"), event.screen_point);
}

VA(0x0080bc40, 0x2c)
bool t_sanctuary::write(std::streambuf& stream) const
{
	t_owned_adv_object::write(stream);
	::write(stream, m_paid, sizeof(m_paid));
	return t_creature_array::write(stream);
}

int t_sanctuary::compute_scouting_range() const
{
	int result = t_owned_adv_object::compute_scouting_range();
	int visitor_range = t_creature_array::compute_scouting_range();

	if (visitor_range > result)
		return visitor_range;
	return result;
}

VA(0x0080bc90, 0x23)
void t_sanctuary::initialize(t_adventure_map& map)
{
	t_owned_adv_object::initialize(map);
	t_creature_array::initialize();
	map.cache_adventure_object_state(this);
}

bool t_sanctuary::is_deleted_by_deletion_marker() const
{
	return false;
}

// Evidence: folded with t_ownable_garrisonable_adv_object::read_postplacement at 0x007d5240, to
// which the table of virtual functions points.
void t_sanctuary::read_postplacement(t_adventure_map& map)
{
	t_owned_adv_object::read_postplacement(map);
	t_creature_array::read_postplacement(map);
}

// Evidence: folded with t_creature_bank::on_event_record_start. The Mac version has it
// at this place (0x435290).
void t_sanctuary::on_event_record_start()
{
	t_owned_adv_object::on_event_record_start();
	if (m_map != NULL && m_map->get_saved_game_version() >= 0
	    && m_map->get_saved_game_version() < k_saved_game_version_with_object_states)
		m_map->cache_adventure_object_state(this);
}

VA(0x0080bcc0, 0x14)
void t_sanctuary::on_begin_turn()
{
	t_creature_array::on_begin_turn();
	t_owned_adv_object::on_begin_turn();
}

void t_sanctuary::on_end_turn()
{
	t_creature_array::on_end_turn();
	t_owned_adv_object::on_end_turn();
}

VA(0x0080bce0, 0x67)
void t_sanctuary::set_owner(int player_number)
{
	if (get_owner() != NULL)
		get_owner()->remove(this);
	t_owned_adv_object::set_owner(player_number);
	if (get_owner() != NULL)
		get_owner()->add(this);
}

VA(0x0080bd50, 0x44)
void t_sanctuary::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_owned_adv_object::place(map, point);
	if (get_owner_number() >= 0)
		get_owner()->add(this);
}

// Evidence: folded with t_adv_dwelling::update_state. The Mac version has it at
// this place (0x4350e0).
void t_sanctuary::update_state()
{
	t_owned_adv_object::update_state();
	if (m_map != NULL)
		m_map->record_update_event(this, false);
}

t_skill_mastery t_sanctuary::get_anti_stealth_level() const
{
	return t_creature_array::get_anti_stealth_level();
}

static t_bitmap_group_cache const k_bitmaps("dialog.sanctuary");
static t_external_string const    k_text_resurrect("sanctuary_resurrect.misc"); // Dead in retail (never used)
static t_external_string const    k_text_entry("sanctuary_entry.misc");

VA(0x0080c0d0, 0xb3b)
t_dialog_sanctuary::t_dialog_sanctuary(t_adventure_frame* frame)
	: t_window(k_invisible, frame), t_adventure_frame_listener(frame)
{
	t_screen_rect         rect;
	t_bitmap_layer const* layer;
	t_window*             background;
	t_text_window*        text_window;
	t_button*             button;

	m_bitmaps = k_bitmaps.get();
	rect = m_bitmaps->get_rect();
	rect += (frame->get_client_rect().size() - rect.size()) / 2;
	init(rect);

	t_screen_point origin(0, 0);

	layer = m_bitmaps->find("background");
	background = new t_bitmap_layer_window(layer, origin, this);
	origin = layer->get_rect().top_left();

	rect = m_bitmaps->find("title")->get_rect() - origin;
	m_title_window = new t_text_window(get_font(rect.height()), rect, background, "", t_pixel_24(0, 0, 0));
	m_title_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	m_title_window->set_center_horizontal();

	rect = m_bitmaps->find("text")->get_rect() - origin;
	m_text_window = new t_text_window(get_font(20), rect, background, "", t_pixel_24(0, 0, 0));
	m_text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	m_text_window->set_center_horizontal();

	t_handler_1<t_button*> handler;

	m_enter_button = create_button(m_bitmaps, "enter", background, origin);
	handler = add_2nd_argument(bound_handler(*this, &t_dialog_sanctuary::close_click), k_result_enter);
	m_enter_button->set_click_handler(handler);

	rect = m_bitmaps->find("close_button")->get_rect() - origin;
	button = new t_button(k_close_button.get(), rect.top_left(), background, "");
	handler = add_2nd_argument(bound_handler(*this, &t_dialog_sanctuary::close_click), k_result_close);
	button->set_click_handler(handler);
	button->add_hotkey(t_key_event(k_key_escape));

	rect = m_bitmaps->find("enter_text")->get_rect() - origin;
	text_window = new t_text_window(get_font(rect.height() / 2), rect, background, k_text_entry, t_pixel_24(0, 0, 0));
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();
}

void t_dialog_sanctuary::enable_entry(bool enabled)
{
	m_enter_button->enable(enabled);
}

void t_dialog_sanctuary::set_text(std::string const& text)
{
	m_text_window->set_text(text);
}

void t_dialog_sanctuary::set_title(std::string const& title)
{
	m_title_window->set_text(title);
}

void t_dialog_sanctuary::close_click(t_button* button, int result)
{
	m_modal_result = result;
	close();
}

VA(0x0080cce0, 0x1f)
void t_dialog_sanctuary::close_dialog()
{
	if (is_open())
	{
		m_modal_result = k_result_close;
		close();
	}
}

VA(0x0080cd00, 0xd4)
t_sea_sanctuary::t_sea_sanctuary(std::string const& model_name)
	: t_sanctuary(model_name)
{
}

bool t_sea_sanctuary::is_triggered_by(t_creature_array const& army) const
{
	return true;
}

// Retail bug: the creatures are in the new army before a place for it is sought. If no cell beside
// the sanctuary is free, they are lost with it.
VA(0x0080cea0, 0x1de)
void t_sea_sanctuary::dump_visitors()
{
	t_adv_map_point       point;
	t_counted_ptr<t_army> army;

	army = new t_army(this);
	army->set_boat_type(army->get_creatures().get_leader().get_alignment());
	army->set_owner(get_owner_number());
	if (!find_adjacent_space(point, *army))
		return;
	army->place(*m_map, point);
	set_owner(k_no_player_number);
	get_adventure_frame()->select_army(army);
	get_adventure_frame()->update();
	army->trigger_events();
}
