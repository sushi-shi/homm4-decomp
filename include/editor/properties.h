#ifndef EDITOR_PROPERTIES_H
#define EDITOR_PROPERTIES_H

#include <memory>
#include <optional>

#include "fixed_ints.h"

class t_editor_campaign;

namespace editor
{
	class t_document;

	struct t_new_map
	{
		i32 size;
		i32 levels;
		bool multiple;
	};

	std::optional<t_new_map> new_map_options(bool new_campaign);
	void edit_object_properties(t_document& document, i32 id);
	void edit_map_properties(t_document& document);
	void edit_campaign_properties(t_document& document);
}

#endif
