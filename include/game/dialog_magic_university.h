// What heroes have learned in a place on the map.
//
// Evidence: the source file has its name from the debug map, which lists no other
// function of it than this one.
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
