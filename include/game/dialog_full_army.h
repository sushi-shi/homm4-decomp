// The dialog for creatures that find no place in an army: the player chooses who stays.
#ifndef DIALOG_FULL_ARMY_H
#define DIALOG_FULL_ARMY_H

class t_adventure_frame;
class t_adventure_map;
class t_creature_array;
class t_network_message;
class t_player;

void run_full_army_dialog(t_player* player, t_adventure_frame* frame, t_creature_array& army, t_creature_array& creatures);

// Makes a new army of the creatures next to the other one. False if the player can have no more
// armies or if there is no place.
bool create_army(t_creature_array& army, t_creature_array& creatures);

// For the message that asks a player at this computer.
void receive_full_army(t_adventure_frame* frame, t_adventure_map* map, t_network_message* message);

#endif
