#include "precompiled.h"

#include "properties.h"

#include <algorithm>
#include <charconv>
#include <string>
#include <utility>
#include <vector>

#include "campaign_editor_strings.h"
#include "dialogs/Dialog.h"
#include "document.h"
#include "editor_layout.h"
#include "map_sizes.h"
#include "replace_keywords.h"
#include "town_properties.h"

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
			static_cast<dialogs::Sheet*>(parent())->setActivePage(*this);
			dialogs::messageBox("Enter a name.", text(), dialogs::Buttons::OK, dialogs::Sign::Warning);
			control(IDC_NAME).focus();
			return false;
		}
	};
	// All pages edit a copy. The sheet validates the pages that were opened
	// before calling any of their onOK handlers.
	class t_map_page : public dialogs::Page
	{
	public:
		t_map_page(i32 id, t_editor_adventure_map& map) : Page(id), m_map(map)
		{
			editor::translate_dialog(*this);
		}

		bool changed() const { return m_changed; }

	protected:
		bool checked(i32 id) const { return get<dialogs::Button>(id).check() != 0; }
		void check(i32 id, bool state) { get<dialogs::Button>(id).setCheck(state); }

		bool reject(i32 field, std::string const& message)
		{
			static_cast<dialogs::Sheet*>(parent())->setActivePage(*this);
			dialogs::messageBox(message, text(), dialogs::Buttons::OK, dialogs::Sign::Error);
			control(field).focus();
			return false;
		}

		t_editor_adventure_map& m_map;
		bool m_changed = false;
	};

	class t_winloss_page : public t_map_page
	{
	public:
		explicit t_winloss_page(t_editor_adventure_map& map) : t_map_page(IDD_MAP_PROPERTIES_WINLOSS, map)
		{
			onClick(IDC_CUSTOM_LOSS, &t_winloss_page::update);
			onClick(IDC_CUSTOM_VICTORY, &t_winloss_page::update);
		}

		void onInit() override
		{
			check(IDC_STANDARD_VICTORY, m_map.is_standard_victory_condition_enabled());
			check(IDC_CUSTOM_LOSS, m_map.get_custom_loss_condition_enabled());
			check(IDC_CUSTOM_VICTORY, m_map.get_custom_victory_condition_enabled());
			control(IDC_LOSS_CONDITION).setText(m_map.get_loss_condition());
			control(IDC_VICTORY_CONDITION).setText(m_map.get_victory_condition());
			update();
		}

		bool onApply() override
		{
			if (checked(IDC_CUSTOM_LOSS) && empty(IDC_LOSS_CONDITION))
				return reject(IDC_LOSS_CONDITION, k_map_properties_winloss_error_no_loss_condition_str);
			if (checked(IDC_CUSTOM_VICTORY) && empty(IDC_VICTORY_CONDITION))
				return reject(IDC_VICTORY_CONDITION, k_map_properties_winloss_error_no_victory_condition_str);
			return true;
		}

		void onOK() override
		{
			auto loss = control(IDC_LOSS_CONDITION).text();
			auto victory = control(IDC_VICTORY_CONDITION).text();

			std::erase(loss, '\r');
			std::erase(victory, '\r');
			if (checked(IDC_STANDARD_VICTORY) != m_map.is_standard_victory_condition_enabled())
			{
				m_map.enable_standard_victory_condition(checked(IDC_STANDARD_VICTORY));
				m_changed = true;
			}
			if (checked(IDC_CUSTOM_LOSS) != m_map.get_custom_loss_condition_enabled()
			    || (checked(IDC_CUSTOM_LOSS) && loss != m_map.get_loss_condition()))
			{
				if (checked(IDC_CUSTOM_LOSS))
					m_map.set_loss_condition(loss);
				else
					m_map.clear_custom_loss_condition();
				m_changed = true;
			}
			if (checked(IDC_CUSTOM_VICTORY) != m_map.get_custom_victory_condition_enabled()
			    || (checked(IDC_CUSTOM_VICTORY) && victory != m_map.get_victory_condition()))
			{
				if (checked(IDC_CUSTOM_VICTORY))
					m_map.set_victory_condition(victory);
				else
					m_map.clear_custom_victory_condition();
				m_changed = true;
			}
		}

	private:
		bool empty(i32 id) const
		{
			return control(id).text().find_first_not_of(" \n\r\t\v\f") == std::string::npos;
		}

		void update()
		{
			control(IDC_LOSS_CONDITION).enable(checked(IDC_CUSTOM_LOSS));
			control(IDC_VICTORY_CONDITION).enable(checked(IDC_CUSTOM_VICTORY));
		}
	};

	class t_player_page : public t_map_page
	{
		using t_alignments = t_editor_player_info::t_alignment_set;

		struct t_player
		{
			t_player_color color;
			bool human;
			bool limit;
			u16 level;
			t_ai_importance importance;
			bool custom;
			t_alignments legal;
			t_alignments alignments;
		};

	public:
		explicit t_player_page(t_editor_adventure_map& map) : t_map_page(IDD_MAP_PROPERTIES_PLAYER, map)
		{
			onSelect(IDC_CHOICE_PLAYER, &t_player_page::change_player);
			onClick(IDC_CUSTOM_ALIGNMENTS, &t_player_page::update);
			onClick(IDC_HAS_MAX_LEVEL, &t_player_page::update);
			for (i32 i = 0; i < k_town_type_count; ++i)
				onClick(IDC_ALIGNMENT_LIFE + i, &t_player_page::update);
		}

		void onInit() override
		{
			auto& choices = get<dialogs::Combo>(IDC_CHOICE_PLAYER);
			auto& priority = get<dialogs::Combo>(IDC_AI_IMPORTANCE);

			priority.add(k_ai_importance_normal_str);
			priority.add(k_ai_importance_high_str);
			priority.add(k_ai_importance_vital_str);
			for (i32 i = 0; i < k_town_type_count; ++i)
				control(IDC_ALIGNMENT_LIFE + i).setText(get_town_type_name(t_town_type(i)));
			for (i32 i = 0; i < k_max_players; ++i)
			{
				auto color = t_player_color(i);

				if (!m_map.is_player_present(color))
					continue;
				auto const& info = std::as_const(m_map).get_player_info(color);
				t_player player{ color, info.can_be_human(), info.has_max_level(), info.get_max_level(),
				                 info.get_ai_importance(), info.get_alignments_customized(), {}, {} };

				info.get_legal_alignments(player.legal);
				info.get_alignments(player.alignments);
				choices.setItemData(choices.add(get_player_color_name(color)), m_players.size());
				m_players.push_back(player);
			}
			if (m_players.empty())
			{
				choices.add(k_player_properties_no_players_message_str);
				choices.select(0);
				for (auto* child : children())
					child->enable(false);
			}
			else
			{
				choices.select(0);
				change_player();
			}
		}

		bool onApply() override
		{
			store_player();
			bool human = false;
			auto& choices = get<dialogs::Combo>(IDC_CHOICE_PLAYER);

			for (size_t i = 0; i < m_players.size(); ++i)
			{
				auto const& player = m_players[i];

				human |= player.human;
				if (player.limit && !player.level)
				{
					choices.select(choices.itemWith(i));
					change_player();
					return reject(IDC_MAX_LEVEL, k_player_properties_error_max_level_too_low_str);
				}
			}
			if (!m_players.empty() && !human)
				return reject(IDC_HUMAN_CHECKBOX, k_player_properties_error_no_humans_str);
			return true;
		}

		void onOK() override
		{
			for (auto const& player : m_players)
			{
				auto& info = m_map.get_player_info(player.color);
				t_alignments old;

				info.get_alignments(old);
				if (player.legal.count() > 1 && (info.get_alignments_customized() != player.custom
				    || (player.custom && old != player.alignments)))
				{
					if (player.custom)
						info.set_alignments(player.alignments);
					else
						info.clear_custom_alignments();
					m_changed = true;
				}
				if (player.human != info.can_be_human())
				{
					info.set_can_be_human(player.human);
					m_changed = true;
				}
				if (player.limit != info.has_max_level() || (player.limit && player.level != info.get_max_level()))
				{
					if (player.limit)
						info.set_max_level(player.level);
					else
						info.clear_max_level();
					m_changed = true;
				}
				if (player.importance != info.get_ai_importance())
				{
					info.set_ai_importance(player.importance);
					m_changed = true;
				}
			}
		}

	private:
		std::vector<t_player> m_players;
		t_player* m_player = nullptr;

		void store_player()
		{
			if (!m_player)
				return;
			auto const& level = control(IDC_MAX_LEVEL).text();
			u16 number = 0;
			auto result = std::from_chars(level.data(), level.data() + level.size(), number);

			m_player->human = checked(IDC_HUMAN_CHECKBOX);
			m_player->limit = checked(IDC_HAS_MAX_LEVEL);
			m_player->level = result.ec == std::errc{} && result.ptr == level.data() + level.size() ? number : 0;
			m_player->importance = t_ai_importance(get<dialogs::Combo>(IDC_AI_IMPORTANCE).selected());
			m_player->custom = checked(IDC_CUSTOM_ALIGNMENTS);
			for (i32 i = 0; i < k_town_type_count; ++i)
				m_player->alignments.set(i, checked(IDC_ALIGNMENT_LIFE + i));
		}

		void change_player()
		{
			store_player();
			auto& choices = get<dialogs::Combo>(IDC_CHOICE_PLAYER);

			m_player = &m_players.at(choices.itemData(choices.selected()));
			check(IDC_HUMAN_CHECKBOX, m_player->human);
			check(IDC_HAS_MAX_LEVEL, m_player->limit);
			control(IDC_MAX_LEVEL).setText(std::to_string(m_player->level));
			get<dialogs::Combo>(IDC_AI_IMPORTANCE).select(m_player->importance);
			check(IDC_CUSTOM_ALIGNMENTS, m_player->custom);
			for (i32 i = 0; i < k_town_type_count; ++i)
				check(IDC_ALIGNMENT_LIFE + i, m_player->alignments.test(i));
			update();
		}

		void update()
		{
			control(IDC_MAX_LEVEL).enable(checked(IDC_HAS_MAX_LEVEL));
			bool custom = m_player->legal.count() > 1;

			control(IDC_CUSTOM_ALIGNMENTS).enable(custom);
			t_alignments chosen;

			for (i32 i = 0; i < k_town_type_count; ++i)
				chosen.set(i, checked(IDC_ALIGNMENT_LIFE + i) && m_player->legal.test(i));
			for (i32 i = 0; i < k_town_type_count; ++i)
			{
				// Leave at least one of the legal alignments available.
				bool allow = custom && checked(IDC_CUSTOM_ALIGNMENTS) && m_player->legal.test(i);

				control(IDC_ALIGNMENT_LIFE + i).enable(allow && (!chosen.test(i) || chosen.count() > 1));
			}
		}
	};

	class t_teams_page : public t_map_page
	{
		static constexpr i32 k_labels[] = { IDC_PLAYER_1_LABEL, IDC_PLAYER_2_LABEL, IDC_PLAYER_3_LABEL,
		                                    IDC_PLAYER_4_LABEL, IDC_PLAYER_5_LABEL, IDC_PLAYER_6_LABEL };
		static constexpr i32 k_rows[] = { IDC_PLAYER_1_TEAM_1, IDC_PLAYER_2_TEAM_1, IDC_PLAYER_3_TEAM_1,
		                                  IDC_PLAYER_4_TEAM_1, IDC_PLAYER_5_TEAM_1, IDC_PLAYER_6_TEAM_1 };

	public:
		explicit t_teams_page(t_editor_adventure_map& map) : t_map_page(IDD_MAP_PROPERTIES_TEAMS, map)
		{
			onClick(IDC_ENABLE_TEAMS, &t_teams_page::update);
			for (auto* button : get<dialogs::Button>(IDC_TEAM_COUNT_1).group())
				onClick(button->id(), &t_teams_page::update);
		}

		void onInit() override
		{
			bool enabled = m_map.get_player_count() > 1 && m_map.has_player_teams();
			auto const& teams = m_map.get_teams();

			check(IDC_ENABLE_TEAMS, enabled);
			if (enabled)
				setRadio(IDC_TEAM_COUNT_1, i32(teams.size()) - 1);
			for (i32 i = 0; i < k_max_players; ++i)
			{
				auto color = t_player_color(i);

				control(k_labels[i]).setText(replace_keywords(k_team_player_format_str, "%number", std::to_string(i + 1),
				                                             "%color", get_player_color_name(color)));
				if (enabled && m_map.is_player_present(color))
				{
					auto team = std::find_if(teams.begin(), teams.end(), [i](auto const& set) { return set.test(i); });

					if (team != teams.end())
						setRadio(k_rows[i], i32(team - teams.begin()));
				}
			}
			update();
		}

		void onOK() override
		{
			t_editor_team_list teams;

			if (checked(IDC_ENABLE_TEAMS))
			{
				teams.resize(radio(IDC_TEAM_COUNT_1) + 1);
				for (i32 i = 0; i < k_max_players; ++i)
					if (m_map.is_player_present(t_player_color(i)))
						teams.at(radio(k_rows[i])).set(i);
				std::erase_if(teams, [](auto const& team) { return team.none(); });
			}
			else
			{
				if (!m_map.has_player_teams())
					return;
				for (i32 i = 0; i < k_max_players; ++i)
					if (m_map.is_player_present(t_player_color(i)))
						teams.push_back(t_editor_team(t_player_color(i)));
			}
			auto const& old = m_map.get_teams();

			if (!std::is_permutation(teams.begin(), teams.end(), old.begin(), old.end()))
			{
				m_map.set_teams(teams);
				m_changed = true;
			}
		}

	private:
		void update()
		{
			i32 players = m_map.get_player_count();
			bool enabled = players > 1 && checked(IDC_ENABLE_TEAMS);

			for (auto* child : children())
				child->enable(child->id() == IDC_ENABLE_TEAMS ? players > 1 : enabled);

			i32 count = enabled ? std::clamp(radio(IDC_TEAM_COUNT_1) + 1, 1, players - 1) : 0;

			setRadio(IDC_TEAM_COUNT_1, count - 1);
			i32 team = 0;
			for (auto* button : get<dialogs::Button>(IDC_TEAM_COUNT_1).group())
			{
				button->enable(enabled && team < players - 1);
				++team;
			}
			for (i32 i = 0; i < k_max_players; ++i)
			{
				bool present = enabled && m_map.is_player_present(t_player_color(i));
				i32 selected = radio(k_rows[i]);

				control(k_labels[i]).enable(present);
				team = 0;
				for (auto* button : get<dialogs::Button>(k_rows[i]).group())
				{
					button->enable(present && team < count);
					++team;
				}
				// Players whose team disappeared move to team one.
				if (!present || selected < 0 || selected >= count)
					setRadio(k_rows[i], present ? 0 : -1);
			}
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
	t_editor_adventure_map map(document.map());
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

	t_winloss_page winloss(map);
	t_player_page players(map);
	t_teams_page teams(map);
	dialogs::Sheet sheet(k_map_properties_str);

	sheet.addPage(general);
	sheet.addPage(winloss);
	sheet.addPage(players);
	sheet.addPage(teams);
	if (sheet.run() != IDOK)
		return;
	std::erase(description, '\r');
	std::erase(carryover, '\r');
	if (name == map.get_map_name() && description == map.get_map_description()
	    && carryover == map.get_carryover_description() && difficulty == map.get_map_difficulty()
	    && multiplayer == map.get_is_multiplayer() && !winloss.changed() && !players.changed() && !teams.changed())
		return;
	if (name != map.get_map_name())
		map.set_map_name(name);
	map.set_map_description(description);
	map.set_carryover_description(carryover);
	map.set_map_difficulty(t_difficulty(difficulty));
	map.set_is_multiplayer(multiplayer != 0);
	document.remember();
	document.map() = map;
}

void editor::edit_campaign_properties(t_document& document)
{
	auto& campaign = *document.multiple();
	std::string name = campaign.get_name();
	std::string description = campaign.get_description();
	t_named_page names(IDD_CAMPAIGN_PROPERTIES_NAME);

	names.bindText(IDC_NAME, name);
	names.bindText(IDC_CAMPAIGN_DESCRIPTION, description);

	dialogs::Sheet sheet(k_campaign_properties_title);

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
