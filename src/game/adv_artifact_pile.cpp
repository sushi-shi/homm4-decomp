#include "precompiled.h"

// FLAGGED FOR CLEANUP (accepted for 100%): nothing uses these names. With them the type
// information and the adjustors of this file stand in the original's order.
extern int q_1_name, q_2_name, q_3_name, q_4_name, q_5_name, q_6_name, q_7_name, q_8_name, q_9_name;

#include "adv_artifact_pile.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "army.h"
#include "creature_array.h"
#include "dialog_booty.h"
#include "function_handler.h"
#include "handler.h"
#include "object_registration.h"
#include "options.h"
#include "player.h"
#include "progress_handler.h"
#include "report_combat_results.h"
#include "simple_dialog.h"
#include "streambuf_operators.h"

namespace
{
	int const k_version = 0;

	t_object_registration<t_adv_artifact_pile> k_registration(k_adv_object_artifact_pile);

	struct t_object_pile_scanner_data
	{
		t_counted_ptr<t_adv_artifact_pile> pile;
		t_adventure_map*                   map;
		t_adv_map_point                    point;
		bool                               found;
		bool                               found_open;
		t_creature_array const*            army;
	};
}

VA(0x004322b0, 0x12f)
t_adv_artifact_pile::t_adv_artifact_pile(std::string const& model_name)
	: t_stationary_adventure_object(model_name)
{
}

VA(0x004324c0, 0x199)
t_adv_artifact_pile::t_adv_artifact_pile(bool at_sea)
	: t_stationary_adventure_object(at_sea ? "Internal.Artifact Pile Ocean" : "Internal.Artifact Pile Land")
{
}

VA(0x00432660, 0x39a)
void t_adv_artifact_pile::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                           t_adventure_frame* frame)
{
	if (army->t_creature_array::get_owner() != 0 && !army->get_owner()->is_computer())
	{
		if (m_artifacts.empty())
			ok_dialog(get_text("empty"), get_dialog_bottom(point), get_name());
		else
		{
			t_counted_ptr<t_dialog_booty> dialog
				= new t_dialog_booty(frame, frame, *army, m_artifacts, get_name(), get_text("initial"));

			dialog->run_modal();
		}
	}
	else
		auto_distribute_booty(*army, m_artifacts);
	destroy();
}

VA(0x00432a00, 0x30f)
void t_adv_artifact_pile::add_artifacts(t_artifact_list const& artifacts, t_player* player, t_player* enemy)
{
	m_artifacts.insert(m_artifacts.begin(), artifacts.begin(), artifacts.end());
	add_player(player);
	add_player(enemy);
}

VA(0x00432f00, 0x24b)
void t_adv_artifact_pile::add_player(t_player* player)
{
	if (player != 0)
	{
		int team = player->get_team();

		if (m_visible_to.size() <= team)
			m_visible_to.resize(team + 1);
		m_visible_to[team] = true;
	}
}

int t_adv_artifact_pile::get_version() const
{
	return k_version;
}

bool t_adv_artifact_pile::is_deleted_by_deletion_marker() const
{
	return false;
}

VA(0x00433150, 0x1db)
bool t_adv_artifact_pile::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	if (version < 0 || version > k_version)
		return false;
	m_artifacts.clear();

	int count = get<unsigned short>(stream);

	while (count != 0)
	{
		m_artifacts.push_back(t_artifact());
		if (!m_artifacts.back().read(stream))
			return false;
		count--;
	}
	if (!m_visible_to.read(stream))
		return false;
	return true;
}

VA(0x004335c0, 0xdb)
bool t_adv_artifact_pile::is_visible_to(int team) const
{
	if (!get_enable_shroud())
		return true;
	t_adventure_tile const& tile = (*get_map())[get_position()];

	if (tile.get_visibility(team) == k_tile_visible)
		return true;
	if (team < 0)
		return true;
	if (m_visible_to.size() <= team)
		return false;
	return m_visible_to[team];
}

bool t_adv_artifact_pile::can_be_hidden() const
{
	return true;
}

