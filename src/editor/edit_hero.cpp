// The properties of a hero in an army, in a garrison or in a prison.
#include "precompiled.h"

#include "edit_object.h"

#include <algorithm>
#include <bitset>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "artifact_properties.h"
#include "artifact_slot.h"
#include "campaign_editor_strings.h"
#include "control_items.h"
#include "default_heroes.h"
#include "dialogs/MainWindow.h"
#include "editor_artifact.h"
#include "editor_hero.h"
#include "editor_layout.h"
#include "enum_operators.h"
#include "events.h"
#include "hero_class_properties.h"
#include "inventory.h"
#include "portrait_ids.h"
#include "replace_keywords.h"
#include "select_skill.h"
#include "skill_properties.h"
#include "spell_properties.h"

namespace
{
	using namespace dialogs;
	using namespace editor;

	// The sheet cannot be closed with OK while the name or the biography is not valid, and the
	// skills of the hero begin with those of the class.
	class t_general_page_client
	{
	public:
		virtual void disable_ok_button() = 0;
		virtual void enable_ok_button() = 0;
		virtual void on_hero_class_changed(t_hero_class old_class, t_hero_class new_class) = 0;

	protected:
		~t_general_page_client() = default;
	};

	class t_general_page : public Page
	{
	public:
		t_general_page(t_general_page_client& client, t_editor_hero& hero);

		bool is_modified() const { return m_modified; }
		void on_skills_changed(t_skill_masteries const* skills) // nullptr: those of the class
		{
			t_hero_class actual_class = ::get_hero_class(m_hero_class, skills);

			if (actual_class != m_actual_class)
			{
				m_actual_class = actual_class;
				if (m_is_initialized)
					show_actual_class();
			}
		}

	protected:
		void onInit() override;
		void onOK() override;
		void on_change_biography();
		void on_change_name();
		void on_custom_biography_clicked();
		void on_custom_portrait_clicked();
		void on_custom_name_clicked();
		void on_gender_selected();
		void on_hero_class_selected();
		bool on_portrait_step(i32 position, i32 step);

	private:
		void        init_portrait_control();
		std::string get_biography() const; // empty if the hero has that of the portrait
		std::string get_default_biography() const;
		std::string get_default_name() const;
		std::string get_name() const; // empty if the hero has that of the portrait
		i32         get_portrait_id() const // -1: any
		{
			i32 result;

			if (!m_has_custom_portrait)
				result = -1;
			else
				result = m_portrait_ids[m_portrait_index];
			return result;
		}
		void init_hero_class_box();
		void init_portrait_spin();
		void set_custom_portrait(bool custom_portrait);
		void show_actual_class();
		void show_portrait(i32 portrait_id);
		void show_unknown_portrait();
		void update_portraits();

		t_general_page_client& m_client;
		t_editor_hero&         m_hero;
		bool                   m_modified;
		bool                   m_is_initialized;
		t_hero_class           m_hero_class;
		t_hero_class           m_actual_class; // the one that the skills lead to
		t_gender               m_gender;
		bool                   m_is_random; // the class or the gender: there is no portrait then
		bool                   m_has_custom_portrait;
		bool                   m_has_custom_name;
		bool                   m_has_valid_name;
		bool                   m_has_custom_biography;
		bool                   m_has_valid_biography;
		std::vector<i32>       m_portrait_ids; // none for a random hero
		Combo&                 m_hero_class_box;
		Text&                  m_actual_class_text;
		Combo&                 m_gender_box;
		Picture&               m_portrait_control;
		Spin&                  m_portrait_spin;
		i32                    m_portrait_index;
		Button&                m_custom_portrait_button;
		Button&                m_custom_name_button;
		Edit&                  m_name_edit;
		Button&                m_custom_biography_button;
		Edit&                  m_biography_edit;
	};

	t_general_page::t_general_page(t_general_page_client& client, t_editor_hero& hero)
		: Page(IDD_HERO_PROPERTIES), m_client(client), m_hero(hero), m_modified(false), m_is_initialized(false),
		  m_hero_class(m_hero.get_class()), m_actual_class(::get_hero_class(m_hero_class, m_hero.get_skills())),
		  m_hero_class_box(get<Combo>(IDC_HERO_CLASS)), m_actual_class_text(get<Text>(IDC_ACTUAL_CLASS)),
		  m_gender_box(get<Combo>(IDC_GENDER)), m_portrait_control(get<Picture>(IDC_PORTRAIT)),
		  m_portrait_spin(get<Spin>(IDC_PORTRAIT_SPIN)), m_portrait_index(0),
		  m_custom_portrait_button(get<Button>(IDC_CUSTOM_PORTRAIT)), m_custom_name_button(get<Button>(IDC_CUSTOM_HERO_NAME)),
		  m_name_edit(get<Edit>(IDC_NAME)), m_custom_biography_button(get<Button>(IDC_CUSTOM_BIOGRAPHY)),
		  m_biography_edit(get<Edit>(IDC_BIOGRAPHY))
	{
		translate_dialog(*this);
		onChange(IDC_BIOGRAPHY, &t_general_page::on_change_biography);
		onChange(IDC_NAME, &t_general_page::on_change_name);
		onClick(IDC_CUSTOM_BIOGRAPHY, &t_general_page::on_custom_biography_clicked);
		onClick(IDC_CUSTOM_PORTRAIT, &t_general_page::on_custom_portrait_clicked);
		onClick(IDC_CUSTOM_HERO_NAME, &t_general_page::on_custom_name_clicked);
		onSelect(IDC_HERO_CLASS, &t_general_page::on_hero_class_selected);
		onSelect(IDC_GENDER, &t_general_page::on_gender_selected);
		onStep(IDC_PORTRAIT_SPIN, &t_general_page::on_portrait_step);
	}

	// A map can have a portrait that the class and gender do not offer: the map reader checks only the range of its number.
	// The original looks for it behind the end of the list. Here the list has it at the end.
	void t_general_page::onInit()
	{
		i32 portrait_id;

		m_modified = false;
		m_gender = m_hero.get_gender();
		m_is_random = m_hero_class == k_random_hero_class || m_gender == k_gender_unknown;
		portrait_id = m_hero.get_portrait_id();
		m_has_custom_portrait = portrait_id != -1;
		if (!m_is_random)
			m_portrait_ids = get_portrait_ids(m_hero_class, m_gender == k_gender_male);
		if (m_has_custom_portrait)
		{
			auto const place = std::find(m_portrait_ids.begin(), m_portrait_ids.end(), portrait_id);

			m_portrait_index = i32(place - m_portrait_ids.begin());
			if (place == m_portrait_ids.end())
				m_portrait_ids.push_back(portrait_id);
		}
		m_has_custom_name = !m_hero.get_name().empty();
		m_has_valid_name = true;
		m_has_custom_biography = !m_hero.get_biography().empty();
		m_has_valid_biography = true;
		init_hero_class_box();
		insert_item(m_gender_box, k_random_str, k_gender_unknown);
		insert_item(m_gender_box, k_male_str, k_gender_male);
		insert_item(m_gender_box, k_female_str, k_gender_female);
		select_item(m_gender_box, m_gender);
		m_custom_name_button.setCheck(m_has_custom_name);
		if (m_has_custom_name)
			m_name_edit.setText(m_hero.get_name());
		else
			m_name_edit.setReadOnly(true);
		m_custom_biography_button.setCheck(m_has_custom_biography);
		if (m_has_custom_biography)
			m_biography_edit.setText(m_hero.get_biography());
		else
			m_biography_edit.setReadOnly(true);
		init_portrait_control();
		m_is_initialized = true;
	}

