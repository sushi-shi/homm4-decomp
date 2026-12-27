#ifndef EDIT_GARRISONED_ADV_OBJECT_H
#define EDIT_GARRISONED_ADV_OBJECT_H

class CWnd;
class t_edit_adv_object_context;
class t_editor_garrisoned_adv_object;
class t_editor_ownable_garrisoned_adv_object;

// Shows the properties of the object in a dialog. True if the object was changed.
//
// Evidence: the name of the file stands in the type information of its dialog's class. The
// function's name is ours: that of the file, as with the game's dialogs.
bool edit_garrisoned_adv_object(CWnd* parent, t_editor_garrisoned_adv_object& object, t_edit_adv_object_context const& context);
bool edit_garrisoned_adv_object(CWnd* parent, t_editor_ownable_garrisoned_adv_object& object, t_edit_adv_object_context const& context);

#endif
