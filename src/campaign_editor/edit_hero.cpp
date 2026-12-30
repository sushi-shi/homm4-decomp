#include "stdafx.h"

#include "edit_hero.h"

#include <bitset>

#include "abstract_scriptable_hero_traits.h"
#include "ai_data_property_page.h"
#include "artifact_backpack_dialog.h"
#include "artifact_properties.h"
#include "artifact_slot.h"
#include "campaign_editor_strings.h"
#include "complex_scriptable_properties_events_page.h"
#include "create_editor_artifact.h"
#include "default_heroes.h"
#include "dialog_template_data.h"
#include "edit_script_context_info.h"
#include "editor_artifact.h"
#include "editor_hero.h"
#include "enum_operators.h"
#include "external_string.h"
#include "handler.h"
#include "hero_class_properties.h"
#include "hero_ids.h"
#include "hero_portrait.h"
#include "mfc_control_item_insert_failure.h"
#include "owned_ptr.h"
#include "portrait_control.h"
#include "portrait_ids.h"
#include "replace_keywords.h"
#include "resource.h"
#include "select_skill.h"
#include "skill_properties.h"
#include "spell_properties.h"

// Evidence: the names of the classes stand in the type information. The names of the functions and
// of the members are ours.
namespace
{
	// The sheet cannot be closed with OK while the name or the biography is not valid, and the
	// skills of the hero begin with those of the class.
	class t_general_page_client
	{
	public:
		virtual void disable_ok_button() = 0;
		virtual void enable_ok_button() = 0;
		virtual void on_hero_class_changed(t_hero_class old_class, t_hero_class new_class) = 0;

	protected:
		~t_general_page_client()
		{
		}
	}; // SIZE(t_general_page_client, 0x4)

	class t_general_page : public CPropertyPage
	{
	public:
		t_general_page(t_general_page_client& client, t_editor_hero& hero);

		bool is_modified() const
		{
			return m_modified;
		}
		void on_skills_changed(t_skill_masteries const* skills) // NULL: those of the class
		{
			t_hero_class actual_class = get_hero_class(m_hero_class, skills);

			if (actual_class != m_actual_class)
			{
				m_actual_class = actual_class;
				if (m_is_initialized)
					show_actual_class();
			}
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_change_biography();
		afx_msg void on_change_name();
		afx_msg void on_custom_biography_clicked();
		afx_msg void on_custom_portrait_clicked();
		afx_msg void on_custom_name_clicked();
		afx_msg void on_gender_selected();
		afx_msg void on_hero_class_selected();
		afx_msg void OnDestroy();
		afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
		DECLARE_MESSAGE_MAP()

	private:
		void        init_portrait_control();
		std::string get_biography() const; // empty if the hero has that of the portrait
		std::string get_default_biography() const;
		std::string get_default_name() const;
		std::string get_name() const; // empty if the hero has that of the portrait
		int         get_portrait_id() const // or k_random_portrait
		{
			int result;

			if (!m_has_custom_portrait)
				result = k_random_portrait;
			else
				result = (*m_portrait_ids)[m_portrait_index];
			return result;
		}
		void init_hero_class_box();
		void init_portrait_spin();
		void set_custom_portrait(bool custom_portrait);
		void show_actual_class();
		void show_portrait(int portrait_id);
		void show_unknown_portrait();
		void update_portraits();

		t_general_page_client&          m_client;
		t_editor_hero&                  m_hero;
		t_dialog_template               m_dialog_template;
		bool                            m_modified;
		bool                            m_is_initialized;
		t_hero_class                    m_hero_class;
		t_hero_class                    m_actual_class; // the one that the skills lead to
		t_gender                        m_gender;
		bool                            m_is_random; // the class or the gender: there is no portrait then
		bool                            m_has_custom_portrait;
		bool                            m_has_custom_name;
		bool                            m_has_valid_name;
		bool                            m_has_custom_biography;
		bool                            m_has_valid_biography;
		std::vector<int> const*         m_portrait_ids; // NULL for a random hero
		CComboBox                       m_hero_class_box;
		CStatic                         m_actual_class_text;
		CComboBox                       m_gender_box;
		t_owned_ptr<t_portrait_control> m_portrait_control;
		CSpinButtonCtrl                 m_portrait_spin;
		int                             m_portrait_index;
		CButton                         m_custom_portrait_button;
		CButton                         m_custom_name_button;
		CEdit                           m_name_edit;
		CButton                         m_custom_biography_button;
		CEdit                           m_biography_edit;
	}; // SIZE(t_general_page, 0x2d8)

	BEGIN_MESSAGE_MAP(t_general_page, CPropertyPage)
		ON_EN_CHANGE(IDC_BIOGRAPHY, on_change_biography)
		ON_EN_CHANGE(IDC_NAME, on_change_name)
		ON_BN_CLICKED(IDC_CUSTOM_BIOGRAPHY, on_custom_biography_clicked)
		ON_BN_CLICKED(IDC_CUSTOM_PORTRAIT, on_custom_portrait_clicked)
		ON_BN_CLICKED(IDC_CUSTOM_HERO_NAME, on_custom_name_clicked)
		ON_CBN_SELCHANGE(IDC_HERO_CLASS, on_hero_class_selected)
		ON_CBN_SELCHANGE(IDC_GENDER, on_gender_selected)
		ON_WM_DESTROY()
		ON_WM_VSCROLL()
	END_MESSAGE_MAP()

	VA(0x005212d0, 0x21a)
	t_general_page::t_general_page(t_general_page_client& client, t_editor_hero& hero)
		: m_client(client), m_hero(hero), m_modified(false), m_is_initialized(false), m_hero_class(m_hero.get_class()),
		  m_actual_class(get_hero_class(m_hero_class, m_hero.get_skills()))
	{
		create_dialog_template(IDD_HERO_PROPERTIES, "hero_properties_general", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	VA(0x00521610, 0xaf)
	void t_general_page::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_HERO_CLASS, m_hero_class_box);
		DDX_Control(pDX, IDC_ACTUAL_CLASS, m_actual_class_text);
		DDX_Control(pDX, IDC_GENDER, m_gender_box);
		DDX_Control(pDX, IDC_PORTRAIT_SPIN, m_portrait_spin);
		DDX_Control(pDX, IDC_CUSTOM_PORTRAIT, m_custom_portrait_button);
		DDX_Control(pDX, IDC_CUSTOM_HERO_NAME, m_custom_name_button);
		DDX_Control(pDX, IDC_NAME, m_name_edit);
		DDX_Control(pDX, IDC_CUSTOM_BIOGRAPHY, m_custom_biography_button);
		DDX_Control(pDX, IDC_BIOGRAPHY, m_biography_edit);
	}

	// Retail bug: the search runs past the last portrait if a custom ID is absent
	// from the list for this class and gender. The map reader checks only the ID range.
	//
	// Chosen for the match, not proven: test the portrait inside the loop.
	VA(0x005216c0, 0x201)
	BOOL t_general_page::OnInitDialog()
	{
		int portrait_id;

		m_modified = false;
		m_gender = m_hero.get_gender();
		m_is_random = m_hero_class == k_random_hero_class || m_gender == k_gender_unknown;
		portrait_id = m_hero.get_portrait_id();
		m_has_custom_portrait = portrait_id != k_random_portrait;
		if (!m_is_random)
		{
			m_portrait_ids = &get_portrait_ids(m_hero_class, m_gender == k_gender_male);
			if (m_has_custom_portrait)
			{
				m_portrait_index = 0;
				while (true)
				{
					if ((*m_portrait_ids)[m_portrait_index] == portrait_id)
						break;
					m_portrait_index++;
				}
			}
		}
		else
			m_portrait_ids = NULL;
		m_has_custom_name = !m_hero.get_name().empty();
		m_has_valid_name = true;
		m_has_custom_biography = !m_hero.get_biography().empty();
		m_has_valid_biography = true;
		CPropertyPage::OnInitDialog();
		init_hero_class_box();
		insert_item(m_gender_box, k_random_str, k_gender_unknown);
		insert_item(m_gender_box, k_male_str, k_gender_male);
		insert_item(m_gender_box, k_female_str, k_gender_female);
		select_item(m_gender_box, m_gender);
		m_custom_name_button.SetCheck(m_has_custom_name);
		if (m_has_custom_name)
			set_window_text(m_name_edit, m_hero.get_name());
		else
			m_name_edit.SetReadOnly();
		m_custom_biography_button.SetCheck(m_has_custom_biography);
		if (m_has_custom_biography)
			set_window_text(m_biography_edit, m_hero.get_biography());
		else
			m_biography_edit.SetReadOnly();
		init_portrait_control();
		m_is_initialized = true;
		return TRUE;
	}

