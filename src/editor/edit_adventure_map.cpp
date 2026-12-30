// The sheet of a map's properties. The pages of its lists, for heroes, spells, skills and artifacts, stand in map_choices.cpp
// and artifact_priorities.cpp, and the page of its events in events.cpp.
#include "precompiled.h"

#include "properties.h"

#include <algorithm>
#include <climits>
#include <cstdlib>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "bitmap_group.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "campaign_editor_strings.h"
#include "convert_newlines.h"
#include "dialogs/Dialog.h"
#include "document.h"
#include "edit_context.h"
#include "editor_layout.h"
#include "editor_window.h"
#include "editor_obelisk_data.h"
#include "editor_scenario_cut_scene_info.h"
#include "editor_team_list.h"
#include "enum_operators.h"
#include "events.h"
#include "inventory.h"
#include "is_blank.h"
#include "map_page.h"
#include "material_names.h"
#include "obelisk_color_names.h"
#include "replace_keywords.h"
#include "town_properties.h"

namespace
{
	using namespace dialogs;
	using editor::t_map_page;

	class t_material_reward_dialog : public Dialog
	{
	public:
		t_material_reward_dialog(t_editor_obelisk_reward& reward, bool is_edit);

	protected:
		void onInit() override;
		void onOK() override;

	private:
		void on_amount_changed();

		Edit& m_amount_edit;
		Combo& m_material_box;
		t_editor_obelisk_reward& m_reward;
	};

	t_material_reward_dialog::t_material_reward_dialog(t_editor_obelisk_reward& reward, bool is_edit)
		: Dialog(IDD_OBELISK_MATERIAL_REWARD), m_amount_edit(get<Edit>(IDC_REWARD_AMOUNT)),
		  m_material_box(get<Combo>(IDC_REWARD_MATERIAL)), m_reward(reward)
	{
		editor::translate_dialog(*this);
		if (is_edit)
			setText(k_material_reward_edit_title_str);
		else
			setText(k_material_reward_create_title_str);
		onChange(IDC_REWARD_AMOUNT, &t_material_reward_dialog::on_amount_changed);
	}

	void t_material_reward_dialog::on_amount_changed()
	{
		control(IDOK).enable(std::atoi(m_amount_edit.text().c_str()) > 0);
	}

	void t_material_reward_dialog::onInit()
	{
		Dialog::onInit();

		i32 selection = 0;

		for (t_material material = k_gold; material < k_material_count; enum_incr(material))
		{
			i32 index = m_material_box.add(get_material_name(material));

			m_material_box.setItemData(index, material);
			if (material == m_reward.get_material())
				selection = index;
		}
		m_material_box.select(selection);
		m_amount_edit.setText(std::to_string(m_reward.get_amount()));
	}

	void t_material_reward_dialog::onOK()
	{
		Dialog::onOK();

		i32 index = m_material_box.selected();

		if (index >= 0)
		{
			t_material material = static_cast<t_material>(m_material_box.itemData(index));

			m_reward.set_material(material, static_cast<u32>(std::atol(m_amount_edit.text().c_str())));
		}
	}

	// What the obelisks of each color give, and how many of them have to be visited for it. The
	// user reads "Oracles" for them.
	class t_obelisk_page : public t_map_page
	{
	public:
		explicit t_obelisk_page(t_editor_adventure_map& map);

		bool validate(Sheet& sheet); // shows what is wrong

	protected:
		void onInit() override;
		void onOK() override;

	private:
		// By a number of the page's own, which the lines of the list keep as their data.
		typedef std::map<u32, t_editor_obelisk_reward> t_reward_map;

		bool on_reward_key(KeyPress press);
		void on_add_artifact_clicked();
		void on_add_material_clicked();
		void on_color_selected();
		void on_custom_rewards_clicked();
		void on_delete_clicked();
		void on_edit_clicked();
		void on_needed_count_changed();
		void on_needed_count_clicked();
		void on_reward_selected();

		void add_reward(t_editor_obelisk_reward const& reward);
		bool delete_reward();
		void edit_reward();
		bool has_custom_rewards() const { return m_has_custom_rewards[m_color]; }
		t_reward_map& get_rewards() { return m_rewards[m_color]; }
		u32 get_unused_reward_id();
		void select_color(t_obelisk_color color);
		void show_color();
		void update_controls();

		Combo& m_color_box;
		Edit& m_needed_count_edit;
		List& m_reward_list;
		bool m_has_custom_rewards[k_obelisk_color_count];
		t_obelisk_color m_color;
		bool m_has_needed_count[k_obelisk_color_count];
		i32 m_needed_counts[k_obelisk_color_count];
		t_reward_map m_rewards[k_obelisk_color_count];
	};

	t_obelisk_page::t_obelisk_page(t_editor_adventure_map& map)
		: t_map_page(IDD_MAP_PROPERTIES_OBELISKS, map), m_color_box(get<Combo>(IDC_OBELISK_COLOR)),
		  m_needed_count_edit(get<Edit>(IDC_NEEDED_COUNT)), m_reward_list(get<List>(IDC_REWARD_LIST)), m_color(k_obelisk_gold)
	{
		for (t_obelisk_color color = k_obelisk_gold; color < k_obelisk_color_count; enum_incr(color))
		{
			t_editor_obelisk_data const& data = std::as_const(m_map).get_obelisk_data(color);
			u32 reward_id = 1;

			m_has_custom_rewards[color] = data.has_custom_rewards();
			for (t_editor_obelisk_reward const& reward : data.get_reward_list())
			{
				m_rewards[color].insert(t_reward_map::value_type(reward_id, reward));
				reward_id++;
			}
			m_has_needed_count[color] = data.has_needed_count();
			if (m_has_needed_count[color])
				m_needed_counts[color] = data.get_needed_count();
			else
				m_needed_counts[color] = 1;
		}
		onKey(IDC_REWARD_LIST, &t_obelisk_page::on_reward_key);
		onClick(IDC_ADD_ARTIFACT_REWARD, &t_obelisk_page::on_add_artifact_clicked);
		onClick(IDC_ADD_MATERIAL_REWARD, &t_obelisk_page::on_add_material_clicked);
		onClick(IDC_CUSTOM_REWARDS, &t_obelisk_page::on_custom_rewards_clicked);
		onClick(IDC_DELETE_REWARD, &t_obelisk_page::on_delete_clicked);
		onClick(IDC_EDIT_REWARD, &t_obelisk_page::on_edit_clicked);
		onClick(IDC_HAS_NEEDED_COUNT, &t_obelisk_page::on_needed_count_clicked);
		onChange(IDC_NEEDED_COUNT, &t_obelisk_page::on_needed_count_changed);
		onSelect(IDC_REWARD_LIST, &t_obelisk_page::on_reward_selected);
		onDoubleClick(IDC_REWARD_LIST, &t_obelisk_page::on_edit_clicked);
		onSelect(IDC_OBELISK_COLOR, &t_obelisk_page::on_color_selected);
	}

