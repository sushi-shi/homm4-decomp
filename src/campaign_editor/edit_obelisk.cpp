#include "stdafx.h"

#include "edit_obelisk.h"

#include "campaign_editor_strings.h"
#include "editor_obelisk.h"
#include "external_string.h"
#include "obelisk_color_names.h"
#include "replace_keywords.h"

// An obelisk has nothing to set: a message says of which color it is.
VA(0x00527d00, 0x23b)
bool edit_obelisk(CWnd* parent, t_editor_obelisk& object, t_edit_adv_object_context const& context)
{
	std::string title = replace_keywords(k_obelisk_object_message_title_str, "%type_name", object.get_name());
	std::string message = replace_keywords(k_obelisk_object_message_str, "%color_name",
	                                       *k_obelisk_color_names[object.get_color()]);

	::MessageBox(parent->GetSafeHwnd(), message.c_str(), title.c_str(), MB_OK);
	return false;
}