	void t_general_page::onOK()
	{
		i32         portrait_id = get_portrait_id();
		std::string name = get_name();
		std::string biography = get_biography();

		m_modified = m_modified || m_hero_class != m_hero.get_class() || m_gender != m_hero.get_gender()
		            || portrait_id != m_hero.get_portrait_id() || name != m_hero.get_name()
		            || biography != m_hero.get_biography();
		m_hero.set_class(m_hero_class);
		m_hero.set_gender(m_gender);
		m_hero.set_portrait_id(portrait_id);
		m_hero.set_name(name);
		m_hero.set_biography(biography);
	}

	void t_general_page::show_unknown_portrait()
	{
		m_portrait_control.setImage(portrait_picture(-1));
		if (!m_has_custom_name)
			m_name_edit.setText(k_unknown_str);
		if (!m_has_custom_biography)
			m_biography_edit.setText(k_unknown_str);
	}

	std::string t_general_page::get_default_biography() const
	{
		i32 portrait_id = get_portrait_id();

		if (portrait_id == -1)
			return k_unknown_str;
		return ::get_default_biography(get_default_biography_id_from_portrait_id(portrait_id));
	}

	std::string t_general_page::get_default_name() const
	{
		i32 portrait_id = get_portrait_id();

		if (portrait_id == -1)
			return k_unknown_str;
		return ::get_default_name(get_default_biography_id_from_portrait_id(portrait_id));
	}

	void t_general_page::on_change_biography()
	{
		if (m_biography_edit.isReadOnly())
			return;

		if (is_valid_hero_biography(m_biography_edit.text()))
		{
			if (!m_has_valid_biography)
			{
				m_client.enable_ok_button();
				m_has_valid_biography = true;
			}
		}
		else if (m_has_valid_biography)
		{
			m_client.disable_ok_button();
			m_has_valid_biography = false;
		}
	}

	void t_general_page::on_change_name()
	{
		if (m_name_edit.isReadOnly())
			return;

		if (is_valid_hero_name(m_name_edit.text()))
		{
			if (!m_has_valid_name)
			{
				m_client.enable_ok_button();
				m_has_valid_name = true;
			}
		}
		else if (m_has_valid_name)
		{
			m_client.disable_ok_button();
			m_has_valid_name = false;
		}
	}

	void t_general_page::on_custom_biography_clicked()
	{
		m_has_custom_biography = !m_has_custom_biography;
		m_custom_biography_button.setCheck(m_has_custom_biography);
		if (m_has_custom_biography)
		{
			m_client.disable_ok_button();
			m_biography_edit.setText("");
			m_biography_edit.setReadOnly(false);
			m_has_valid_biography = false;
			m_biography_edit.focus();
		}
		else
		{
			m_biography_edit.setReadOnly(true);
			m_biography_edit.setText(get_default_biography());
			if (!m_has_valid_biography)
				m_client.enable_ok_button();
		}
	}

	void t_general_page::on_custom_portrait_clicked()
	{
		set_custom_portrait(!m_has_custom_portrait);
	}

	void t_general_page::set_custom_portrait(bool custom_portrait)
	{
		m_has_custom_portrait = custom_portrait;
		m_custom_portrait_button.setCheck(m_has_custom_portrait);
		if (m_has_custom_portrait)
		{
			show_portrait(m_portrait_ids[0]);
			m_portrait_spin.enable();
			init_portrait_spin();
		}
		else
		{
			show_unknown_portrait();
			m_portrait_spin.enable(false);
		}
	}

	void t_general_page::init_portrait_spin()
	{
		m_portrait_spin.setRange(0, i32(m_portrait_ids.size()) - 1);
		m_portrait_spin.setPosition(0);
		m_portrait_index = 0;
	}

	void t_general_page::on_custom_name_clicked()
	{
		m_has_custom_name = !m_has_custom_name;
		m_custom_name_button.setCheck(m_has_custom_name);
		if (m_has_custom_name)
		{
			m_client.disable_ok_button();
			m_name_edit.setText("");
			m_name_edit.setReadOnly(false);
			m_has_valid_name = false;
			m_name_edit.focus();
		}
		else
		{
			m_name_edit.setReadOnly(true);
			m_name_edit.setText(get_default_name());
			if (!m_has_valid_name)
				m_client.enable_ok_button();
		}
	}

	// After a choice of another class or gender.
	void t_general_page::update_portraits()
	{
		bool is_random = m_hero_class == k_random_hero_class || m_gender == k_gender_unknown;

		if (is_random != m_is_random)
		{
			if (is_random)
			{
				if (m_has_custom_portrait)
					set_custom_portrait(false);
				m_portrait_ids.clear();
				m_custom_portrait_button.enable(false);
			}
			else
			{
				m_portrait_ids = get_portrait_ids(m_hero_class, m_gender == k_gender_male);
				m_custom_portrait_button.enable();
			}
			m_is_random = is_random;
		}
		else if (!m_is_random)
		{
			m_portrait_ids = get_portrait_ids(m_hero_class, m_gender == k_gender_male);
			if (m_has_custom_portrait)
			{
				show_portrait(m_portrait_ids[0]);
				init_portrait_spin();
			}
		}
	}

	void t_general_page::on_gender_selected()
	{
		t_gender old_gender = m_gender;

		m_gender = static_cast<t_gender>(m_gender_box.itemData(m_gender_box.selected()));
		if (m_gender != old_gender)
			update_portraits();
	}

	void t_general_page::on_hero_class_selected()
	{
		t_hero_class old_class = m_hero_class;

		m_hero_class = static_cast<t_hero_class>(m_hero_class_box.itemData(m_hero_class_box.selected()));
		if (m_hero_class != old_class)
		{
			update_portraits();
			m_actual_class = m_hero_class;
			show_actual_class();
			m_client.on_hero_class_changed(old_class, m_hero_class);
		}
	}

	bool t_general_page::on_portrait_step(i32 position, i32 step)
	{
		m_portrait_spin.setPosition(position + step);
		m_portrait_index = m_portrait_spin.position();
		show_portrait(m_portrait_ids[m_portrait_index]);
		return false;
	}

	std::string t_general_page::get_biography() const
	{
		if (!m_has_custom_biography)
			return std::string();
		return m_biography_edit.text();
	}

	std::string t_general_page::get_name() const
	{
		if (!m_has_custom_name)
			return std::string();
		return m_name_edit.text();
	}

