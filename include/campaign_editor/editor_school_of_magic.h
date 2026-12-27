// The eight places of the editor's map where a hero learns skills.
//
// Not finished: the bases and their order are the type information's. The members and the
// functions follow with the object's source.
#ifndef EDITOR_SCHOOL_OF_MAGIC_H
#define EDITOR_SCHOOL_OF_MAGIC_H

#include "editor_stationary_adv_object.h"

class t_editor_school_base : public t_editor_stationary_adv_object
{
};

class t_editor_beastmasters_hut : public t_editor_school_base
{
};

class t_editor_library : public t_editor_school_base
{
};

class t_editor_magic_university : public t_editor_school_base
{
};

class t_editor_school_of_magic : public t_editor_school_base
{
};

class t_editor_school_of_war : public t_editor_school_base
{
};

class t_editor_war_college : public t_editor_school_base
{
};

class t_editor_war_institute : public t_editor_school_base
{
};

class t_editor_witchs_hut : public t_editor_school_base
{
};

#endif
