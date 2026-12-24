// The window that shows the adventure map.
//
// Evidence: only the members that the units matched so far use are described; the bases are missing.
#ifndef ADVENTURE_MAP_WINDOW_H
#define ADVENTURE_MAP_WINDOW_H

class t_adventure_frame;

class t_adventure_map_window_base
{
public:
	t_adventure_frame* get_frame() const
	{
		return m_frame;
	}

private:
	char               m_unknown_0[0xdc];
	t_adventure_frame* m_frame;
};

class t_adventure_map_window : public t_adventure_map_window_base
{
public:
	bool halt_movement();
};

#endif