	void t_general_page::show_portrait(i32 portrait_id)
	{
		m_portrait_control.setImage(portrait_picture(portrait_id));

		i32 biography_id = get_default_biography_id_from_portrait_id(portrait_id);

		if (!m_has_custom_name)
			m_name_edit.setText(::get_default_name(biography_id));
		if (!m_has_custom_biography)
			m_biography_edit.setText(::get_default_biography(biography_id));
	}

	void t_general_page::init_hero_class_box()
	{
		insert_item(m_hero_class_box, k_random_str, k_random_hero_class);
		for (t_hero_class hero_class = k_hero_class_knight; hero_class < k_hero_class_basic_count; enum_incr(hero_class))
			insert_item(m_hero_class_box, get_class_name(hero_class), hero_class);
		select_item(m_hero_class_box, m_hero_class);
		show_actual_class();
	}

	void t_general_page::init_portrait_control()
	{
		// The portraits always change one by one.
		m_portrait_spin.setLongestStep(1);
		m_custom_portrait_button.enable(!m_is_random);
		m_custom_portrait_button.setCheck(m_has_custom_portrait);
		m_portrait_spin.enable(m_has_custom_portrait);
		if (m_has_custom_portrait)
		{
			show_portrait(m_portrait_ids[m_portrait_index]);
			m_portrait_spin.setRange(0, i32(m_portrait_ids.size()) - 1);
			m_portrait_spin.setPosition(m_portrait_index);
		}
		else
			show_unknown_portrait();
	}

	void t_general_page::show_actual_class()
	{
		if (m_actual_class != k_random_hero_class)
			m_actual_class_text.setText(get_class_name(m_actual_class));
		else
			m_actual_class_text.setText(k_unknown_str);
	}

	std::string get_slot_text(t_artifact_slot slot, t_editor_artifact const* artifact) // nullptr for an empty slot
	{
		std::string result = get_artifact_slot_name(slot);

		result += '\t';
		if (artifact)
			result += artifact->get_name();
		else
			result += k_empty_slot_str;
		return result;
	}

	// The artifacts that the hero wears, and those in the backpack.
	class t_artifacts_page : public Page
	{
	public:
		explicit t_artifacts_page(t_editor_hero& hero);

		bool is_modified() const { return m_modified; }

	protected:
		void onInit() override;
		void onOK() override;
		void on_double_clicked();
		void on_new_edit_clicked();
		void on_remove_clicked();
		void on_remove_all_clicked();
		void on_selection_changed();
		bool on_key(KeyPress press);

	private:
		void            edit_artifact();
		t_artifact_slot get_selected_slot() const { return static_cast<t_artifact_slot>(m_slot_list.itemData(m_slot_list.selected())); }
		bool            have_artifacts_changed() const;
		bool            has_artifacts() const;
		bool            is_left_hand_blocked() const // by a weapon for both hands
		{
			return m_artifacts[k_artifact_slot_right_hand]
			       && get_slot(m_artifacts[k_artifact_slot_right_hand]->get_type()) == k_artifact_slot_both_hands;
		}
		void new_artifact();
		void read_button_texts();
		void create_backpack_dialog();
		void fill_slot_list();
		void update_slot(t_artifact_slot slot);
		void write_artifacts();

		t_editor_hero&                     m_hero;
		bool                               m_modified;
		std::unique_ptr<t_editor_artifact> m_artifacts[k_artifact_slot_hero_count];
		std::string                        m_new_text; // the two texts of the one button
		std::string                        m_edit_text;
		List&                              m_slot_list;
		Button&                            m_new_edit_button;
		Button&                            m_remove_button;
		Button&                            m_remove_all_button;
		t_backpack                         m_backpack_dialog;
	};

	t_artifacts_page::t_artifacts_page(t_editor_hero& hero)
		: Page(IDD_HERO_ARTIFACTS), m_hero(hero), m_modified(false), m_slot_list(get<List>(IDC_EQUIPPED_ARTIFACTS)),
		  m_new_edit_button(get<Button>(IDC_NEW_EDIT_BUTTON)), m_remove_button(get<Button>(IDC_REMOVE_BUTTON)),
		  m_remove_all_button(get<Button>(IDC_REMOVE_ALL_BUTTON)), m_backpack_dialog(hero.get_artifacts(), IDD_HERO_BACKPACK)
	{
		translate_dialog(*this);
		onDoubleClick(IDC_EQUIPPED_ARTIFACTS, &t_artifacts_page::on_double_clicked);
		onClick(IDC_NEW_EDIT_BUTTON, &t_artifacts_page::on_new_edit_clicked);
		onClick(IDC_REMOVE_BUTTON, &t_artifacts_page::on_remove_clicked);
		onClick(IDC_REMOVE_ALL_BUTTON, &t_artifacts_page::on_remove_all_clicked);
		onSelect(IDC_EQUIPPED_ARTIFACTS, &t_artifacts_page::on_selection_changed);
		onKey(IDC_EQUIPPED_ARTIFACTS, &t_artifacts_page::on_key);
	}

	// The dialog's text of the button is two texts, one on each line.
	void t_artifacts_page::read_button_texts()
	{
		std::string text = m_new_edit_button.text();
		size_t      separator = text.find('\n');

		m_new_text = text.substr(0, separator);
		text.erase(0, separator + 1);
		m_edit_text.swap(text);
	}

	bool t_artifacts_page::has_artifacts() const
	{
		for (t_artifact_slot slot = k_artifact_slot_bow; slot < k_artifact_slot_hero_count; enum_incr(slot))
		{
			if (m_artifacts[slot])
				return true;
		}
		return false;
	}

	void t_artifacts_page::onInit()
	{
		m_modified = false;
		for (t_artifact_slot slot = k_artifact_slot_bow; slot < k_artifact_slot_hero_count; enum_incr(slot))
		{
			t_editor_artifact const* artifact = m_hero.get_artifact(slot);

			if (artifact)
				m_artifacts[slot] = artifact->clone();
			else
				m_artifacts[slot].reset();
		}
		read_button_texts();
		fill_slot_list();
		m_new_edit_button.setText(m_new_text);
		m_new_edit_button.enable(false);
		m_remove_button.enable(false);
		m_remove_all_button.enable(has_artifacts());
		create_backpack_dialog();
	}

	void t_artifacts_page::create_backpack_dialog()
	{
		place_panel(*this, IDC_PANE, m_backpack_dialog);
	}

	void t_artifacts_page::fill_slot_list()
	{
		i32 artifact_tab_stop = 70;

		m_slot_list.setTabStops({ artifact_tab_stop });
		for (t_artifact_slot slot = k_artifact_slot_bow; slot < k_artifact_slot_hero_count; enum_incr(slot))
			insert_item(m_slot_list, get_slot_text(slot, m_artifacts[slot].get()), slot);
	}

