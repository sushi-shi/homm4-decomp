// A dwelling of the editor's map, and the one whose creature the game chooses.
//
// Not finished: the bases and their order are the type information's. The members and the
// functions follow with the object's source.
#ifndef EDITOR_CREATURE_DWELLING_H
#define EDITOR_CREATURE_DWELLING_H

#include "editor_linked_object.h"
#include "editor_ownable_scriptable_stationary_adv_object.h"

// Not finished: the type information has a second base, t_editor_abstract_playable_adv_object,
// behind the first one.
class t_editor_creature_dwelling_base : public t_editor_ownable_scriptable_stationary_adv_object
{
};

class t_editor_creature_dwelling : public t_editor_creature_dwelling_base
{
};

class t_editor_random_creature_dwelling : public t_editor_creature_dwelling_base, public t_editor_linked_object
{
};

#endif
