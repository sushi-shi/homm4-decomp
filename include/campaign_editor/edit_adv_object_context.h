// What the dialogs of the map's objects know about the map and the campaign around the object.
//
// Evidence: the class's name stands in the type information, as the base of t_internal_edit_context
// of campaign_doc and of adv_object_listing_window_base. The names of the members and of the file
// are ours; their order is that of the table.
#ifndef EDIT_ADV_OBJECT_CONTEXT_H
#define EDIT_ADV_OBJECT_CONTEXT_H

#include "edit_script_context_info.h"

class t_edit_adv_object_context : public t_edit_script_context_info
{
public:
	// The names of the heroes on all maps of the campaign.
	virtual t_editor_name_set const& get_campaign_hero_names() const = 0;
	virtual t_editor_name_set const& get_placed_event_names() const = 0;
	// False where no player can own an object. Evidence: the document of a campaign answers true,
	// the window that lists objects false, and the pane of the owner disables its buttons at false.
	virtual bool                     has_players() const = 0;

protected:
	~t_edit_adv_object_context()
	{
	}
};

#endif