	void t_obelisk_page::show_color()
	{
		bool has_needed_count = m_has_needed_count[m_color];

		m_needed_count_edit.setText(std::to_string(m_needed_counts[m_color]));
		check(IDC_HAS_NEEDED_COUNT, has_needed_count);
		m_needed_count_edit.enable(has_needed_count);
		m_reward_list.clear();
		for (auto const& [reward_id, reward] : get_rewards())
			m_reward_list.setItemData(m_reward_list.add(reward.get_description()), reward_id);
		if (!get_rewards().empty())
			m_reward_list.select(0);
		check(IDC_CUSTOM_REWARDS, has_custom_rewards());
		update_controls();
	}

	bool t_obelisk_page::delete_reward()
	{
		i32 index = m_reward_list.selected();

		if (index < 0)
			return false;

		t_reward_map& rewards = get_rewards();
		t_reward_map::iterator reward = rewards.find(m_reward_list.itemData(index));

		if (reward == rewards.end())
			return false;
		rewards.erase(reward);
		m_reward_list.removeItem(index);
		if (index > 0)
			m_reward_list.select(index - 1);
		else
			m_reward_list.select(index);
		update_controls();
		return true;
	}

	void t_obelisk_page::edit_reward()
	{
		i32 index = m_reward_list.selected();

		if (index < 0)
			return;

		t_reward_map& rewards = get_rewards();
		t_reward_map::iterator reward = rewards.find(m_reward_list.itemData(index));

		if (reward == rewards.end())
			return;

		bool was_edited;

		if (reward->second.get_type() == k_obelisk_reward_artifact)
		{
			std::unique_ptr<t_editor_artifact> artifact = std::as_const(*reward->second.get_artifact()).clone();
			i32 amount = reward->second.get_amount();

			if (editor::change_artifacts(artifact, amount))
			{
				reward->second.set_artifact(t_editor_obelisk_reward::t_artifact_ptr(std::move(artifact)), amount);
				was_edited = true;
			}
			else
				was_edited = false;
		}
		else
		{
			t_material_reward_dialog dialog(reward->second, true);

			was_edited = dialog.run() == IDOK;
		}
		if (was_edited)
		{
			i32 new_index = m_reward_list.insert(index, reward->second.get_description());

			m_reward_list.setItemData(new_index, reward->first);
			m_reward_list.removeItem(index + 1);
			m_reward_list.select(new_index);
		}
	}

	void t_obelisk_page::update_controls()
	{
		bool is_custom = checked(IDC_CUSTOM_REWARDS);
		bool is_selected = is_custom && !get_rewards().empty() && m_reward_list.selected() >= 0;

		m_reward_list.enable(is_custom);
		control(IDC_ADD_ARTIFACT_REWARD).enable(is_custom);
		control(IDC_ADD_MATERIAL_REWARD).enable(is_custom);
		control(IDC_DELETE_REWARD).enable(is_selected);
		control(IDC_EDIT_REWARD).enable(is_selected);
	}

	void t_obelisk_page::on_delete_clicked()
	{
		delete_reward();
	}

	bool t_obelisk_page::on_reward_key(KeyPress press)
	{
		if (press.key != Key::Delete)
			return false;
		on_delete_clicked();
		return true;
	}

	void t_obelisk_page::select_color(t_obelisk_color color)
	{
		m_color_box.select(std::max(0, m_color_box.itemWith(color)));
		m_color = color;
		show_color();
	}

	bool t_obelisk_page::validate(Sheet& sheet)
	{
		for (t_obelisk_color color = k_obelisk_gold; color < k_obelisk_color_count; enum_incr(color))
		{
			if (m_has_custom_rewards[color] && m_rewards[color].empty())
			{
				sheet.setActivePage(*this);
				messageBox(k_error_obelisk_no_reward_str, editor::k_window_title, Buttons::OK, Sign::Error);
				select_color(color);
				m_reward_list.focus();
				return false;
			}
			if (m_has_needed_count[color] && (m_needed_counts[color] <= 0 || m_needed_counts[color] >= USHRT_MAX))
			{
				t_external_string const& message
					= m_needed_counts[color] <= 0 ? k_error_obelisk_needed_too_low_str : k_error_obelisk_needed_too_high_str;

				sheet.setActivePage(*this);
				messageBox(message, editor::k_window_title, Buttons::OK, Sign::Error);
				select_color(color);
				m_needed_count_edit.focus();
				return false;
			}
		}
		return true;
	}

	void t_obelisk_page::onInit()
	{
		Page::onInit();

		i32 selection = 0;

		for (t_obelisk_color color = k_obelisk_gold; color < k_obelisk_color_count; enum_incr(color))
		{
			i32 index = m_color_box.add(*k_obelisk_color_names[color]);

			m_color_box.setItemData(index, color);
			if (color == m_color)
				selection = index;
		}
		m_color_box.select(selection);
		show_color();
	}

	void t_obelisk_page::onOK()
	{
		for (t_obelisk_color color = k_obelisk_gold; color < k_obelisk_color_count; enum_incr(color))
		{
			t_editor_obelisk_data const& data = std::as_const(m_map).get_obelisk_data(color);

			if (m_has_custom_rewards[color])
			{
				t_editor_obelisk_data::t_reward_list rewards;

				for (auto const& [reward_id, reward] : m_rewards[color])
					rewards.push_back(reward);
				if (!data.has_custom_rewards() || data.get_reward_list() != rewards)
				{
					m_changed = true;
					m_map.get_obelisk_data(color).set_reward_list(rewards);
				}
			}
			else if (data.has_custom_rewards())
			{
				m_changed = true;
				m_map.get_obelisk_data(color).set_reward_list_to_defaults(color);
			}
			if (m_has_needed_count[color])
			{
				u16 needed_count = static_cast<u16>(m_needed_counts[color]);

				if (std::as_const(m_map).get_obelisk_data(color).get_needed_count() != needed_count)
				{
					m_changed = true;
					m_map.get_obelisk_data(color).set_needed_count(needed_count);
				}
			}
			else if (std::as_const(m_map).get_obelisk_data(color).has_needed_count())
			{
				m_changed = true;
				m_map.get_obelisk_data(color).clear_needed_count();
			}
		}
	}