	bool t_artifacts_page::have_artifacts_changed() const
	{
		for (t_artifact_slot slot = k_artifact_slot_bow; slot < k_artifact_slot_hero_count; enum_incr(slot))
		{
			t_editor_artifact const* old_artifact = m_hero.get_artifact(slot);
			t_editor_artifact const* artifact = m_artifacts[slot].get();

			if ((artifact != nullptr) != (old_artifact != nullptr))
				return true;
			if (artifact && !(*artifact == *old_artifact))
				return true;
		}
		return false;
	}

	void t_artifacts_page::onOK()
	{
		bool backpack_changed = m_backpack_dialog.is_modified();

		if (backpack_changed)
			m_hero.set_artifacts(m_backpack_dialog.artifacts());

		bool artifacts_changed = have_artifacts_changed();

		m_modified = m_modified || artifacts_changed || backpack_changed;
		if (artifacts_changed)
			write_artifacts();
	}

	void t_artifacts_page::on_double_clicked()
	{
		i32 index = m_slot_list.selected();

		if (index == -1)
			return;
		if (m_slot_list.itemData(index) == k_artifact_slot_left_hand && is_left_hand_blocked())
			return;
		on_new_edit_clicked();
	}

	void t_artifacts_page::edit_artifact()
	{
		t_artifact_slot                     slot = get_selected_slot();
		std::unique_ptr<t_editor_artifact>& old_artifact = m_artifacts[slot];
		bool one_handed_only = slot == k_artifact_slot_right_hand && m_artifacts[k_artifact_slot_left_hand];
		std::unique_ptr<t_editor_artifact> artifact(choose_artifact(slot, one_handed_only, old_artifact->get_type()));

		if (artifact && !(*old_artifact == *artifact))
		{
			old_artifact.swap(artifact);
			update_slot(slot);
		}
	}

	void t_artifacts_page::new_artifact()
	{
		t_artifact_slot                     slot = get_selected_slot();
		std::unique_ptr<t_editor_artifact>& artifact = m_artifacts[slot];
		bool one_handed_only = slot == k_artifact_slot_right_hand && m_artifacts[k_artifact_slot_left_hand];

		artifact = choose_artifact(slot, one_handed_only, k_artifact_none);
		if (artifact)
		{
			update_slot(slot);
			m_new_edit_button.setText(m_edit_text);
			m_remove_button.enable();
			m_remove_all_button.enable();
		}
	}

	void t_artifacts_page::on_new_edit_clicked()
	{
		if (m_artifacts[get_selected_slot()])
			edit_artifact();
		else
			new_artifact();
	}

	void t_artifacts_page::on_remove_clicked()
	{
		t_artifact_slot slot = get_selected_slot();

		m_artifacts[slot].reset();
		update_slot(slot);
		m_new_edit_button.setText(m_new_text);
		m_remove_button.enable(false);
		m_remove_all_button.enable(has_artifacts());
	}

	void t_artifacts_page::on_remove_all_clicked()
	{
		for (t_artifact_slot slot = k_artifact_slot_bow; slot < k_artifact_slot_hero_count; enum_incr(slot))
		{
			if (m_artifacts[slot])
				m_artifacts[slot].reset();
			update_slot(slot);
		}
		m_new_edit_button.setText(m_new_text);
		m_remove_button.enable(false);
		m_remove_all_button.enable(false);
	}

	void t_artifacts_page::on_selection_changed()
	{
		i32 index = m_slot_list.selected();

		if (index != -1)
		{
			t_artifact_slot slot = static_cast<t_artifact_slot>(m_slot_list.itemData(index));

			m_new_edit_button.enable();
			if (m_artifacts[slot])
			{
				m_new_edit_button.setText(m_edit_text);
				m_remove_button.enable();
			}
			else
			{
				m_new_edit_button.setText(m_new_text);
				m_new_edit_button.enable(slot != k_artifact_slot_left_hand || !is_left_hand_blocked());
				m_remove_button.enable(false);
			}
		}
		else
		{
			m_new_edit_button.setText(m_new_text);
			m_new_edit_button.enable(false);
			m_remove_button.enable(false);
		}
	}

	bool t_artifacts_page::on_key(KeyPress press)
	{
		if (press.key == Key::Delete && m_slot_list.selected() != -1 && m_artifacts[get_selected_slot()])
		{
			on_remove_clicked();
			return true;
		}
		return false;
	}

	void t_artifacts_page::write_artifacts()
	{
		for (t_artifact_slot slot = k_artifact_slot_bow; slot < k_artifact_slot_hero_count; enum_incr(slot))
		{
			if (m_artifacts[slot])
				m_hero.set_artifact(std::move(m_artifacts[slot]), slot);
			else
				m_hero.remove_artifact(slot);
		}
	}

	void t_artifacts_page::update_slot(t_artifact_slot slot)
	{
		i32  index = find_item(m_slot_list, slot);
		bool is_selected = index == m_slot_list.selected();

		m_slot_list.removeItem(index);
		index = m_slot_list.insert(index, get_slot_text(slot, m_artifacts[slot].get()));
		m_slot_list.setItemData(index, slot);
		if (is_selected)
			m_slot_list.select(index);
	}

	// The class of the hero follows from the skills.
	class t_skills_page_client
	{
	public:
		virtual void on_skills_changed(t_skill_masteries const* skills) = 0; // nullptr: those of the class

	protected:
		~t_skills_page_client() = default;
	};

	// The skills in which a hero of the class starts; none for a random hero.
	void init_masteries(t_skill_masteries& masteries, t_hero_class hero_class)
	{
		std::fill(masteries.begin(), masteries.end(), k_mastery_none);
		if (hero_class != k_random_hero_class)
		{
			for (t_skill const& skill : get_starting_skills(hero_class))
				masteries[skill.type] = skill.mastery;
		}
	}

	class t_skills_page : public Page
	{
	public:
		t_skills_page(t_skills_page_client& client, t_editor_hero& hero);

		bool is_modified() const { return m_modified; }
		// Retail bug: the level that the skills are worth stays in its field until a skill changes. And if the player never
		// opens this page, a hero with custom skills keeps those of the old class.
		void set_hero_class(t_hero_class hero_class)
		{
			m_hero_class = hero_class;
			if (hero_class == k_random_hero_class)
				m_has_custom_skills = false;
			init_masteries(m_masteries, m_hero_class);
			if (m_is_initialized)
			{
				if (m_hero_class == k_random_hero_class)
				{
					m_custom_skills_button.setCheck(false);
					m_custom_skills_button.enable(false);
				}
				else
					m_custom_skills_button.enable();
				init_custom_skills_button();
				update_skill_list();
				update_buttons();
			}
		}

	protected:
		void onInit() override;
		void onOK() override;
		void on_custom_level_clicked();
		void on_custom_skills_clicked();
		void on_double_clicked();
		void on_edit_clicked();
		void on_level_edited();
		void on_new_clicked();
		void on_remove_clicked();
		void on_remove_all_clicked();
		void on_selection_changed();
		bool on_key(KeyPress press);

	private:
		typedef std::bitset<k_skill_type_count> t_skill_set;

