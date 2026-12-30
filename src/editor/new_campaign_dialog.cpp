// The questions for a new campaign and for a new scenario.
#include "precompiled.h"

#include "properties.h"

#include "dialogs/Dialog.h"
#include "editor_layout.h"
#include "map_sizes.h"

std::optional<editor::t_new_map> editor::new_map_options(bool new_campaign)
{
	i32 size = k_map_size_medium;
	i32 underground = 0;
	i32 multiple = 0;
	dialogs::Dialog dialog(new_campaign ? IDD_NEW_CAMPAIGN : IDD_NEW_MAP);

	translate_dialog(dialog);
	dialog.bindRadio(IDC_NEW_MAP_SMALL, size);
	dialog.bindCheck(IDC_NEW_MAP_TWO_LEVEL, underground);
	if (new_campaign)
		dialog.bindRadio(IDC_NEW_CAMPAIGN_SINGLE_SCENARIO, multiple);
	if (dialog.run() != IDOK)
		return std::nullopt;
	return t_new_map{ get_map_size(t_map_size(size)), underground ? 2 : 1, multiple != 0 };
}