	u32 t_obelisk_page::get_unused_reward_id()
	{
		t_reward_map& rewards = get_rewards();

		if (rewards.empty())
			return 1;
		return rewards.rbegin()->first + 1;
	}

	void t_obelisk_page::add_reward(t_editor_obelisk_reward const& reward)
	{
		u32 reward_id = get_unused_reward_id();

		get_rewards().insert(t_reward_map::value_type(reward_id, reward));

		i32 index = m_reward_list.add(reward.get_description());

		m_reward_list.setItemData(index, reward_id);
		m_reward_list.select(index);
		m_reward_list.setTop(index);
		update_controls();
	}

	void t_obelisk_page::on_add_artifact_clicked()
	{
		i32 amount = 0;
		std::unique_ptr<t_editor_artifact> artifact = editor::choose_artifacts(amount);

		if (artifact.get() != NULL)
			add_reward(t_editor_obelisk_reward(t_editor_obelisk_reward::t_artifact_ptr(std::move(artifact)), amount));
	}

	void t_obelisk_page::on_add_material_clicked()
	{
		t_editor_obelisk_reward reward(k_gold, 3000);
		t_material_reward_dialog dialog(reward, false);

		if (dialog.run() == IDOK)
			add_reward(reward);
	}

	void t_obelisk_page::on_color_selected()
	{
		i32 index = m_color_box.selected();

		if (index < 0)
		{
			index = 0;
			m_color_box.select(0);
		}
		m_color = static_cast<t_obelisk_color>(m_color_box.itemData(index));
		show_color();
	}

	void t_obelisk_page::on_custom_rewards_clicked()
	{
		m_has_custom_rewards[m_color] = checked(IDC_CUSTOM_REWARDS);
		update_controls();
	}

	void t_obelisk_page::on_edit_clicked()
	{
		edit_reward();
	}

	void t_obelisk_page::on_needed_count_clicked()
	{
		bool has_needed_count = checked(IDC_HAS_NEEDED_COUNT);

		m_has_needed_count[m_color] = has_needed_count;
		m_needed_count_edit.enable(has_needed_count);
	}

	void t_obelisk_page::on_needed_count_changed()
	{
		m_needed_counts[m_color] = std::atoi(m_needed_count_edit.text().c_str());
	}

	void t_obelisk_page::on_reward_selected()
	{
		update_controls();
	}

	// The name, the difficulty and the descriptions. The sheet hears of it when the name is empty
	// or no longer so.
	class t_general_page : public t_map_page
	{
	public:
		typedef std::function<void()> t_handler;

		t_general_page(t_editor_adventure_map& map, t_handler name_entered_handler, t_handler name_cleared_handler);

	protected:
		void onOK() override;

	private:
		void on_name_changed();

		std::string m_name;
		i32 m_difficulty;
		std::string m_description;
		std::string m_carryover_description;
		i32 m_is_multiplayer;
		t_handler m_name_entered_handler;
		t_handler m_name_cleared_handler;
	};

	t_general_page::t_general_page(t_editor_adventure_map& map, t_handler name_entered_handler, t_handler name_cleared_handler)
		: t_map_page(IDD_MAP_PROPERTIES_GENERAL, map), m_name(map.get_map_name()), m_difficulty(map.get_map_difficulty()),
		  m_description(map.get_map_description()), m_carryover_description(map.get_carryover_description()),
		  m_is_multiplayer(map.get_is_multiplayer()), m_name_entered_handler(std::move(name_entered_handler)),
		  m_name_cleared_handler(std::move(name_cleared_handler))
	{
		bindText(IDC_NAME, m_name);
		bindRadio(IDC_MAP_DIFFICULTY, m_difficulty);
		bindText(IDC_MAP_DESCRIPTION, m_description);
		bindText(IDC_CARRYOVER_DESCRIPTION, m_carryover_description);
		bindCheck(IDC_MULTIPLAYER, m_is_multiplayer);
		onChange(IDC_NAME, &t_general_page::on_name_changed);
	}

	void t_general_page::on_name_changed()
	{
		takeValues();
		if (m_name.empty())
			m_name_cleared_handler();
		else
			m_name_entered_handler();
	}

	void t_general_page::onOK()
	{
		std::string description = remove_carriage_returns(m_description);
		std::string carryover_description = remove_carriage_returns(m_carryover_description);
		t_difficulty difficulty = static_cast<t_difficulty>(m_difficulty);
		bool is_multiplayer = m_is_multiplayer != 0;

		if (m_name != m_map.get_map_name())
		{
			m_changed = true;
			m_map.set_map_name(m_name);
		}
		if (difficulty != m_map.get_map_difficulty())
		{
			m_changed = true;
			m_map.set_map_difficulty(difficulty);
		}
		if (description != m_map.get_map_description())
		{
			m_changed = true;
			m_map.set_map_description(description);
		}
		if (carryover_description != m_map.get_carryover_description())
		{
			m_changed = true;
			m_map.set_carryover_description(carryover_description);
		}
		if (is_multiplayer != m_map.get_is_multiplayer())
		{
			m_changed = true;
			m_map.set_is_multiplayer(is_multiplayer);
		}
	}

	// Which victory and which defeat the map has, in the author's own words.
	class t_winloss_page : public t_map_page
	{
	public:
		explicit t_winloss_page(t_editor_adventure_map& map);

		bool validate(Sheet& sheet);

	protected:
		void onInit() override;
		void onOK() override;

	private:
		void on_customize_clicked();

		bool m_is_open;
	};

	t_winloss_page::t_winloss_page(t_editor_adventure_map& map) : t_map_page(IDD_MAP_PROPERTIES_WINLOSS, map), m_is_open(false)
	{
		onClick(IDC_LOSS_CUSTOMIZE, &t_winloss_page::on_customize_clicked);
		onClick(IDC_VICTORY_CUSTOMIZE, &t_winloss_page::on_customize_clicked);
	}

