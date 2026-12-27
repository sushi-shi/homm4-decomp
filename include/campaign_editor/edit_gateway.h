#ifndef EDIT_GATEWAY_H
#define EDIT_GATEWAY_H

class CWnd;
class t_edit_adv_object_context;
class t_editor_gateway;

// Shows the properties of the object in a dialog. True if the object was changed.
//
// Evidence: the name of the file stands in the type information of its dialog's class. The
// function's name is ours: that of the file, as with the game's dialogs.
bool edit_gateway(CWnd* parent, t_editor_gateway& object, t_edit_adv_object_context const& context);

#endif
