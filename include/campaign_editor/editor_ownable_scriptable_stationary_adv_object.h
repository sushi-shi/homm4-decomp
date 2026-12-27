// An object of the editor's map with an owner and with events that run scripts.
//
// Not finished: the bases and their order are the type information's. The members and the
// functions follow with the object's source.
#ifndef EDITOR_OWNABLE_SCRIPTABLE_STATIONARY_ADV_OBJECT_H
#define EDITOR_OWNABLE_SCRIPTABLE_STATIONARY_ADV_OBJECT_H

#include "editor_ownable_stationary_adv_object.h"
#include "editor_scriptable_object.h"

class t_editor_ownable_scriptable_stationary_adv_object : public t_editor_ownable_stationary_adv_object,
                                                          public t_editor_scriptable_object
{
};

#endif
