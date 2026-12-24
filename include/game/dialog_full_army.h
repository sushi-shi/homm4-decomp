// The dialog for creatures that find no place in an army: the player chooses who stays.
#ifndef DIALOG_FULL_ARMY_H
#define DIALOG_FULL_ARMY_H

class t_adventure_frame;
class t_creature_array;
class t_player;

void run_full_army_dialog(t_player* player, t_adventure_frame* frame, t_creature_array& army, t_creature_array& creatures);

#endif
