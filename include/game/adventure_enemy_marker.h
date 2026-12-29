// Marks the cells of the adventure map that the enemies of an army guard.
//
// Evidence: the constructors, clear() and get_sector() fix the members. The debug map has the names
// of the functions and the text of two asserts of calculate_data_index(); get() and
// calculate_data_index() have the size and the calls that stand there. The compiler of the Chinese
// edition proves how calculate_data_index() divides its sum: with any other division it expands
// less in push() and search_to() than that program has.
#ifndef ADVENTURE_ENEMY_MARKER_H
#define ADVENTURE_ENEMY_MARKER_H

#include <assert.h>
#include <vector>

#include "adv_map_point.h"
#include "adventure_path.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "uncopyable.h"

class t_adventure_enemy_marker;
class t_adventure_map;
class t_army;
class t_creature_array;

enum t_path_search_type;
enum t_skill_mastery;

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

	bool enemies_are_marked() const
	{
		return m_enemies_marked;
	}
	t_adventure_path_data& get(int row, int column)
	{
		return m_data[row * k_size + column];
	}
	void set_enemies_marked(bool marked)
	{
		m_enemies_marked = marked;
	}

private:
	bool                  m_enemies_marked;
	t_adventure_path_data m_data[k_size * k_size];
}; // SIZE(t_adv_path_sector, 0x3c0c)

// The sectors are made when somebody first asks for one of their cells.
class t_adv_path_map
{
public:
	t_adv_path_map(int size, int level_count);

	void                   clear();
	t_adventure_path_data& get(t_adv_map_point const& point, bool mark_enemies)
	{
		int index = calculate_data_index(point); // Dead in retail (never read)

		return get_sector(point, mark_enemies)->get(point.row & (t_adv_path_sector::k_size - 1),
		                                            point.column & (t_adv_path_sector::k_size - 1));
	}
	t_adventure_path_data const& get(t_adv_map_point const& point, bool mark_enemies) const
	{
		int index = calculate_data_index(point); // Dead in retail (never read)

		return get_sector(point, mark_enemies)->get(point.row & (t_adv_path_sector::k_size - 1),
		                                            point.column & (t_adv_path_sector::k_size - 1));
	}
	bool point_exists(t_adv_map_point const& point) const // whether somebody has asked for it
	{
		int index = calculate_data_index(point);

		return m_data[index].get() != NULL;
	}
	void set_parent(t_adventure_enemy_marker* parent)
	{
		m_parent = parent;
	}

protected:
	int calculate_data_index(t_adv_map_point const& point) const
	{
		int row = point.row >> t_adv_path_sector::k_size_shift;
		int column = point.column >> t_adv_path_sector::k_size_shift;

		assert(point.level >= 0 && point.level < m_levels);
		assert(row >= 0 && row < m_size);
		assert(column >= 0 && column < m_size);

		int index = ((point.on_bridge * m_levels + point.level) * m_size + row) * m_size;

		index += column;
		assert(index < m_data.size());
		return index;
	}

	t_adv_path_sector* get_sector(t_adv_map_point const& point, bool mark_enemies) const;

	int                                                    m_size; // in sectors
	int                                                    m_levels;
	t_adventure_enemy_marker*                              m_parent;
	mutable std::vector<t_counted_ptr<t_adv_path_sector> > m_data;
}; // SIZE(t_adv_path_map, 0x1c)

// What mark_enemy() writes into the data of the map: the enemies as they are, or
// as the player sees them.
class t_adventure_path_finder_enemy_data_view
{
public:
	virtual bool compare_point(t_adventure_path_data const& data, t_adventure_path_data const& point) const = 0;
	virtual void set_point(t_adventure_path_data& data, t_adventure_path_data const& point) const = 0;

protected:
	~t_adventure_path_finder_enemy_data_view()
	{
	}
};

class t_adventure_enemy_marker : private t_uncopyable
{
public:
	t_adventure_enemy_marker(t_adventure_map& map);

	void clear() // the enemies are marked anew when somebody asks for them
	{
		m_initialized = false;
	}
	t_creature_array* get_army()
	{
		return m_army;
	}
	t_creature_array const* get_army() const
	{
		return m_army;
	}
	t_adventure_path_data& get_existing_data(t_adv_map_point const& point)
	{
		return m_path_map.get(point, true);
	}
	t_adventure_path_data const& get_existing_data(t_adv_map_point const& point) const
	{
		return m_path_map.get(point, true);
	}
	t_adventure_map* get_map() const
	{
		return m_map;
	}
	t_path_search_type get_path_type() const
	{
		return m_path_type;
	}
	void initialize();
	void set_army(t_creature_array* army);
	void set_path_type(t_path_search_type type);

protected:
	friend class t_adv_path_map;

	void find_blocked_directions(t_adventure_path_point const& point, t_creature_array const& army, bool at_sea,
	                             t_adv_map_point* points, bool* blocked, bool* valid);
	void mark_enemies(t_adv_map_point const& point, int row_count, int column_count);
	void mark_enemy(t_army const* enemy, t_adventure_path_finder_enemy_data_view const& view, t_skill_mastery stealth);

	t_creature_array*  m_army;
	t_adv_path_map     m_path_map;
	bool               m_initialized;
	t_adventure_map*   m_map;
	t_path_search_type m_path_type;
}; // SIZE(t_adventure_enemy_marker, 0x2c)

#endif
