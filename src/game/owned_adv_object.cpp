#include "precompiled.h"

#include "owned_adv_object.h"

#include "adventure_map.h"
#include "float_object.h"
#include "footprint.h"
#include "player.h"
#include "streambuf_operators.h"
#include "va.h"

VA(0x007d6bb0, 0x31)
void t_owned_adv_object::destroy()
{
	if (is_on_map() && m_owner >= 0)
		get_owner()->remove_object(this);
	t_stationary_adventure_object::destroy();
}

VA(0x007d6bf0, 0x7f)
void t_owned_adv_object::set_owner(int player_number)
{
	if (player_number == m_owner)
		return;
	if (m_map != 0)
		m_map->record_set_owner_event(this, player_number);

	int old_owner_number = m_owner;

	if (is_on_map() && m_owner >= 0)
		get_owner()->remove_object(this);
	m_owner = player_number;
	if (is_on_map() && m_owner >= 0)
		get_owner()->add_object(this);
	setup_flag_color();
	on_owner_changed(m_owner, old_owner_number);
}

bool t_owned_adv_object::write(std::streambuf& stream) const
{
	put<signed char>(stream, m_owner);
	return true;
}

VA(0x007d6c70, 0x4c)
bool t_owned_adv_object::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	set_owner(get<signed char>(stream));
	return true;
}

// Evidence: the debug build has an assert at the start, as long as the test of one
// member; the words are ours.
VA(0x007d6cc0, 0x63)
void t_owned_adv_object::initialize(t_adventure_map& map)
{
	assert(m_map != 0);
	t_stationary_adventure_object::initialize(map);
	if (m_initial_color != k_player_gray)
	{
		m_owner = map.get_or_add_player_number(m_initial_color);
		assert(m_owner >= 0);
		m_initial_color = k_player_gray;
	}
	if (m_owner >= 0)
		get_owner()->add_object(this);
	setup_flag_color();
	if (m_owner >= 0)
		on_owner_changed(m_owner, -1);
}

VA(0x007d6d30, 0x3d)
void t_owned_adv_object::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_stationary_adventure_object::place(map, point);
	if (m_owner >= 0)
		get_owner()->add_object(this);
	setup_flag_color();
}

VA(0x007d6d70, 0x88)
void t_owned_adv_object::setup_flag_color()
{
	if (is_on_map())
	{
		t_float_object float_object(this);

		if (m_owner >= 0)
			set_flag_color(m_map->get_player(m_owner).get_color());
		else
			set_flag_color(k_player_gray);
	}
}

VA(0x007d6e00, 0x4)
int t_owned_adv_object::get_scouting_range() const
{
	return m_scouting_range;
}

// Half of the longer side of the object, and three cells more.
//
// Evidence: the debug build of 2002 has a constant here and adds twice. How the three cells are
// divided between the two, and the name of the constant, are ours.
VA(0x007d6e10, 0x3a)
int t_owned_adv_object::compute_scouting_range() const
{
	t_map_point_2d size = get_footprint().get_size();
	int const      k_extra_range = 2;
	int            result;

	if (size.row > size.column)
		result = size.row;
	else
		result = size.column;
	result = result / 2 + 1;
	return result + k_extra_range;
}

VA(0x007d6e50, 0x27)
void t_owned_adv_object::update_state()
{
	t_stationary_adventure_object::update_state();

	int new_range = compute_scouting_range();

	if (new_range != m_scouting_range)
	{
		int old_range = m_scouting_range;

		m_scouting_range = new_range;
		on_scouting_range_changed(new_range, old_range);
	}
}

VA(0x007d6e80, 0x23)
t_player_color t_owned_adv_object::get_player_color() const
{
	t_player*      owner = get_owner();
	t_player_color color;

	if (owner != 0)
		color = owner->get_color();
	else
		color = m_initial_color;
	return color;
}
