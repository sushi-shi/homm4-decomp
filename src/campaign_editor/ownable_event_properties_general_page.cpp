#include "stdafx.h"

#include "ownable_event_properties_general_page.h"

#include <iostream>

#include "resource.h"

int const t_ownable_event_properties_general_page_base::k_player_button_ids[k_player_color_count] = {
	IDC_RED_PLAYER_CHECKBOX,
	IDC_BLUE_PLAYER_CHECKBOX,
	IDC_GREEN_PLAYER_CHECKBOX,
	IDC_ORANGE_PLAYER_CHECKBOX,
	IDC_PURPLE_PLAYER_CHECKBOX,
	IDC_TEAL_PLAYER_CHECKBOX,
	IDC_NOBODY_CHECKBOX,
};

int const t_ownable_event_properties_general_page_base::k_player_type_button_ids[k_event_player_type_count] = {
	IDC_HUMAN_CHECKBOX,
	IDC_COMPUTER_CHECKBOX,
};

VA(0x00615300, 0x18)
int t_ownable_event_properties_general_page_base::find_player_button(int id)
{
	int i;

	for (i = 0; i < k_player_color_count; i++)
		if (k_player_button_ids[i] == id)
			break;
	return i;
}

VA(0x00615320, 0x18)
int t_ownable_event_properties_general_page_base::find_player_type_button(int id)
{
	int i;

	for (i = 0; i < k_event_player_type_count; i++)
		if (k_player_type_button_ids[i] == id)
			break;
	return i;
}
