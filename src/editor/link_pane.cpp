#include "precompiled.h"

#include "link_pane.h"

#include <algorithm>
#include <string>

#include "dialogs/Desktop.h"
#include "dialogs/Layout.h"
#include "edit_adv_object_context.h"
#include "editor_layout.h"
#include "editor_linked_object.h"
#include "player_color.h"

namespace editor
{
	using namespace dialogs;

	namespace
	{
		bool begins_with(std::string const& text, std::string const& start)
		{
			i32 const code_page = Desktop::current().codePage();

			return text.size() >= start.size()
			       && std::equal(start.begin(), start.end(), text.begin(), [code_page](char left, char right) {
				          return upperCase(u8(left), code_page) == upperCase(u8(right), code_page);
			          });
		}

		// Retail bug: the list looks for a text that begins with the name, in upper or lower case. An object that is tied to
		// a town "Ax", which the map no longer has, is tied to "Axeoth" after OK.
		void select_town(Combo& towns, std::string const& name)
		{
			towns.select(0);
			for (i32 i = 0; i < towns.count(); ++i)
				if (begins_with(towns.itemText(i), name))
				{
					towns.select(i);
					return;
				}
		}
	}

	t_link_pane::t_link_pane(t_editor_linked_object& object, t_edit_adv_object_context const& context)
		: Dialog(IDD_LINKED_OBJECT_LINK), m_object(object), m_context(context)
	{
		onClick(IDC_LINK_NONE, &t_link_pane::choose);
		onClick(IDC_LINK_TOWN, &t_link_pane::choose);
		onClick(IDC_LINK_PLAYER, &t_link_pane::choose);
	}

	// On a map without towns a link to one becomes no link.
	void t_link_pane::onInit()
	{
		auto& towns = get<Combo>(IDC_LINK_TOWN_NAME);
		auto& players = get<Combo>(IDC_LINK_PLAYER_COLOR);
		auto type = m_object.get_link_type();

		for (auto const& town : m_context.get_town_names())
			towns.add(town);
		if (towns.count() == 0)
		{
			if (type == k_link_town)
				type = k_link_none;
			control(IDC_LINK_TOWN).enable(false);
		}
		else
			select_town(towns, m_object.get_linked_town_name());
		for (i32 i = k_player_red; i < k_max_players; ++i)
			players.setItemData(players.add(get_player_color_name(t_player_color(i))), i);
		players.select(std::max(0, players.itemWith(m_object.get_linked_player())));
		get<Button>(type == k_link_town ? IDC_LINK_TOWN : type == k_link_player ? IDC_LINK_PLAYER : IDC_LINK_NONE).setCheck(1);
		choose();
	}

	void t_link_pane::choose()
	{
		control(IDC_LINK_TOWN_NAME).enable(get<Button>(IDC_LINK_TOWN).check() != 0);
		control(IDC_LINK_PLAYER_COLOR).enable(get<Button>(IDC_LINK_PLAYER).check() != 0);
	}

	bool t_link_pane::apply()
	{
		if (get<Button>(IDC_LINK_TOWN).check())
		{
			auto const& towns = get<Combo>(IDC_LINK_TOWN_NAME);
			auto const& town = towns.itemText(std::max(0, towns.selected()));
			bool changed = m_object.get_link_type() != k_link_town || m_object.get_linked_town_name() != town;

			m_object.set_linked_town_name(town);
			return changed;
		}
		if (get<Button>(IDC_LINK_PLAYER).check())
		{
			auto const& players = get<Combo>(IDC_LINK_PLAYER_COLOR);
			auto player = t_player_color(players.itemData(std::max(0, players.selected())));
			bool changed = m_object.get_link_type() != k_link_player || m_object.get_linked_player() != player;

			m_object.set_linked_player(player);
			return changed;
		}
		bool changed = m_object.get_link_type() != k_link_none;

		m_object.set_link_type(k_link_none);
		return changed;
	}

	void t_link_pane::focus_choice()
	{
		for (i32 id : { IDC_LINK_NONE, IDC_LINK_TOWN, IDC_LINK_PLAYER })
			if (get<Button>(id).check())
				control(id).focus();
	}
}
