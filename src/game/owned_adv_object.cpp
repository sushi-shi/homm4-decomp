#include "precompiled.h"

#include "owned_adv_object.h"

#include "adventure_map.h"
#include "float_object.h"
#include "footprint.h"
#include "player.h"
#include "streambuf_operators.h"

void t_owned_adv_object::destroy()
{
	if (is_on_map() && m_owner >= 0)
		get_owner()->remove_object(this);
	t_stationary_adventure_object::destroy();
}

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

bool t_owned_adv_object::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	set_owner(get<signed char>(stream));
	return true;
}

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

void t_owned_adv_object::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_stationary_adventure_object::place(map, point);
	if (m_owner >= 0)
		get_owner()->add_object(this);
	setup_flag_color();
}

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

int t_owned_adv_object::get_scouting_range() const
{
	return m_scouting_range;
}

// Half of the longer side of the object, and three cells more.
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