	void t_winloss_page::onInit()
	{
		m_is_open = true;
		check(IDC_ENABLE_STANDARD_VICTORY, m_map.is_standard_victory_condition_enabled());
		check(IDC_LOSS_CUSTOMIZE, m_map.get_custom_loss_condition_enabled());
		control(IDC_LOSS_CONDITION).setText(m_map.get_loss_condition());
		check(IDC_VICTORY_CUSTOMIZE, m_map.get_custom_victory_condition_enabled());
		control(IDC_VICTORY_CONDITION).setText(m_map.get_victory_condition());
		on_customize_clicked();
	}

	void t_winloss_page::onOK()
	{
		bool is_standard_victory_enabled = checked(IDC_ENABLE_STANDARD_VICTORY);

		if (is_standard_victory_enabled != m_map.is_standard_victory_condition_enabled())
		{
			m_changed = true;
			m_map.enable_standard_victory_condition(is_standard_victory_enabled);
		}
		if (checked(IDC_LOSS_CUSTOMIZE))
		{
			std::string loss_condition = remove_carriage_returns(control(IDC_LOSS_CONDITION).text());

			if (!m_map.get_custom_loss_condition_enabled() || m_map.get_loss_condition() != loss_condition)
			{
				m_changed = true;
				m_map.set_loss_condition(loss_condition);
			}
		}
		else if (m_map.get_custom_loss_condition_enabled())
		{
			m_changed = true;
			m_map.clear_custom_loss_condition();
		}
		if (checked(IDC_VICTORY_CUSTOMIZE))
		{
			std::string victory_condition = remove_carriage_returns(control(IDC_VICTORY_CONDITION).text());

			if (!m_map.get_custom_victory_condition_enabled() || m_map.get_victory_condition() != victory_condition)
			{
				m_changed = true;
				m_map.set_victory_condition(victory_condition);
			}
		}
		else if (m_map.get_custom_victory_condition_enabled())
		{
			m_changed = true;
			m_map.clear_custom_victory_condition();
		}
	}

	void t_winloss_page::on_customize_clicked()
	{
		control(IDC_LOSS_CONDITION).enable(checked(IDC_LOSS_CUSTOMIZE));
		control(IDC_VICTORY_CONDITION).enable(checked(IDC_VICTORY_CUSTOMIZE));
	}

	// A text of the author's own may not be empty.
	bool t_winloss_page::validate(Sheet& sheet)
	{
		if (m_is_open)
		{
			if (checked(IDC_LOSS_CUSTOMIZE) && is_blank(control(IDC_LOSS_CONDITION).text()))
			{
				sheet.setActivePage(*this);
				messageBox(k_error_map_no_loss_condition_str, editor::k_window_title, Buttons::OK, Sign::Error);
				control(IDC_LOSS_CONDITION).focus();
				return false;
			}
			if (checked(IDC_VICTORY_CUSTOMIZE) && is_blank(control(IDC_VICTORY_CONDITION).text()))
			{
				sheet.setActivePage(*this);
				messageBox(k_error_map_no_victory_condition_str, editor::k_window_title, Buttons::OK, Sign::Error);
				control(IDC_VICTORY_CONDITION).focus();
				return false;
			}
		}
		return true;
	}

	// Who may play a color, with which towns and up to which level of the heroes. The page keeps
	// the data of all six and shows those of one.
	class t_player_page : public t_map_page
	{
	public:
		explicit t_player_page(t_editor_adventure_map& map);

		bool validate(Sheet& sheet);

	protected:
		void onInit() override;
		void onOK() override;

	private:
		typedef t_editor_player_info::t_alignment_set t_alignment_set;

		void on_option_clicked();
		void on_player_selected();

		void disable_controls();
		void show_player(t_player_color color);
		void store_player();
		void update_controls();

		Combo& m_ai_importance_box;
		Button* m_alignment_buttons[k_town_type_count];
		Button& m_custom_alignments_button;
		Edit& m_max_level_edit;
		Combo& m_player_box;
		t_ai_importance m_ai_importance[k_max_players];
		t_alignment_set m_alignments[k_max_players];
		bool m_has_custom_alignments[k_max_players];
		bool m_is_present[k_max_players];
		bool m_can_be_human[k_max_players];
		u16 m_max_level[k_max_players];
		bool m_has_max_level[k_max_players];
		t_alignment_set m_legal_alignments[k_max_players];
		t_player_color m_player; // k_max_players if the map has none, or if the page is not open yet
	};

	t_player_page::t_player_page(t_editor_adventure_map& map)
		: t_map_page(IDD_MAP_PROPERTIES_PLAYER, map), m_ai_importance_box(get<Combo>(IDC_AI_IMPORTANCE)),
		  m_custom_alignments_button(get<Button>(IDC_CUSTOM_ALIGNMENTS)), m_max_level_edit(get<Edit>(IDC_MAX_LEVEL)),
		  m_player_box(get<Combo>(IDC_CHOICE_PLAYER)), m_player(k_max_players)
	{
		m_alignment_buttons[k_town_chaos] = &get<Button>(IDC_ALIGNMENT_CHAOS);
		m_alignment_buttons[k_town_death] = &get<Button>(IDC_ALIGNMENT_DEATH);
		m_alignment_buttons[k_town_life] = &get<Button>(IDC_ALIGNMENT_LIFE);
		m_alignment_buttons[k_town_might] = &get<Button>(IDC_ALIGNMENT_MIGHT);
		m_alignment_buttons[k_town_nature] = &get<Button>(IDC_ALIGNMENT_NATURE);
		m_alignment_buttons[k_town_order] = &get<Button>(IDC_ALIGNMENT_ORDER);
		for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
		{
			if (m_map.is_player_present(color))
			{
				t_editor_player_info const& info = std::as_const(m_map).get_player_info(color);

				m_is_present[color] = true;
				info.get_alignments(m_alignments[color]);
				m_has_custom_alignments[color] = info.get_alignments_customized();
				m_can_be_human[color] = info.can_be_human();
				m_max_level[color] = info.get_max_level();
				m_has_max_level[color] = info.has_max_level();
				info.get_legal_alignments(m_legal_alignments[color]);
				m_ai_importance[color] = info.get_ai_importance();
			}
			else
				m_is_present[color] = false;
		}
		for (Button* button : m_alignment_buttons)
			onClick(button->id(), &t_player_page::on_option_clicked);
		onClick(IDC_CUSTOM_ALIGNMENTS, &t_player_page::on_option_clicked);
		onClick(IDC_HAS_MAX_LEVEL, &t_player_page::on_option_clicked);
		onSelect(IDC_CHOICE_PLAYER, &t_player_page::on_player_selected);
	}

