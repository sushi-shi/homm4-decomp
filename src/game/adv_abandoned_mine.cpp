#include "precompiled.h"

#include "adv_abandoned_mine.h"

#include "abstract_script_action.h"
#include "adventure_ai.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "ai_value.h"
#include "army.h"
#include "basic_dialog.h"
#include "combat_context_adv_object.h"
#include "combat_result.h"
#include "combat_side.h"
#include "creature_array.h"
#include "enum_operators.h"
#include "estimate_outcome.h"
#include "format_string.h"
#include "hero_keyword_replacer.h"
#include "material_names.h"
#include "mine.h"
#include "mouse_event.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "progress_handler.h"
#include "random.h"
#include "replace_keywords.h"
#include "run_combat.h"
#include "script_context.h"
#include "script_targeting.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"
#include "string_insensitive_compare.h"

namespace
{
	int const k_map_version = 1;
	int const k_version_with_creature_array_version = 4;
	int const k_version = k_version_with_creature_array_version;

	DATA_AT(0x00971968)
	float const k_maximum_loss = 0.95f;

	t_object_registration<t_adv_abandoned_mine> registration(k_adv_object_abandoned_mine);
}

VA(0x00423670, 0x295)
t_adv_abandoned_mine::t_adv_abandoned_mine(std::string const& model_name)
	: t_stationary_adventure_object(model_name)
{
	int i;

	for (i = 0; i < k_garrison_scriptable_event_count; i++)
		m_built_in_events[i] = t_counted_ptr<t_ownable_built_in_event>(new t_ownable_built_in_event);
}

// After Cancel this returns without starting the music again; post_trigger of the map does it then.
VA(0x00423ad0, 0x6d7)
void t_adv_abandoned_mine::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                            t_adventure_frame* frame)
{
	int player_number = army->get_owner_number();

	if (player_number == k_no_player_number)
		return;

	bool is_computer = army->get_owner()->is_computer();

	if (player_number >= m_visited.size())
		m_visited.insert(m_visited.end(), player_number - m_visited.size() + 1, false);
	m_visited[player_number] = true;
	if (!empty())
	{
		if (!is_computer)
		{
			t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(frame);
			t_hero_keyword_replacer       replacer;
			t_skill_mastery               level = get_information_level();

			replacer.add_creatures(*this, level < k_mastery_advanced);

			std::string text = replacer(get_text("initial"));

			if (level >= k_mastery_expert)
				text += "  " + get_outcome_text(*this);
			dialog->set_text(text);
			dialog->add_creatures(*this, level < k_mastery_advanced);
			dialog->add_cancel_button();
			dialog->add_ok_button();
			dialog->set_title(get_name());
			dialog->set_default_result(t_basic_dialog::k_result_cancel);
			dialog->open(get_dialog_bottom(point));

			t_sound_cache music = get_music_playing();

			stop_music();
			get_dialog_sound(k_dialog_sound_abandoned_mine)->play(get_sound_volume());
			if (dialog->run_modal() == t_basic_dialog::k_result_cancel)
				return;
			play_music(music);
		}
		execute_script(k_garrison_event_begin_combat, army);

		t_counted_ptr<t_combat_context> context;

		context = new t_combat_context_adv_object(army, this, get_position(), NULL, NULL);
		run_combat(*context, false, false);
		return;
	}
	execute_script(k_garrison_event_lose_combat, army);
	visit(army, frame, *this);
}

VA(0x00424320, 0x54)
void t_adv_abandoned_mine::on_combat_end(t_army* army, t_combat_result result, t_creature_array* losses, t_adventure_frame* frame)
{
	frame->update_army(army);
	if (attacker_lost(result))
	{
		execute_script(k_garrison_event_win_combat, army);
		return;
	}
	execute_script(k_garrison_event_lose_combat, army);
	visit(army, frame, losses[k_combat_side_defender]);
}

