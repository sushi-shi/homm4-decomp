#include "precompiled.h"

#include "linked_object_link_pane.h"

#include <algorithm>
#include <string>

#include "control_items.h"
#include "dialogs/Desktop.h"
#include "dialogs/Layout.h"
#include "edit_adv_object_context.h"
#include "editor_layout.h"
#include "editor_linked_object.h"
#include "enum_operators.h"
#include "player_color.h"

namespace editor
{
	using namespace dialogs;

	namespace
	{
		// What a combo box of Windows does. False if no item begins with the text, in upper or lower case.
		//
		// Retail bug: the name of a town need not be complete. An object that is tied to a town "Ax", which the map no longer
		// has, is tied to "Axeoth" after OK.
		bool select_string(Combo& box, std::string const& text)
		{
			i32 const code_page = Desktop::current().codePage();
			auto const same = [code_page](char left, char right) {
				return upperCase(u8(left), code_page) == upperCase(u8(right), code_page);
			};

			for (i32 index = 0; index < box.count(); ++index)
			{
				auto const& item = box.itemText(index);

				if (item.size() >= text.size() && std::equal(text.begin(), text.end(), item.begin(), same))
				{
					box.select(index);
					return true;
				}
			}
			return false;
		}
	}

	t_linked_object_link_pane::t_linked_object_link_pane(t_editor_linked_object& object,
	                                                     t_edit_adv_object_context const& context)
		: Dialog(IDD_LINKED_OBJECT_LINK), m_context(context), m_none_button(get<Button>(IDC_LINK_NONE)),
		  m_town_box(get<Combo>(IDC_LINK_TOWN_NAME)), m_town_button(get<Button>(IDC_LINK_TOWN)),
		  m_player_box(get<Combo>(IDC_LINK_PLAYER_COLOR)), m_player_button(get<Button>(IDC_LINK_PLAYER)), m_object(object)
	{
		onClick(IDC_LINK_NONE, &t_linked_object_link_pane::on_link_none_clicked);
		onClick(IDC_LINK_PLAYER, &t_linked_object_link_pane::on_link_player_clicked);
		onClick(IDC_LINK_TOWN, &t_linked_object_link_pane::on_link_town_clicked);
	}

	void t_linked_object_link_pane::onInit()
	{
		Dialog::onInit();

		t_random_object_link_type link_type = m_object.get_link_type();
		t_editor_name_set const& towns = m_context.get_town_names();

		if (towns.empty())
		{
			if (link_type == k_link_town)
				link_type = k_link_none;
			m_town_button.enable(false);
		}
		else
		{
			for (t_editor_name_set::const_iterator town = towns.begin(); town != towns.end(); ++town)
				m_town_box.add(*town);
			if (!select_string(m_town_box, m_object.get_linked_town_name()))
				m_town_box.select(0);
		}
		for (t_player_color player = k_player_red; player < k_max_players; enum_incr(player))
		{
			std::string name = get_player_color_name(player);
			i32 index = m_player_box.add(name);

			m_player_box.setItemData(index, player);
			if (player == m_object.get_linked_player())
				m_player_box.select(index);
		}
		if (m_object.get_linked_player() == k_player_gray)
			m_player_box.select(0);

		switch (link_type)
		{
			case k_link_town:
				m_town_button.setCheck(1);
				m_player_box.enable(false);
				m_town_box.enable();
				break;
			case k_link_player:
				m_player_button.setCheck(1);
				m_player_box.enable();
				m_town_box.enable(false);
				break;
			default:
				m_none_button.setCheck(1);
				m_player_box.enable(false);
				m_town_box.enable(false);
				break;
		}
	}

	bool t_linked_object_link_pane::apply()
	{
		bool changed = false;

		if (m_town_button.check())
		{
			if (m_object.get_link_type() != k_link_town)
				changed = true;

			i32 index = m_town_box.selected();

			if (index < 0)
				index = 0;

			std::string const& name = m_town_box.itemText(index);

			if (m_object.get_linked_town_name() != name)
				changed = true;
			m_object.set_linked_town_name(name);
		}
		else if (m_player_button.check())
		{
			if (m_object.get_link_type() != k_link_player)
				changed = true;

			i32 index = m_player_box.selected();

			if (index < 0)
				index = 0;

			t_player_color player = static_cast<t_player_color>(m_player_box.itemData(index));

			if (player != m_object.get_linked_player())
				changed = true;
			m_object.set_linked_player(player);
		}
		else
		{
			if (m_object.get_link_type() != k_link_none)
				changed = true;
			m_object.set_link_type(k_link_none);
		}
		return changed;
	}

	void t_linked_object_link_pane::on_link_none_clicked()
	{
		if (m_none_button.check())
		{
			m_player_box.enable(false);
			m_town_box.enable(false);
		}
	}

	void t_linked_object_link_pane::on_link_player_clicked()
	{
		if (m_player_button.check())
		{
			m_player_box.enable();
			m_town_box.enable(false);
		}
	}

	void t_linked_object_link_pane::on_link_town_clicked()
	{
		if (m_town_button.check())
		{
			m_player_box.enable(false);
			m_town_box.enable();
		}
	}

	void t_linked_object_link_pane::set_focus()
	{
		if (m_none_button.check())
			m_none_button.focus();
		else if (m_town_button.check())
			m_town_button.focus();
		else
			m_player_button.focus();
	}
}
