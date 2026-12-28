#ifndef EDIT_CAMPAIGN_PROPERTIES_H
#define EDIT_CAMPAIGN_PROPERTIES_H

#include <string>

#include "campaign_position_choice.h"
#include "string_vector.h"

class CWnd;

// Shows the properties of a campaign in a dialog. False if the dialog was canceled.
//
// Evidence: the name of the file stands in the type information of its dialog's class. The
// function's name is ours: that of the file, as with the game's dialogs.
bool edit_campaign_properties(CWnd* parent, std::string& name, std::string& description, bool& has_carryin,
                              t_string_vector& carryin_campaigns, bool& has_carryout, t_campaign_position_choice& choice);

#endif