// Retail bug: the message that the army has no hero appears for a computer player, too. A mine and
// a town ask is_local_human() first.
VA(0x00424380, 0xa0c)
void t_adv_abandoned_mine::visit(t_army* army, t_adventure_frame* frame, t_creature_array& losses)
{
	execute_script(k_garrison_event_entered, army);
	frame->update_army(army);
	get_map()->process_continuous_events(frame);

	t_adv_map_point       position;
	t_counted_ptr<t_mine> mine;
	t_adventure_map*      map = frame->get_map();
	t_two_way_facing      facing = static_cast<t_two_way_facing>(get_minor_subtype());

	position = get_position();

	t_counted_ptr<t_adv_abandoned_mine> self = this;

	destroy();
	mine = new t_mine(get_material(), facing);
	mine->copy_events(m_built_in_events, m_continuous_events, m_timed_events, m_triggerable_events);
	map = frame->get_map();
	mine->place(*map, position);
	if (army->get_living_hero_count() == 0)
	{
		mine->set_owner(k_no_player_number);
		ok_dialog(mine->get_text("no_heroes"));
		return;
	}
	else
		mine->set_owner(army->get_owner_number());
	if (!army->get_owner()->is_computer())
	{
		// Chosen for the match, not proven: the debug build has 7 bytes here that nothing
		// reads; the name is ours.
		int                           count = 0;
		std::string                   text;
		std::string                   material_text;
		t_counted_ptr<t_basic_dialog> dialog;

		material_text = format_string("%i %s", mine->get_production(), get_material_name(get_material()).c_str());
		if (losses.empty())
			text = replace_keywords(get_text("initial_empty"), "%material", material_text, "%object_name", get_name());
		else
		{
			t_hero_keyword_replacer replacer;

			replacer.add_creatures(losses, true);
			replacer.add_keyword("%material", material_text);
			text = replacer(get_text("defeat"));
		}
		dialog = new t_basic_dialog(NULL);
		dialog->set_text(text);
		dialog->set_title(get_name());
		dialog->add_ok_button();
		dialog->add_material(get_material(), mine->get_production(), true, true);
		dialog->open(get_dialog_bottom(army->get_position()));

		t_sound_cache music = get_music_playing();

		stop_music();
		get_dialog_sound(k_dialog_sound_abandoned_mine)->play(get_sound_volume());
		dialog->run_modal();
		play_music(music);
	}
}

VA(0x00424d90, 0x5b0)
void t_adv_abandoned_mine::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	bool            is_visited = false;
	int             player_number = get_map()->get_local_player_number();
	std::string     text;
	t_skill_mastery level = get_information_level();

	if (level > k_mastery_none)
	{
		if (player_number >= m_visited.size())
			m_visited.insert(m_visited.end(), player_number - m_visited.size() + 1, false);
		m_visited[player_number] = true;
	}

	if (player_number < m_visited.size())
		is_visited = m_visited[player_number];
	if (!is_visited)
		text = get_text("help");
	else if (empty())
		text = get_text("help_empty");
	else
	{
		t_hero_keyword_replacer replacer;

		replacer.add_creatures(*this, level < k_mastery_advanced);
		text = replacer(get_text("help_visited"));
		if (level >= k_mastery_expert)
			text += "  " + get_outcome_text(*this);
	}
	show_popup_text(text, event.screen_point);
}