		bool can_add_skill() const;
		bool can_have(t_skill_type skill, t_skill_mastery mastery) const; // the skills that it needs are there
		bool can_remove(t_skill_type skill) const;
		bool can_remove_any() const;
		void enable_level_controls(bool enable)
		{
			m_level_edit.enable(enable);
			m_level_spin.enable(enable);
		}
		void            update_skill_list();
		t_skill_set     get_allowed_skills() const;
		i32             get_default_level() const;
		t_skill_mastery get_starting_mastery(t_skill_type skill) const;
		i32             get_primary_skill_count() const;
		t_skill_type    get_selected_skill() const;
		bool            have_skills_changed() const;
		void            init_custom_skills_button();
		void            lower_skill(t_skill_type skill, t_skill_mastery mastery); // and those that need it
		void            on_skills_changed();
		void            raise_skill(t_skill_type skill, t_skill_mastery mastery); // and those that it needs
		void            select_skill(t_skill_type skill);
		void            set_selected_mastery(t_skill_mastery mastery);
		void            show_mastery_menu();
		void            update_buttons();
		void            set_mastery(t_skill_type skill, t_skill_mastery mastery);
		void            update_level();
		void            write_skills();

		t_skills_page_client& m_client;
		t_editor_hero&        m_hero;
		bool                  m_modified;
		bool                  m_is_initialized;
		t_hero_class          m_hero_class;
		bool                  m_has_custom_skills;
		t_skill_masteries     m_masteries;
		bool                  m_has_custom_level;
		Edit&                 m_level_edit;
		Spin&                 m_level_spin;
		Button&               m_custom_level_button;
		Button&               m_custom_skills_button;
		List&                 m_skill_list;
		Button&               m_new_button;
		Button&               m_edit_button;
		Button&               m_remove_button;
		Button&               m_remove_all_button;
	};

	t_skill_type t_skills_page::get_selected_skill() const
	{
		i32 index = m_skill_list.selected();

		if (index == -1)
			return k_skill_none;
		return static_cast<t_skill_type>(m_skill_list.itemData(index));
	}

	void t_skills_page::update_level()
	{
		if (!m_has_custom_level)
			set_window_int(m_level_edit, get_default_level());
	}

	void t_skills_page::on_skills_changed()
	{
		update_skill_list();
		update_level();
		m_client.on_skills_changed(m_has_custom_skills ? &m_masteries : nullptr);
	}

	void t_skills_page::select_skill(t_skill_type skill)
	{
		i32 index = find_item(m_skill_list, skill);

		if (index != -1)
			m_skill_list.select(index);
	}

	void t_skills_page::set_selected_mastery(t_skill_mastery mastery)
	{
		t_skill_type skill = get_selected_skill();

		if (m_masteries[skill] != mastery)
			set_mastery(skill, mastery);
	}

	void t_skills_page::set_mastery(t_skill_type skill, t_skill_mastery mastery)
	{
		if (m_masteries[skill] < mastery)
			raise_skill(skill, mastery);
		else
			lower_skill(skill, mastery);
		on_skills_changed();
		select_skill(skill);
		update_buttons();
	}

	t_skills_page::t_skills_page(t_skills_page_client& client, t_editor_hero& hero)
		: Page(IDD_HERO_SKILLS), m_client(client), m_hero(hero), m_modified(false), m_is_initialized(false),
		  m_hero_class(hero.get_class()), m_has_custom_level(false), m_level_edit(get<Edit>(IDC_EXP_LEVEL)),
		  m_level_spin(get<Spin>(IDC_EXP_LEVEL_SPIN)), m_custom_level_button(get<Button>(IDC_CUSTOM_EXP_LEVEL)),
		  m_custom_skills_button(get<Button>(IDC_CUSTOM_HERO_SKILLS)), m_skill_list(get<List>(IDC_HERO_SKILLS)),
		  m_new_button(get<Button>(IDC_NEW_BUTTON)), m_edit_button(get<Button>(IDC_EDIT_BUTTON)),
		  m_remove_button(get<Button>(IDC_REMOVE_BUTTON)), m_remove_all_button(get<Button>(IDC_REMOVE_ALL_BUTTON))
	{
		translate_dialog(*this);
		onClick(IDC_CUSTOM_EXP_LEVEL, &t_skills_page::on_custom_level_clicked);
		onClick(IDC_CUSTOM_HERO_SKILLS, &t_skills_page::on_custom_skills_clicked);
		onDoubleClick(IDC_HERO_SKILLS, &t_skills_page::on_double_clicked);
		onClick(IDC_EDIT_BUTTON, &t_skills_page::on_edit_clicked);
		onFocusLost(IDC_EXP_LEVEL, &t_skills_page::on_level_edited);
		onClick(IDC_NEW_BUTTON, &t_skills_page::on_new_clicked);
		onClick(IDC_REMOVE_BUTTON, &t_skills_page::on_remove_clicked);
		onClick(IDC_REMOVE_ALL_BUTTON, &t_skills_page::on_remove_all_clicked);
		onSelect(IDC_HERO_SKILLS, &t_skills_page::on_selection_changed);
		onKey(IDC_HERO_SKILLS, &t_skills_page::on_key);

		t_skill_masteries const* skills = m_hero.get_skills();

		if (skills)
		{
			m_has_custom_skills = true;
			m_masteries = *skills;
		}
		else
		{
			m_has_custom_skills = false;
			init_masteries(m_masteries, m_hero_class);
		}
	}

	void t_skills_page::onInit()
	{
		m_modified = false;
		m_has_custom_level = m_hero.get_level() != 0;
		m_level_edit.setLimit(2);
		m_level_spin.setRange(1, k_maximum_hero_level);
		if (m_has_custom_level)
		{
			set_window_int(m_level_edit, m_hero.get_level());
			m_custom_level_button.setCheck(true);
		}
		else
		{
			enable_level_controls(false);
			set_window_int(m_level_edit, get_default_level());
		}
		init_custom_skills_button();
		update_skill_list();
		update_buttons();
		m_is_initialized = true;
	}

	void t_skills_page::init_custom_skills_button()
	{
		m_custom_skills_button.setCheck(m_has_custom_skills);
		m_custom_skills_button.enable(m_hero_class != k_random_hero_class);
	}

	i32 limit(i32 value, i32 minimum, i32 maximum)
	{
		if (value < minimum)
			return minimum;
		if (value > maximum)
			return maximum;
		return value;
	}

	bool t_skills_page::have_skills_changed() const
	{
		t_skill_masteries const* skills = m_hero.get_skills();

		if (m_has_custom_skills)
			return !skills || *skills != m_masteries;
		return skills != nullptr;
	}

	void t_skills_page::onOK()
	{
		bool skills_changed = have_skills_changed();
		i32  level = m_has_custom_level ? limit(get_window_int(m_level_edit), 1, k_maximum_hero_level) : 0;

		m_modified = m_modified || skills_changed || level != m_hero.get_level();
		if (skills_changed)
			write_skills();
		m_hero.set_level(level);
	}

