#ifndef EDIT_ADVENTURE_MAP_H
#define EDIT_ADVENTURE_MAP_H

class CWnd;
class t_edit_script_context_info;
class t_editor_adventure_map;

// Shows the properties of the map in a dialog. True if the map was changed.
//
// Evidence: the name of the file stands in the type information of its dialogs' classes. The
// function's name is ours: that of the file, as with the game's dialogs.
bool edit_adventure_map(CWnd* parent, t_editor_adventure_map& map, t_edit_script_context_info const& context);

#endif