// The guards of a mine for which the map gives none: one of three or four groups, drawn by the
// resource. Skeletons with ghosts are always among the groups; wood adds bandits or wolves,
// mercury imps or orcs, and the other resources troglodytes, trolls or gargoyles. A gold mine
// has the most guards, wood and ore have the fewest.
VA(0x00425340, 0x6c0)
void t_adv_abandoned_mine::default_garrison()
{
	clear();
	switch (get_material())
	{
	case k_gold:
		switch (random(1, 4))
		{
		case 1:
			add(k_creature_skeleton, random(100, 120));
			add(k_creature_ghost, random(26, 34));
			break;
		case 2:
			add(k_creature_troglodyte, random(325, 395));
			break;
		case 3:
			add(k_creature_troll, random(40, 48));
			break;
		case 4:
			add(k_creature_gargoyle, random(58, 70));
			break;
		}
		break;
	case k_wood:
		switch (random(1, 3))
		{
		case 1:
			add(k_creature_skeleton, random(30, 40));
			add(k_creature_ghost, random(5, 7));
			break;
		case 2:
			add(k_creature_bandit, random(55, 75));
			break;
		case 3:
			add(k_creature_wolf, random(54, 64));
			break;
		}
		break;
	case k_ore:
		switch (random(1, 4))
		{
		case 1:
			add(k_creature_skeleton, random(30, 40));
			add(k_creature_ghost, random(5, 7));
			break;
		case 2:
			add(k_creature_troglodyte, random(80, 100));
			break;
		case 3:
			add(k_creature_troll, random(9, 12));
			break;
		case 4:
			add(k_creature_gargoyle, random(14, 18));
			break;
		}
		break;
	case k_crystal:
	case k_sulfur:
	case k_gems:
		switch (random(1, 4))
		{
		case 1:
			add(k_creature_skeleton, random(54, 66));
			add(k_creature_ghost, random(12, 16));
			break;
		case 2:
			add(k_creature_troglodyte, random(160, 200));
			break;
		case 3:
			add(k_creature_troll, random(20, 24));
			break;
		case 4:
			add(k_creature_gargoyle, random(28, 36));
			break;
		}
		break;
	case k_mercury:
		switch (random(1, 3))
		{
		case 1:
			add(k_creature_skeleton, random(54, 66));
			add(k_creature_ghost, random(12, 16));
			break;
		case 2:
			add(k_creature_imp, random(225, 275));
			break;
		case 3:
			add(k_creature_orc, random(110, 140));
			break;
		}
		break;
	}
	assert(!empty());
}

VA(0x00425a00, 0x39)
bool t_adv_abandoned_mine::write(std::streambuf& stream) const
{
	if (!t_creature_array::write(stream) || !m_visited.write(stream))
		return false;
	return write_events(stream);
}

VA(0x00425a40, 0x1f7)
bool t_adv_abandoned_mine::write_events(std::streambuf& stream) const
{
	t_garrison_scriptable_event event_type;
	int                         i;
	int                         count;

	put<unsigned short>(stream, t_abstract_script_action::get_version());
	for (event_type = k_garrison_event_begin_combat; event_type < k_garrison_scriptable_event_count; enum_incr(event_type))
	{
		if (!m_built_in_events[event_type]->write(stream))
			return false;
	}
	count = m_timed_events.size();
	put<unsigned short>(stream, count);
	for (i = 0; i < count; i++)
	{
		if (!m_timed_events[i]->write(stream))
			return false;
	}
	count = m_triggerable_events.size();
	put<unsigned short>(stream, count);
	for (i = 0; i < count; i++)
	{
		if (!m_triggerable_events[i]->write(stream))
			return false;
	}
	count = m_continuous_events.size();
	put<unsigned short>(stream, count);
	for (i = 0; i < count; i++)
	{
		if (!m_continuous_events[i]->write(stream))
			return false;
	}
	return true;
}

VA(0x00425c40, 0x6)
int t_adv_abandoned_mine::get_version() const
{
	return k_version;
}

VA(0x00425c50, 0xf1)
bool t_adv_abandoned_mine::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	if (version < 0 || version > k_version)
		return false;
	if (version == 1)
	{
		t_material material = get<t_material>(stream);

		if (material != type.major_subtype())
			return false;
	}
	if (version <= 2)
	{
		if (!t_creature_array::read_version(stream, 0))
			return false;
	}
	else if (version < k_version_with_creature_array_version)
	{
		if (!t_creature_array::read_version(stream, 1))
			return false;
	}
	else if (!t_creature_array::read(stream))
		return false;
	if (version == 0)
		get<unsigned char>(stream);
	else if (!m_visited.read(stream))
		return false;
	return read_events(stream, version);
}

