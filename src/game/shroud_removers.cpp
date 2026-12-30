#include "precompiled.h"

#include "shroud_removers.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "adventure_sounds.h"
#include "army.h"
#include "basic_dialog.h"
#include "external_string.h"
#include "footprint.h"
#include "handler.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "replace_keywords.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"
#include "tile_size.h"
#include "visibility_point.h"

namespace
{
	float const k_ai_value = 750.0f;

	int const k_cartographer_land_range = 24;
	int const k_cartographer_water_range = 36;
	int const k_tower_range = 24;

	DATA_AT(0x00ac3c24)
	t_object_registration<t_cartographer> const k_cartographer_registration(k_adv_object_cartographer);
	DATA_AT(0x00ac3c20)
	t_object_registration<t_magi_hut> const k_magi_hut_registration(k_adv_object_hut_of_the_magi);
	DATA_AT(0x00ac3c1c)
	t_object_registration<t_tower> const k_tower_registration(k_adv_object_tower);

	t_external_string const k_text_first_visit("first_visit.shroud_removers");
	t_external_string const k_text_re_visit("re_visit.shroud_removers");
	t_external_string const k_text_first_visit_magi("first_visit_magi.shroud_removers");
	t_external_string const k_text_re_visit_magi("re_visit_magi.shroud_removers");
}

VA(0x00841ef0, 0x11a)
t_shroud_remover::t_shroud_remover(t_stationary_adventure_object const& other)
	: t_stationary_adventure_object(other)
{
}

VA(0x00842120, 0x56)
float t_shroud_remover::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	int team = army.get_owner()->get_team();

	if (m_visited.test(team))
		return 0;
	return k_ai_value;
}

VA(0x00842180, 0x73)
void t_shroud_remover::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                        t_adventure_frame* frame)
{
	t_player* owner = army->get_owner();

	if (owner == NULL)
		return;
	army->get_map()->record_visiblity_event(army, point, direction, this);
	m_visited.set(owner->get_team());
}

void t_shroud_remover::do_logic(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_frame* frame)
{
}

void t_shroud_remover::show_dialog(bool visited, t_adv_map_point const& point)
{
}

VA(0x00842200, 0x53)
bool t_shroud_remover::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	if (version > 0)
		m_visited = get<std::bitset<k_max_players> >(stream);
	return true;
}

bool t_shroud_remover::write(std::streambuf& stream) const
{
	put(stream, m_visited);
	return true;
}

VA(0x00842260, 0xc0)
t_cartographer::t_cartographer(t_stationary_adventure_object const& other)
	: t_shroud_remover(other)
{
}

VA(0x008423b0, 0x91)
void t_cartographer::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                      t_adventure_frame* frame)
{
	if (army == NULL || frame == NULL)
		return;

	bool visited = get_visited(army->get_owner()->get_team());

	do_logic(army, point, direction, frame);
	if (army->get_owner() != NULL && !army->get_owner()->is_computer())
		show_dialog(visited, point);
}

VA(0x00842450, 0x18d)
void t_cartographer::do_logic(t_army* army, t_adv_map_point const& point, t_direction direction,
                              t_adventure_frame* frame)
{
	if (army == NULL || frame == NULL)
		return;

	t_vector_set<t_visibility_point> changes;
	t_adventure_map*                 map = frame->get_map();

	bool visited = get_visited(army->get_owner()->get_team()); // Dead in retail (never read)

	t_shroud_remover::activate_trigger(army, point, direction, frame);

	t_player* owner = army->get_owner();

	if (map != NULL)
	{
		t_map_point_2d const& size = get_footprint().get_size();

		if (owner != NULL)
		{
			map->increase_visibility(owner->get_team(), point, size, k_cartographer_water_range, k_tile_explored, changes,
			                         k_increase_visibility_water);
			map->increase_visibility(owner->get_team(), point, size, k_cartographer_land_range, k_tile_explored, changes,
			                         k_increase_visibility_land);
			map->on_visibility_changed(owner->get_team(), point.level, changes);
		}
	}
}

VA(0x008425e0, 0x3a1)
void t_cartographer::show_dialog(bool visited, t_adv_map_point const& point)
{
	std::string     text;
	t_basic_dialog* dialog = new t_basic_dialog(NULL);

	if (!visited)
		text = replace_keywords(k_text_first_visit, "%name", get_name());
	else
		text = replace_keywords(k_text_re_visit, "%name", get_name());
	dialog->set_text(text);
	dialog->add_ok_button();
	dialog->set_title(get_name());
	dialog->open(get_dialog_bottom(point));

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_tower)->play(get_sound_volume());
	dialog->run_modal();
	play_music(music);
}

VA(0x00842990, 0xfe)
t_magi_hut::t_magi_hut(t_stationary_adventure_object const& other)
	: t_shroud_remover(other), t_idle_processor(1, 3000)
{
	m_is_eye_visible = false;
	m_old_level = -1;
	m_team = k_no_team;
}

VA(0x00842b60, 0x274)
void t_magi_hut::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                  t_adventure_frame* frame)
{
	if (army == NULL || frame == NULL)
		return;
	assert(!is_active());
	assert(!m_is_eye_visible);
	m_old_position = frame->get_map_window()->get_view_pos();
	m_old_level = frame->get_map_window()->get_view_level();
	m_is_first_eye = true;
	if (army->get_owner() != NULL)
		m_team = army->get_owner()->get_team();
	else
		m_team = k_no_team;
	if (army->get_owner() == NULL || army->get_owner()->is_computer())
	{
		do_logic(army, point, direction, frame);
		return;
	}

	bool visited = get_visited(army->get_owner()->get_team());

	t_shroud_remover::activate_trigger(army, point, direction, frame);
	show_dialog(visited, point);
	m_input.reset(new t_override_input);

	t_handler handler = bound_handler(*this, &t_magi_hut::cancel);

	m_input->set_input_handler(handler);
	resume_idle_processing();
	on_idle();
}