	i32 t_skills_page::get_primary_skill_count() const
	{
		i32 result = 0;

		for (t_skill_type primary = k_skill_tactics; primary < k_primary_skill_count; enum_incr(primary))
		{
			if (m_masteries[primary] != k_mastery_none)
				result++;
		}
		return result;
	}

	t_skills_page::t_skill_set t_skills_page::get_allowed_skills() const
	{
		t_skill_set result;

		if (get_primary_skill_count() >= k_primary_skill_limit)
		{
			for (t_skill_type primary = k_skill_tactics; primary < k_primary_skill_count; enum_incr(primary))
			{
				if (m_masteries[primary] == k_mastery_none)
					continue;
				for (t_skill_type secondary = k_skill_offense; secondary < k_skill_type_count; enum_incr(secondary))
				{
					if (get_primary_skill(secondary) == primary && m_masteries[secondary] == k_mastery_none)
						result.set(secondary);
				}
			}
		}
		else
		{
			for (t_skill_type skill = k_skill_tactics; skill < k_skill_type_count; enum_incr(skill))
			{
				if (m_masteries[skill] == k_mastery_none)
					result.set(skill);
			}
		}
		return result;
	}

	// A map can have a hero of no class with skills (set_hero_class). The original looks in front of its table of classes then,
	// here and in get_starting_mastery.
	i32 t_skills_page::get_default_level() const
	{
		if (m_has_custom_skills && m_hero_class != k_random_hero_class)
			return compute_default_experience_level(m_hero_class, get_skills(m_masteries));
		return 1;
	}

	void t_skills_page::lower_skill(t_skill_type skill, t_skill_mastery mastery)
	{
		m_masteries[skill] = mastery;
		for (t_skill_type other_skill = k_skill_tactics; other_skill < k_skill_type_count; enum_incr(other_skill))
		{
			if (other_skill == skill)
				continue;

			t_skill_mastery other_mastery = m_masteries[other_skill];

			if (can_have(other_skill, other_mastery))
				continue;
			do
				enum_decr(other_mastery);
			while (!can_have(other_skill, other_mastery));
			lower_skill(other_skill, other_mastery);
		}
	}

	void t_skills_page::on_custom_level_clicked()
	{
		m_has_custom_level = !m_has_custom_level;
		m_custom_level_button.setCheck(m_has_custom_level);
		enable_level_controls(m_has_custom_level);
		if (m_has_custom_level)
			m_level_edit.focus();
		else
			set_window_int(m_level_edit, get_default_level());
	}

	void t_skills_page::on_custom_skills_clicked()
	{
		m_has_custom_skills = !m_has_custom_skills;
		m_custom_skills_button.setCheck(m_has_custom_skills);
		m_skill_list.enable(m_has_custom_skills);
		if (!m_has_custom_skills)
			init_masteries(m_masteries, m_hero_class);
		on_skills_changed();
		update_buttons();
	}

	void t_skills_page::on_double_clicked()
	{
		if (get_selected_skill() == k_skill_none)
			return;
		show_mastery_menu();
	}

	void t_skills_page::on_edit_clicked()
	{
		show_mastery_menu();
	}

	void t_skills_page::on_level_edited()
	{
		limit_window_int(m_level_edit, 1, k_maximum_hero_level);
	}

	void t_skills_page::on_new_clicked()
	{
		t_skill skill;

		if (!editor::select_skill(skill, get_allowed_skills()))
			return;
		raise_skill(skill.type, skill.mastery);
		on_skills_changed();
		select_skill(skill.type);
		update_buttons();
	}

	void t_skills_page::on_remove_clicked()
	{
		if (get_selected_skill() == k_skill_none) // see update_buttons
			return;
		lower_skill(get_selected_skill(), k_mastery_none);
		on_skills_changed();
		update_buttons();
	}

	void t_skills_page::on_remove_all_clicked()
	{
		t_skill_type skill = get_selected_skill();

		init_masteries(m_masteries, m_hero_class);
		on_skills_changed();
		if (skill != k_skill_none)
			select_skill(skill);
		update_buttons();
	}

	void t_skills_page::on_selection_changed()
	{
		update_buttons();
	}

	t_skill_mastery t_skills_page::get_starting_mastery(t_skill_type skill) const
	{
		if (m_hero_class == k_random_hero_class)
			return k_mastery_none;
		for (t_skill const& starting_skill : get_starting_skills(m_hero_class))
		{
			if (starting_skill.type == skill)
				return starting_skill.mastery;
		}
		return k_mastery_none;
	}

	// The skills of the class stay.
	bool t_skills_page::can_remove(t_skill_type skill) const
	{
		return m_masteries[skill] != k_mastery_none && get_starting_mastery(skill) == k_mastery_none;
	}

	bool t_skills_page::on_key(KeyPress press)
	{
		if (press.key == Key::Delete)
		{
			i32 index = m_skill_list.selected();

			if (index != -1 && can_remove(static_cast<t_skill_type>(m_skill_list.itemData(index))))
			{
				on_remove_clicked();
				return true;
			}
		}
		return false;
	}

	// The class gives a hero some skills, which cannot be lower than they are then.
	void t_skills_page::show_mastery_menu()
	{
		static t_external_string const* k_names[k_skill_mastery_count] = {
			&k_edit_hero_mastery_menu_basic_str,
			&k_edit_hero_mastery_menu_advanced_str,
			&k_edit_hero_mastery_menu_expert_str,
			&k_edit_hero_mastery_menu_master_str,
			&k_edit_hero_mastery_menu_grandmaster_str,
		};
		static i32 const k_commands[k_skill_mastery_count] = {
			ID_MASTERY_BASIC, ID_MASTERY_ADVANCED, ID_MASTERY_EXPERT, ID_MASTERY_MASTER, ID_MASTERY_GRANDMASTER,
		};
		t_skill_type skill = get_selected_skill();

		if (skill == k_skill_none) // see update_buttons
			return;

		Menu            menu(Rows<MenuItemTemplate>{});
		t_skill_mastery first = get_starting_mastery(skill);

		if (first < k_mastery_basic)
			first = k_mastery_basic;
		for (t_skill_mastery mastery = first; mastery < k_skill_mastery_count; enum_incr(mastery))
		{
			MenuItem& item = menu.items().emplace_back();

			item.command = k_commands[mastery];
			item.text = *k_names[mastery];
			item.checked = mastery == m_masteries[skill];
		}
		switch (runContextMenu(menu))
		{
		case ID_MASTERY_BASIC: set_selected_mastery(k_mastery_basic); break;
		case ID_MASTERY_ADVANCED: set_selected_mastery(k_mastery_advanced); break;
		case ID_MASTERY_EXPERT: set_selected_mastery(k_mastery_expert); break;
		case ID_MASTERY_MASTER: set_selected_mastery(k_mastery_master); break;
		case ID_MASTERY_GRANDMASTER: set_selected_mastery(k_mastery_grandmaster); break;
		}
	}

