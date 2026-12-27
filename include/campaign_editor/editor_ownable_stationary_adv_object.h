// An object of the editor's map that stands still and can have an owner.
//
// Not finished: the bases and their order are the type information's. The members and the
// functions follow with the object's source.
#ifndef EDITOR_OWNABLE_STATIONARY_ADV_OBJECT_H
#define EDITOR_OWNABLE_STATIONARY_ADV_OBJECT_H

#include "editor_ownable_adv_object.h"
#include "editor_stationary_adv_object.h"

class t_editor_ownable_stationary_adv_object : public t_editor_stationary_adv_object, public t_editor_ownable_adv_object
{
};

#endif
