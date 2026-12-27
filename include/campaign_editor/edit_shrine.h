#ifndef EDIT_SHRINE_H
#define EDIT_SHRINE_H

class CWnd;
class t_edit_adv_object_context;
class t_editor_random_shrine;
class t_editor_shrine;

// Shows the properties of the object in a dialog. True if the object was changed.
//
// Evidence: the name of the file stands in the type information of its dialog's class. The
// function's name is ours: that of the file, as with the game's dialogs.
bool edit_shrine(CWnd* parent, t_editor_random_shrine& object, t_edit_adv_object_context const& context);
bool edit_shrine(CWnd* parent, t_editor_shrine& object, t_edit_adv_object_context const& context);

#endif
