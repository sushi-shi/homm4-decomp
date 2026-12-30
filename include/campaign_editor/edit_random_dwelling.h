#ifndef EDIT_RANDOM_DWELLING_H
#define EDIT_RANDOM_DWELLING_H

class CWnd;
class t_edit_adv_object_context;
class t_editor_random_creature_dwelling;

// Shows the properties of the object in a dialog. True if the object was changed.
bool edit_random_dwelling(CWnd* parent, t_editor_random_creature_dwelling& object, t_edit_adv_object_context const& context);

#endif
