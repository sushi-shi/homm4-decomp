// The sheet of a campaign's properties.
#include "precompiled.h"

#include "properties.h"

#include <cstdlib>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "campaign_editor_strings.h"
#include "campaign_position_choice.h"
#include "convert_newlines.h"
#include "default_heroes.h"
#include "dialogs/Dialog.h"
#include "document.h"
#include "editor_layout.h"
#include "editor_window.h"
#include "enum_operators.h"
#include "expansion_version.h"
#include "hero_class_properties.h"
#include "installed_expansion.h"
#include "inventory.h"
#include "is_blank.h"
#include "map_page.h"
#include "player_color.h"
#include "portrait_ids.h"
#include "prompt.h"
#include "replace_keywords.h"
#include "string_vector.h"

namespace
{
	using namespace dialogs;

	i32 const k_minimum_choice_count = 2;

	// The pages change what they get when the sheet is accepted. Those that were never open have nothing to check.
	class t_campaign_page : public Page
	{
	public:
		explicit t_campaign_page(i32 id) : Page(id) { editor::translate_dialog(*this); }

		void onInit() override
		{
			Page::onInit();
			m_is_open = true;
		}

	protected:
		bool is_open() const { return m_is_open; }
		bool checked(i32 id) const { return get<Button>(id).check() != 0; }
		void check(i32 id, bool state) { get<Button>(id).setCheck(state); }

		// Shows what is wrong.
		void refuse(Sheet& sheet, std::string const& message)
		{
			sheet.setActivePage(*this);
			messageBox(message, editor::k_window_title, Buttons::OK, Sign::Error);
		}

	private:
		bool m_is_open = false;
	};

	class t_name_page : public t_campaign_page
	{
	public:
		t_name_page(std::string& name, std::string& description);

		bool validate(Sheet& sheet);

	protected:
		void onInit() override;
		void onOK() override;

	private:
		std::string& m_name;
		std::string& m_description;
		Edit& m_name_edit;
		Edit& m_description_edit;
	};

	t_name_page::t_name_page(std::string& name, std::string& description)
		: t_campaign_page(IDD_CAMPAIGN_PROPERTIES_NAME), m_name(name), m_description(description),
		  m_name_edit(get<Edit>(IDC_NAME)), m_description_edit(get<Edit>(IDC_CAMPAIGN_DESCRIPTION))
	{
	}

	void t_name_page::onInit()
	{
		t_campaign_page::onInit();
		m_name_edit.setText(m_name);
		m_description_edit.setText(m_description);
	}

	void t_name_page::onOK()
	{
		m_name = m_name_edit.text();
		m_description = remove_carriage_returns(m_description_edit.text());
	}

	bool t_name_page::validate(Sheet& sheet)
	{
		if (!is_open())
			return true;
		if (is_blank(m_name_edit.text()))
		{
			refuse(sheet, k_error_campaign_no_name_str);
			m_name_edit.focus();
			return false;
		}
		return true;
	}

	// What the campaign takes from other campaigns and gives to them.
	class t_cross_campaign_carryover_page : public t_campaign_page
	{
	public:
		t_cross_campaign_carryover_page(bool& has_carryin, t_string_vector& carryin_campaigns, bool& has_carryout);

		bool validate(Sheet& sheet)
		{
			if (is_open() && checked(IDC_CARRYIN) && m_carryin_campaigns.empty())
			{
				refuse(sheet, k_error_campaign_no_carryin_names_str);
				control(IDC_NEW_CARRYIN).focus();
				return false;
			}
			return true;
		}

	protected:
		void onInit() override;
		void onOK() override;

	private:
		void on_carryin_clicked();
		void on_edit_clicked();
		void on_new_clicked();
		void on_remove_clicked();
		void on_selection_changed();
		bool on_campaign_key(KeyPress press);

		void edit_campaign();
		void remove_campaign();
		void update_controls();

		bool& m_has_carryin;
		t_string_vector& m_carryin_campaigns;
		bool& m_has_carryout;
		List& m_carryin_list;
	};