	void t_player_page::disable_controls()
	{
		for (Control* child : children())
			child->enable(false);
	}

	// The original also stores the controls of a map without players, in what lies behind its arrays.
	void t_player_page::store_player()
	{
		if (m_player != k_max_players)
		{
			for (i32 i = 0; i < k_town_type_count; i++)
				m_alignments[m_player][i] = m_alignment_buttons[i]->check() != 0;
			m_has_custom_alignments[m_player] = m_custom_alignments_button.check() != 0;
			m_can_be_human[m_player] = checked(IDC_HUMAN_CHECKBOX);
			m_has_max_level[m_player] = checked(IDC_HAS_MAX_LEVEL);
			// Retail bug: a level above 65535 loses its upper bits.
			m_max_level[m_player] = static_cast<u16>(std::atoi(m_max_level_edit.text().c_str()));
			m_ai_importance[m_player] = static_cast<t_ai_importance>(m_ai_importance_box.itemData(m_ai_importance_box.selected()));
		}
	}

	// Of the alignments that the author allows one has to be left.
	void t_player_page::update_controls()
	{
		i32 i;

		if (m_player == k_max_players)
		{
			disable_controls();
			return;
		}
		if (m_legal_alignments[m_player].count() <= 1)
		{
			m_custom_alignments_button.enable(false);
			for (i = 0; i < k_town_type_count; i++)
				m_alignment_buttons[i]->enable(false);
		}
		else
		{
			m_custom_alignments_button.enable();
			if (m_custom_alignments_button.check() != 0)
			{
				i32 count = 0;

				for (i = 0; i < k_town_type_count; i++)
				{
					if (m_legal_alignments[m_player].test(i))
					{
						m_alignment_buttons[i]->enable();
						if (m_alignment_buttons[i]->check() != 0)
							count++;
					}
					else
						m_alignment_buttons[i]->enable(false);
				}
				if (count <= 1)
				{
					for (i = 0; i < k_town_type_count; i++)
					{
						if (m_legal_alignments[m_player].test(i) && m_alignment_buttons[i]->check() != 0)
							m_alignment_buttons[i]->enable(false);
					}
				}
			}
			else
			{
				for (i = 0; i < k_town_type_count; i++)
					m_alignment_buttons[i]->enable(false);
			}
		}
		m_max_level_edit.enable(checked(IDC_HAS_MAX_LEVEL));
	}

	void t_player_page::on_option_clicked()
	{
		update_controls();
	}

	void t_player_page::on_player_selected()
	{
		t_player_color color = static_cast<t_player_color>(m_player_box.itemData(m_player_box.selected()));

		store_player();
		show_player(color);
	}

	void t_player_page::onInit()
	{
		i32 i;
		bool has_players;

		Page::onInit();
		for (i = 0; i < k_town_type_count; i++)
			m_alignment_buttons[i]->setText(get_alignment_name(static_cast<t_town_type>(i)));
		has_players = false;
		for (i = 0; i < k_max_players; i++)
		{
			if (m_is_present[i])
			{
				has_players = true;
				m_player_box.setItemData(m_player_box.add(get_player_color_name(static_cast<t_player_color>(i))), i);
			}
		}
		if (has_players)
		{
			m_ai_importance_box.setItemData(m_ai_importance_box.add(k_ai_importance_normal_str), k_ai_importance_normal);
			m_ai_importance_box.setItemData(m_ai_importance_box.add(k_ai_importance_high_str), k_ai_importance_high);
			m_ai_importance_box.setItemData(m_ai_importance_box.add(k_ai_importance_vital_str), k_ai_importance_vital);
			show_player(static_cast<t_player_color>(m_player_box.itemData(0)));
		}
		else
		{
			m_player_box.setItemData(m_player_box.add(k_no_players_str), k_max_players);
			disable_controls();
			m_player = static_cast<t_player_color>(k_max_players);
		}
		m_player_box.select(0);
	}

	void t_player_page::onOK()
	{
		if (m_player != k_max_players)
		{
			store_player();
			for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
			{
				if (m_is_present[color])
				{
					t_editor_player_info& info = m_map.get_player_info(color);

					if (m_legal_alignments[color].count() > 1)
					{
						if (m_has_custom_alignments[color])
						{
							if (info.get_alignments_customized())
							{
								t_alignment_set alignments;

								info.get_alignments(alignments);
								if (alignments != m_alignments[color])
									m_changed = true;
							}
							else
								m_changed = true;
							info.set_alignments(m_alignments[color]);
						}
						else
						{
							if (info.get_alignments_customized())
								m_changed = true;
							info.clear_custom_alignments();
						}
					}
					if (m_can_be_human[color] != info.can_be_human())
					{
						m_changed = true;
						info.set_can_be_human(m_can_be_human[color]);
					}
					if (m_has_max_level[color])
					{
						if (!info.has_max_level() || info.get_max_level() != m_max_level[color])
						{
							m_changed = true;
							info.set_max_level(m_max_level[color]);
						}
					}
					else if (info.has_max_level())
					{
						m_changed = true;
						info.clear_max_level();
					}
					if (info.get_ai_importance() != m_ai_importance[color])
					{
						info.set_ai_importance(m_ai_importance[color]);
						m_changed = true;
					}
				}
			}
		}
	}

	void t_player_page::show_player(t_player_color color)
	{
		m_player = color;
		for (i32 i = 0; i < k_town_type_count; i++)
			m_alignment_buttons[i]->setCheck(m_alignments[m_player][i]);
		if (m_legal_alignments[m_player].count() <= 1)
			m_custom_alignments_button.setCheck(0);
		else
			m_custom_alignments_button.setCheck(m_has_custom_alignments[m_player]);
		m_ai_importance_box.select(m_ai_importance_box.itemWith(m_ai_importance[m_player]));
		check(IDC_HUMAN_CHECKBOX, m_can_be_human[m_player]);
		check(IDC_HAS_MAX_LEVEL, m_has_max_level[m_player]);
		m_max_level_edit.setText(std::to_string(m_max_level[m_player]));
		update_controls();
	}

