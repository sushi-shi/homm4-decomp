#ifndef EDIT_CREATURE_STACK_H
#define EDIT_CREATURE_STACK_H

#include <memory>

#include "editor_creature_stack.h"

class CWnd;

// Show the properties of a stack of creatures in a dialog: of a new one, or null if the dialog was
// canceled, and of an existing one. The second is true if the stack was changed.
std::auto_ptr<t_editor_creature_stack> create_creature_stack(CWnd* parent);
bool                                   edit_creature_stack(CWnd* parent, t_editor_creature_stack& stack);

#endif
