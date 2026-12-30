#include "precompiled.h"

#include "saved_combat.h"

#include "adventure_ai.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "adventure_object.h"
#include "adventure_object_global_id.h"
#include "army.h"
#include "battlefield.h"
#include "battlefield_terrain_map.h"
#include "combat_context_adv_object.h"
#include "combat_context_army.h"
#include "combat_context_coliseum.h"
#include "combat_results_listener.h"
#include "combat_side.h"
#include "combat_window.h"
#include "external_string.h"
#include "network_combat.h"
#include "ownable_garrisonable_adv_object.h"
#include "player.h"
#include "random.h"
#include "run_combat.h"
#include "simple_dialog.h"
#include "streambuf_operators.h"
#include "town.h"
#include "turn_duration_timer.h"

#include "debug_message.h"

static int const k_version_with_escape_data = 1;
static int const k_version_with_seed = 2;
static int const k_version = k_version_with_seed;

VA(0x0080d400, 0x65)
t_saved_combat::t_saved_combat()
{
	m_is_remote = false;
	m_seed = 0;
}

VA(0x0080d540, 0x231)
t_saved_combat::t_saved_combat(t_combat_window& window)
{
	m_battlefield = window.get_battlefield();
	m_context = window.get_context();
	m_terrain_map = window.get_terrain_map();
	m_escape_data = window.get_battlefield()->get_escape_data();
	m_seed = m_battlefield->get_random().get_seed();
	m_is_remote = false;
}

VA(0x0080d780, 0x14a)
t_saved_combat::t_saved_combat(t_counted_ptr<t_combat_context> context, t_combat_escape_data const& escape_data, int seed)
	: m_seed(seed), m_context(context), m_is_remote(true), m_escape_data(escape_data)
{
}

// Evidence: folded with t_potential_creature::get_footprint_size.
t_combat_context* t_saved_combat::get_context() const
{
	return m_context;
}

DATA_AT(0x00ac1c00)
static t_external_string const k_attacking_player_not_local("attacking_player_not_local.error");
DATA_AT(0x00ac1be8)
static t_external_string const k_no_humans_in_combat("no_humans_in_combat.error");

VA(0x0080daf0, 0x3a4)
bool t_saved_combat::read(std::streambuf& stream, t_adventure_map* map)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_version)
		return false;

	t_counted_ptr<t_combat_context> context;
	t_combat_context_type           type = static_cast<t_combat_context_type>(get<signed char>(stream));

	switch (type)
	{
	case k_combat_context_adv_object:
		context = new t_combat_context_adv_object;
		break;
	case k_combat_context_army:
		context = new t_combat_context_army;
		break;
	case k_combat_context_coliseum:
		context = new t_combat_context_coliseum;
		break;
	case k_combat_context_unknown_2:
	case k_combat_context_remote:
	case k_combat_context_script:
		return false;
	default:
		return false;
	}
	if (!context->read(stream, *map, *this))
		return false;
	if (!m_is_remote)
		m_context = context;
	m_terrain_map = new t_battlefield_terrain_map;
	if (!m_terrain_map->read(stream))
		return false;
	if (version < k_version_with_escape_data)
	{
		if (!m_is_remote)
		{
			t_creature_array* armies[k_combat_side_count] = {m_context->get_attacker(), m_context->get_defender()};

			m_escape_data.find_towns(map, armies, m_context->get_location(), m_context->get_town(), m_context->get_garrison());
		}
	}
	else if (!m_escape_data.read(stream))
		return false;
	if (version < k_version_with_seed)
	{
		if (!m_is_remote)
			m_seed = random();
	}
	else
		m_seed = get<long>(stream);
	m_battlefield = new t_battlefield(m_context->get_attacker(), m_context->get_defender(), m_escape_data, m_seed);
	return m_battlefield->read(stream, m_context);
}

//      +---------+------+---------+-------------+-------------+------+-------------+
//      | version | type | context | terrain map | escape data | seed | battlefield |
//      +---------+------+---------+-------------+-------------+------+-------------+
//           2       1                                            4                   bytes
//
// The type is that of the context and says which class reads it. Version 0 has no escape data and
// no seed, version 1 has no seed.
VA(0x0080dea0, 0xf2)
bool t_saved_combat::write(std::streambuf& stream) const
{
	put<unsigned short>(stream, k_version);
	put<unsigned char>(stream, m_context->get_type());
	if (!m_context->write(stream))
		return false;
	if (!m_terrain_map->write(stream))
		return false;
	if (!m_escape_data.write(stream))
		return false;
	put(stream, m_seed);
	return m_battlefield->write(stream);
}

