#ifndef EDIT_HERO_H
#define EDIT_HERO_H

#include <memory>
#include <string>

class CWnd;
class t_edit_script_context_info;
class t_editor_hero;

// Show the properties of a hero in a dialog: of a new one, or null if the dialog was canceled, and
// of an existing one. The second is true if the hero was changed.
//
// Evidence: the name of the file stands in the type information of its dialogs' classes. The names
// of the functions are ours: the second has that of the file, as with the game's dialogs.
std::auto_ptr<t_editor_hero> create_hero(CWnd* parent, t_edit_script_context_info const& context, std::string const& title);
bool                         edit_hero(CWnd* parent, t_editor_hero& hero, t_edit_script_context_info const& context,
                                       std::string const& title); // an empty title: the usual one

#endif