	// One of the players has to be for a human, and a greatest level may not be zero.
	bool t_player_page::validate(Sheet& sheet)
	{
		bool has_players = false;
		bool has_humans = false;

		store_player();
		for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
		{
			if (m_is_present[color])
			{
				has_players = true;
				if (m_can_be_human[color])
					has_humans = true;
				if (m_has_max_level[color] && m_max_level[color] <= 0)
				{
					sheet.setActivePage(*this);
					messageBox(k_error_player_max_level_too_low_str, editor::k_window_title, Buttons::OK, Sign::Error);
					m_player_box.select(m_player_box.itemWith(color));
					show_player(color);
					m_max_level_edit.focus();
					return false;
				}
			}
		}
		if (has_players && !has_humans)
		{
			sheet.setActivePage(*this);
			messageBox(k_error_player_no_humans_str, editor::k_window_title, Buttons::OK, Sign::Error);
			control(IDC_HUMAN_CHECKBOX).focus();
			return false;
		}
		return true;
	}

	i32 const k_max_teams = 5;

	// Which players play together:
	//
	//     [x] Enable Teams
	//     Number of Teams   (o) 1  ( ) 2  ( ) 3 ...
	//     Team Number:         1    2    3    4    5
	//     Player 1 (red)      (o)  ( )
	//     Player 2 (blue)     ( )  (o)
	//
	// A click on a player goes to the buttons beside, and the player has a mark while the focus is there.
	class t_teams_page : public t_map_page
	{
	public:
		explicit t_teams_page(t_editor_adventure_map& map);

	protected:
		void onInit() override;
		void onOK() override;

	private:
		void on_option_clicked();
		void on_player_kill_focus(i32 player);
		void on_player_clicked(i32 player);
		void on_player_set_focus(i32 player);

		void update_controls();
		i32 get_team_count() const;

		Button& m_enable_button;
		std::vector<Button*> m_number_teams_buttons;
		Text* m_player_labels[k_max_players];
		std::vector<Button*> m_team_buttons[k_max_players]; // by team
	};

	t_teams_page::t_teams_page(t_editor_adventure_map& map)
		: t_map_page(IDD_MAP_PROPERTIES_TEAMS, map), m_enable_button(get<Button>(IDC_ENABLE_TEAMS)),
		  m_number_teams_buttons(get<Button>(IDC_TEAM_COUNT_1).group())
	{
		static i32 const k_labels[k_max_players] = { IDC_PLAYER_1_LABEL, IDC_PLAYER_2_LABEL, IDC_PLAYER_3_LABEL,
			                                         IDC_PLAYER_4_LABEL, IDC_PLAYER_5_LABEL, IDC_PLAYER_6_LABEL };
		static i32 const k_first_teams[k_max_players] = { IDC_PLAYER_1_TEAM_1, IDC_PLAYER_2_TEAM_1, IDC_PLAYER_3_TEAM_1,
			                                              IDC_PLAYER_4_TEAM_1, IDC_PLAYER_5_TEAM_1, IDC_PLAYER_6_TEAM_1 };

		onClick(IDC_ENABLE_TEAMS, &t_teams_page::on_option_clicked);
		for (Button* button : m_number_teams_buttons)
			onClick(button->id(), &t_teams_page::on_option_clicked);
		for (i32 player = 0; player < k_max_players; player++)
		{
			auto handler = [this, player](void (t_teams_page::*handle)(i32 player)) {
				return [this, player, handle](i32, i32) {
					(this->*handle)(player);
					return true;
				};
			};

			m_player_labels[player] = &get<Text>(k_labels[player]);
			m_team_buttons[player] = get<Button>(k_first_teams[player]).group();
			on(Event::Click, k_labels[player], handler(&t_teams_page::on_player_clicked));
			for (Button* button : m_team_buttons[player])
			{
				on(Event::Focus, button->id(), handler(&t_teams_page::on_player_set_focus));
				on(Event::FocusLost, button->id(), handler(&t_teams_page::on_player_kill_focus));
			}
		}
	}

	void t_teams_page::update_controls()
	{
		i32 player_count = m_map.get_player_count();

		if (player_count <= 1)
		{
			m_enable_button.enable(false);
			m_enable_button.setCheck(0);
		}
		else
			m_enable_button.enable();
		if (m_enable_button.check() != 0)
		{
			for (Control* control = m_enable_button.next(); control != NULL; control = control->next())
				control->enable();

			i32 i;
			i32 team_count = 0;

			for (i = 0; i < player_count - 1; i++)
			{
				if (m_number_teams_buttons[i]->check() != 0)
					team_count = i + 1;
				m_number_teams_buttons[i]->enable();
			}
			for (; i < k_max_teams; i++)
				m_number_teams_buttons[i]->enable(false);
			if (team_count == 0)
			{
				m_number_teams_buttons[0]->setCheck(1);
				team_count = 1;
			}
			for (i = 0; i < k_max_players; i++)
			{
				bool is_present = m_map.is_player_present(static_cast<t_player_color>(i));
				bool has_team = false;

				for (i32 team = 0; team < k_max_teams; team++)
				{
					if (team < team_count && is_present)
					{
						m_team_buttons[i][team]->enable();
						has_team = has_team || m_team_buttons[i][team]->check() != 0;
					}
					else
					{
						m_team_buttons[i][team]->enable(false);
						m_team_buttons[i][team]->setCheck(0);
					}
				}
				if (is_present && !has_team)
					m_team_buttons[i][0]->setCheck(1);
				m_player_labels[i]->enable(is_present);
			}
		}
		else
		{
			for (Control* control = m_enable_button.next(); control != NULL; control = control->next())
			{
				control->enable(false);

				Button* button = dynamic_cast<Button*>(control);

				if (button != NULL)
					button->setCheck(0);
			}
		}
	}

	void t_teams_page::on_option_clicked()
	{
		update_controls();
	}

	void t_teams_page::on_player_kill_focus(i32 player)
	{
		m_player_labels[player]->showFocus(false);
	}

	void t_teams_page::on_player_clicked(i32 player)
	{
		focusAfter(*m_player_labels[player]);
	}

	void t_teams_page::on_player_set_focus(i32 player)
	{
		m_player_labels[player]->showFocus(true);
	}

	void t_teams_page::onInit()
	{
		i32 i;

		Page::onInit();
		for (i = 0; i < k_max_players; i++)
			m_player_labels[i]->setText(replace_keywords(k_team_player_format_str, "%number", std::to_string(i + 1), "%color",
			                                             get_player_color_name(static_cast<t_player_color>(i))));
		if (m_map.get_player_count() > 1)
		{
			if (m_map.has_player_teams())
			{
				m_enable_button.setCheck(1);

				t_editor_team_list const& teams = m_map.get_teams();

				m_number_teams_buttons[teams.size() - 1]->setCheck(1);
				for (i = 0; i < k_max_players; i++)
				{
					if (m_map.is_player_present(static_cast<t_player_color>(i)))
					{
						t_editor_team_list::const_iterator team;

						for (team = teams.begin(); team != teams.end(); team++)
						{
							if ((*team)[i])
							{
								m_team_buttons[i][team - teams.begin()]->setCheck(1);
								break;
							}
						}
						if (team == teams.end())
							m_team_buttons[i][0]->setCheck(1);
					}
				}
			}
			else
				m_enable_button.setCheck(0);
		}
		update_controls();
	}