	bool t_skills_page::can_have(t_skill_type skill, t_skill_mastery mastery) const
	{
		if (mastery == k_mastery_none)
			return true;
		for (t_skill const& requirement : get_requirements(t_skill(skill, mastery)))
		{
			if (m_masteries[requirement.type] < requirement.mastery || !can_have(requirement.type, requirement.mastery))
				return false;
		}
		return true;
	}

	void t_skills_page::write_skills()
	{
		std::unique_ptr<t_skill_masteries> skills;

		if (m_has_custom_skills)
			skills = std::make_unique<t_skill_masteries>(m_masteries);
		m_hero.set_skills(std::move(skills));
	}

	bool t_skills_page::can_add_skill() const
	{
		if (get_primary_skill_count() < k_primary_skill_limit)
			return true;
		for (t_skill_type primary = k_skill_tactics; primary < k_primary_skill_count; enum_incr(primary))
		{
			if (m_masteries[primary] == k_mastery_none)
				continue;
			for (t_skill_type secondary = k_skill_offense; secondary < k_skill_type_count; enum_incr(secondary))
			{
				if (get_primary_skill(secondary) == primary && m_masteries[secondary] == k_mastery_none)
					return true;
			}
		}
		return false;
	}

	bool t_skills_page::can_remove_any() const
	{
		for (t_skill_type skill = k_skill_tactics; skill < k_skill_type_count; enum_incr(skill))
		{
			if (can_remove(skill))
				return true;
		}
		return false;
	}

	// Retail bug: the buttons for the selected skill stay as they are if there is none. The original reads and writes in front of
	// its table of skills if they are pressed then. Here they do nothing.
	void t_skills_page::update_buttons()
	{
		if (m_has_custom_skills)
		{
			m_new_button.enable(can_add_skill());
			m_remove_all_button.enable(can_remove_any());

			i32 index = m_skill_list.selected();

			if (index != -1)
			{
				m_edit_button.enable();
				m_remove_button.enable(can_remove(static_cast<t_skill_type>(m_skill_list.itemData(index))));
			}
		}
		else
		{
			m_new_button.enable(false);
			m_edit_button.enable(false);
			m_remove_button.enable(false);
			m_remove_all_button.enable(false);
		}
	}

	// Every primary skill has its secondary skills below it.
	void t_skills_page::update_skill_list()
	{
		m_skill_list.clear();
		if (m_hero_class == k_random_hero_class)
		{
			insert_item(m_skill_list, k_unknown_str, k_skill_none);
			m_skill_list.enable(false);
		}
		for (t_skill_type primary = k_skill_tactics; primary < k_primary_skill_count; enum_incr(primary))
		{
			t_skill_mastery mastery = m_masteries[primary];

			if (mastery == k_mastery_none)
				continue;
			insert_item(m_skill_list, ::get_name(t_skill(primary, mastery)), primary);
			for (t_skill_type secondary = k_skill_offense; secondary < k_skill_type_count; enum_incr(secondary))
			{
				if (get_primary_skill(secondary) != primary || m_masteries[secondary] == k_mastery_none)
					continue;
				insert_item(m_skill_list, "    " + ::get_name(t_skill(secondary, m_masteries[secondary])), secondary);
			}
		}
		m_skill_list.enable(m_has_custom_skills);
	}

	void t_skills_page::raise_skill(t_skill_type skill, t_skill_mastery mastery)
	{
		for (t_skill const& requirement : get_requirements(t_skill(skill, mastery)))
		{
			if (m_masteries[requirement.type] < requirement.mastery)
				raise_skill(requirement.type, requirement.mastery);
		}
		m_masteries[skill] = mastery;
	}

	class t_spells_page : public Page
	{
	public:
		explicit t_spells_page(t_editor_hero& hero);

		bool is_modified() const { return m_modified; }

	protected:
		void onInit() override;
		void onOK() override;

	private:
		t_editor_hero::t_spell_set get_checked_spells();
		void                       init_spell_list();

		t_editor_hero& m_hero;
		bool           m_modified;
		CheckList&     m_spell_list;
	};

	t_spells_page::t_spells_page(t_editor_hero& hero)
		: Page(IDD_HERO_SPELLS), m_hero(hero), m_modified(false), m_spell_list(get<CheckList>(IDC_HERO_SPELLS))
	{
		translate_dialog(*this);
	}

	void t_spells_page::onInit()
	{
		init_spell_list();
	}

	t_editor_hero::t_spell_set t_spells_page::get_checked_spells()
	{
		t_editor_hero::t_spell_set result;
		i32                        count = m_spell_list.count();

		for (i32 i = 0; i < count; i++)
			result.set(m_spell_list.itemData(i), m_spell_list.check(i) != 0);
		return result;
	}

	void t_spells_page::onOK()
	{
		t_editor_hero::t_spell_set spells = get_checked_spells();
		bool                       spells_changed = spells != m_hero.get_spells();

		m_modified = m_modified || spells_changed;
		if (spells_changed)
			m_hero.set_spells(spells);
	}

	void t_spells_page::init_spell_list()
	{
		m_spell_list.setColumnWidth(m_spell_list.innerWidth() / 2);

		t_editor_hero::t_spell_set const& spells = m_hero.get_spells();

		for (t_spell spell = k_spell_acid; spell < k_spell_count; enum_incr(spell))
		{
			if (!spell_is(spell, k_spell_property_teachable))
				continue;

			i32 index = insert_item(m_spell_list, get_spell_name(spell), spell);

			m_spell_list.setCheck(index, spells.test(spell));
		}
	}

	// The first two controls have the names of an older version. The user reads "Attack Bonus" and
	// "Defense Bonus", and that is where the game applies them.
	class t_bonuses_page : public Page
	{
	public:
		explicit t_bonuses_page(t_editor_hero& hero);

		bool is_modified() const { return m_modified; }

	protected:
		void onInit() override;
		void onOK() override;
		void on_damage_edited();
		void on_hit_points_edited();
		void on_speed_edited();
		void on_spell_points_edited();

	private:
		t_editor_hero& m_hero;
		bool           m_modified;
		Edit&          m_damage_edit;
		Spin&          m_damage_spin;
		Edit&          m_hit_point_edit;
		Spin&          m_hit_point_spin;
		Edit&          m_spell_point_edit;
		Spin&          m_spell_point_spin;
		Edit&          m_speed_edit;
		Spin&          m_speed_spin;
	};

	t_bonuses_page::t_bonuses_page(t_editor_hero& hero)
		: Page(IDD_HERO_BONUSES), m_hero(hero), m_modified(false), m_damage_edit(get<Edit>(IDC_DAMAGE_BONUS)),
		  m_damage_spin(get<Spin>(IDC_DAMAGE_BONUS_SPIN)), m_hit_point_edit(get<Edit>(IDC_HIT_POINT_BONUS)),
		  m_hit_point_spin(get<Spin>(IDC_HIT_POINT_BONUS_SPIN)), m_spell_point_edit(get<Edit>(IDC_SPELL_POINT_BONUS)),
		  m_spell_point_spin(get<Spin>(IDC_SPELL_POINT_BONUS_SPIN)), m_speed_edit(get<Edit>(IDC_SPEED_BONUS)),
		  m_speed_spin(get<Spin>(IDC_SPEED_BONUS_SPIN))
	{
		translate_dialog(*this);
		onFocusLost(IDC_DAMAGE_BONUS, &t_bonuses_page::on_damage_edited);
		onFocusLost(IDC_HIT_POINT_BONUS, &t_bonuses_page::on_hit_points_edited);
		onFocusLost(IDC_SPELL_POINT_BONUS, &t_bonuses_page::on_spell_points_edited);
		onFocusLost(IDC_SPEED_BONUS, &t_bonuses_page::on_speed_edited);
	}

