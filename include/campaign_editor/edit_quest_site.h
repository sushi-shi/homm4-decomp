#ifndef EDIT_QUEST_SITE_H
#define EDIT_QUEST_SITE_H

class CWnd;
class t_edit_adv_object_context;
class t_editor_quest_gate;
class t_editor_quest_guard;
class t_editor_seers_hut;

// Shows the properties of the object in a dialog. True if the object was changed.
//
// Evidence: the name of the file stands in the type information of its dialog's class. The
// function's name is ours: that of the file, as with the game's dialogs.
bool edit_quest_site(CWnd* parent, t_editor_quest_gate& object, t_edit_adv_object_context const& context);
bool edit_quest_site(CWnd* parent, t_editor_quest_guard& object, t_edit_adv_object_context const& context);
bool edit_quest_site(CWnd* parent, t_editor_seers_hut& object, t_edit_adv_object_context const& context);

#endif