	t_cross_campaign_carryover_page::t_cross_campaign_carryover_page(bool& has_carryin, t_string_vector& carryin_campaigns,
	                                                                 bool& has_carryout)
		: t_campaign_page(IDD_CAMPAIGN_PROPERTIES_CARRYOVER), m_has_carryin(has_carryin), m_carryin_campaigns(carryin_campaigns),
		  m_has_carryout(has_carryout), m_carryin_list(get<List>(IDC_CARRYIN_CAMPAIGNS))
	{
		onClick(IDC_CARRYIN, &t_cross_campaign_carryover_page::on_carryin_clicked);
		onClick(IDC_NEW_CARRYIN, &t_cross_campaign_carryover_page::on_new_clicked);
		onClick(IDC_EDIT_CARRYIN, &t_cross_campaign_carryover_page::on_edit_clicked);
		onClick(IDC_REMOVE_CARRYIN, &t_cross_campaign_carryover_page::on_remove_clicked);
		onSelect(IDC_CARRYIN_CAMPAIGNS, &t_cross_campaign_carryover_page::on_selection_changed);
		onDoubleClick(IDC_CARRYIN_CAMPAIGNS, &t_cross_campaign_carryover_page::on_edit_clicked);
		onKey(IDC_CARRYIN_CAMPAIGNS, &t_cross_campaign_carryover_page::on_campaign_key);
	}

	void t_cross_campaign_carryover_page::onInit()
	{
		t_campaign_page::onInit();
		check(IDC_CARRYOUT, m_has_carryout);
		check(IDC_CARRYIN, m_has_carryin);
		if (m_has_carryin)
		{
			i32 position = 0;

			for (std::string const& campaign : m_carryin_campaigns)
			{
				m_carryin_list.setItemData(m_carryin_list.add(campaign), position);
				position++;
			}
		}
		update_controls();
	}

	void t_cross_campaign_carryover_page::onOK()
	{
		m_has_carryin = checked(IDC_CARRYIN);
		if (!m_has_carryin)
			m_carryin_campaigns.clear();
		m_has_carryout = checked(IDC_CARRYOUT);
	}

	void t_cross_campaign_carryover_page::update_controls()
	{
		bool has_carryin = checked(IDC_CARRYIN);
		bool has_selection = has_carryin && m_carryin_list.selected() >= 0;

		control(IDC_CARRYIN_LABEL).enable(has_carryin);
		m_carryin_list.enable(has_carryin);
		control(IDC_NEW_CARRYIN).enable(has_carryin);
		control(IDC_EDIT_CARRYIN).enable(has_selection);
		control(IDC_REMOVE_CARRYIN).enable(has_selection);
	}

	void t_cross_campaign_carryover_page::on_carryin_clicked()
	{
		update_controls();
	}

	void t_cross_campaign_carryover_page::on_selection_changed()
	{
		update_controls();
	}

	bool t_cross_campaign_carryover_page::on_campaign_key(KeyPress press)
	{
		if (press.key != Key::Delete)
			return false;
		on_remove_clicked();
		return true;
	}

	void t_cross_campaign_carryover_page::on_new_clicked()
	{
		std::string name;

		if (editor::enter_text(name, k_new_carryin_title, k_new_carryin_caption, false))
		{
			i32 position = static_cast<i32>(m_carryin_campaigns.size());

			m_carryin_campaigns.push_back(name);

			i32 index = m_carryin_list.add(name);

			m_carryin_list.setItemData(index, position);
			m_carryin_list.select(index);
		}
		update_controls();
	}

	void t_cross_campaign_carryover_page::edit_campaign()
	{
		i32 index = m_carryin_list.selected();

		if (index < 0)
			return;

		i32 position = static_cast<i32>(m_carryin_list.itemData(index));
		std::string name = m_carryin_campaigns[position];

		if (editor::enter_text(name, k_edit_carryin_title, k_edit_carryin_caption, false))
		{
			m_carryin_campaigns[position] = name;
			m_carryin_list.removeItem(index);
			index = m_carryin_list.insert(index, name);
			m_carryin_list.setItemData(index, position);
			m_carryin_list.select(index);
			update_controls();
		}
	}