VA(0x00425d50, 0x641)
bool t_adv_abandoned_mine::read_events(std::streambuf& stream, int version)
{
	int                                                      count;
	int                                                      script_version;
	t_garrison_scriptable_event                              event_type;
	std::vector<t_counted_ptr<t_ownable_timed_event> >       timed_events;
	std::vector<t_counted_ptr<t_ownable_triggerable_event> > triggerable_events;
	std::vector<t_counted_ptr<t_ownable_continuous_event> >  continuous_events;

	if (version >= 2)
	{
		script_version = get<unsigned short>(stream);
		for (event_type = k_garrison_event_begin_combat; event_type < k_garrison_scriptable_event_count; enum_incr(event_type))
		{
			t_counted_ptr<t_ownable_built_in_event> event = new t_ownable_built_in_event;

			if (!event->read(stream, script_version))
				return false;
			m_built_in_events[event_type] = event;
		}
		count = get<unsigned short>(stream);
		timed_events.reserve(count);
		while (count > 0)
		{
			t_counted_ptr<t_ownable_timed_event> event = new t_ownable_timed_event;

			if (!event->read(stream, script_version))
				return false;
			timed_events.push_back(event);
			count--;
		}
		count = get<unsigned short>(stream);
		triggerable_events.reserve(count);
		while (count > 0)
		{
			t_counted_ptr<t_ownable_triggerable_event> event = new t_ownable_triggerable_event;

			if (!event->read(stream, script_version))
				return false;
			triggerable_events.push_back(event);
			count--;
		}
		count = get<unsigned short>(stream);
		continuous_events.reserve(count);
		while (count > 0)
		{
			t_counted_ptr<t_ownable_continuous_event> event = new t_ownable_continuous_event;

			if (!event->read(stream, script_version))
				return false;
			continuous_events.push_back(event);
			count--;
		}
	}
	m_timed_events.swap(timed_events);
	m_triggerable_events.swap(triggerable_events);
	m_continuous_events.swap(continuous_events);
	return true;
}

VA(0x004263e0, 0x122)
bool t_adv_abandoned_mine::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	unsigned short version = get<unsigned short>(stream);

	if (version > k_map_version)
		return false;
	return read_built_in_events_from_map(stream, version) && read_continuous_events_from_map(stream, version)
	       && read_timed_events_from_map(stream, version) && read_triggerable_events_from_map(stream, version)
	       && read_garrison_from_map(stream, version);
}

bool t_adv_abandoned_mine::read_built_in_events_from_map(std::streambuf& stream, unsigned short version)
{
	int i;

	if (version == 0)
		return true;
	for (i = 0; i < k_garrison_scriptable_event_count; i++)
	{
		if (!m_built_in_events[i]->read_from_map(stream))
			return false;
	}
	return true;
}

VA(0x00426510, 0x233)
bool t_adv_abandoned_mine::read_continuous_events_from_map(std::streambuf& stream, unsigned short version)
{
	unsigned short count;

	m_continuous_events.clear();
	if (version == 0)
		return true;
	count = get<unsigned short>(stream);
	m_continuous_events.reserve(count);
	while (count != 0)
	{
		t_counted_ptr<t_ownable_continuous_event> event = new t_ownable_continuous_event;

		if (!event->read_from_map(stream))
			return false;
		m_continuous_events.push_back(event);
		count--;
	}
	return true;
}

bool t_adv_abandoned_mine::read_garrison_from_map(std::streambuf& stream, unsigned short version)
{
	bool has_garrison;

	if (version == 0)
		has_garrison = false;
	else
		has_garrison = get<unsigned char>(stream) != 0;
	if (has_garrison)
	{
		if (!t_creature_array::read_from_map(stream))
			return false;
	}
	else
		default_garrison();
	return true;
}

VA(0x00426750, 0x218)
bool t_adv_abandoned_mine::read_timed_events_from_map(std::streambuf& stream, unsigned short version)
{
	unsigned short count;

	m_timed_events.clear();
	if (version == 0)
		return true;
	count = get<unsigned short>(stream);
	m_timed_events.reserve(count);
	while (count != 0)
	{
		t_counted_ptr<t_ownable_timed_event> event = new t_ownable_timed_event;

		if (!event->read_from_map(stream))
			return false;
		m_timed_events.push_back(event);
		count--;
	}
	return true;
}

