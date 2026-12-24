// Marks the cells of the adventure map that the enemies of an army guard.
//
// Evidence: the constructors, clear() and get_sector() fix the members. The debug map has the names of the functions and the
// text of two asserts of calculate_data_index(); get() and calculate_data_index() have the size and the calls that stand there.
#ifndef ADVENTURE_ENEMY_MARKER_H
#define ADVENTURE_ENEMY_MARKER_H

#include <assert.h>
#include <vector>

#include "adv_map_point.h"
#include "adventure_path.h"
#include "counted_object.h"
#include "counted_ptr.h"

class t_adventure_enemy_marker;
class t_adventure_map;
class t_creature_array;

enum t_path_search_type;

// 16 rows and 16 columns of the map.
class t_adv_path_sector : public t_counted_object
{
public:
	enum
	{
		k_size_shift = 4,
		k_size = 1 << k_size_shift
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
		int index = calculate_data_index(point);

		return get_sector(point, mark_enemies)->get(point.row & (t_adv_path_sector::k_size - 1),
		                                            point.column & (t_adv_path_sector::k_size - 1));
	}

protected:
	int calculate_data_index(t_adv_map_point const& point) const
	{
		int row = point.row >> t_adv_path_sector::k_size_shift;
		int column = point.column >> t_adv_path_sector::k_size_shift;

		assert(point.level >= 0 && point.level < m_level_count);
		assert(row >= 0 && row < m_size);
		assert(column >= 0 && column < m_size);

		int index = point.on_bridge * m_level_count + point.level;

		index = (index * m_size + row) * m_size + column;
		assert(index < m_data.size());
		return index;
	}

	t_adv_path_sector* get_sector(t_adv_map_point const& point, bool mark_enemies) const;

	int                                             m_size; // in sectors
	int                                             m_level_count;
	t_adventure_enemy_marker*                       m_parent;
	std::vector<t_counted_ptr<t_adv_path_sector> > m_data;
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