	void t_cross_campaign_carryover_page::remove_campaign()
	{
		i32 index = m_carryin_list.selected();

		if (index < 0)
			return;

		i32 position = static_cast<i32>(m_carryin_list.itemData(index));

		m_carryin_campaigns.erase(m_carryin_campaigns.begin() + position);
		m_carryin_list.removeItem(index);
		for (i32 i = 0; i < m_carryin_list.count(); i++)
		{
			if (m_carryin_list.itemData(i) > position)
				m_carryin_list.setItemData(i, m_carryin_list.itemData(i) - 1);
		}
		if (m_carryin_list.count() > 0)
		{
			if (index >= m_carryin_list.count())
				m_carryin_list.select(index - 1);
			else
				m_carryin_list.select(index);
		}
		update_controls();
	}

	void t_cross_campaign_carryover_page::on_edit_clicked()
	{
		edit_campaign();
	}

	void t_cross_campaign_carryover_page::on_remove_clicked()
	{
		remove_campaign();
	}

	// Whether the player of the first map chooses among several positions, each with a portrait.
	// The portrait has a help balloon and a text for the right mouse button: the name of its hero,
	// or two texts of the author's own.
	class t_choose_position_page : public t_campaign_page
	{
	public:
		explicit t_choose_position_page(t_campaign_position_choice& choice);

		bool validate(Sheet& sheet);

	protected:
		void onInit() override;
		void onOK() override;

	private:
		void on_option_clicked();
		void on_player_selected();
		void on_portrait_group_selected();
		bool on_portrait_step(i32 position, i32 step);

		void init_hero_class_box();
		void init_player_box();
		void read_position(); // from the choice
		void update_controls();
		void update_portrait();
		void write_position();

		std::vector<i32> const& get_portraits() const // of the class and the gender
		{
			return get_portrait_ids(static_cast<t_hero_class>(m_hero_class_box.itemData(m_hero_class_box.selected())),
			                        m_gender_box.itemData(m_gender_box.selected()) != 0);
		}

		Button& m_enable_button;
		t_campaign_position_choice& m_choice;
		Edit& m_text_edit;
		Edit& m_balloon_help_edit;
		Button& m_custom_help_button;
		Edit& m_right_click_text_edit;
		t_player_color m_color;
		Combo& m_gender_box;
		Button& m_human_button;
		Combo& m_hero_class_box;
		Edit& m_max_human_positions_edit;
		Spin& m_max_human_positions_spin;
		Combo& m_player_box;
		Picture& m_portrait_control;
		Spin& m_portrait_spin;
		i32 m_portrait_index; // among those of the class and the gender
	};

	t_choose_position_page::t_choose_position_page(t_campaign_position_choice& choice)
		: t_campaign_page(IDD_CAMPAIGN_PROPERTIES_CHOOSE_POSITION), m_enable_button(get<Button>(IDC_ENABLE_POSITION_CHOICE)),
		  m_choice(choice), m_text_edit(get<Edit>(IDC_CHOICE_TEXT)), m_balloon_help_edit(get<Edit>(IDC_BALLOON_HELP)),
		  m_custom_help_button(get<Button>(IDC_CUSTOMIZE_HELP_STRINGS)), m_right_click_text_edit(get<Edit>(IDC_RIGHT_CLICK_TEXT)),
		  m_color(k_player_red), m_gender_box(get<Combo>(IDC_GENDER)), m_human_button(get<Button>(IDC_HUMAN_CHECKBOX)),
		  m_hero_class_box(get<Combo>(IDC_HERO_CLASS)), m_max_human_positions_edit(get<Edit>(IDC_MAX_HUMAN_POSITIONS)),
		  m_max_human_positions_spin(get<Spin>(IDC_MAX_HUMAN_POSITIONS_SPIN)), m_player_box(get<Combo>(IDC_CHOICE_PLAYER)),
		  m_portrait_control(get<Picture>(IDC_PORTRAIT)), m_portrait_spin(get<Spin>(IDC_PORTRAIT_SPIN)), m_portrait_index(0)
	{
		onClick(IDC_ENABLE_POSITION_CHOICE, &t_choose_position_page::on_option_clicked);
		onClick(IDC_HUMAN_CHECKBOX, &t_choose_position_page::on_option_clicked);
		onClick(IDC_CUSTOMIZE_HELP_STRINGS, &t_choose_position_page::on_option_clicked);
		onSelect(IDC_CHOICE_PLAYER, &t_choose_position_page::on_player_selected);
		onSelect(IDC_HERO_CLASS, &t_choose_position_page::on_portrait_group_selected);
		onSelect(IDC_GENDER, &t_choose_position_page::on_portrait_group_selected);
		onStep(IDC_PORTRAIT_SPIN, &t_choose_position_page::on_portrait_step);
	}