VA(0x00426970, 0x225)
bool t_adv_abandoned_mine::read_triggerable_events_from_map(std::streambuf& stream, unsigned short version)
{
	unsigned short count;

	m_triggerable_events.clear();
	if (version == 0)
		return true;
	count = get<unsigned short>(stream);
	m_triggerable_events.reserve(count);
	while (count != 0)
	{
		t_counted_ptr<t_ownable_triggerable_event> event = new t_ownable_triggerable_event;

		if (!event->read_from_map(stream))
			return false;
		m_triggerable_events.push_back(event);
		count--;
	}
	return true;
}

VA(0x00426ba0, 0xc9)
float t_adv_abandoned_mine::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	t_player* player = army.get_owner();

	if (army.get_living_hero_count() == 0)
		return 0.0f;

	float lost = value_lost_in_combat(&army, this, false);
	float value = army.ai_value() * lost;

	if (lost >= k_maximum_loss)
		return 0.0f;

	float result = player->get_material_value(get_material()) * get_mine_production(get_material()) * k_ai_mine_value_multiplier - value;

	return result;
}

VA(0x00426c70, 0x3c)
bool t_adv_abandoned_mine::preplacement(t_adventure_map& map, int pass)
{
	bool result = t_stationary_adventure_object::preplacement(map, pass);
	bool garrison_result = t_creature_array::preplacement(map, pass, NULL);

	return result || garrison_result;
}

void t_adv_abandoned_mine::read_postplacement(t_adventure_map& map)
{
	t_stationary_adventure_object::read_postplacement(map);
	t_creature_array::read_postplacement(map);
}

// Evidence: folded with t_creature_bank::on_event_record_start. The Mac version has it
// at this place (0x192b0).
void t_adv_abandoned_mine::on_event_record_start()
{
	t_stationary_adventure_object::on_event_record_start();
	if (m_map != NULL && m_map->get_saved_game_version() >= 0
	    && m_map->get_saved_game_version() < k_saved_game_version_with_object_states)
		m_map->cache_adventure_object_state(this);
}

VA(0x00426cb0, 0x23)
void t_adv_abandoned_mine::initialize(t_adventure_map& map)
{
	t_stationary_adventure_object::initialize(map);
	t_creature_array::initialize();
	map.cache_adventure_object_state(this);
}

// Retail bug: nothing takes this away when somebody takes the mine, and the new mine adds itself
// again. So the bars for the income in the thieves' guild get shorter, until the game is loaded.
VA(0x00426ce0, 0x38)
void t_adv_abandoned_mine::place(t_adventure_map& map, t_adv_map_point const& point)
{
	int income;

	t_stationary_adventure_object::place(map, point);
	if (get_material() == k_gold)
		income = k_gold_income;
	else
		income = k_material_income;
	map.add_to_total_income(income);
}

VA(0x00426d20, 0x16)
void t_adv_abandoned_mine::process_new_day()
{
	t_creature_array::process_new_day(true);
	t_stationary_adventure_object::process_new_day();
}

VA(0x00426d40, 0x26b)
void t_adv_abandoned_mine::execute_script(t_garrison_scriptable_event event, t_army* army)
{
	assert(event >= 0 && event < k_garrison_scriptable_event_count && m_built_in_events[event] != NULL);

	t_counted_ptr<t_ownable_built_in_event>& trigger = m_built_in_events[event];

	if (!trigger->ownership_test(get_owner()))
		return;

	t_adventure_frame* frame = get_adventure_frame();

	trigger->execute_effects(get_map()->get_current_player(), frame);
	frame->update();

	t_abstract_script_action const& script = trigger->get_script();

	script.execute(t_script_context_town(get_map(), NULL, this, army, army->get_owner(), &army->get_position(), NULL));
	if (get_map()->is_game_over())
		return;
	frame->update();
	post_execute_validate(this);
	post_execute_validate(army);
	if (t_abstract_script_action::pending_removal())
	{
		t_abstract_script_action::clear_removal();
		trigger = new t_ownable_built_in_event;
	}
	get_map()->process_continuous_events(frame);
	frame->update();
}