// Goes on with the combat, and then with the turn.
//
// Retail bug: a combat of an army without a player, at the end of the day, is followed by the new
// day alone (t_adventure_map::resume_turn). What do_end_turn does for the first player is left out:
// a human gets no message and no automatic save, caravans come a day later, and the timed events of
// the day never happen. The armies that had moved before the combat may move once more, too, with
// what they have left of their movement.
VA(0x0080dfa0, 0x715)
bool t_saved_combat::launch(t_adventure_map* map, t_adventure_frame* frame)
{
	t_turn_duration_timer_suspender   suspender(frame->get_turn_duration_timer());
	t_counted_ptr<t_saved_combat>     self(this);
	t_combat_result                   result = k_combat_result_none;
	t_counted_ptr<t_army>             new_army;
	t_counted_ptr<t_adventure_object> defending_object;
	t_counted_ptr<t_adventure_object> attacking_object;
	t_creature_array*                 army;
	t_adventure_map_window*           map_window;

	army = m_context->get_defender();
	if (army->get_adventure_object() != NULL)
		defending_object = army->get_adventure_object();
	army = m_context->get_attacker();
	if (army->get_adventure_object() != NULL)
		attacking_object = army->get_adventure_object();
	m_context->get_attacker()->set_in_combat(true);
	m_context->get_defender()->set_in_combat(true);
	m_context->get_adventure_frame()->set_in_combat(true);
	map_window = map->get_map_window();
	map_window->center_view(m_context->get_location());
	map->clear_saved_combat();

	t_player* attacker = m_context->get_attacker()->get_owner();
	t_player* defender = m_context->get_defender()->get_owner();
	bool      attacker_is_human = attacker != NULL && !attacker->is_computer();
	bool      defender_is_human = defender != NULL && !defender->is_computer();
	bool      attacker_is_local = false;
	bool      defender_is_local = false;
	bool      connection_failed = false;

	if (m_is_remote)
	{
		attacker_is_local = attacker != NULL && !attacker->is_computer() && attacker->is_local();
		defender_is_local = defender != NULL && !defender->is_computer() && defender->is_local();
	}
	else
	{
		attacker_is_local = attacker == NULL || attacker->is_computer() || attacker->is_local();
		defender_is_local = defender == NULL || defender->is_computer() || defender->is_local();
	}
	if (!m_is_remote)
	{
		if (!attacker_is_local)
		{
			ok_dialog(k_attacking_player_not_local);
			return false;
		}
		if (!defender_is_human && !attacker_is_human)
		{
			ok_dialog(k_no_humans_in_combat);
			return false;
		}
		if (defender != NULL && !defender->is_computer() && !defender->is_local())
		{
			try
			{
				if (!send_combat_start(defender->get_network_id(), *m_context, m_escape_data, m_seed, this))
					connection_failed = true;
			}
			catch (std::exception& error)
			{
				DEBUG_MESSAGE(error.what());
				connection_failed = true;
			}
		}
	}
	if (!(attacker_is_human && attacker_is_local) && !(defender_is_human && defender_is_local) && !connection_failed)
	{
		t_combat_results_listener listener(*m_context, defender->get_network_id(), m_escape_data);

		listener.wait_for_results();
		new_army = listener.get_new_army_ptr();
		result = listener.get_result();
	}
	else
	{
		t_counted_ptr<t_combat_window> window(new t_combat_window(*this, NULL));

		window->start();
		if (connection_failed)
			window->show_communications_failure();
		if (window->is_open())
			window->run_modal();
		new_army = window->get_new_army_ptr();
		result = window->get_result();
	}
	if (!m_is_remote)
	{
		on_combat_end(*m_context, result, new_army);
		if (!map->is_game_over())
			map->resume_turn(frame);
	}
	return true;
}

// Evidence: folded with t_town::get_ai_town_data_cache.
t_battlefield_terrain_map* t_saved_combat::get_terrain_map()
{
	return m_terrain_map;
}

VA(0x0080e6c0, 0xa0)
t_combat_context::t_combat_context(t_creature_array* attacker, t_creature_array* defender, t_adv_map_point const& location,
                                   t_town* town, t_ownable_garrisonable_adv_object const* garrison)
{
	m_attacker = attacker;
	m_defender = defender;
	m_garrison = garrison;
	m_location = location;
	m_town = town;
}

VA(0x0080e760, 0x53)
t_combat_context::~t_combat_context()
{
}

VA(0x0080e7c0, 0x31)
t_adventure_map* t_combat_context::get_adventure_map() const
{
	t_adventure_map* result = m_attacker->get_map();

	if (result == NULL)
		result = m_defender->get_map();
	return result;
}

VA(0x0080e800, 0x31)
t_adventure_frame* t_combat_context::get_adventure_frame() const
{
	t_adventure_frame* result = m_attacker->get_adventure_frame();

	if (result == NULL)
		result = m_defender->get_adventure_frame();
	return result;
}

VA(0x0080e840, 0x6)
bool const* t_combat_context::get_are_real_armies() const
{
	DATA_AT(0x00990bd0)
	static bool const k_are_real_armies[] = {true, true};

	return k_are_real_armies;
}

