#include "precompiled.h"

#include "lighthouse.h"

#include "adventure_ai.h"
#include "adventure_map.h"
#include "army.h"
#include "creature_array.h"
#include "object_registration.h"
#include "player.h"
#include "simple_dialog.h"
#include "streambuf_operators.h"
#include "va.h"

namespace
{
	DATA(0x00abde3c)
	t_object_registration<t_lighthouse> g_lighthouse_registration(k_adv_object_lighthouse);

	inline int to_base_map_format_version(int version)
	{
		return version;
	}
}

bool t_lighthouse::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int const k_map_version = 2;
	int       version = get<unsigned short>(stream);

	if (version < 0 || version > k_map_version)
		return false;
	return t_owned_scriptable_adv_object::read_from_map(stream, handler, to_base_map_format_version(version));
}

VA(0x0075bf60, 0x3ee)
void t_lighthouse::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                    t_adventure_frame* frame)
{
	t_player*   player = army->get_owner();
	std::string text;

	if (player == get_owner())
		text = get_text("empty");
	else if (is_ally(player, get_owner()))
		text = get_text("refused_ally");
	else if (army->get_living_hero_count() == 0)
		text = get_text("no_heroes");
	else
	{
		set_owner(army->get_owner_number());
		text = get_text("initial");
	}
	if (player != 0 && !player->is_computer())
		ok_dialog(text, get_dialog_bottom(point), get_name());
}

// The more water the map has, the more it is worth: up to 2/15 of the value of the army on a map
// without land. A friend's lighthouse is worth nothing, and only a living hero can take one.
VA(0x0075c350, 0xab)
float t_lighthouse::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	if (get_owner() == army.get_owner())
		return 0;
	if (army.get_living_hero_count() == 0)
		return 0;

	float scale = ai.scale_for_aggression(get_owner(), army.get_owner());

	scale *= 1.0f - ai.get_land_coverage();
	return army.ai_value() * scale * 0.1333f;
}

VA(0x0075c400, 0x42)
void t_lighthouse::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_owned_scriptable_adv_object::place(map, point);
	if (get_owner() != 0)
		get_owner()->add_lighthouse(this);
}

VA(0x0075c450, 0x67)
void t_lighthouse::set_owner(int player_number)
{
	if (get_owner() != 0)
		get_owner()->remove_lighthouse(this);
	t_owned_scriptable_adv_object::set_owner(player_number);
	if (get_owner() != 0)
		get_owner()->add_lighthouse(this);
}
