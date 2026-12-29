#include "precompiled.h"

#include "properties.h"

#include <algorithm>
#include <string>

#include "dialogs/Dialog.h"
#include "document.h"
#include "editor_layout.h"
#include "map_sizes.h"

namespace
{
	// Empty names cannot be used in the scenario list.
	class t_named_page : public dialogs::Page
	{
	public:
		explicit t_named_page(i32 id) : Page(id)
		{
			editor::translate_dialog(*this);
		}

		bool onApply() override
		{
			if (!control(IDC_NAME).text().empty())
				return true;
			dialogs::messageBox("Enter a name.", text(), dialogs::Buttons::OK, dialogs::Sign::Warning);
			control(IDC_NAME).focus();
			return false;
		}
	};
}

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

void editor::edit_map_properties(t_document& document)
{
	t_editor_adventure_map& map = document.map();
	std::string name = map.get_map_name();
	std::string description = map.get_map_description();
	std::string carryover = map.get_carryover_description();
	i32 difficulty = map.get_map_difficulty();
	i32 multiplayer = map.get_is_multiplayer();

	t_named_page general(IDD_MAP_PROPERTIES_GENERAL);

	general.bindText(IDC_NAME, name);
	general.bindRadio(IDC_MAP_DIFFICULTY, difficulty);
	general.bindText(IDC_MAP_DESCRIPTION, description);
	general.bindText(IDC_CARRYOVER_DESCRIPTION, carryover);
	general.bindCheck(IDC_MULTIPLAYER, multiplayer);

	dialogs::Sheet sheet("Map Properties");

	sheet.addPage(general);
	if (sheet.run() != IDOK)
		return;
	std::erase(description, '\r');
	std::erase(carryover, '\r');
	if (name == map.get_map_name() && description == map.get_map_description()
	    && carryover == map.get_carryover_description() && difficulty == map.get_map_difficulty()
	    && multiplayer == map.get_is_multiplayer())
		return;
	document.remember();
	if (name != map.get_map_name())
		map.set_map_name(name);
	map.set_map_description(description);
	map.set_carryover_description(carryover);
	map.set_map_difficulty(t_difficulty(difficulty));
	map.set_is_multiplayer(multiplayer != 0);
}

void editor::edit_campaign_properties(t_document& document)
{
	auto& campaign = *document.multiple();
	std::string name = campaign.get_name();
	std::string description = campaign.get_description();
	t_named_page names(IDD_CAMPAIGN_PROPERTIES_NAME);

	names.bindText(IDC_NAME, name);
	names.bindText(IDC_CAMPAIGN_DESCRIPTION, description);

	dialogs::Sheet sheet("Campaign Properties");

	sheet.addPage(names);
	if (sheet.run() != IDOK)
		return;
	std::erase(description, '\r');
	if (name == campaign.get_name() && description == campaign.get_description())
		return;

	document.remember();
	if (name != campaign.get_name())
		campaign.set_name(name, true);
	campaign.set_description(description);
}