	i32 t_teams_page::get_team_count() const
	{
		i32 count = radio(IDC_TEAM_COUNT_1) + 1;

		return count > 0 ? count : k_max_teams;
	}

	void t_teams_page::onOK()
	{
		if (m_enable_button.check() != 0)
		{
			t_editor_team_list teams;
			i32 team_count = get_team_count();

			teams.resize(team_count);
			for (t_player_color player = k_player_red; player < k_max_players; enum_incr(player))
			{
				if (m_map.is_player_present(player))
				{
					for (i32 team = 0; team < team_count; team++)
					{
						if (m_team_buttons[player][team]->check() != 0)
						{
							teams[team][player] = true;
							break;
						}
					}
				}
			}
			std::erase_if(teams, [](auto const& team) { return team.none(); });

			// The order of the teams means nothing.
			t_editor_team_list const& old_teams = m_map.get_teams();

			if (!std::is_permutation(teams.begin(), teams.end(), old_teams.begin(), old_teams.end()))
			{
				m_changed = true;
				m_map.set_teams(teams);
			}
		}
		else if (m_map.has_player_teams())
		{
			m_changed = true;

			t_editor_team_list teams;

			for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
			{
				if (m_map.is_player_present(color))
					teams.push_back(t_editor_team(color));
			}
			m_map.set_teams(teams);
		}
	}

	t_bitmap_group_cache& get_small_image(t_scenario_cut_scene_image_id id)
	{
		static std::unique_ptr<t_bitmap_group_cache> caches[k_scenario_cut_scene_image_count];

		if (!caches[id])
			caches[id] = std::make_unique<t_bitmap_group_cache>("campaign_splashscreens.192x154." + get_resource_name(id));
		return *caches[id];
	}

	// The scene in front of the map or after it: a picture, a voice and a text.
	class t_cut_scene_info_page_base : public t_map_page
	{
	public:
		t_cut_scene_info_page_base(t_editor_adventure_map& map, std::string const& title);

	protected:
		void onInit() override;
		void onOK() override;
		virtual t_editor_scenario_cut_scene_info const* get_info(t_editor_adventure_map const& map) const = 0;
		virtual void set_info(t_editor_adventure_map& map, std::unique_ptr<t_editor_scenario_cut_scene_info> info) const = 0;

	private:
		void on_enable_clicked();
		void on_image_changed();

		t_scenario_cut_scene_image_id get_image_id() const
		{
			return static_cast<t_scenario_cut_scene_image_id>(m_image_list.itemData(m_image_list.selected()));
		}
		t_scenario_cut_scene_voice_over_id get_voice_over_id() const
		{
			return static_cast<t_scenario_cut_scene_voice_over_id>(m_voice_over_box.itemData(m_voice_over_box.selected()));
		}
		void set_image(t_scenario_cut_scene_image_id id); // k_scenario_cut_scene_image_count for none

		bool m_is_enabled;
		Button& m_enable_button;
		List& m_image_list;
		Picture& m_image;
		Combo& m_voice_over_box;
		Edit& m_message_edit;
	};

	t_cut_scene_info_page_base::t_cut_scene_info_page_base(t_editor_adventure_map& map, std::string const& title)
		: t_map_page(IDD_MAP_PROPERTIES_CUT_SCENE, map), m_is_enabled(false), m_enable_button(get<Button>(IDC_ENABLE_CUT_SCENE)),
		  m_image_list(get<List>(IDC_CUT_SCENE_IMAGE_LIST)), m_image(get<Picture>(IDC_CUT_SCENE_IMAGE)),
		  m_voice_over_box(get<Combo>(IDC_CUT_SCENE_VOICE_OVER)), m_message_edit(get<Edit>(IDC_CUT_SCENE_MESSAGE))
	{
		setText(title);
		onClick(IDC_ENABLE_CUT_SCENE, &t_cut_scene_info_page_base::on_enable_clicked);
		onSelect(IDC_CUT_SCENE_IMAGE_LIST, &t_cut_scene_info_page_base::on_image_changed);
	}

	void t_cut_scene_info_page_base::set_image(t_scenario_cut_scene_image_id id)
	{
		Image image;

		if (id >= 0 && id < k_scenario_cut_scene_image_count && is_available(id))
		{
			t_cached_ptr<t_bitmap_group> group = get_small_image(id).get();

			if (group.get() != NULL && !group->empty() && group->front().get() != NULL)
			{
				t_bitmap_layer const& layer = *group->front();
				t_memory_bitmap<u16> buffer(layer.get_width(), layer.get_height());

				fill(buffer, buffer.get_rect(), 0);
				layer.draw_to(buffer);
				image = imageFrom15Bit(buffer.get_data_ptr(), layer.get_width(), layer.get_height(), buffer.get_pitch() / sizeof(u16));
			}
		}
		m_image.setImage(std::move(image));
	}

	void t_cut_scene_info_page_base::onInit()
	{
		t_editor_scenario_cut_scene_info const* info = get_info(m_map);

		m_is_enabled = info != NULL;
		Page::onInit();
		for (t_scenario_cut_scene_image_id image_id = t_scenario_cut_scene_image_id(0);
		     image_id < k_scenario_cut_scene_image_count; enum_incr(image_id))
		{
			if (is_available(image_id))
				m_image_list.setItemData(m_image_list.add(::get_name(image_id)), image_id);
		}
		m_voice_over_box.setItemData(m_voice_over_box.add(k_none_str), k_scenario_cut_scene_voice_over_none);
		for (t_scenario_cut_scene_voice_over_id voice_over_id = t_scenario_cut_scene_voice_over_id(0);
		     voice_over_id < k_scenario_cut_scene_voice_over_count; enum_incr(voice_over_id))
		{
			if (is_available(voice_over_id))
				m_voice_over_box.setItemData(m_voice_over_box.add(::get_name(voice_over_id)), voice_over_id);
		}
		m_enable_button.setCheck(m_is_enabled);
		if (m_is_enabled)
		{
			m_image_list.select(m_image_list.itemWith(info->get_image_id()));
			set_image(info->get_image_id());
			m_voice_over_box.select(m_voice_over_box.itemWith(info->get_voice_over_id()));
			m_message_edit.setText(info->get_text());
		}
		else
		{
			m_image_list.enable(false);
			m_image.enable(false);
			m_voice_over_box.enable(false);
			m_message_edit.enable(false);
		}
	}