VA(0x00842de0, 0x8d)
void t_magi_hut::do_logic(t_army* army, t_adv_map_point const& point, t_direction direction,
                          t_adventure_frame* frame)
{
	t_shroud_remover::activate_trigger(army, point, direction, frame);
	while (visit_next_eye(k_tile_explored))
	{
	}
}

VA(0x00842e70, 0x76)
void t_magi_hut::cancel()
{
	assert(get_map_window() != NULL);
	while (visit_next_eye(k_tile_explored))
	{
	}
	m_input.reset();
	get_map_window()->move_view(m_old_position);
	get_map_window()->get_frame()->set_view_level(m_old_level);
	suspend_idle_processing();
}

VA(0x00842ef0, 0x86)
void t_magi_hut::on_idle()
{
	if (!visit_next_eye(k_tile_visible))
		cancel();
}

// Goes on to the next eye that belongs to the hut. The result is false if there is none.
//
// Evidence: the debug build leaves first if m_team is negative. With that the inliner copies
// _Destroy of the cleared vector, which the game calls.
VA(0x00842f80, 0x2f4)
bool t_magi_hut::visit_next_eye(t_tile_visibility visibility)
{
	assert(get_map() != NULL);
	if (m_team >= 0)
	{
		t_vector_set<t_visibility_point> changes;
		int const                        k_eye_range = 9;

		if (m_is_first_eye)
		{
			m_eye = get_map()->get_magi_eyes().begin();
			m_is_first_eye = false;
		}
		else if (m_eye != get_map()->get_magi_eyes().end())
		{
			if (m_is_eye_visible)
			{
				m_is_eye_visible = false;
				get_map()->remove_visibility(m_team, m_eye->get_position(), m_eye->get_footprint().get_size(), k_eye_range, changes);
				get_map()->on_visibility_changed(m_team, m_eye->get_position().level, changes);
				changes.clear();
			}
			m_eye++;
		}
		while (m_eye != get_map()->get_magi_eyes().end() && m_eye->get_major_subtype() != get_major_subtype())
			m_eye++;
		if (m_eye != get_map()->get_magi_eyes().end())
		{
			get_map()->increase_visibility(m_team, m_eye->get_position(), m_eye->get_footprint().get_size(), k_eye_range, visibility,
			                               changes, k_increase_visibility_all);
			get_map()->on_visibility_changed(m_team, m_eye->get_position().level, changes);
			if (visibility == k_tile_visible)
			{
				get_map_window()->center_view(m_eye->get_position());
				m_is_eye_visible = true;
			}
			return true;
		}
	}
	return false;
}

VA(0x00843280, 0x275)
void t_magi_hut::show_dialog(bool visited, t_adv_map_point const& point)
{
	std::string     text;
	t_basic_dialog* dialog = new t_basic_dialog(NULL);

	if (!visited)
		text = k_text_first_visit_magi;
	else
		text = k_text_re_visit_magi;
	dialog->set_text(text);
	dialog->add_ok_button();
	dialog->set_title(get_name());
	dialog->open(get_dialog_bottom(point));

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_tower)->play(get_sound_volume());
	dialog->run_modal();
	play_music(music);
}

VA(0x00843500, 0xc0)
t_tower::t_tower(t_stationary_adventure_object const& other)
	: t_shroud_remover(other)
{
}

// Evidence: folded with the one of the cartographer.
void t_tower::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                               t_adventure_frame* frame)
{
	if (army == NULL || frame == NULL)
		return;

	bool visited = get_visited(army->get_owner()->get_team());

	do_logic(army, point, direction, frame);
	if (army->get_owner() != NULL && !army->get_owner()->is_computer())
		show_dialog(visited, point);
}

VA(0x00843650, 0x197)
void t_tower::do_logic(t_army* army, t_adv_map_point const& point, t_direction direction,
                       t_adventure_frame* frame)
{
	if (army == NULL || frame == NULL)
		return;

	t_vector_set<t_visibility_point> changes;
	t_adventure_map*                 map = frame->get_map();

	bool visited = get_visited(army->get_owner()->get_team()); // Dead in retail (never read)

	t_shroud_remover::activate_trigger(army, point, direction, frame);

	t_player* owner = army->get_owner();

	if (map != NULL)
	{
		t_map_point_2d const& size = get_footprint().get_size();

		if (owner != NULL)
		{
			map->increase_visibility(owner->get_team(), point, size, k_tower_range, k_tile_explored, changes,
			                         k_increase_visibility_all);
			map->on_visibility_changed(owner->get_team(), point.level, changes);
		}
	}
}

VA(0x008437f0, 0x3a1)
void t_tower::show_dialog(bool visited, t_adv_map_point const& point)
{
	std::string     text;
	t_basic_dialog* dialog = new t_basic_dialog(NULL);

	if (!visited)
		text = replace_keywords(k_text_first_visit, "%name", get_name());
	else
		text = replace_keywords(k_text_re_visit, "%name", get_name());
	dialog->set_text(text);
	dialog->add_ok_button();
	dialog->set_title(get_name());
	dialog->open(get_dialog_bottom(point));

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_tower)->play(get_sound_volume());
	dialog->run_modal();
	play_music(music);
}
