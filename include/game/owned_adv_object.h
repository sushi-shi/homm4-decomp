// The objects that do not move and that a player can own.
#ifndef OWNED_ADV_OBJECT_H
#define OWNED_ADV_OBJECT_H

#include <assert.h>

#include "fixed_ints.h"
#include "adventure_object.h"
#include "player_color.h"
#include "stationary_adventure_object.h"

class t_owned_adv_object : public t_stationary_adventure_object
{
public:
	t_owned_adv_object(std::string const& model_name)
		: t_stationary_adventure_object(model_name)
	{
		m_owner = k_no_player_number;
		m_initial_color = k_player_gray;
		m_scouting_range = 0;
	}

	virtual void           destroy();
	virtual i32            get_owner_number() const
	{
		return m_owner;
	}
	virtual t_player_color get_player_color() const;
	virtual i32            get_scouting_range() const;
	virtual void           initialize(t_adventure_map& map);
	virtual void           place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool           read(std::streambuf& stream, t_qualified_adv_object_type const& type, i32 version);
	virtual void           set_owner(i32 player_number); // less than 0 for nobody
	virtual void           update_state();
	virtual bool           write(std::streambuf& stream) const;

protected:
	virtual i32 compute_scouting_range() const;
	void        set_player_color(t_player_color new_player_color)
	{
		assert(new_player_color >= 0 && new_player_color < k_player_color_count);
		assert(m_owner < 0);
		m_initial_color = new_player_color;
	}
	void setup_flag_color();

	i32            m_owner;
	t_player_color m_initial_color; // the owner that the map gives, until the map is ready to number the players
	i32            m_scouting_range;
};

#endif
