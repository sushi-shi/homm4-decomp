// One of the players of a game.
//
// Evidence: only the members that the units matched so far use are described.
#ifndef PLAYER_H
#define PLAYER_H

#include "abstract_grail_data_source.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "material_array.h"
#include "player_color.h"
#include "town_type.h"

class t_army_array;

class t_player : public t_abstract_grail_data_source, public t_counted_object
{
public:
	t_town_type get_alignment() const
	{
		return m_alignment;
	}
	t_army_array*       get_armies();
	t_army_array const* get_armies() const;
	t_player_color      get_color() const
	{
		return m_color;
	}
	int get_team() const
	{
		return m_team;
	}
	bool is_computer() const
	{
		return m_is_computer;
	}
	t_material_array const& get_materials() const
	{
		return m_materials;
	}
	void force_elimination();
	void gain(t_material material, int amount);
	void gain(t_material_array const& materials);
	int  get_magic_dampener_bonus() const;
	unsigned short get_max_level() const
	{
		return m_max_level;
	}
	bool has_max_level() const
	{
		return m_has_max_level;
	}
	bool is_eliminated() const;
	bool is_local() const
	{
		return m_is_local;
	}

private:
	char                        m_unknown_c[0x58];
	t_town_type                 m_alignment;
	t_counted_ptr<t_army_array> m_armies;
	char                        m_unknown_6c[0x18];
	t_player_color              m_color;
	bool                        m_is_computer;
	char                        m_unknown_8c[0x3c];
	t_material_array            m_materials;
	bool                        m_unknown_e4;
	bool                        m_has_max_level;
	char                        m_unknown_e6[0x22];
	bool                        m_is_local;
	char                        m_unknown_109[0x1f];
	unsigned short              m_max_level;
	char                        m_unknown_12a[0x18e];
	int                         m_team;
};

inline bool same_team(t_player const* left, t_player const* right)
{
	if (left == right)
		return true;
	return left != 0 && right != 0 && left->get_team() == right->get_team();
}

#endif