	VA(0x005218d0, 0x22e)
	void t_general_page::OnOK()
	{
		CPropertyPage::OnOK();

		int         portrait_id = get_portrait_id();
		std::string name;

		get_name().swap(name);

		std::string biography;

		get_biography().swap(biography);
		m_modified = m_modified || m_hero_class != m_hero.get_class() || m_gender != m_hero.get_gender()
		            || portrait_id != m_hero.get_portrait_id() || name != m_hero.get_name()
		            || biography != m_hero.get_biography();
		m_hero.set_class(m_hero_class);
		m_hero.set_gender(m_gender);
		m_hero.set_portrait_id(portrait_id);
		m_hero.set_name(name);
		m_hero.set_biography(biography);
	}

	VA(0x00521b00, 0xb3)
	void t_general_page::show_unknown_portrait()
	{
		m_portrait_control->set_portrait(t_cached_ptr<t_bitmap_layer>());
		if (!m_has_custom_name)
			set_window_text(m_name_edit, k_unknown_str);
		if (!m_has_custom_biography)
			set_window_text(m_biography_edit, k_unknown_str);
	}

	VA(0x00521bc0, 0x188)
	std::string t_general_page::get_default_biography() const
	{
		int portrait_id = get_portrait_id();

		if (portrait_id == k_random_portrait)
			return k_unknown_str;
		return ::get_default_biography(get_default_biography_id_from_portrait_id(portrait_id));
	}

	VA(0x00521d50, 0x188)
	std::string t_general_page::get_default_name() const
	{
		int portrait_id = get_portrait_id();

		if (portrait_id == k_random_portrait)
			return k_unknown_str;
		return ::get_default_name(get_default_biography_id_from_portrait_id(portrait_id));
	}

