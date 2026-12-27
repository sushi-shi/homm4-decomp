// What an object of the editor's map that a player can own has beside the map's own class.
//
// Not finished: the bases and their order are the type information's. The members and the
// functions follow with the object's source.
#ifndef EDITOR_OWNABLE_ADV_OBJECT_H
#define EDITOR_OWNABLE_ADV_OBJECT_H

#include "player_color.h"

class t_editor_ownable_adv_object
{
public:
	virtual ~t_editor_ownable_adv_object()
	{
	}

protected:
	t_player_color m_owner;
};

#endif
