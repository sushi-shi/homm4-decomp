// The place where a combat happens, with everything that stands on it.
//
// Evidence: partial, only what other units ask for. t_creature_stack gets the flag 0x36c as the argument `at_sea`,
// check_steal_enchantment (0x005B26C0) walks over the list 0xd0. t_battlefield_window reads 0x50 (get_base_height, by its
// place in the constructor of the debug build), 0x68, 0x350 and 0x524, and walks over the list 0x448.
#ifndef BATTLEFIELD_H
#define BATTLEFIELD_H

#include <string>

#include "battlefield_cell.h"
#include "battlefield_size.h"
#include "combat_creature_list.h"
#include "combat_object_list.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "isometric_map.h"

class t_battlefield_window;
class t_combat_creature;
class t_combat_object_base;
class t_combat_window;
class t_mouse_window;

struct t_map_point_2d;
struct t_map_point_3d;

class t_battlefield : public t_counted_object
{
public:
	virtual ~t_battlefield();

	void add_viewer(t_battlefield_window* window)
	{
		m_window = window;
	}
	bool can_place(t_combat_object_base const& object, t_map_point_2d const& position) const;
	bool can_see(t_combat_creature const& creature, t_combat_creature const& target) const;
	bool can_see_cell(t_combat_creature const& creature, t_map_point_2d const& position) const;

	t_combat_creature_list::iterator creatures_begin()
	{
		return m_creatures.begin();
	}
	t_combat_creature_list::iterator creatures_end()
	{
		return m_creatures.end();
	}
	int get_base_height() const
	{
		return m_base_height;
	}
	t_battlefield_cell const& get_cell(t_map_point_2d const& position) const
	{
		return m_map.get(t_level_map_point_2d(position, 0));
	}
	t_combat_window* get_combat_window() const;
	std::string      get_help_text() const
	{
		return m_help_text;
	}
	t_mouse_window*       get_new_cursor(t_screen_point point);
	int                   get_size() const
	{
		return m_map.get_size();
	}
	t_screen_point const& get_view_size() const;
	bool                  is_sea_battle() const
	{
		return m_is_sea_battle;
	}
	bool is_valid(t_map_point_2d const& position) const
	{
		return m_map.is_valid(position);
	}
	void left_button_down(t_screen_point const& point);
	void left_click(t_screen_point const& point);
	t_combat_object_list::iterator objects_begin()
	{
		return m_objects.begin();
	}
	t_combat_object_list::const_iterator objects_begin() const
	{
		return m_objects.begin();
	}
	t_combat_object_list::iterator objects_end()
	{
		return m_objects.end();
	}
	t_combat_object_list::const_iterator objects_end() const
	{
		return m_objects.end();
	}
	void place_object(t_counted_ptr<t_abstract_combat_object> object, t_map_point_3d const& position);
	void remove_object(t_counted_ptr<t_abstract_combat_object> object);
	void remove_viewer(t_battlefield_window* window)
	{
		if (m_window == window)
			m_window = 0;
	}
	void right_click(t_screen_point const& point);

private:
	unsigned char                       m_unknown_008[0x50 - 0x08];
	int                                 m_base_height;
	unsigned char                       m_unknown_054[0x68 - 0x54];
	t_isometric_map<t_battlefield_cell> m_map;
	unsigned char                       m_unknown_094[0xd0 - 0x94];
	t_combat_creature_list              m_creatures;
	unsigned char                       m_unknown_0dc[0x350 - 0xdc];
	std::string                         m_help_text;
	unsigned char                       m_unknown_360[0x36c - 0x360];
	bool                                m_is_sea_battle;
	unsigned char                       m_unknown_370[0x448 - 0x370];
	t_combat_object_list                m_objects; // those with a smaller depth stand behind
	unsigned char                       m_unknown_454[0x524 - 0x454];
	t_battlefield_window*               m_window;
};

#endif