	VA(0x00521ee0, 0x130)
	void t_general_page::on_change_biography()
	{
		if (m_biography_edit.GetStyle() & ES_READONLY)
			return;

		std::string biography;

		get_window_text(m_biography_edit).swap(biography);
		if (is_valid_hero_biography(biography))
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

	VA(0x00522010, 0x130)
	void t_general_page::on_change_name()
	{
		if (m_name_edit.GetStyle() & ES_READONLY)
			return;

		std::string name;

		get_window_text(m_name_edit).swap(name);
		if (is_valid_hero_name(name))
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

	VA(0x00522140, 0x176)
	void t_general_page::on_custom_biography_clicked()
	{
		m_has_custom_biography = !m_has_custom_biography;
		m_custom_biography_button.SetCheck(m_has_custom_biography);
		if (m_has_custom_biography)
		{
			m_client.disable_ok_button();
			set_window_text(m_biography_edit, std::string());
			m_biography_edit.SetReadOnly(FALSE);
			m_has_valid_biography = false;
			GotoDlgCtrl(&m_biography_edit);
		}
		else
		{
			m_biography_edit.SetReadOnly();
			set_window_text(m_biography_edit, get_default_biography());
			if (!m_has_valid_biography)
				m_client.enable_ok_button();
		}
	}

	VA(0x005222c0, 0xc1)
	void t_general_page::on_custom_portrait_clicked()
	{
		set_custom_portrait(!m_has_custom_portrait);
	}

	void t_general_page::set_custom_portrait(bool custom_portrait)
	{
		m_has_custom_portrait = custom_portrait;
		m_custom_portrait_button.SetCheck(m_has_custom_portrait);
		if (m_has_custom_portrait)
		{
			show_portrait((*m_portrait_ids)[0]);
			m_portrait_spin.EnableWindow();
			init_portrait_spin();
		}
		else
		{
			show_unknown_portrait();
			m_portrait_spin.EnableWindow(FALSE);
		}
	}

	void t_general_page::init_portrait_spin()
	{
		m_portrait_spin.SetRange(0, m_portrait_ids->size() - 1);
		m_portrait_spin.SetPos(0);
		m_portrait_index = 0;
	}

	VA(0x00522390, 0x176)
	void t_general_page::on_custom_name_clicked()
	{
		m_has_custom_name = !m_has_custom_name;
		m_custom_name_button.SetCheck(m_has_custom_name);
		if (m_has_custom_name)
		{
			m_client.disable_ok_button();
			set_window_text(m_name_edit, std::string());
			m_name_edit.SetReadOnly(FALSE);
			m_has_valid_name = false;
			GotoDlgCtrl(&m_name_edit);
		}
		else
		{
			m_name_edit.SetReadOnly();
			set_window_text(m_name_edit, get_default_name());
			if (!m_has_valid_name)
				m_client.enable_ok_button();
		}
	}

	// After a choice of another class or gender.
	VA(0x00522510, 0x1b2)
	void t_general_page::update_portraits()
	{
		bool is_random = m_hero_class == k_random_hero_class || m_gender == k_gender_unknown;

		if (is_random != m_is_random)
		{
			if (is_random)
			{
				if (m_has_custom_portrait)
					set_custom_portrait(false);
				m_portrait_ids = NULL;
				m_custom_portrait_button.EnableWindow(FALSE);
			}
			else
			{
				m_portrait_ids = &get_portrait_ids(m_hero_class, m_gender == k_gender_male);
				m_custom_portrait_button.EnableWindow();
			}
			m_is_random = is_random;
		}
		else if (!m_is_random)
		{
			m_portrait_ids = &get_portrait_ids(m_hero_class, m_gender == k_gender_male);
			if (m_has_custom_portrait)
			{
				show_portrait((*m_portrait_ids)[0]);
				init_portrait_spin();
			}
		}
	}

	VA(0x005226d0, 0x49)
	void t_general_page::on_gender_selected()
	{
		t_gender old_gender = m_gender;

		m_gender = static_cast<t_gender>(m_gender_box.GetItemData(m_gender_box.GetCurSel()));
		if (m_gender != old_gender)
			update_portraits();
	}

	VA(0x00522720, 0x6f)
	void t_general_page::on_hero_class_selected()
	{
		t_hero_class old_class = m_hero_class;

		m_hero_class = static_cast<t_hero_class>(m_hero_class_box.GetItemData(m_hero_class_box.GetCurSel()));
		if (m_hero_class != old_class)
		{
			update_portraits();
			m_actual_class = m_hero_class;
			show_actual_class();
			m_client.on_hero_class_changed(old_class, m_hero_class);
		}
	}

	VA(0x00522790, 0xc)
	void t_general_page::OnDestroy()
	{
		m_is_initialized = false;
		CPropertyPage::OnDestroy();
	}

	VA(0x005227a0, 0x2d)
	void t_general_page::OnVScroll(UINT, UINT nPos, CScrollBar* pScrollBar)
	{
		if (static_cast<CWnd*>(pScrollBar) == &m_portrait_spin)
		{
			m_portrait_index = nPos;
			show_portrait((*m_portrait_ids)[m_portrait_index]);
		}
	}

	VA(0x005227d0, 0x41)
	std::string t_general_page::get_biography() const
	{
		if (!m_has_custom_biography)
			return std::string();
		return get_window_text(m_biography_edit);
	}

	VA(0x00522820, 0x41)
	std::string t_general_page::get_name() const
	{
		if (!m_has_custom_name)
			return std::string();
		return get_window_text(m_name_edit);
	}

	VA(0x00522870, 0x123)
	void t_general_page::show_portrait(int portrait_id)
	{
		m_portrait_control->set_portrait(get_hero_portrait(portrait_id, t_portrait_control::k_portrait_size.y));

		int biography_id = get_default_biography_id_from_portrait_id(portrait_id);

		if (!m_has_custom_name)
			set_window_text(m_name_edit, ::get_default_name(biography_id));
		if (!m_has_custom_biography)
			set_window_text(m_biography_edit, ::get_default_biography(biography_id));
	}

	VA(0x005229a0, 0x15f)
	void t_general_page::init_hero_class_box()
	{
		insert_item(m_hero_class_box, k_random_str, k_random_hero_class);
		for (t_hero_class hero_class = k_hero_class_knight; hero_class < k_hero_class_basic_count; enum_incr(hero_class))
			insert_item(m_hero_class_box, get_class_name(hero_class), hero_class);
		select_item(m_hero_class_box, m_hero_class);
		show_actual_class();
	}

	VA(0x00522b00, 0x265)
	void t_general_page::init_portrait_control()
	{
		CWnd* placeholder = GetDlgItem(IDC_PORTRAIT);
		CRect rect;

		placeholder->GetWindowRect(&rect);
		ScreenToClient(&rect);
		m_portrait_control.reset(new t_portrait_control(this));
		m_portrait_control->SetWindowPos(placeholder, rect.left, rect.top, rect.Width(), rect.Height(), 0);
		placeholder->DestroyWindow();

		UDACCEL acceleration;

		// The portraits always change one by one.
		m_portrait_spin.GetAccel(1, &acceleration);
		m_portrait_spin.SetAccel(1, &acceleration);
		m_custom_portrait_button.EnableWindow(!m_is_random);
		m_custom_portrait_button.SetCheck(m_has_custom_portrait);
		m_portrait_spin.EnableWindow(m_has_custom_portrait);
		if (m_has_custom_portrait)
		{
			show_portrait((*m_portrait_ids)[m_portrait_index]);
			m_portrait_spin.SetRange(0, m_portrait_ids->size() - 1);
			m_portrait_spin.SetPos(m_portrait_index);
		}
		else
			show_unknown_portrait();
	}

	// Retail bug: for a fixed class, the temporary class name is destroyed before
	// SetWindowText reads the pointer returned by c_str().
	VA(0x00522d70, 0xa9)
	void t_general_page::show_actual_class()
	{
		char const* name;

		if (m_actual_class != k_random_hero_class)
			name = get_class_name(m_actual_class).c_str();
		else
			name = k_unknown_str.c_str();
		m_actual_class_text.SetWindowText(name);
	}

	VA(0x00522e20, 0x1b1)
	std::string get_slot_text(t_artifact_slot slot, t_editor_artifact const* artifact) // NULL for an empty slot
	{
		std::string result;

		get_artifact_slot_name(slot).swap(result);
		result += '\t';
		if (artifact != NULL)
			result += artifact->get_name();
		else
			result += k_empty_slot_str;
		return result;
	}

	// The artifacts that the hero wears, and those in the backpack.
	class t_artifacts_page : public CPropertyPage
	{
	public:
		t_artifacts_page(t_editor_hero& hero);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_double_clicked();
		afx_msg void on_new_edit_clicked();
		afx_msg void on_remove_clicked();
		afx_msg void on_remove_all_clicked();
		afx_msg void on_selection_changed();
		afx_msg int  OnVKeyToItem(UINT nKey, CListBox* pListBox, UINT nIndex);
		DECLARE_MESSAGE_MAP()

	private:
		void            edit_artifact();
		t_artifact_slot get_selected_slot() const
		{
			return static_cast<t_artifact_slot>(m_slot_list.GetItemData(m_slot_list.GetCurSel()));
		}
		bool have_artifacts_changed() const;
		bool has_artifacts() const;
		bool is_left_hand_blocked() const // by a weapon for both hands
		{
			return m_artifacts[k_artifact_slot_right_hand].get() != NULL
			       && get_slot(m_artifacts[k_artifact_slot_right_hand]->get_type()) == k_artifact_slot_both_hands;
		}
		void new_artifact();
		void read_button_texts();
		void create_backpack_dialog();
		void fill_slot_list();
		void update_slot(t_artifact_slot slot);
		void write_artifacts();

		t_editor_hero&                          m_hero;
		t_dialog_template                       m_dialog_template;
		bool                                    m_modified;
		t_owned_ptr<t_editor_artifact>          m_artifacts[k_artifact_slot_hero_count];
		std::string                             m_new_text; // the two texts of the one button
		std::string                             m_edit_text;
		CListBox                                m_slot_list;
		CButton                                 m_new_edit_button;
		CButton                                 m_remove_button;
		CButton                                 m_remove_all_button;
		t_owned_ptr<t_artifact_backpack_dialog> m_backpack_dialog;
	}; // SIZE(t_artifacts_page, 0x1e4)

	BEGIN_MESSAGE_MAP(t_artifacts_page, CPropertyPage)
		ON_LBN_DBLCLK(IDC_EQUIPPED_ARTIFACTS, on_double_clicked)
		ON_BN_CLICKED(IDC_NEW_EDIT_BUTTON, on_new_edit_clicked)
		ON_BN_CLICKED(IDC_REMOVE_BUTTON, on_remove_clicked)
		ON_BN_CLICKED(IDC_REMOVE_ALL_BUTTON, on_remove_all_clicked)
		ON_LBN_SELCHANGE(IDC_EQUIPPED_ARTIFACTS, on_selection_changed)
		ON_WM_VKEYTOITEM()
	END_MESSAGE_MAP()

	VA(0x00522ff0, 0x194)
	t_artifacts_page::t_artifacts_page(t_editor_hero& hero)
		: m_hero(hero), m_modified(false)
	{
		create_dialog_template(IDD_HERO_ARTIFACTS, "hero_properties_artifacts", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	VA(0x005232f0, 0x55)
	void t_artifacts_page::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_EQUIPPED_ARTIFACTS, m_slot_list);
		DDX_Control(pDX, IDC_NEW_EDIT_BUTTON, m_new_edit_button);
		DDX_Control(pDX, IDC_REMOVE_BUTTON, m_remove_button);
		DDX_Control(pDX, IDC_REMOVE_ALL_BUTTON, m_remove_all_button);
	}

	// The dialog's text of the button is two texts, one on each line.
	void t_artifacts_page::read_button_texts()
	{
		std::string text;

		get_window_text(m_new_edit_button).swap(text);

		int separator = text.find('\n');

		std::string(text, 0, separator).swap(m_new_text);
		text.erase(0, separator + 1);
		m_edit_text.swap(text);
	}

	bool t_artifacts_page::has_artifacts() const
	{
		for (t_artifact_slot slot = k_artifact_slot_bow; slot < k_artifact_slot_hero_count; enum_incr(slot))
		{
			if (m_artifacts[slot].get() != NULL)
				return true;
		}
		return false;
	}

	VA(0x00523350, 0x2a9)
	BOOL t_artifacts_page::OnInitDialog()
	{
		m_modified = false;
		for (t_artifact_slot slot = k_artifact_slot_bow; slot < k_artifact_slot_hero_count; enum_incr(slot))
		{
			t_editor_artifact const* artifact = m_hero.get_artifact(slot);

			if (artifact != NULL)
				m_artifacts[slot] = artifact->clone();
			else
				m_artifacts[slot].reset();
		}
		CPropertyPage::OnInitDialog();
		read_button_texts();
		fill_slot_list();
		set_window_text(m_new_edit_button, m_new_text);
		m_new_edit_button.EnableWindow(FALSE);
		m_remove_button.EnableWindow(FALSE);
		m_remove_all_button.EnableWindow(has_artifacts());
		create_backpack_dialog();
		return TRUE;
	}

	void t_artifacts_page::create_backpack_dialog()
	{
		m_backpack_dialog.reset(new t_artifact_backpack_dialog(IDD_HERO_BACKPACK, this, m_hero));
		replace_dlg_item(*this, IDC_PANE, *m_backpack_dialog);
	}

	void t_artifacts_page::fill_slot_list()
	{
		int artifact_tab_stop = 70;

		m_slot_list.SetTabStops(1, &artifact_tab_stop);
		for (t_artifact_slot slot = k_artifact_slot_bow; slot < k_artifact_slot_hero_count; enum_incr(slot))
			insert_item(m_slot_list, get_slot_text(slot, m_artifacts[slot].get()), slot);
	}

	bool t_artifacts_page::have_artifacts_changed() const
	{
		for (t_artifact_slot slot = k_artifact_slot_bow; slot < k_artifact_slot_hero_count; enum_incr(slot))
		{
			t_editor_artifact const* old_artifact = m_hero.get_artifact(slot);
			t_editor_artifact const* artifact = m_artifacts[slot].get();

			if ((artifact != NULL) != (old_artifact != NULL))
				return true;
			if (artifact != NULL && !(*artifact == *old_artifact))
				return true;
		}
		return false;
	}

	VA(0x00523600, 0x9f)
	void t_artifacts_page::OnOK()
	{
		CPropertyPage::OnOK();
		m_backpack_dialog->apply();

		bool artifacts_changed = have_artifacts_changed();

		m_modified = m_modified || artifacts_changed || m_backpack_dialog->is_modified();
		if (artifacts_changed)
			write_artifacts();
	}

	VA(0x005236a0, 0x92)
	void t_artifacts_page::on_double_clicked()
	{
		int index = m_slot_list.GetCurSel();

		if (index == LB_ERR)
			return;
		if (m_slot_list.GetItemData(index) == k_artifact_slot_left_hand && is_left_hand_blocked())
			return;
		on_new_edit_clicked();
	}

	VA(0x00523740, 0x1a6)
	void t_artifacts_page::edit_artifact()
	{
		t_artifact_slot                slot = get_selected_slot();
		t_owned_ptr<t_editor_artifact>& old_artifact = m_artifacts[slot];
		bool one_handed_only = slot == k_artifact_slot_right_hand && m_artifacts[k_artifact_slot_left_hand].get() != NULL;
		t_owned_ptr<t_editor_artifact> artifact(
			create_editor_artifact(this, slot, one_handed_only, old_artifact->get_type()));

		if (artifact.get() != NULL && !(*old_artifact == *artifact))
		{
			old_artifact.swap(artifact);
			update_slot(slot);
		}
	}

	VA(0x005238f0, 0x191)
	void t_artifacts_page::new_artifact()
	{
		t_artifact_slot slot = get_selected_slot();
		t_owned_ptr<t_editor_artifact>& artifact = m_artifacts[slot];
		bool one_handed_only = slot == k_artifact_slot_right_hand && m_artifacts[k_artifact_slot_left_hand].get() != NULL;

		artifact = create_editor_artifact(this, slot, one_handed_only, k_artifact_none);
		if (artifact.get() != NULL)
		{
			update_slot(slot);
			set_window_text(m_new_edit_button, m_edit_text);
			m_remove_button.EnableWindow();
			m_remove_all_button.EnableWindow();
		}
	}

	VA(0x00523a90, 0x4a)
	void t_artifacts_page::on_new_edit_clicked()
	{
		if (m_artifacts[get_selected_slot()].get() != NULL)
			edit_artifact();
		else
			new_artifact();
	}

	VA(0x00523ae0, 0xad)
	void t_artifacts_page::on_remove_clicked()
	{
		t_artifact_slot slot = get_selected_slot();

		m_artifacts[slot].reset();
		update_slot(slot);
		set_window_text(m_new_edit_button, m_new_text);
		m_remove_button.EnableWindow(FALSE);
		m_remove_all_button.EnableWindow(has_artifacts());
	}

	VA(0x00523b90, 0x5f)
	void t_artifacts_page::on_remove_all_clicked()
	{
		for (t_artifact_slot slot = k_artifact_slot_bow; slot < k_artifact_slot_hero_count; enum_incr(slot))
		{
			if (m_artifacts[slot].get() != NULL)
				m_artifacts[slot].reset();
			update_slot(slot);
		}
		set_window_text(m_new_edit_button, m_new_text);
		m_remove_button.EnableWindow(FALSE);
		m_remove_all_button.EnableWindow(FALSE);
	}

	VA(0x00523bf0, 0xd8)
	void t_artifacts_page::on_selection_changed()
	{
		int index = m_slot_list.GetCurSel();

		if (index != LB_ERR)
		{
			t_artifact_slot slot = static_cast<t_artifact_slot>(m_slot_list.GetItemData(index));

			m_new_edit_button.EnableWindow();
			if (m_artifacts[slot].get() != NULL)
			{
				set_window_text(m_new_edit_button, m_edit_text);
				m_remove_button.EnableWindow();
			}
			else
			{
				set_window_text(m_new_edit_button, m_new_text);
				m_new_edit_button.EnableWindow(slot != k_artifact_slot_left_hand || !is_left_hand_blocked());
				m_remove_button.EnableWindow(FALSE);
			}
		}
		else
		{
			set_window_text(m_new_edit_button, m_new_text);
			m_new_edit_button.EnableWindow(FALSE);
			m_remove_button.EnableWindow(FALSE);
		}
	}

	VA(0x00523cd0, 0xfd)
	int t_artifacts_page::OnVKeyToItem(UINT nKey, CListBox* pListBox, UINT nIndex)
	{
		if (nKey == VK_DELETE && m_artifacts[m_slot_list.GetItemData(nIndex)].get() != NULL)
		{
			on_remove_clicked();
			return -2;
		}
		return CPropertyPage::OnVKeyToItem(nKey, pListBox, nIndex);
	}

	VA(0x00523dd0, 0x70)
	void t_artifacts_page::write_artifacts()
	{
		for (t_artifact_slot slot = k_artifact_slot_bow; slot < k_artifact_slot_hero_count; enum_incr(slot))
		{
			if (m_artifacts[slot].get() != NULL)
				m_hero.set_artifact(std::auto_ptr<t_editor_artifact>(m_artifacts[slot].release()), slot);
			else
				m_hero.remove_artifact(slot);
		}
	}

	VA(0x00523ed0, 0xe4)
	void t_artifacts_page::update_slot(t_artifact_slot slot)
	{
		int  index = find_item(m_slot_list, slot);
		bool is_selected = index == m_slot_list.GetCurSel();

		m_slot_list.DeleteString(index);
		index = insert_item(m_slot_list, index, get_slot_text(slot, m_artifacts[slot].get()), slot);
		if (is_selected)
			m_slot_list.SetCurSel(index);
	}

	// The class of the hero follows from the skills.
	class t_skills_page_client
	{
	public:
		virtual void on_skills_changed(t_skill_masteries const* skills) = 0; // NULL: those of the class

	protected:
		~t_skills_page_client()
		{
		}
	}; // SIZE(t_skills_page_client, 0x4)

	// The skills in which a hero of the class starts; none for a random hero.
	void init_masteries(t_skill_masteries& masteries, t_hero_class hero_class)
	{
		std::fill(masteries.begin(), masteries.end(), k_mastery_none);
		if (hero_class != k_random_hero_class)
		{
			std::vector<t_skill> const&                skills = get_starting_skills(hero_class);
			std::vector<t_skill>::const_iterator const end = skills.end();

			for (std::vector<t_skill>::const_iterator skill = skills.begin(); skill != end; ++skill)
				masteries[skill->type] = skill->mastery;
		}
	}

	class t_skills_page : public CPropertyPage
	{
	public:
		t_skills_page(t_skills_page_client& client, t_editor_hero& hero);

		bool is_modified() const
		{
			return m_modified;
		}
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
					m_custom_skills_button.SetCheck(BST_UNCHECKED);
					m_custom_skills_button.EnableWindow(FALSE);
				}
				else
					m_custom_skills_button.EnableWindow();
				init_custom_skills_button();
				update_skill_list();
				update_buttons();
			}
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_custom_level_clicked();
		afx_msg void on_custom_skills_clicked();
		afx_msg void on_double_clicked();
		afx_msg void on_edit_clicked();
		afx_msg void on_level_edited();
		VA(0x00523fc0, 0x159)
		afx_msg void on_basic_clicked()
		{
			set_selected_mastery(k_mastery_basic);
		}
		VA(0x00524120, 0x162)
		afx_msg void on_advanced_clicked()
		{
			set_selected_mastery(k_mastery_advanced);
		}
		VA(0x00524290, 0x162)
		afx_msg void on_expert_clicked()
		{
			set_selected_mastery(k_mastery_expert);
		}
		VA(0x00524400, 0x162)
		afx_msg void on_master_clicked()
		{
			set_selected_mastery(k_mastery_master);
		}
		VA(0x00524570, 0x162)
		afx_msg void on_grandmaster_clicked()
		{
			set_selected_mastery(k_mastery_grandmaster);
		}
		afx_msg void on_new_clicked();
		afx_msg void on_remove_clicked();
		afx_msg void on_remove_all_clicked();
		afx_msg void on_selection_changed();
		afx_msg void OnDestroy();
		afx_msg int  OnVKeyToItem(UINT nKey, CListBox* pListBox, UINT nIndex);
		DECLARE_MESSAGE_MAP()

	private:
		typedef std::bitset<k_skill_type_count> t_skill_set;

		bool            can_add_skill() const;
		bool            can_have(t_skill_type skill, t_skill_mastery mastery) const; // the skills that it needs are there
		bool            can_remove(t_skill_type skill) const;
		bool            can_remove_any() const;
		void            enable_level_controls(bool enable)
		{
			m_level_edit.EnableWindow(enable);
			m_level_spin.EnableWindow(enable);
		}
		void            update_skill_list();
		t_skill_set     get_allowed_skills() const;
		int             get_default_level() const;
		t_skill_mastery get_starting_mastery(t_skill_type skill) const;
		int             get_primary_skill_count() const;
		t_skill_type    get_selected_skill() const;
		bool            have_skills_changed() const;
		void            init_custom_skills_button();
		void            lower_skill(t_skill_type skill, t_skill_mastery mastery); // and those that need it
		void            on_skills_changed();
		void            raise_skill(t_skill_type skill, t_skill_mastery mastery); // and those that it needs
		void            select_skill(t_skill_type skill);
		void            set_selected_mastery(t_skill_mastery mastery);
		void            show_mastery_menu(CPoint position);
		void            update_buttons();
		void            set_mastery(t_skill_type skill, t_skill_mastery mastery);
		void            update_level();
		void            write_skills();

		t_skills_page_client& m_client;
		t_editor_hero&        m_hero;
		t_dialog_template     m_dialog_template;
		bool                  m_modified;
		bool                  m_is_initialized;
		t_hero_class          m_hero_class;
		bool                  m_has_custom_skills;
		t_skill_masteries     m_masteries;
		bool                  m_has_custom_level;
		CEdit                 m_level_edit;
		CSpinButtonCtrl       m_level_spin;
		CButton               m_custom_level_button;
		CButton               m_custom_skills_button;
		CListBox              m_skill_list;
		CButton               m_new_button;
		CButton               m_edit_button;
		CButton               m_remove_button;
		CButton               m_remove_all_button;
	}; // SIZE(t_skills_page, 0x354)

