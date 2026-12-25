// The state of the screen belongs to one player: the other one at the computer must not see it.
#ifndef PLAYER_INFO_HIDER_H
#define PLAYER_INFO_HIDER_H

#include "adventure_frame.h"

class t_player_info_hider
{
public:
	t_player_info_hider(t_adventure_frame& frame)
		: m_frame(frame)
	{
		m_is_hidden = true;
		m_frame.hide_player_info();
	}
	~t_player_info_hider()
	{
		if (m_is_hidden)
			m_frame.show_player_info();
	}

	void release() // it stays hidden
	{
		m_is_hidden = false;
	}

private:
	bool               m_is_hidden;
	t_adventure_frame& m_frame;
};

#endif
