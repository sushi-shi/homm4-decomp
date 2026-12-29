// Compares two stacks of armies on the editor's map: they are equal if they have the same class and
// the same contents.
#ifndef EDITOR_ARMY_STACK_EQUIVALENT_H
#define EDITOR_ARMY_STACK_EQUIVALENT_H

class t_editor_army_stack;

bool equivalent(t_editor_army_stack const& left, t_editor_army_stack const& right);

#endif
