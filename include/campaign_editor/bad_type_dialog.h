// What to do with an object that was stored under another type than its model now has.
//
// Evidence: the name of the file stands in the type information of its dialog's class. The other
// names are ours.
#ifndef BAD_TYPE_DIALOG_H
#define BAD_TYPE_DIALOG_H

#include <string>

class t_qualified_adv_object_type;

// Where the object comes from.
//
// Evidence: the numbers and the messages of the dialog. Those of the palette and of a single brush
// tell the user about the change and do not ask.
enum t_adv_object_source
{
	k_adv_object_source_file,
	k_adv_object_source_palette,
	k_adv_object_source_drag, // the change is refused without a word
	k_adv_object_source_brush,
	k_adv_object_source_brush_import,
	k_adv_object_source_paste_test, // only whether there is something to paste; without a word
	k_adv_object_source_paste
};

enum t_bad_type_answer
{
	k_bad_type_change,
	k_bad_type_change_all, // and all others with the same two types
	k_bad_type_skip
};

// Asks whether the object of the model takes the model's type.
t_bad_type_answer ask_bad_type(t_qualified_adv_object_type const& file_type, t_qualified_adv_object_type const& model_type,
                               std::string const& model_name, t_adv_object_source source);

#endif
