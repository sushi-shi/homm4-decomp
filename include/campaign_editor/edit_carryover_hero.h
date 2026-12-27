#ifndef EDIT_CARRYOVER_HERO_H
#define EDIT_CARRYOVER_HERO_H

class CWnd;
class t_edit_adv_object_context;
class t_editor_carryover_hero;

// Shows the properties of the object in a dialog. True if the object was changed.
//
// Evidence: the name of the file stands in the type information of its dialog's class. The
// function's name is ours: that of the file, as with the game's dialogs.
bool edit_carryover_hero(CWnd* parent, t_editor_carryover_hero& object, t_edit_adv_object_context const& context);

#endif
