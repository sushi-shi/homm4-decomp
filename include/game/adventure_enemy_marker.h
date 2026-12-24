// Marks the cells of the adventure map that the enemies of an army guard.
//
// Evidence: the constructors, clear() and get_sector() fix the members; the debug map has the names of the functions. The
// meaning of most members of t_adventure_path_data is open, because nothing matched so far uses them.
#ifndef ADVENTURE_ENEMY_MARKER_H
#define ADVENTURE_ENEMY_MARKER_H

#include <string.h>
#include <vector>

#include "adv_map_point.h"
#include "counted_object.h"
#include "counted_ptr.h"

class t_adventure_enemy_marker;
class t_adventure_map;
class t_creature_array;

enum t_path_search_type;

struct t_adventure_path_data
{
	t_adventure_path_data()
	{
		memset(this, 0, sizeof(*this));
	}

	unsigned             unknown_0 : 8;
	unsigned             enemy_near : 1; // an army that comes here can be attacked
	unsigned             unknown_9 : 23;
	char                 m_unknown_4[0x14];
	t_level_map_point_2d m_unknown_18;
	char                 m_unknown_24[0x18];
};

// 16 rows and 16 columns of the map.
class t_adv_path_sector : public t_counted_object
{
public:
	enum
	{
		k_size = 16
	};

	t_adv_path_sector();

	t_adventure_path_data& get(int row, int column)
	{
		return m_data[row * k_size + column];
	}

private:
	bool                  m_enemies_marked;
	t_adventure_path_data m_data[k_size * k_size];
};

// The sectors are made when somebody first asks for one of their cells.
class t_adv_path_map
{
public:
	t_adv_path_map(int size, int level_count);

	void                   clear();
	t_adventure_path_data& get(t_adv_map_point const& point, bool mark_enemies)
	{
		int column = point.column & (t_adv_path_sector::k_size - 1);
		int row = point.row & (t_adv_path_sector::k_size - 1);

		return get_sector(point, mark_enemies)->get(row, column);
	}

protected:
	t_adv_path_sector* get_sector(t_adv_map_point const& point, bool mark_enemies) const;

	int                                             m_size; // in sectors
	int                                             m_level_count;
	t_adventure_enemy_marker*                       m_parent;
	std::vector<t_counted_ptr<t_adv_path_sector> > m_sectors;
};

class t_adventure_enemy_marker
{
public:
	t_adventure_enemy_marker(t_adventure_map& map);

	t_adventure_path_data& get_existing_data(t_adv_map_point const& point)
	{
		return m_path_map.get(point, true);
	}
	void initialize();
	void set_army(t_creature_array* army);
	void set_path_type(t_path_search_type type);

protected:
	t_creature_array*  m_army;
	t_adv_path_map     m_path_map;
	bool               m_initialized;
	t_adventure_map*   m_map;
	t_path_search_type m_path_type;
};

#endif