	t_skill_type t_skills_page::get_selected_skill() const
	{
		int index = m_skill_list.GetCurSel();

		if (index == LB_ERR)
			return k_skill_none;
		return static_cast<t_skill_type>(m_skill_list.GetItemData(index));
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
		m_client.on_skills_changed(m_has_custom_skills ? &m_masteries : NULL);
	}

	void t_skills_page::select_skill(t_skill_type skill)
	{
		int index = find_item(m_skill_list, skill);

		if (index != LB_ERR)
			m_skill_list.SetCurSel(index);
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

	BEGIN_MESSAGE_MAP(t_skills_page, CPropertyPage)
		ON_BN_CLICKED(IDC_CUSTOM_EXP_LEVEL, on_custom_level_clicked)
		ON_BN_CLICKED(IDC_CUSTOM_HERO_SKILLS, on_custom_skills_clicked)
		ON_LBN_DBLCLK(IDC_HERO_SKILLS, on_double_clicked)
		ON_BN_CLICKED(IDC_EDIT_BUTTON, on_edit_clicked)
		ON_EN_KILLFOCUS(IDC_EXP_LEVEL, on_level_edited)
		ON_COMMAND(ID_MASTERY_BASIC, on_basic_clicked)
		ON_COMMAND(ID_MASTERY_ADVANCED, on_advanced_clicked)
		ON_COMMAND(ID_MASTERY_EXPERT, on_expert_clicked)
		ON_COMMAND(ID_MASTERY_MASTER, on_master_clicked)
		ON_COMMAND(ID_MASTERY_GRANDMASTER, on_grandmaster_clicked)
		ON_BN_CLICKED(IDC_NEW_BUTTON, on_new_clicked)
		ON_BN_CLICKED(IDC_REMOVE_BUTTON, on_remove_clicked)
		ON_BN_CLICKED(IDC_REMOVE_ALL_BUTTON, on_remove_all_clicked)
		ON_LBN_SELCHANGE(IDC_HERO_SKILLS, on_selection_changed)
		ON_WM_DESTROY()
		ON_WM_VKEYTOITEM()
	END_MESSAGE_MAP()

	VA(0x005246f0, 0x294)
	t_skills_page::t_skills_page(t_skills_page_client& client, t_editor_hero& hero)
		: m_client(client), m_hero(hero), m_modified(false), m_is_initialized(false), m_hero_class(hero.get_class())
	{
		create_dialog_template(IDD_HERO_SKILLS, "hero_properties_skills", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();

		t_skill_masteries const* skills = m_hero.get_skills();

		if (skills != NULL)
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

	VA(0x00524aa0, 0xaf)
	void t_skills_page::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_EXP_LEVEL, m_level_edit);
		DDX_Control(pDX, IDC_EXP_LEVEL_SPIN, m_level_spin);
		DDX_Control(pDX, IDC_CUSTOM_EXP_LEVEL, m_custom_level_button);
		DDX_Control(pDX, IDC_CUSTOM_HERO_SKILLS, m_custom_skills_button);
		DDX_Control(pDX, IDC_HERO_SKILLS, m_skill_list);
		DDX_Control(pDX, IDC_NEW_BUTTON, m_new_button);
		DDX_Control(pDX, IDC_EDIT_BUTTON, m_edit_button);
		DDX_Control(pDX, IDC_REMOVE_BUTTON, m_remove_button);
		DDX_Control(pDX, IDC_REMOVE_ALL_BUTTON, m_remove_all_button);
	}

	VA(0x00524b50, 0x108)
	BOOL t_skills_page::OnInitDialog()
	{
		m_modified = false;
		m_has_custom_level = m_hero.get_level() != k_hero_level_from_skills;
		CPropertyPage::OnInitDialog();
		m_level_edit.SetLimitText(2);
		m_level_spin.SetRange(1, k_maximum_hero_level);
		if (m_has_custom_level)
		{
			set_window_int(m_level_edit, m_hero.get_level());
			m_custom_level_button.SetCheck(BST_CHECKED);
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
		return TRUE;
	}

	void t_skills_page::init_custom_skills_button()
	{
		m_custom_skills_button.SetCheck(m_has_custom_skills);
		m_custom_skills_button.EnableWindow(m_hero_class != k_random_hero_class);
	}

	void keep_in_range(CEdit& edit, int minimum, int maximum)
	{
		int value = get_window_int(edit);

		if (value < minimum || value > maximum)
			set_window_int(edit, value < minimum ? minimum : maximum);
	}

	int limit(int value, int minimum, int maximum)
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
			return skills == NULL || *skills != m_masteries;
		return skills != NULL;
	}

	VA(0x00524c60, 0xdb)
	void t_skills_page::OnOK()
	{
		CPropertyPage::OnOK();

		bool skills_changed = have_skills_changed();
		int  level = m_has_custom_level ? limit(get_window_int(m_level_edit), 1, k_maximum_hero_level)
		                                : k_hero_level_from_skills;

		m_modified = m_modified || skills_changed || level != m_hero.get_level();
		if (skills_changed)
			write_skills();
		m_hero.set_level(level);
	}

	int t_skills_page::get_primary_skill_count() const
	{
		int result = 0;

		for (t_skill_type primary = k_skill_tactics; primary < k_primary_skill_count; enum_incr(primary))
		{
			if (m_masteries[primary] != k_mastery_none)
				result++;
		}
		return result;
	}

	VA(0x00524d40, 0xf6)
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

	VA(0x00524e40, 0x7f)
	int t_skills_page::get_default_level() const
	{
		if (m_has_custom_skills)
			return compute_default_experience_level(m_hero_class, get_skills(m_masteries));
		return 1;
	}

	VA(0x00524ec0, 0xfb)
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

	VA(0x00524fc0, 0x99)
	void t_skills_page::on_custom_level_clicked()
	{
		m_has_custom_level = !m_has_custom_level;
		m_custom_level_button.SetCheck(m_has_custom_level);
		enable_level_controls(m_has_custom_level);
		if (m_has_custom_level)
			GotoDlgCtrl(&m_level_edit);
		else
			set_window_int(m_level_edit, get_default_level());
	}

	VA(0x00525060, 0xe8)
	void t_skills_page::on_custom_skills_clicked()
	{
		m_has_custom_skills = !m_has_custom_skills;
		m_custom_skills_button.SetCheck(m_has_custom_skills);
		m_skill_list.EnableWindow(m_has_custom_skills);
		if (!m_has_custom_skills)
			init_masteries(m_masteries, m_hero_class);
		on_skills_changed();
		update_buttons();
	}

	VA(0x00525150, 0x60)
	void t_skills_page::on_double_clicked()
	{
		if (get_selected_skill() == k_skill_none)
			return;

		CPoint position;

		if (GetCursorPos(&position))
			show_mastery_menu(position);
	}

	VA(0x005251b0, 0x2e)
	void t_skills_page::on_edit_clicked()
	{
		CRect rect;

		m_edit_button.GetWindowRect(&rect);
		show_mastery_menu(CPoint(rect.left, rect.bottom));
	}

	VA(0x005251e0, 0x33)
	void t_skills_page::on_level_edited()
	{
		keep_in_range(m_level_edit, 1, k_maximum_hero_level);
	}

	VA(0x00525220, 0x100)
	void t_skills_page::on_new_clicked()
	{
		t_skill skill;

		if (!::select_skill(this, skill, get_allowed_skills()))
			return;
		raise_skill(skill.type, skill.mastery);
		on_skills_changed();
		select_skill(skill.type);
		update_buttons();
	}

	VA(0x00525320, 0x174)
	void t_skills_page::on_remove_clicked()
	{
		lower_skill(get_selected_skill(), k_mastery_none);
		on_skills_changed();
		update_buttons();
	}

	VA(0x005254a0, 0xfb)
	void t_skills_page::on_remove_all_clicked()
	{
		t_skill_type skill = get_selected_skill();

		init_masteries(m_masteries, m_hero_class);
		on_skills_changed();
		if (skill != k_skill_none)
			select_skill(skill);
		update_buttons();
	}

	VA(0x005255a0, 0x5)
	void t_skills_page::on_selection_changed()
	{
		update_buttons();
	}

	// Evidence: folded with the equal function of t_general_page at 0x00522790.
	void t_skills_page::OnDestroy()
	{
		m_is_initialized = false;
		CPropertyPage::OnDestroy();
	}

	t_skill_mastery t_skills_page::get_starting_mastery(t_skill_type skill) const
	{
		std::vector<t_skill> const&                skills = get_starting_skills(m_hero_class);
		std::vector<t_skill>::const_iterator const end = skills.end();

		for (std::vector<t_skill>::const_iterator starting_skill = skills.begin(); starting_skill != end; ++starting_skill)
		{
			if (starting_skill->type == skill)
				return starting_skill->mastery;
		}
		return k_mastery_none;
	}

	// The skills of the class stay.
	bool t_skills_page::can_remove(t_skill_type skill) const
	{
		return m_masteries[skill] != k_mastery_none && get_starting_mastery(skill) == k_mastery_none;
	}

	VA(0x005255b0, 0x1c0)
	int t_skills_page::OnVKeyToItem(UINT nKey, CListBox* pListBox, UINT nIndex)
	{
		if (nKey == VK_DELETE)
		{
			int index = m_skill_list.GetCurSel();

			if (index != LB_ERR && can_remove(static_cast<t_skill_type>(m_skill_list.GetItemData(index))))
			{
				on_remove_clicked();
				return -2;
			}
		}
		return CPropertyPage::OnVKeyToItem(nKey, pListBox, nIndex);
	}

	// The class gives a hero some skills, which cannot be lower than they are then.
	VA(0x00525770, 0x172)
	void t_skills_page::show_mastery_menu(CPoint position)
	{
		static t_external_string const* k_names[k_skill_mastery_count] = {
			&k_edit_hero_mastery_menu_basic_str,
			&k_edit_hero_mastery_menu_advanced_str,
			&k_edit_hero_mastery_menu_expert_str,
			&k_edit_hero_mastery_menu_master_str,
			&k_edit_hero_mastery_menu_grandmaster_str,
		};
		static int const k_commands[k_skill_mastery_count] = {
			ID_MASTERY_BASIC, ID_MASTERY_ADVANCED, ID_MASTERY_EXPERT, ID_MASTERY_MASTER, ID_MASTERY_GRANDMASTER,
		};
		CMenu menu;

		if (!menu.CreatePopupMenu())
			return;

		t_skill_type    skill = get_selected_skill();
		t_skill_mastery first = get_starting_mastery(skill);

		if (first < k_mastery_basic)
			first = k_mastery_basic;
		for (t_skill_mastery mastery = first; mastery < k_skill_mastery_count; enum_incr(mastery))
		{
			UINT flags = MF_STRING;

			if (mastery == m_masteries[skill])
				flags |= MF_CHECKED;
			if (!menu.AppendMenu(flags, k_commands[mastery], k_names[mastery]->c_str()))
				return;
		}
		menu.TrackPopupMenu(TPM_RIGHTBUTTON, position.x, position.y, this);
	}

	VA(0x005258f0, 0x68)
	bool t_skills_page::can_have(t_skill_type skill, t_skill_mastery mastery) const
	{
		if (mastery == k_mastery_none)
			return true;

		std::vector<t_skill> const&                requirements = get_requirements(t_skill(skill, mastery));
		std::vector<t_skill>::const_iterator const end = requirements.end();

		for (std::vector<t_skill>::const_iterator requirement = requirements.begin(); requirement != end; ++requirement)
		{
			if (m_masteries[requirement->type] < requirement->mastery || !can_have(requirement->type, requirement->mastery))
				return false;
		}
		return true;
	}

	VA(0x00525960, 0xb3)
	void t_skills_page::write_skills()
	{
		std::auto_ptr<t_skill_masteries> skills;

		if (m_has_custom_skills)
			skills = std::auto_ptr<t_skill_masteries>(new t_skill_masteries(m_masteries));
		m_hero.set_skills(skills);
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

	// Retail bug: the buttons for the selected skill stay as they are if there is none.
	VA(0x00525a20, 0x1fc)
	void t_skills_page::update_buttons()
	{
		if (m_has_custom_skills)
		{
			m_new_button.EnableWindow(can_add_skill());
			m_remove_all_button.EnableWindow(can_remove_any());

			int index = m_skill_list.GetCurSel();

			if (index != LB_ERR)
			{
				m_edit_button.EnableWindow();
				m_remove_button.EnableWindow(can_remove(static_cast<t_skill_type>(m_skill_list.GetItemData(index))));
			}
		}
		else
		{
			m_new_button.EnableWindow(FALSE);
			m_edit_button.EnableWindow(FALSE);
			m_remove_button.EnableWindow(FALSE);
			m_remove_all_button.EnableWindow(FALSE);
		}
	}

	// Every primary skill has its secondary skills below it.
	VA(0x00525c20, 0x26c)
	void t_skills_page::update_skill_list()
	{
		m_skill_list.ResetContent();
		if (m_hero_class == k_random_hero_class)
		{
			insert_item(m_skill_list, k_unknown_str, k_skill_none);
			m_skill_list.EnableWindow(FALSE);
		}
		for (t_skill_type primary = k_skill_tactics; primary < k_primary_skill_count; enum_incr(primary))
		{
			t_skill_mastery mastery = m_masteries[primary];

			if (mastery == k_mastery_none)
				continue;

			std::string text;

			::get_name(t_skill(primary, mastery)).swap(text);
			insert_item(m_skill_list, text, primary);
			for (t_skill_type secondary = k_skill_offense; secondary < k_skill_type_count; enum_incr(secondary))
			{
				if (get_primary_skill(secondary) != primary || m_masteries[secondary] == k_mastery_none)
					continue;
				::get_name(t_skill(secondary, m_masteries[secondary])).swap(text);
				insert_item(m_skill_list, "    " + text, secondary);
			}
		}
		m_skill_list.EnableWindow(m_has_custom_skills);
	}

	VA(0x00525e90, 0x74)
	void t_skills_page::raise_skill(t_skill_type skill, t_skill_mastery mastery)
	{
		std::vector<t_skill> const&                requirements = get_requirements(t_skill(skill, mastery));
		std::vector<t_skill>::const_iterator const end = requirements.end();

		for (std::vector<t_skill>::const_iterator requirement = requirements.begin(); requirement != end; ++requirement)
		{
			if (m_masteries[requirement->type] < requirement->mastery)
				raise_skill(requirement->type, requirement->mastery);
		}
		m_masteries[skill] = mastery;
	}

	class t_spells_page : public CPropertyPage
	{
	public:
		t_spells_page(t_editor_hero& hero);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();

	private:
		t_editor_hero::t_spell_set get_checked_spells();
		void init_spell_list();

		t_editor_hero&    m_hero;
		t_dialog_template m_dialog_template;
		bool              m_modified;
		CCheckListBox     m_spell_list;
	}; // SIZE(t_spells_page, 0xdc)

	VA(0x00525f10, 0x12b)
	t_spells_page::t_spells_page(t_editor_hero& hero)
		: m_hero(hero), m_modified(false)
	{
		create_dialog_template(IDD_HERO_SPELLS, "hero_properties_spells", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	VA(0x005260c0, 0x19)
	void t_spells_page::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_HERO_SPELLS, m_spell_list);
	}

	VA(0x005260e0, 0x16)
	BOOL t_spells_page::OnInitDialog()
	{
		CPropertyPage::OnInitDialog();
		init_spell_list();
		return TRUE;
	}

	t_editor_hero::t_spell_set t_spells_page::get_checked_spells()
	{
		t_editor_hero::t_spell_set result;
		int                        count = m_spell_list.GetCount();

		for (int i = 0; i < count; i++)
			result.set(m_spell_list.GetItemData(i), m_spell_list.GetCheck(i) != BST_UNCHECKED);
		return result;
	}

	VA(0x00526100, 0x139)
	void t_spells_page::OnOK()
	{
		CPropertyPage::OnOK();

		t_editor_hero::t_spell_set spells = get_checked_spells();
		bool                       spells_changed = spells != m_hero.get_spells();

		m_modified = m_modified || spells_changed;
		if (spells_changed)
			m_hero.set_spells(spells);
	}

	VA(0x00526240, 0x259)
	void t_spells_page::init_spell_list()
	{
		CRect rect;

		m_spell_list.GetClientRect(&rect);
		m_spell_list.SetColumnWidth(rect.Width() / 2);

		t_editor_hero::t_spell_set const& spells = m_hero.get_spells();

		for (t_spell spell = k_spell_acid; spell < k_spell_count; enum_incr(spell))
		{
			if (!spell_is(spell, k_spell_property_teachable))
				continue;

			int index = insert_item(m_spell_list, get_spell_name(spell).c_str(), spell);

			m_spell_list.SetCheck(index, spells.test(spell));
		}
	}

	// The first two controls have the names of an older version. The user reads "Attack Bonus" and
	// "Defense Bonus", and that is where the game applies them.
	//
	// Evidence: dialog 272 has the keys %damage_label and %hit_point_label for these two texts.
	class t_bonuses_page : public CPropertyPage
	{
	public:
		t_bonuses_page(t_editor_hero& hero);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_damage_edited();
		afx_msg void on_hit_points_edited();
		afx_msg void on_speed_edited();
		afx_msg void on_spell_points_edited();
		afx_msg void OnDestroy();
		DECLARE_MESSAGE_MAP()

	private:
		t_editor_hero&    m_hero;
		t_dialog_template m_dialog_template;
		bool              m_modified;
		bool              m_is_initialized;
		CEdit             m_damage_edit;
		CSpinButtonCtrl   m_damage_spin;
		CEdit             m_hit_point_edit;
		CSpinButtonCtrl   m_hit_point_spin;
		CEdit             m_spell_point_edit;
		CSpinButtonCtrl   m_spell_point_spin;
		CEdit             m_speed_edit;
		CSpinButtonCtrl   m_speed_spin;
	}; // SIZE(t_bonuses_page, 0x278)

	BEGIN_MESSAGE_MAP(t_bonuses_page, CPropertyPage)
		ON_EN_KILLFOCUS(IDC_DAMAGE_BONUS, on_damage_edited)
		ON_EN_KILLFOCUS(IDC_HIT_POINT_BONUS, on_hit_points_edited)
		ON_EN_KILLFOCUS(IDC_SPELL_POINT_BONUS, on_spell_points_edited)
		ON_EN_KILLFOCUS(IDC_SPEED_BONUS, on_speed_edited)
		ON_WM_DESTROY()
	END_MESSAGE_MAP()

	VA(0x005264b0, 0x1a7)
	t_bonuses_page::t_bonuses_page(t_editor_hero& hero)
		: m_hero(hero), m_modified(false), m_is_initialized(false)
	{
		create_dialog_template(IDD_HERO_BONUSES, "hero_properties_bonuses", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	VA(0x00526750, 0x9d)
	void t_bonuses_page::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_DAMAGE_BONUS, m_damage_edit);
		DDX_Control(pDX, IDC_DAMAGE_BONUS_SPIN, m_damage_spin);
		DDX_Control(pDX, IDC_HIT_POINT_BONUS, m_hit_point_edit);
		DDX_Control(pDX, IDC_HIT_POINT_BONUS_SPIN, m_hit_point_spin);
		DDX_Control(pDX, IDC_SPELL_POINT_BONUS, m_spell_point_edit);
		DDX_Control(pDX, IDC_SPELL_POINT_BONUS_SPIN, m_spell_point_spin);
		DDX_Control(pDX, IDC_SPEED_BONUS, m_speed_edit);
		DDX_Control(pDX, IDC_SPEED_BONUS_SPIN, m_speed_spin);
	}

	VA(0x005267f0, 0x102)
	BOOL t_bonuses_page::OnInitDialog()
	{
		m_modified = false;
		CPropertyPage::OnInitDialog();
		m_is_initialized = true;
		m_damage_edit.SetLimitText(2);
		m_damage_spin.SetRange(0, k_maximum_hero_bonus);
		set_window_int(m_damage_edit, m_hero.get_bonus(t_editor_hero::k_bonus_attack));
		m_hit_point_edit.SetLimitText(2);
		m_hit_point_spin.SetRange(0, k_maximum_hero_bonus);
		set_window_int(m_hit_point_edit, m_hero.get_bonus(t_editor_hero::k_bonus_defense));
		m_spell_point_edit.SetLimitText(2);
		m_spell_point_spin.SetRange(0, k_maximum_hero_bonus);
		set_window_int(m_spell_point_edit, m_hero.get_bonus(t_editor_hero::k_bonus_spell_points));
		m_speed_edit.SetLimitText(2);
		m_speed_spin.SetRange(0, k_maximum_hero_bonus);
		set_window_int(m_speed_edit, m_hero.get_bonus(t_editor_hero::k_bonus_speed));
		return FALSE;
	}

	VA(0x00526900, 0xe3)
	void t_bonuses_page::OnOK()
	{
		CPropertyPage::OnOK();

		int damage = limit(get_window_int(m_damage_edit), 0, k_maximum_hero_bonus);
		int hit_points = limit(get_window_int(m_hit_point_edit), 0, k_maximum_hero_bonus);
		int spell_points = limit(get_window_int(m_spell_point_edit), 0, k_maximum_hero_bonus);
		int speed = limit(get_window_int(m_speed_edit), 0, k_maximum_hero_bonus);

		m_modified = m_modified || damage != m_hero.get_bonus(t_editor_hero::k_bonus_attack)
		            || hit_points != m_hero.get_bonus(t_editor_hero::k_bonus_defense)
		            || spell_points != m_hero.get_bonus(t_editor_hero::k_bonus_spell_points)
		            || speed != m_hero.get_bonus(t_editor_hero::k_bonus_speed);
		m_hero.set_bonus(t_editor_hero::k_bonus_attack, damage);
		m_hero.set_bonus(t_editor_hero::k_bonus_defense, hit_points);
		m_hero.set_bonus(t_editor_hero::k_bonus_spell_points, spell_points);
		m_hero.set_bonus(t_editor_hero::k_bonus_speed, speed);
	}

	void limit_bonus(CEdit& edit)
	{
		keep_in_range(edit, 0, k_maximum_hero_bonus);
	}

	VA(0x005269f0, 0x2f)
	void t_bonuses_page::on_damage_edited()
	{
		limit_bonus(m_damage_edit);
	}

	VA(0x00526a20, 0x2f)
	void t_bonuses_page::on_hit_points_edited()
	{
		limit_bonus(m_hit_point_edit);
	}

	VA(0x00526a50, 0x2f)
	void t_bonuses_page::on_speed_edited()
	{
		limit_bonus(m_speed_edit);
	}

	VA(0x00526a80, 0x2f)
	void t_bonuses_page::on_spell_points_edited()
	{
		limit_bonus(m_spell_point_edit);
	}

	VA(0x00526ab0, 0xc)
	void t_bonuses_page::OnDestroy()
	{
		m_is_initialized = false;
		CPropertyPage::OnDestroy();
	}

	class t_hero_sheet : public CPropertySheet, private t_general_page_client, private t_skills_page_client
	{
	public:
		t_hero_sheet(CWnd* parent, t_editor_hero& hero, t_edit_script_context_info const& context, std::string const& title);
		virtual ~t_hero_sheet();

		bool is_modified() const
		{
			return m_general_page->is_modified() || m_skills_page->is_modified() || m_artifacts_page->is_modified()
			       || m_spells_page->is_modified() || m_bonuses_page->is_modified() || m_ai_data_page->is_modified()
			       || m_events_page->is_modified();
		}

		virtual void disable_ok_button();
		virtual void enable_ok_button();
		virtual void on_hero_class_changed(t_hero_class old_class, t_hero_class new_class);
		virtual void on_skills_changed(t_skill_masteries const* skills);

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		typedef t_complex_scriptable_properties_events_page<t_editor_abstract_scriptable_hero> t_events_page;

		std::string                          m_title; // empty: the usual one
		CButton                              m_ok_button;
		int                                  m_ok_button_disable_count;
		t_owned_ptr<t_general_page>          m_general_page;
		t_owned_ptr<t_skills_page>           m_skills_page;
		t_owned_ptr<t_artifacts_page>        m_artifacts_page;
		t_owned_ptr<t_spells_page>           m_spells_page;
		t_owned_ptr<t_bonuses_page>          m_bonuses_page;
		t_owned_ptr<t_events_page>           m_events_page;
		t_owned_ptr<t_ai_data_property_page> m_ai_data_page;
	}; // SIZE(t_hero_sheet, 0xfc)

	VA(0x00526ac0, 0x436)
	t_hero_sheet::t_hero_sheet(CWnd* parent, t_editor_hero& hero, t_edit_script_context_info const& context,
	                           std::string const& title)
		: CPropertySheet(replace_keywords(k_object_properties_fmt_str, "%type_name", k_hero_str).c_str(), parent), m_title(title),
		  m_general_page(new t_general_page(*this, hero)), m_skills_page(new t_skills_page(*this, hero)),
		  m_artifacts_page(new t_artifacts_page(hero)), m_spells_page(new t_spells_page(hero)),
		  m_bonuses_page(new t_bonuses_page(hero)), m_events_page(new t_events_page(hero, context)),
		  m_ai_data_page(
			  new t_ai_data_property_page(hero.get_ai_importance(), bound_handler(hero, &t_editor_hero::set_ai_importance)))
	{
		m_psh.dwFlags |= PSH_NOAPPLYNOW;
		AddPage(m_general_page.get());
		AddPage(m_skills_page.get());
		AddPage(m_artifacts_page.get());
		AddPage(m_spells_page.get());
		AddPage(m_bonuses_page.get());
		AddPage(m_events_page.get());
		AddPage(m_ai_data_page.get());
	}

	VA(0x00526f50, 0x1d2)
	t_hero_sheet::~t_hero_sheet()
	{
		RemovePage(m_ai_data_page.get());
		RemovePage(m_events_page.get());
		RemovePage(m_bonuses_page.get());
		RemovePage(m_spells_page.get());
		RemovePage(m_artifacts_page.get());
		RemovePage(m_skills_page.get());
		RemovePage(m_general_page.get());
	}

	VA(0x00527130, 0x16)
	void t_hero_sheet::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDOK, m_ok_button);
	}

