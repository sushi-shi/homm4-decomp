// What the dialogs of the map's objects know about the map and the campaign around the object.
#ifndef EDIT_ADV_OBJECT_CONTEXT_H
#define EDIT_ADV_OBJECT_CONTEXT_H

#include "edit_script_context_info.h"

class t_edit_adv_object_context : public t_edit_script_context_info
{
public:
	// The names of the heroes on all maps of the campaign.
	virtual t_editor_name_set const& get_campaign_hero_names() const = 0;
	virtual t_editor_name_set const& get_placed_event_names() const = 0;
	// False where no player can own an object.
	virtual bool                     has_players() const = 0;

protected:
	~t_edit_adv_object_context()
	{
	}
};

#endif
