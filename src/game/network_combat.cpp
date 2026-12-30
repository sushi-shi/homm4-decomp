#include "precompiled.h"

#include "adventure_frame.h"
#include "artifact.h"
#include "combat_context.h"
#include "combat_escape_data.h"
#include "combat_result.h"
#include "combat_side.h"
#include "combat_window.h"
#include "creature_array_wrapper.h"
#include "game_application.h"
// Chosen for the match, not proven: the place of this line among the others.
#include "network_combat.h"
#include "network_manager.h"
#include "ownable_garrisonable_adv_object.h"
#include "persistant_grail_data_source.h"
#include "saved_combat.h"
#include "streambuf_adv_map_point.h"
#include "streambuf_operators.h"
#include "town.h"

namespace
{
	// The army of a player whose towns are at another computer.
	class t_creature_array_wrapper_with_grail_data : public t_creature_array_wrapper
	{
	public:
		t_creature_array_wrapper_with_grail_data(t_adventure_map* map, int player_number);

		virtual t_abstract_grail_data_source const& get_grail_data() const;

		void set_grail_data(t_abstract_grail_data_source const* grail_data)
		{
			m_grail_data = grail_data;
		}

	private:
		t_abstract_grail_data_source const* m_grail_data;
	}; // SIZE(t_creature_array_wrapper_with_grail_data, 0x78)

	typedef t_counted_ptr<t_creature_array_wrapper_with_grail_data> t_creature_array_wrapper_ptr;

	// A combat that began on the adventure map of another computer.
	class t_combat_context_remote : public t_combat_context
	{
	public:
		t_combat_context_remote();

		virtual t_combat_context_type get_type() const;
		virtual bool                  keeps_artifacts() const;
		virtual void                  on_combat_end(t_combat_result result);
		virtual bool                  read(std::streambuf& stream, t_adventure_map& map, t_saved_combat& saved_combat);
		virtual bool                  save_allowed() const;
		virtual bool                  write(std::streambuf& stream) const;

		t_creature_array_wrapper_ptr create_army(bool is_defender, t_adventure_map* map, int player_number);
		void                         set_location(t_adv_map_point const& location)
		{
			m_location = location;
		}
		void set_keeps_artifacts(bool keeps_artifacts)
		{
			m_keeps_artifacts = keeps_artifacts;
		}

	private:
		t_creature_array_wrapper_ptr m_armies[k_combat_side_count];
		bool                         m_keeps_artifacts; // the answer of the other computer's context
	}; // SIZE(t_combat_context_remote, 0xd8)

	// What the combat window has to know about the place.
	enum t_combat_place
	{
		k_place_town,
		k_place_garrison,
		k_place_other
	};

	t_creature_array_wrapper_with_grail_data::t_creature_array_wrapper_with_grail_data(t_adventure_map* map, int player_number)
		: t_creature_array_wrapper(map, player_number, k_creature_array_wrapper_movement)
	{
		m_grail_data = NULL;
	}

	VA(0x007a57d0, 0xd)
	t_abstract_grail_data_source const& t_creature_array_wrapper_with_grail_data::get_grail_data() const
	{
		if (m_grail_data != NULL)
			return *m_grail_data;
		return t_creature_array_wrapper::get_grail_data();
	}

	t_combat_context_remote::t_combat_context_remote()
	{
		m_attacker = NULL;
		m_defender = NULL;
		m_garrison = NULL;
		m_town = NULL;
		m_was_cursor_visible = t_game_application::is_cursor_visible();
	}

	VA(0x007a5880, 0x130)
	t_creature_array_wrapper_ptr t_combat_context_remote::create_army(bool is_defender, t_adventure_map* map, int player_number)
	{
		m_armies[is_defender] = new t_creature_array_wrapper_with_grail_data(map, player_number);
		if (is_defender)
			m_defender = m_armies[is_defender].get();
		else
			m_attacker = m_armies[k_combat_side_attacker].get();
		return m_armies[is_defender];
	}

	// Evidence: the Mac version has create_army and the next six in this order
	// (0x636980 to 0x636920).
	t_combat_context_type t_combat_context_remote::get_type() const
	{
		return k_combat_context_remote;
	}