// Retail bug: an abandoned mine has no owner, so no day of a player is its day, and the timed
// events for "no player" that a map can give it wait until somebody owns the mine.
VA(0x00426fb0, 0x2be)
bool t_adv_abandoned_mine::process_timed_events(t_adventure_map& map, bool new_day)
{
	bool result = false;
	int  count = m_timed_events.size();
	int  i;

	for (i = 0; i < count; i++)
	{
		t_counted_ptr<t_ownable_timed_event>& event = m_timed_events[i];

		if (event->is_active_on_day(map.get_day()) && &map.get_current_player() == get_owner()
		    && event->ownership_test(get_owner()))
		{
			if (new_day || !event->has_executed())
			{
				result = true;
				event->set_execution_flag();
				event->execute_effects(map.get_current_player(), get_adventure_frame());
				get_adventure_frame()->update();

				t_abstract_script_action const& script = event->get_script();

				script.execute(t_script_context_town(&map, NULL, this, NULL, NULL, &get_position(), NULL));
				if (map.is_game_over())
					return false;
				get_adventure_frame()->update();
				post_execute_validate(this);
				if (t_abstract_script_action::pending_removal())
				{
					t_abstract_script_action::clear_removal();
					event = new t_ownable_timed_event;
				}
			}
		}
		else if (new_day)
			event->clear_execution_flag();
	}
	return result;
}

VA(0x00427270, 0x250)
bool t_adv_abandoned_mine::process_continuous_events(t_adventure_map& map)
{
	bool result = false;
	int  count = m_continuous_events.size();
	int  i;

	for (i = 0; i < count; i++)
	{
		t_counted_ptr<t_ownable_continuous_event>& event = m_continuous_events[i];

		if ((!event->get_run_only_during_owners_turn() || &map.get_current_player() == get_owner())
		    && event->ownership_test(get_owner()))
		{
			result = true;

			t_abstract_script_action const& script = event->get_script();

			script.execute(t_script_context_town(&map, NULL, this, NULL, NULL, &get_position(), NULL));
			if (map.is_game_over())
				return false;
			get_adventure_frame()->update();
			post_execute_validate(this);
			if (t_abstract_script_action::pending_removal())
			{
				t_abstract_script_action::clear_removal();
				event = new t_ownable_continuous_event;
			}
		}
	}
	return result;
}

VA(0x004274c0, 0x267)
bool t_adv_abandoned_mine::process_triggerable_events(t_adventure_map& map, std::string const& name)
{
	bool result = false;
	int  count = m_triggerable_events.size();
	int  i;

	for (i = 0; i < count; i++)
	{
		t_counted_ptr<t_ownable_triggerable_event>& event = m_triggerable_events[i];

		if (string_insensitive_compare(event->get_name(), name) == 0 && event->ownership_test(get_owner()))
		{
			result = true;
			event->execute_effects(map.get_current_player(), get_adventure_frame());
			get_adventure_frame()->update();

			t_abstract_script_action const& script = event->get_script();

			script.execute(t_script_context_town(&map, NULL, this, NULL, NULL, &get_position(), NULL));
			if (map.is_game_over())
				return false;
			get_adventure_frame()->update();
			post_execute_validate(this);
			if (t_abstract_script_action::pending_removal())
			{
				t_abstract_script_action::clear_removal();
				event = new t_ownable_triggerable_event;
			}
		}
	}
	return result;
}

VA(0x00427730, 0x14)
void t_adv_abandoned_mine::on_begin_turn()
{
	t_creature_array::on_begin_turn();
	t_stationary_adventure_object::on_begin_turn();
}

VA(0x00427750, 0x14)
void t_adv_abandoned_mine::on_end_turn()
{
	t_creature_array::on_end_turn();
	t_stationary_adventure_object::on_end_turn();
}

VA(0x00427770, 0x2e)
float t_adv_abandoned_mine::ai_activation_value_drop(t_creature_array const& army) const
{
	return value_lost_in_combat(&army, this, false);
}

t_skill_mastery t_adv_abandoned_mine::get_anti_stealth_level() const
{
	return t_creature_array::get_anti_stealth_level();
}

// Evidence: folded with t_quest_origin_site::update_state. The Mac version has it
// at this place (0x18620).
void t_adv_abandoned_mine::update_state()
{
	t_stationary_adventure_object::update_state();
	if (m_map != NULL)
		m_map->record_update_event(this, false);
}
