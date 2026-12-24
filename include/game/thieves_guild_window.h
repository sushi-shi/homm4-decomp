// What the thieves' guilds tell about the players.
//
// Evidence: only the constructor (0x00887b40) and the size are described.
#ifndef THIEVES_GUILD_WINDOW_H
#define THIEVES_GUILD_WINDOW_H

#include "window.h"

class t_adventure_frame;
class t_adventure_map;

class t_thieves_guild_window : public t_window
{
public:
	t_thieves_guild_window(t_adventure_frame* frame, t_adventure_map& map);

private:
	char m_unknown[0xf8 - sizeof(t_window)];
};

#endif
