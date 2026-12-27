// What the game knows about each skill: its texts, its icons and what a hero needs to learn it.
#ifndef SKILL_PROPERTIES_H
#define SKILL_PROPERTIES_H

#include <string>
#include <vector>

#include "fixed_ints.h"
#include "cached_ptr.h"
#include "skill.h"
#include "town_type.h"

class t_bitmap_group;

i32                          get_charm_surrender_percentage(t_skill_mastery mastery);
i32                          get_diplomacy_surrender_percentage(t_skill_mastery mastery);
std::string                  get_help_text(t_skill const& skill);
std::string                  get_keyword(t_skill const& skill);
std::string                  get_keyword(t_skill_type skill);
std::string                  get_mastery_keyword(t_skill_mastery mastery);
std::string                  get_name(t_skill const& skill);
std::string                  get_name(t_skill_type skill);
t_skill_type                 get_primary_skill(t_skill_type skill); // the one that a secondary skill belongs to
std::vector<t_skill> const&  get_requirements(t_skill const& skill); // what a hero must have before learning it
t_town_type                  get_skill_alignment(t_skill_type skill);
t_cached_ptr<t_bitmap_group> get_skill_icons(t_skill_type skill, i32 size); // one image for each mastery
t_skill_type                 get_skill_type(std::string const& keyword);
bool                         is_magic_skill(t_skill_type skill);
bool                         is_primary_skill(t_skill_type skill);

#endif