	void t_choose_position_page::write_position()
	{
		bool is_enabled = m_human_button.check() != 0;

		m_choice.set_enabled(m_color, is_enabled);
		if (is_enabled)
		{
			std::vector<i32> const& portrait_ids = get_portraits();

			if (m_portrait_index >= 0 && m_portrait_index < static_cast<i32>(portrait_ids.size()))
				m_choice.set_portrait(m_color, portrait_ids[m_portrait_index]);
			else
				m_choice.set_portrait(m_color, -1);
			if (m_custom_help_button.check() != 0)
				m_choice.set_custom_help(m_color, m_balloon_help_edit.text(), m_right_click_text_edit.text());
			else
				m_choice.clear_custom_help(m_color);
		}
		else
		{
			m_choice.set_portrait(m_color, -1);
			m_choice.clear_custom_help(m_color);
		}
	}

	void t_choose_position_page::update_controls()
	{
		bool is_choice_enabled = m_enable_button.check() != 0;
		bool is_position_enabled = m_human_button.check() != 0;
		bool has_custom_help = m_custom_help_button.check() != 0;

		m_text_edit.enable(is_choice_enabled);
		control(IDC_CHOICE_TEXT_LABEL).enable(is_choice_enabled);
		control(IDC_CHOICE_PLAYER_LABEL).enable(is_choice_enabled);
		m_player_box.enable(is_choice_enabled);
		m_human_button.enable(is_choice_enabled);
		m_max_human_positions_edit.enable(is_choice_enabled);
		control(IDC_MAX_HUMAN_POSITIONS_LABEL).enable(is_choice_enabled);
		m_max_human_positions_spin.enable(is_choice_enabled);
		control(IDC_CHOICE_PORTRAIT_LABEL).enable(is_choice_enabled && is_position_enabled);
		m_hero_class_box.enable(is_choice_enabled && is_position_enabled);
		m_gender_box.enable(is_choice_enabled && is_position_enabled);
		m_portrait_spin.enable(is_choice_enabled && is_position_enabled);
		m_custom_help_button.enable(is_choice_enabled && is_position_enabled);
		m_balloon_help_edit.enable(is_choice_enabled && is_position_enabled && has_custom_help);
		m_right_click_text_edit.enable(is_choice_enabled && is_position_enabled && has_custom_help);
		update_portrait();
	}

	void t_choose_position_page::on_option_clicked()
	{
		update_controls();
	}

	void t_choose_position_page::on_player_selected()
	{
		write_position();
		read_position();
	}

	void t_choose_position_page::on_portrait_group_selected()
	{
		update_portrait();
	}

	void t_choose_position_page::onInit()
	{
		t_campaign_page::onInit();
		m_enable_button.setCheck(m_choice.is_enabled());
		m_text_edit.setText(m_choice.get_text());
		m_max_human_positions_edit.setText(std::to_string(m_choice.get_max_human_positions()));
		// The portraits always change one by one.
		m_portrait_spin.setLongestStep(1);
		init_hero_class_box();
		m_gender_box.setItemData(m_gender_box.add(k_male_str), true);
		m_gender_box.setItemData(m_gender_box.add(k_female_str), false);
		m_gender_box.select(0);
		init_player_box();
		read_position();
		update_controls();
		m_max_human_positions_spin.setRange(1, k_max_players);
		m_max_human_positions_spin.setPosition(m_choice.get_max_human_positions());
	}

	void t_choose_position_page::onOK()
	{
		write_position();
		m_choice.set_enabled(m_enable_button.check() != 0);
		m_choice.set_text(m_text_edit.text());
		m_choice.set_max_human_positions(static_cast<u8>(std::atoi(m_max_human_positions_edit.text().c_str())));
	}