VA(0x0080e850, 0x136)
bool t_combat_context::base_read(std::streambuf& stream, t_adventure_map& map, int version, t_saved_combat& saved_combat)
{
	unsigned int        id;
	t_adventure_object* object;

	id = read_adventure_global_id(stream);
	if (!saved_combat.is_remote())
	{
		object = map.get_object_by_global_id(id);
		m_garrison = dynamic_cast<t_ownable_garrisonable_adv_object*>(object);
	}
	id = read_adventure_global_id(stream);
	if (!saved_combat.is_remote())
	{
		object = map.get_object_by_global_id(id);
		m_town = dynamic_cast<t_town*>(object);
	}
	if (version < 1)
		m_was_cursor_visible = true;
	else
		m_was_cursor_visible = get<unsigned char>(stream) != 0;
	::read(stream, &m_location, sizeof(m_location));
	return true;
}

VA(0x0080e990, 0x6b)
bool t_combat_context::base_read(std::streambuf& stream, t_adventure_map& map, t_saved_combat& saved_combat)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > 1)
		return false;
	return base_read(stream, map, version, saved_combat);
}

// Evidence: folded with t_combat_object_base::can_be_attacked.
bool t_combat_context::save_allowed() const
{
	return false;
}

// Evidence: folded with t_combat_object_base::can_be_attacked.
bool t_combat_context::keeps_artifacts() const
{
	return false;
}

// Evidence: folded with t_adv_actor_model::is_trigger_cell.
bool t_combat_context::allows_auto_arrange(bool is_defender) const
{
	return true;
}

VA(0x0080ea00, 0xb5)
bool t_combat_context::write(std::streambuf& stream) const
{
	unsigned int id;

	put<unsigned short>(stream, 1);
	if (m_garrison == NULL)
		id = k_no_global_id;
	else
		id = m_garrison->get_global_id();
	write_adventure_global_id(stream, id);
	if (m_town == NULL)
		id = k_no_global_id;
	else
		id = m_town->get_global_id();
	write_adventure_global_id(stream, id);
	put<unsigned char>(stream, m_was_cursor_visible);
	::write(stream, &m_location, sizeof(m_location));
	return true;
}

VA(0x0080eac0, 0x82)
t_combat_context_adv_object::t_combat_context_adv_object()
{
}

VA(0x0080eb70, 0xfb)
t_combat_context_adv_object::t_combat_context_adv_object(t_army* attacker, t_creature_array* defender,
                                                         t_adv_map_point const& location, t_town* town,
                                                         t_ownable_garrisonable_adv_object const* garrison)
	: t_combat_context(attacker, defender, location, town, garrison)
{
	m_army = attacker;
}

// Evidence: folded with t_abstract_combat_object::get_compound_object.
t_combat_context_type t_combat_context_adv_object::get_type() const
{
	return k_combat_context_adv_object;
}

VA(0x0080ec70, 0xa3)
void t_combat_context_adv_object::on_combat_end(t_combat_result result)
{
	t_adventure_object* object = m_defender->get_adventure_object();
	t_adventure_frame*  frame = m_defender->get_adventure_frame();

	object->on_combat_end(m_army.get(), result, m_losses, frame);
	get_adventure_map()->post_trigger(m_army.get(), object, frame);
}

VA(0x0080ed20, 0x1d5)
bool t_combat_context_adv_object::read(std::streambuf& stream, t_adventure_map& map, t_saved_combat& saved_combat)
{
	int                 version = get<unsigned short>(stream);
	unsigned int        id;
	t_adventure_object* object;

	if (version < 0 || version > 1)
		return false;
	if (version < 1)
	{
		if (!base_read(stream, map, 0, saved_combat))
			return false;
	}
	else if (!base_read(stream, map, saved_combat))
		return false;
	id = read_adventure_global_id(stream);
	if (!saved_combat.is_remote())
	{
		object = map.get_object_by_global_id(id);
		m_army = dynamic_cast<t_army*>(object);
		m_attacker = m_army.get();
	}
	id = read_adventure_global_id(stream);
	if (!saved_combat.is_remote())
	{
		object = map.get_object_by_global_id(id);
		m_defender = dynamic_cast<t_creature_array*>(object);
	}
	return true;
}

VA(0x0080ef00, 0x138)
bool t_combat_context_adv_object::write(std::streambuf& stream) const
{
	put<unsigned short>(stream, 1);
	if (!t_combat_context::write(stream))
		return false;

	unsigned int id = m_army->get_adventure_object()->get_global_id();

	write_adventure_global_id(stream, id);
	assert(m_army == m_attacker);
	id = m_defender->get_adventure_object()->get_global_id();
	write_adventure_global_id(stream, id);
	return true;
}

// Evidence: folded with t_combat_object_base::is_permanent.
bool t_combat_context_adv_object::save_allowed() const
{
	return true;
}
