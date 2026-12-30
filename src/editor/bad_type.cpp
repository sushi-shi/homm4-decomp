// The question about an object whose model has another type now. The original's dialog (IDD_BAD_TYPE) is still to be ported.
#include "precompiled.h"

#include "bad_type_dialog.h"

#include <stdexcept>

#include "dialogs/Dialog.h"
#include "editor_window.h"

t_bad_type_answer ask_bad_type(t_qualified_adv_object_type const&, t_qualified_adv_object_type const&,
                              std::string const& model_name, t_adv_object_source)
{
	i32 response = dialogs::messageBox("The type of " + model_name + " has changed. Use its current type?\n"
	                                   "Choose No to leave this object out of the map.",
	                                   editor::k_window_title, dialogs::Buttons::YesNoCancel, dialogs::Sign::Question);

	if (response == IDCANCEL)
		throw std::runtime_error("Loading cancelled.");
	return response == IDYES ? k_bad_type_change : k_bad_type_skip;
}
