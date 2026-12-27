#ifndef GET_EDITOR_ARMY_STACK_DESCRIPTION_H
#define GET_EDITOR_ARMY_STACK_DESCRIPTION_H

#include <string>

class t_editor_army_stack;

// What the lists of the troops say about a stack: the number and the name of the creatures, or the
// class, the level and the name of the hero, and the number of the artifacts.
//
// Evidence: a class of the unnamed namespace names the file, and the file names the function.
std::string get_editor_army_stack_description(t_editor_army_stack const& stack);

#endif
