// What heroes have learned in a place on the map.
#ifndef DIALOG_MAGIC_UNIVERSITY_H
#define DIALOG_MAGIC_UNIVERSITY_H

#include <string>
#include <vector>

class t_hero;
class t_window;
struct t_skill;

// Shows the skill and below it the heroes that have learned it.
void display_skill(t_skill const& skill, t_window* parent, std::vector<t_hero*> const& heroes, std::string const& text);

#endif
