// The ring on the map below the selected army.
#ifndef SELECTION_MARKER_H
#define SELECTION_MARKER_H

#include "stationary_adventure_object.h"

class t_selection_marker : public t_stationary_adventure_object
{
public:
	t_selection_marker(int type);

	virtual std::unique_ptr<t_abstract_adv_object> clone() const;
	virtual std::string                          get_name() const;
	virtual bool                                 is_event_recordable() const;
};

#endif
