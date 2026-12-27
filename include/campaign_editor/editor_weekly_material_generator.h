// A place of the editor's map that gives materials every week, and the one whose
// kind the game chooses.
//
// Not finished: the bases and their order are the type information's. The members and the
// functions follow with the object's source.
#ifndef EDITOR_WEEKLY_MATERIAL_GENERATOR_H
#define EDITOR_WEEKLY_MATERIAL_GENERATOR_H

#include "editor_ownable_scriptable_stationary_adv_object.h"

class t_editor_weekly_material_generator_base : public t_editor_ownable_scriptable_stationary_adv_object
{
};

class t_editor_weekly_material_generator : public t_editor_weekly_material_generator_base
{
};

class t_editor_random_weekly_material_generator : public t_editor_weekly_material_generator_base
{
};

#endif
