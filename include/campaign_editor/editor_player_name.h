#ifndef EDITOR_PLAYER_NAME_H
#define EDITOR_PLAYER_NAME_H

#include <string>

#include "player_color.h"

// "Red player", or the name for objects that belong to nobody.
//
// Evidence: the names of the file and of the function are ours. The object stands at 0x00582b20,
// between editor_placed_event_trigger and editor_prison.
std::string get_editor_player_name(t_player_color color);

#endif