	// The arrows stop at the first and at the last portrait.
	bool t_choose_position_page::on_portrait_step(i32 position, i32 step)
	{
		m_portrait_index = position + step;
		update_portrait();
		return false;
	}

	void t_choose_position_page::read_position()
	{
		t_player_color color = static_cast<t_player_color>(m_player_box.itemData(m_player_box.selected()));

		m_color = color;
		m_human_button.setCheck(m_choice.is_enabled(color));

		bool is_portrait_missing = true;

		m_custom_help_button.setCheck(0);
		if (m_choice.is_enabled(color))
		{
			i32 portrait_id = m_choice.get_portrait(color);

			if (portrait_id >= 0)
			{
				i32 biography_id = get_default_biography_id_from_portrait_id(portrait_id);

				if (biography_id >= 0)
				{
					t_hero_class hero_class = get_default_hero_class(biography_id);
					bool is_male = get_default_is_male(biography_id);

					if (hero_class != k_hero_class_none)
					{
						m_hero_class_box.select(m_hero_class_box.itemWith(hero_class));
						m_gender_box.select(m_gender_box.itemWith(is_male));

						std::vector<i32> const& portrait_ids = get_portrait_ids(hero_class, is_male);

						for (m_portrait_index = 0; m_portrait_index < static_cast<i32>(portrait_ids.size()); m_portrait_index++)
						{
							if (portrait_ids[m_portrait_index] == portrait_id)
							{
								is_portrait_missing = false;
								break;
							}
						}
					}
				}
			}
			if (m_choice.has_custom_help(color))
			{
				m_custom_help_button.setCheck(1);
				m_balloon_help_edit.setText(m_choice.get_help_balloon_text(color));
				m_right_click_text_edit.setText(m_choice.get_right_click_text(color));
			}
		}
		if (is_portrait_missing)
		{
			m_gender_box.select(0);
			m_hero_class_box.select(0);
			m_portrait_index = 0;
		}
		update_portrait();
		update_controls();
	}

	void t_choose_position_page::update_portrait()
	{
		if (m_enable_button.check() != 0 && m_human_button.check() != 0)
		{
			std::vector<i32> const& portrait_ids = get_portraits();

			if (m_portrait_index < 0)
				m_portrait_index = 0;
			else if (m_portrait_index >= static_cast<i32>(portrait_ids.size()))
				m_portrait_index = static_cast<i32>(portrait_ids.size()) - 1;

			i32 portrait_id = portrait_ids[m_portrait_index];

			m_portrait_control.setImage(editor::portrait_picture(portrait_id));
			m_portrait_spin.setRange(0, static_cast<i32>(portrait_ids.size()) - 1);
			m_portrait_spin.setPosition(m_portrait_index);
			if (m_custom_help_button.check() == 0)
			{
				std::string name;
				i32 biography_id = get_default_biography_id_from_portrait_id(portrait_id);

				if (biography_id >= 0)
					name = get_default_name(biography_id);
				// Both texts are the hero's name then, as in the dialog of the game.
				m_balloon_help_edit.setText(name);
				m_right_click_text_edit.setText(name);
			}
		}
		else
		{
			m_portrait_control.setImage({});
			m_custom_help_button.setCheck(0);
			m_balloon_help_edit.setText("");
			m_right_click_text_edit.setText("");
		}
	}

	void t_choose_position_page::init_hero_class_box()
	{
		for (t_hero_class hero_class = k_hero_class_knight; hero_class < k_hero_class_basic_count; enum_incr(hero_class))
			m_hero_class_box.setItemData(m_hero_class_box.add(get_class_name(hero_class)), hero_class);
		m_hero_class_box.select(0);
	}

	void t_choose_position_page::init_player_box()
	{
		for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
			m_player_box.setItemData(m_player_box.add(get_player_color_name(color)), color);
		m_player_box.select(0);
	}

