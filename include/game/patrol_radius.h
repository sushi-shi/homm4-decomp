// The radius of a patrol that has no limit. The campaign editor writes it into a map, and the game
// keeps it for an army, a random monster and a hero of the map before.
//
// Evidence: the names of the file and the constant are ours. With the constant in creature_array.h,
// beside the other two radii, t_dialog_garrison::create_garrison_window (0x006b7410) and
// t_dialog_caravan_view::init_dialog (0x006962a0) are other functions. The same holds for
// save_undo_state of campaign_doc.cpp in the editor if editor_patroller.h reads this file.
#ifndef PATROL_RADIUS_H
#define PATROL_RADIUS_H

int const k_unlimited_patrol_radius = -1;

#endif