	void t_cut_scene_info_page_base::onOK()
	{
		std::unique_ptr<t_editor_scenario_cut_scene_info> info;

		if (m_is_enabled)
			info = std::make_unique<t_editor_scenario_cut_scene_info>(remove_carriage_returns(m_message_edit.text()), get_image_id(),
			                                                          get_voice_over_id());

		t_editor_scenario_cut_scene_info const* old_info = get_info(m_map);

		if (old_info != NULL ? info.get() == NULL || *info != *old_info : info.get() != NULL)
			m_changed = true;
		if (changed())
			set_info(m_map, std::move(info));
	}

	void t_cut_scene_info_page_base::on_enable_clicked()
	{
		m_is_enabled = !m_is_enabled;
		m_enable_button.setCheck(m_is_enabled);
		m_image_list.enable(m_is_enabled);
		m_image.enable(m_is_enabled);
		m_voice_over_box.enable(m_is_enabled);
		m_message_edit.enable(m_is_enabled);
		if (m_is_enabled)
		{
			m_image_list.select(0);
			set_image(static_cast<t_scenario_cut_scene_image_id>(m_image_list.itemData(0)));
			m_voice_over_box.select(0);
		}
		else
		{
			m_image_list.select(-1);
			set_image(k_scenario_cut_scene_image_count);
			m_voice_over_box.select(-1);
			m_message_edit.setText(std::string());
		}
	}

	void t_cut_scene_info_page_base::on_image_changed()
	{
		set_image(get_image_id());
	}

	class t_prologue_info_page : public t_cut_scene_info_page_base
	{
	public:
		explicit t_prologue_info_page(t_editor_adventure_map& map)
			: t_cut_scene_info_page_base(map, k_adventure_map_prologue_page_title_str)
		{
		}

	protected:
		t_editor_scenario_cut_scene_info const* get_info(t_editor_adventure_map const& map) const override
		{
			return map.get_prologue();
		}
		void set_info(t_editor_adventure_map& map, std::unique_ptr<t_editor_scenario_cut_scene_info> info) const override
		{
			map.set_prologue(std::move(info));
		}
	};

	class t_epilogue_info_page : public t_cut_scene_info_page_base
	{
	public:
		explicit t_epilogue_info_page(t_editor_adventure_map& map)
			: t_cut_scene_info_page_base(map, k_adventure_map_epilogue_page_title_str)
		{
		}

	protected:
		t_editor_scenario_cut_scene_info const* get_info(t_editor_adventure_map const& map) const override
		{
			return map.get_epilogue();
		}
		void set_info(t_editor_adventure_map& map, std::unique_ptr<t_editor_scenario_cut_scene_info> info) const override
		{
			map.set_epilogue(std::move(info));
		}
	};

	class t_map_properties_sheet : public Sheet
	{
	public:
		t_map_properties_sheet(t_editor_adventure_map& map, t_edit_script_context_info const& context, bool has_carryover);

		bool is_modified() const;

	protected:
		void onOK() override;

	private:
		void on_name_entered();
		void on_name_cleared();

		editor::t_map_pages m_pages;
		t_winloss_page* m_winloss_page;
		t_player_page* m_player_page;
		t_obelisk_page* m_obelisk_page;
		bool m_name_is_empty;
	};

	t_map_properties_sheet::t_map_properties_sheet(t_editor_adventure_map& map, t_edit_script_context_info const& context,
	                                               bool has_carryover)
		: Sheet(k_map_properties_str), m_name_is_empty(false)
	{
		auto winloss_page = std::make_unique<t_winloss_page>(map);
		auto player_page = std::make_unique<t_player_page>(map);
		auto obelisk_page = std::make_unique<t_obelisk_page>(map);

		m_winloss_page = winloss_page.get();
		m_player_page = player_page.get();
		m_obelisk_page = obelisk_page.get();
		m_pages.push_back(std::make_unique<t_general_page>(map, [this] { on_name_entered(); }, [this] { on_name_cleared(); }));
		m_pages.push_back(std::move(winloss_page));
		m_pages.push_back(std::move(player_page));
		m_pages.push_back(std::make_unique<t_teams_page>(map));
		if (auto events_page = editor::events_page(map, context))
			m_pages.push_back(std::move(events_page));
		m_pages.push_back(std::move(obelisk_page));
		editor::add_map_choices(m_pages, map);
		m_pages.push_back(std::make_unique<t_prologue_info_page>(map));
		m_pages.push_back(std::make_unique<t_epilogue_info_page>(map));
		m_pages.push_back(editor::artifact_priorities(map));
		if (has_carryover)
			m_pages.push_back(editor::carryover_artifacts(map));
		for (auto const& page : m_pages)
			addPage(*page);
	}

	bool t_map_properties_sheet::is_modified() const
	{
		return std::any_of(m_pages.begin(), m_pages.end(), [](auto const& page) { return page->changed(); });
	}

	void t_map_properties_sheet::onOK()
	{
		if (!m_winloss_page->validate(*this) || !m_player_page->validate(*this) || !m_obelisk_page->validate(*this))
			return;
		Sheet::onOK();
	}

	void t_map_properties_sheet::on_name_entered()
	{
		if (m_name_is_empty)
		{
			m_name_is_empty = false;
			control(IDOK).enable();
		}
	}

	void t_map_properties_sheet::on_name_cleared()
	{
		if (!m_name_is_empty)
		{
			m_name_is_empty = true;
			control(IDOK).enable(false);
		}
	}

	bool edit_adventure_map(t_editor_adventure_map& map, t_edit_script_context_info const& context, bool has_carryover)
	{
		t_map_properties_sheet sheet(map, context, has_carryover);

		return sheet.run() == IDOK && sheet.is_modified();
	}
}

void editor::edit_map_properties(t_document& document)
{
	t_editor_adventure_map map(document.map());

	if (!edit_adventure_map(map, t_edit_context(document), document.multiple() != nullptr))
		return;
	document.remember();
	document.map() = map;
}
