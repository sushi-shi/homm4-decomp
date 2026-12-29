#include "precompiled.h"

#include "editor_resources.h"

#include <stdexcept>

#include "convert_16_bit.h"
#include "external_string.h"
#include "installed_expansion.h"
#include "pointer_cache.h"
#include "resource_directory.h"
#include "string_table.h"

void editor::load_resources()
{
	set_pixel_masks(0x7c00, 0x03e0, 0x001f);
	std::string const directory = "./";
	std::string const data_directory = "data/";
	add_resource_file((data_directory + "new.h4r").c_str());
	add_resource_folder(data_directory.c_str());

	bool has_storm = get_installed_expansion() >= 1;
	bool has_x2 = get_installed_expansion() >= 2;

	if (has_x2)
	{
		add_resource_file((data_directory + "x2_updates.h4r").c_str());
		add_resource_file((data_directory + "x2_override.h4r").c_str());
	}
	if (has_storm)
	{
		add_resource_file((data_directory + "storm_updates.h4r").c_str());
		add_resource_file((data_directory + "storm_override.h4r").c_str());
	}
	add_resource_file((data_directory + "updates.h4r").c_str());
	add_resource_file((data_directory + "text.h4r").c_str());
	if (has_x2)
		add_resource_file((data_directory + "x2.h4r").c_str());
	if (has_storm)
		add_resource_file((data_directory + "storm.h4r").c_str());
	if (!add_resource_file((data_directory + "heroes4.h4r").c_str()))
		throw std::runtime_error("Cannot open Data/heroes4.h4r.");
	add_resource_folder(directory.c_str());
	add_resource_file((directory + "heroes4.h4r").c_str());
	{
		t_pointer_cache<t_string_table> text("text");

		t_external_string::add_table(*text.get());
	}
	{
		t_pointer_cache<t_string_table> text("campaign_editor.text");

		t_external_string::add_table(t_string_table(*text.get(), "camp_ed"));
	}
}
