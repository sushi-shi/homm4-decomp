#include "precompiled.h"

#include "adventure_map.h"
#include "army.h"
// Chosen for the match, not proven: the place of this line among the others.
#include "placed_event_trigger.h"
#include "object_registration.h"
#include "streambuf_operators.h"
#include "tile_size.h"

namespace
{
	int const k_map_version = 1;

	DATA_AT(0x00ac1340)
	t_object_registration<t_placed_event_trigger>    g_placed_event_trigger_registration(k_adv_object_event_trigger);
	DATA_AT(0x00ac133c)
	t_object_registration<t_adv_object_pandoras_box> g_pandoras_box_registration(k_adv_object_pandoras_box);
}

int t_placed_event_base::get_version() const
{
	return 1;
}

bool t_placed_event_base::is_visible_to(int team) const
{
	return false;
}

bool t_placed_event_base::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	return version < 1 || read_string16(stream, m_event_name);
}

bool t_placed_event_base::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_map_version)
		return false;
	return version < 1 || read_string16(stream, m_event_name);
}

bool t_placed_event_base::write(std::streambuf& stream) const
{
	return write_string16(stream, m_event_name);
}

VA(0x007dc390, 0x96)
bool t_placed_event_base::trigger_event(t_army& army)
{
	if (army.get_owner() != 0)
	{
		get_map()->process_placed_events(get_event_name(), army, this);
		return true;
	}
	return false;
}

bool t_placed_event_trigger::is_triggered_by(t_creature_array const& army) const
{
	return false;
}

bool t_placed_event_trigger::blocks_army(t_creature_array const& army, t_path_search_type search_type) const
{
	return false;
}

VA(0x007dc440, 0x14)
t_screen_rect t_placed_event_trigger::get_shadow_rect() const
{
	return t_screen_rect(0, 0, 0, 0);
}

VA(0x007dc460, 0x14)
t_screen_rect t_placed_event_trigger::get_shadow_rect(unsigned long time) const
{
	return t_screen_rect(0, 0, 0, 0);
}

int t_placed_event_trigger::get_subimage_count() const
{
	return 0;
}

bool t_adv_object_pandoras_box::is_triggered_by(t_creature_array const& army) const
{
	return true;
}

VA(0x007dc480, 0x12)
bool t_adv_object_pandoras_box::blocks_army(t_creature_array const& army, t_path_search_type search_type) const
{
	return t_adventure_object::blocks_army(army, search_type);
}

VA(0x007dc4a0, 0x6a)
void t_adv_object_pandoras_box::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                                 t_adventure_frame* frame)
{
	t_counted_ptr<t_adventure_object> self = this; // the event may take it from the map

	trigger_event(*army);
}

VA(0x007dc510, 0x17)
bool t_adv_object_pandoras_box::is_visible_to(int team) const
{
	return t_abstract_adv_object::is_visible_to(team);
}