	bool t_choose_position_page::validate(Sheet& sheet)
	{
		if (!is_open() || m_enable_button.check() == 0)
			return true;
		if (is_blank(m_text_edit.text()))
		{
			refuse(sheet, k_error_campaign_no_choice_text_str);
			m_text_edit.focus();
			return false;
		}

		i32 max_human_positions = std::atoi(m_max_human_positions_edit.text().c_str());

		if (max_human_positions < 1 || max_human_positions > k_max_players)
		{
			refuse(sheet, replace_keywords(k_error_campaign_max_human_positions_range_str, "%max", std::to_string(k_max_players)));
			m_max_human_positions_edit.focus();
			return false;
		}
		write_position();

		i32 count = 0;

		for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
		{
			if (m_choice.is_enabled(color))
			{
				count++;
				if (m_choice.get_portrait(color) < 0)
				{
					sheet.setActivePage(*this);
					// Retail bug: the page goes on showing the position that it showed, under the name of this one.
					m_player_box.select(m_player_box.itemWith(color));
					refuse(sheet, k_error_campaign_no_choice_portrait_str);
					m_portrait_spin.focus();
					return false;
				}
			}
		}
		if (count < k_minimum_choice_count)
		{
			refuse(sheet, k_error_campaign_not_enough_choices_str);
			m_player_box.focus();
			return false;
		}
		if (count < max_human_positions)
		{
			refuse(sheet, k_error_campaign_max_less_than_choices_str);
			m_player_box.focus();
			return false;
		}
		return true;
	}

	class t_campaign_properties_sheet : public Sheet
	{
	public:
		t_campaign_properties_sheet(std::string& name, std::string& description, bool& has_carryin, t_string_vector& carryin_campaigns,
		                            bool& has_carryout, t_campaign_position_choice& choice);

		void onOK() override;

	private:
		t_name_page m_name_page;
		t_cross_campaign_carryover_page m_carryover_page;
		std::unique_ptr<t_choose_position_page> m_choose_position_page; // only with the second expansion
	};

	t_campaign_properties_sheet::t_campaign_properties_sheet(std::string& name, std::string& description, bool& has_carryin,
	                                                         t_string_vector& carryin_campaigns, bool& has_carryout,
	                                                         t_campaign_position_choice& choice)
		: Sheet(k_campaign_properties_title), m_name_page(name, description),
		  m_carryover_page(has_carryin, carryin_campaigns, has_carryout)
	{
		if (get_installed_expansion() >= k_winds_of_war)
			m_choose_position_page = std::make_unique<t_choose_position_page>(choice);
		addPage(m_name_page);
		addPage(m_carryover_page);
		if (m_choose_position_page.get() != NULL)
			addPage(*m_choose_position_page);
	}

	void t_campaign_properties_sheet::onOK()
	{
		if (!m_name_page.validate(*this) || !m_carryover_page.validate(*this)
		    || (m_choose_position_page.get() != NULL && !m_choose_position_page->validate(*this)))
			return;
		Sheet::onOK();
	}
}

void editor::edit_campaign_properties(t_document& document)
{
	auto& campaign = *document.multiple();
	std::string name = campaign.get_name();
	std::string description = campaign.get_description();
	bool has_carryout = campaign.has_carryout();
	bool has_carryin = campaign.has_carryin();
	t_string_vector campaigns = campaign.get_carryin_campaigns();
	t_campaign_position_choice choice = campaign.get_choice();

	if (t_campaign_properties_sheet(name, description, has_carryin, campaigns, has_carryout, choice).run() != IDOK)
		return;

	bool name_changed = name != campaign.get_name();
	bool description_changed = description != campaign.get_description();
	bool choice_changed = choice != campaign.get_choice();
	bool carryout_changed = has_carryout != campaign.has_carryout();
	bool carryin_changed = has_carryin != campaign.has_carryin() || (has_carryin && campaigns != campaign.get_carryin_campaigns());

	if (!name_changed && !description_changed && !carryin_changed && !carryout_changed && !choice_changed)
		return;
	document.remember();
	if (name_changed)
		campaign.set_name(name, true);
	if (description_changed)
		campaign.set_description(description);
	if (carryin_changed)
	{
		if (has_carryin)
			campaign.set_carryin(campaigns);
		else
			campaign.clear_carryin();
	}
	if (carryout_changed)
	{
		if (has_carryout)
			campaign.set_carryout();
		else
			campaign.clear_carryout();
	}
	if (choice_changed)
		campaign.set_choice(choice);
}
