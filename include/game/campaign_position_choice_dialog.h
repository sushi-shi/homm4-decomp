// The dialog for a t_campaign_position_choice.
#ifndef CAMPAIGN_POSITION_CHOICE_DIALOG_H
#define CAMPAIGN_POSITION_CHOICE_DIALOG_H

#include <vector>

class t_campaign_position_choice;
class t_map_header;
struct t_player_setup;

// Changes who plays in setups. Returns false if the player has cancelled the dialog.
bool do_campaign_position_choice_dialog(t_campaign_position_choice const& choice, t_map_header const& header,
                                        std::vector<t_player_setup>& setups);

#endif