VA(0x004336a0, 0xa2)
bool t_adv_artifact_pile::write(std::streambuf& stream) const
{
	put<unsigned short>(stream, m_artifacts.size());
	for (t_artifact_list::const_iterator artifact = m_artifacts.begin(); artifact != m_artifacts.end(); ++artifact)
	{
		if (!artifact->write(stream))
			return false;
	}
	if (!m_visible_to.write(stream))
		return false;
	return true;
}

VA(0x00433750, 0x163)
bool t_adv_artifact_pile::is_good_creation_point(t_adv_map_point point, t_counted_ptr<t_adv_artifact_pile>& pile,
                                                 t_adventure_map* map)
{
	if (!map->is_valid(point))
		return false;

	t_adventure_tile const& tile = (*map)[point];
	int                     count = tile.get_intersecting_object_count();

	for (int i = 0; i < count; i++)
	{
		int                 id = tile.get_intersecting_object_id(i);
		t_adventure_object& object = map->get_adv_object(id);

		if (object.get_position() == point)
		{
			t_adv_artifact_pile* other = dynamic_cast<t_adv_artifact_pile*>(&object);

			if (other != 0)
			{
				pile = other;
				return true;
			}
		}
	}
	return !tile.is_blocked(point.on_bridge);
}

VA(0x00433b10, 0x170)
static void object_pile_scanner(t_adv_map_point const& point, bool& stop, t_object_pile_scanner_data& data)
{
	if (!point.on_bridge && data.map->get_adv_tile(point).has_ramp())
		return;
	if (t_adv_artifact_pile::is_good_creation_point(point, data.pile, data.map))
	{
		if (data.pile != 0)
		{
			data.point = point;
			stop = true;
			return;
		}
		if (data.found_open)
			return;
		if (data.map->is_open(point, *data.army))
		{
			data.found = true;
			data.found_open = true;
			data.point = point;
		}
		if (!data.found)
		{
			data.point = point;
			data.found = true;
		}
	}
	else if (!data.found)
		data.point = point;
}

VA(0x004338c0, 0x249)
bool t_adv_artifact_pile::scan_for_good_creation_point(t_adventure_object const& object, t_creature_array const& army,
                                                       t_adv_map_point& point, t_counted_ptr<t_adv_artifact_pile>& pile)
{
	assert(object.is_on_map());

	t_object_pile_scanner_data data;

	data.found = false;
	data.found_open = false;
	data.point = object.get_position();
	data.pile = pile;
	data.map = object.get_map();
	data.army = &army;

	t_adv_map_point                                                         trigger;
	t_handler_3<t_adv_map_point const&, bool&, t_object_pile_scanner_data&> function
		= function_3_handler(object_pile_scanner);
	t_handler_2<t_adv_map_point const&, bool&>                              handler
		= add_3rd_argument<t_adv_map_point const&, bool&, t_object_pile_scanner_data&>(function, data);
	t_handler_3<t_adv_map_point const&, t_adv_map_point const&, bool&>      scanner
		= new t_discard_2nd_handler_3<t_adv_map_point const&, t_adv_map_point const&, bool&>(handler);
	object.scan_adjacent_spaces(scanner, trigger);
	pile = data.pile;
	point = data.point;
	return data.found;
}

VA(0x00433c80, 0x2d0)
void t_adv_artifact_pile::drop_graveyard_artifacts(t_creature_array& army, t_player* player)
{
	t_adventure_map* map = army.get_map();

	if (map == 0)
		return;

	t_adv_map_point point;

	if (!army.get_virtual_position(point))
		return;

	t_artifact_list artifacts;
	t_army          graveyard;

	for (int i = 0; i < t_creature_array::k_size; i++)
		army[i].redistribute_artifacts(graveyard, artifacts);
	if (!artifacts.empty())
	{
		t_counted_ptr<t_adv_artifact_pile> pile;

		is_good_creation_point(point, pile, map);
		if (pile == 0)
		{
			pile = new t_adv_artifact_pile(map->is_ocean(point));
			pile->place(*map, point);
		}
		pile->add_artifacts(artifacts, player, 0);
	}
}