	VA(0x007a59b0, 0x7)
	bool t_combat_context_remote::keeps_artifacts() const
	{
		return m_keeps_artifacts;
	}

	bool t_combat_context_remote::read(std::streambuf& stream, t_adventure_map& map, t_saved_combat& saved_combat)
	{
		return false;
	}

	bool t_combat_context_remote::save_allowed() const
	{
		return false;
	}

	bool t_combat_context_remote::write(std::streambuf& stream) const
	{
		return false;
	}

	void t_combat_context_remote::on_combat_end(t_combat_result result)
	{
	}
}

// What the message holds behind its type. The numbers are bytes:
//
//     13 location | 1 keeps_artifacts | the escape data
//     for the attacker and then for the defender:
//         1 player number | the army | 1 magic dampener, 0 to 100 | the grail data | 2 type of boat
//     4 seed
//     1 place     town:      1 castle level | 1 type of the town
//                 garrison:  1 castle level
//                 other:     nothing
//     1 flag      the saved combat, if the flag is set
//
// Evidence: the boat's type goes through the operator, its copy has a place of its own in the
// frame; the copies that put() gets of the other values lie in the place of a parameter. The
// frame also shows the local for the player's number.
//
// Chosen for the match, not proven: the locals for the level of the castle and for the town's type,
// written like the one for the player. The inliner asks for 22 to 30 more than a function without
// all four, and with any one left out a call differs.
VA(0x007a59c0, 0x632)
bool send_combat_start(unsigned long player_id, t_combat_context const& context, t_combat_escape_data const& escape_data, long seed,
                       t_saved_combat const* saved_combat)
{
	t_counted_ptr<t_network_message> message_ptr = new t_network_message(k_message_combat_start);
	t_network_message*               message = message_ptr;
	t_creature_array*                armies[k_combat_side_count] = {context.get_attacker(), context.get_defender()};
	int                              i;

	*message << context.get_location();
	put(*message, context.keeps_artifacts());
	if (!escape_data.write(*message))
		return false;
	for (i = 0; i < k_combat_side_count; i++)
	{
		t_creature_array* army = armies[i];
		int               player_number = army->get_owner_number();

		put<signed char>(*message, player_number);
		if (!army->write(*message))
			return false;

		int bonus = army->get_magic_dampener_bonus();

		if (bonus < 0)
			bonus = 0;
		else if (bonus > 100)
			bonus = 100;
		put<unsigned char>(*message, bonus);

		t_persistant_grail_data_source grail_data(army->get_grail_data());

		if (!grail_data.write(*message))
			return false;
		*message << static_cast<unsigned short>(army->get_boat_type());
	}
	put(*message, seed);

	t_town*                                  town = context.get_town();
	t_ownable_garrisonable_adv_object const* garrison = context.get_garrison();

	if (town != NULL)
	{
		put<unsigned char>(*message, k_place_town);

		int castle_level = town->get_castle_level();

		put<unsigned char>(*message, castle_level);

		int town_type = town->get_type();

		put<unsigned char>(*message, town_type);
	}
	else if (garrison != NULL)
	{
		put<unsigned char>(*message, k_place_garrison);

		int castle_level = garrison->get_castle_level();

		put<unsigned char>(*message, castle_level);
	}
	else
		put<unsigned char>(*message, k_place_other);
	if (saved_combat != NULL)
	{
		put(*message, true);
		if (!saved_combat->write(*message))
			return false;
	}
	else
		put(*message, false);
	return get_network_manager()->send(player_id, message);
}