	VA(0x00527150, 0x46)
	BOOL t_hero_sheet::OnInitDialog()
	{
		BOOL result = CPropertySheet::OnInitDialog();

		UpdateData(FALSE);
		m_ok_button_disable_count = 0;
		if (!m_title.empty())
			SetTitle(m_title.c_str());
		return result;
	}

	VA(0x005271a0, 0x17)
	void t_hero_sheet::disable_ok_button()
	{
		if (m_ok_button_disable_count++ == 0)
			m_ok_button.EnableWindow(FALSE);
	}

	VA(0x005271c0, 0x14)
	void t_hero_sheet::enable_ok_button()
	{
		if (--m_ok_button_disable_count == 0)
			m_ok_button.EnableWindow();
	}

	VA(0x005271e0, 0xfb)
	void t_hero_sheet::on_hero_class_changed(t_hero_class, t_hero_class new_class)
	{
		m_skills_page->set_hero_class(new_class);
	}

	VA(0x005272e0, 0x36)
	void t_hero_sheet::on_skills_changed(t_skill_masteries const* skills)
	{
		m_general_page->on_skills_changed(skills);
	}
}

VA(0x00527320, 0x126)
std::auto_ptr<t_editor_hero> create_hero(CWnd* parent, t_edit_script_context_info const& context, std::string const& title)
{
	std::auto_ptr<t_editor_hero> hero(new t_editor_hero(k_random_hero_class, k_gender_unknown));
	t_hero_sheet                 sheet(parent, *hero, context, title);

	if (sheet.DoModal() != IDOK)
		return std::auto_ptr<t_editor_hero>();
	return hero;
}

VA(0x00527450, 0xe7)
bool edit_hero(CWnd* parent, t_editor_hero& hero, t_edit_script_context_info const& context, std::string const& title)
{
	t_hero_sheet sheet(parent, hero, context, title);

	return sheet.DoModal() == IDOK && sheet.is_modified();
}
