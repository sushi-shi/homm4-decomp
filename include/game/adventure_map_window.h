// The window that shows the adventure map.
//
// Evidence: only the members that the units matched so far use are described. What the header of t_map_renderer includes stands here: the initializers of script_creature_action, which sees
// this window but not the adventure map, are those of the size of a tile and of abstract_tile.h.
#ifndef ADVENTURE_MAP_WINDOW_H
#define ADVENTURE_MAP_WINDOW_H

#include "abstract_tile.h"
#include "map_renderer.h"
#include "tile_size.h"
#include "window.h"

class t_adventure_frame;

struct t_bitmap_cursor
{
	t_bitmap_cursor();
	~t_bitmap_cursor();

private:
	char m_unknown_0[8]; // two references that are counted
};

class t_adventure_map_window_base : public t_window, public t_map_renderer
{
public:
	void               center_view(t_screen_point point);
	void               center_view(t_level_map_point_2d const& point);
	t_adventure_frame* get_frame() const
	{
		return m_frame;
	}

private:
	char               m_unknown_d0[0xc];
	t_adventure_frame* m_frame;
};

class t_adventure_map_window : public t_adventure_map_window_base
{
public:
	t_bitmap_cursor const& get_activate_cursor() const
	{
		return use_boat_cursors() ? m_boat_activate_cursor : m_activate_cursor;
	}
	t_bitmap_cursor const& get_attack_cursor() const
	{
		return m_attack_cursor;
	}
	t_bitmap_cursor const& get_move_cursor() const
	{
		return use_boat_cursors() ? m_boat_move_cursor : m_move_cursor;
	}
	t_bitmap_cursor const& get_normal_cursor() const
	{
		return m_normal_cursor;
	}
	t_bitmap_cursor const& get_transfer_cursor() const
	{
		return m_transfer_cursor;
	}
	bool halt_movement();
	bool use_boat_cursors() const;

private:
	char            m_unknown_e0[4];
	t_bitmap_cursor m_activate_cursor;
	t_bitmap_cursor m_boat_activate_cursor;
	char            m_unknown_f4[8];
	t_bitmap_cursor m_attack_cursor;
	char            m_unknown_104[0x20];
	t_bitmap_cursor m_normal_cursor;
	t_bitmap_cursor m_move_cursor;
	t_bitmap_cursor m_boat_move_cursor;
	char            m_unknown_13c[0x10];
	t_bitmap_cursor m_transfer_cursor;
};

#endif