VA(0x007a6000, 0x749)
bool receive_combat_start(t_adventure_frame* frame, std::streambuf& stream)
{
	t_combat_escape_data                   escape_data;
	t_adventure_map*                       map = frame->get_map();
	t_counted_ptr<t_combat_context_remote> context(new t_combat_context_remote);

	t_adv_map_point location;

	stream >> location;
	context->set_location(location);
	context->set_keeps_artifacts(get<bool>(stream));
	if (!escape_data.read(stream))
		return false;

	t_persistant_grail_data_source grail_data[k_combat_side_count];
	int                            dampener_bonuses[k_combat_side_count];
	t_town_type                    boat_types[k_combat_side_count];

	for (int i = 0; i < k_combat_side_count; i++)
	{
		int                          player_number = get<signed char>(stream);
		t_creature_array_wrapper_ptr army(context->create_army(i != k_combat_side_attacker, map, player_number));

		if (!army->read(stream))
			return false;
		army->read_postplacement(*map);
		dampener_bonuses[i] = get<unsigned char>(stream);
		if (!grail_data[i].read(stream))
			return false;
		army->set_grail_data(&grail_data[i]);
		boat_types[i] = static_cast<t_town_type>(get<short>(stream));
	}

	long               seed = get<long>(stream);
	int                place = get<unsigned char>(stream); // a t_combat_place
	t_town_image_level castle_level;
	t_town_type        town_type;

	if (place == k_place_town)
	{
		castle_level = static_cast<t_town_image_level>(get<unsigned char>(stream));
		town_type = static_cast<t_town_type>(get<unsigned char>(stream));
	}
	else if (place == k_place_garrison)
	{
		castle_level = static_cast<t_town_image_level>(get<unsigned char>(stream));
		town_type = k_town_none;
	}
	else
	{
		castle_level = k_town_image_village;
		town_type = k_town_none;
	}
	// Retail bug: if the saved combat cannot be read below, this stays set until the next combat on
	// this computer. Until then close_modal_dialog() always fails, and the messages of the other
	// players wait in the queue. Only a damaged message can do that.
	frame->set_in_combat(true);

	bool has_saved_combat = get<bool>(stream);

	if (has_saved_combat)
	{
		t_counted_ptr<t_saved_combat> saved_combat(new t_saved_combat(context.get(), escape_data, seed));

		if (!saved_combat->read(stream, map))
			return false;
		if (!saved_combat->launch(map, frame))
			return false;
	}
	else
	{
		t_counted_ptr<t_combat_window> window;

		window = new t_combat_window(context.get(), frame, dampener_bonuses, &escape_data, castle_level, town_type,
		                             place == k_place_town, place == k_place_garrison, boat_types[k_combat_side_attacker],
		                             boat_types[k_combat_side_defender], seed);
		window->start();
		window->run_modal();
		t_game_application::set_cursor_visible(context->was_cursor_visible());
	}
	frame->set_in_combat(false);
	return true;
}

VA(0x007a6800, 0x270)
bool send_combat_results(unsigned long player_id, t_creature_array** armies, t_creature_array const* losses, t_combat_result result,
                         t_artifact_list const& artifacts)
{
	t_counted_ptr<t_network_message> message_ptr = new t_network_message(k_message_combat_results);
	t_network_message*               message = message_ptr;

	for (int i = 0; i < k_combat_side_count; i++)
	{
		if (!armies[i]->write(*message))
			return false;
		if (!losses[i].write(*message))
			return false;
	}
	put<signed char>(*message, result);
	put<unsigned long>(*message, artifacts.size());

	t_artifact_list::const_iterator artifact;

	for (artifact = artifacts.begin(); artifact != artifacts.end(); artifact++)
	{
		if (!artifact->write(*message))
			return false;
	}
	return get_network_manager()->send(player_id, message);
}

VA(0x007a6a70, 0x39a)
bool receive_combat_results(t_combat_context& context, std::streambuf& stream, t_combat_result& result, t_artifact_list& artifacts)
{
	t_adventure_map*                        map = context.get_adventure_map();
	t_counted_ptr<t_creature_array_wrapper> army;
	t_creature_array*                       losses = context.get_losses();
	t_creature_array*                       armies[k_combat_side_count] = {context.get_attacker(), context.get_defender()};

	for (int i = 0; i < k_combat_side_count; i++)
	{
		army = new t_creature_array_wrapper(map, armies[i]->get_owner_number(), k_creature_array_wrapper_movement);
		if (!army->read(stream) || !losses[i].read(stream))
			return false;
		armies[i]->swap_creatures(*army);
		armies[i]->read_postplacement(*map);
	}
	result = static_cast<t_combat_result>(get<signed char>(stream));

	int count = get<unsigned long>(stream);

	while (count != 0)
	{
		t_artifact artifact;

		if (!artifact.read(stream))
			return false;
		artifacts.push_back(artifact);
		count--;
	}
	return true;
}