	void t_bonuses_page::onInit()
	{
		m_modified = false;
		m_damage_edit.setLimit(2);
		m_damage_spin.setRange(0, k_maximum_hero_bonus);
		set_window_int(m_damage_edit, m_hero.get_bonus(t_editor_hero::k_bonus_attack));
		m_hit_point_edit.setLimit(2);
		m_hit_point_spin.setRange(0, k_maximum_hero_bonus);
		set_window_int(m_hit_point_edit, m_hero.get_bonus(t_editor_hero::k_bonus_defense));
		m_spell_point_edit.setLimit(2);
		m_spell_point_spin.setRange(0, k_maximum_hero_bonus);
		set_window_int(m_spell_point_edit, m_hero.get_bonus(t_editor_hero::k_bonus_spell_points));
		m_speed_edit.setLimit(2);
		m_speed_spin.setRange(0, k_maximum_hero_bonus);
		set_window_int(m_speed_edit, m_hero.get_bonus(t_editor_hero::k_bonus_speed));
	}

	void t_bonuses_page::onOK()
	{
		i32 damage = limit(get_window_int(m_damage_edit), 0, k_maximum_hero_bonus);
		i32 hit_points = limit(get_window_int(m_hit_point_edit), 0, k_maximum_hero_bonus);
		i32 spell_points = limit(get_window_int(m_spell_point_edit), 0, k_maximum_hero_bonus);
		i32 speed = limit(get_window_int(m_speed_edit), 0, k_maximum_hero_bonus);

		m_modified = m_modified || damage != m_hero.get_bonus(t_editor_hero::k_bonus_attack)
		            || hit_points != m_hero.get_bonus(t_editor_hero::k_bonus_defense)
		            || spell_points != m_hero.get_bonus(t_editor_hero::k_bonus_spell_points)
		            || speed != m_hero.get_bonus(t_editor_hero::k_bonus_speed);
		m_hero.set_bonus(t_editor_hero::k_bonus_attack, damage);
		m_hero.set_bonus(t_editor_hero::k_bonus_defense, hit_points);
		m_hero.set_bonus(t_editor_hero::k_bonus_spell_points, spell_points);
		m_hero.set_bonus(t_editor_hero::k_bonus_speed, speed);
	}

	void limit_bonus(Edit& edit)
	{
		limit_window_int(edit, 0, k_maximum_hero_bonus);
	}

	void t_bonuses_page::on_damage_edited()
	{
		limit_bonus(m_damage_edit);
	}

	void t_bonuses_page::on_hit_points_edited()
	{
		limit_bonus(m_hit_point_edit);
	}

	void t_bonuses_page::on_speed_edited()
	{
		limit_bonus(m_speed_edit);
	}

	void t_bonuses_page::on_spell_points_edited()
	{
		limit_bonus(m_spell_point_edit);
	}

	class t_hero_sheet : public Sheet, private t_general_page_client, private t_skills_page_client
	{
	public:
		t_hero_sheet(t_editor_hero& hero, t_edit_script_context_info const& context, std::string const& title);

		bool is_modified() const
		{
			return m_general_page.is_modified() || m_skills_page.is_modified() || m_artifacts_page.is_modified()
			       || m_spells_page.is_modified() || m_bonuses_page.is_modified() || m_ai_data_modified
			       || m_events_page->changed();
		}

		void onOK() override;
		void disable_ok_button() override;
		void enable_ok_button() override;
		void on_hero_class_changed(t_hero_class old_class, t_hero_class new_class) override;
		void on_skills_changed(t_skill_masteries const* skills) override;

	private:
		t_editor_hero&                 m_hero;
		Button&                        m_ok_button;
		i32                            m_ok_button_disable_count;
		t_general_page                 m_general_page;
		t_skills_page                  m_skills_page;
		t_artifacts_page               m_artifacts_page;
		t_spells_page                  m_spells_page;
		t_bonuses_page                 m_bonuses_page;
		std::unique_ptr<t_object_page> m_events_page;
		t_ai_page                      m_ai_data_page;
		bool                           m_ai_data_modified;
	};

	t_hero_sheet::t_hero_sheet(t_editor_hero& hero, t_edit_script_context_info const& context, std::string const& title)
		: Sheet(title.empty() ? replace_keywords(k_object_properties_fmt_str, "%type_name", k_hero_str) : title), m_hero(hero),
		  m_ok_button(get<Button>(IDOK)), m_ok_button_disable_count(0), m_general_page(*this, hero), m_skills_page(*this, hero),
		  m_artifacts_page(hero), m_spells_page(hero), m_bonuses_page(hero), m_events_page(events_page(hero, context)),
		  m_ai_data_page(hero.get_ai_importance()), m_ai_data_modified(false)
	{
		addPage(m_general_page);
		addPage(m_skills_page);
		addPage(m_artifacts_page);
		addPage(m_spells_page);
		addPage(m_bonuses_page);
		addPage(*m_events_page);
		addPage(m_ai_data_page);
	}

	void t_hero_sheet::onOK()
	{
		Sheet::onOK();
		m_ai_data_modified = m_ai_data_page.importance != m_hero.get_ai_importance();
		m_hero.set_ai_importance(m_ai_data_page.importance);
	}

	void t_hero_sheet::disable_ok_button()
	{
		if (m_ok_button_disable_count++ == 0)
			m_ok_button.enable(false);
	}

	void t_hero_sheet::enable_ok_button()
	{
		if (--m_ok_button_disable_count == 0)
			m_ok_button.enable();
	}

	void t_hero_sheet::on_hero_class_changed(t_hero_class, t_hero_class new_class)
	{
		m_skills_page.set_hero_class(new_class);
	}

	void t_hero_sheet::on_skills_changed(t_skill_masteries const* skills)
	{
		m_general_page.on_skills_changed(skills);
	}
}

std::unique_ptr<t_editor_hero> editor::create_hero(t_edit_script_context_info const& context, std::string const& title)
{
	auto         hero = std::make_unique<t_editor_hero>(k_random_hero_class, k_gender_unknown);
	t_hero_sheet sheet(*hero, context, title);

	if (sheet.run() != IDOK)
		return nullptr;
	return hero;
}

bool editor::edit_hero(t_editor_hero& hero, t_edit_script_context_info const& context, std::string const& title)
{
	t_hero_sheet sheet(hero, context, title);

	return sheet.run() == IDOK && sheet.is_modified();
}
