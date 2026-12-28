#include "stdafx.h"

#include "edit_adventure_map.h"

#include <list>
#include <map>
#include <vector>

#include "artifact_ai_importance_map.h"
#include "artifact_properties.h"
#include "campaign_editor_strings.h"
#include "counted_ptr.h"
#include "create_editor_artifact.h"
#include "dialog_template_data.h"
#include "edit_global_event.h"
#include "editor_adventure_map.h"
#include "editor_artifact.h"
#include "editor_global_event.h"
#include "editor_obelisk_data.h"
#include "external_string.h"
#include "format_string.h"
#include "handler.h"
#include "listbox_with_delete_handler.h"
#include "material_names.h"
#include "mfc_control_item_insert_failure.h"
#include "named_event_list_dialog.h"
#include "obelisk_color_names.h"
#include "owned_ptr.h"
#include "replace_keywords.h"
#include "resource.h"
#include "script_context_type.h"
#include "select_spell.h"
#include "spell_ai_importance_map.h"
#include "spell_properties.h"
#include "timed_event_list_dialog.h"

// Evidence: the names of the classes stand in the type information. The names of the functions and
// of the members are ours.
namespace
{
	// The list does not draw itself again while such an object lives.
	class t_redraw_lock
	{
	public:
		t_redraw_lock(CWnd& window) : m_window(window)
		{
			window.SetRedraw(false);
		}
		~t_redraw_lock()
		{
			m_window.SetRedraw(true);
		}

	private:
		CWnd& m_window;
	};

	// Which artifact a line of the list of important artifacts stands for. A parchment and a scroll
	// have an importance for each spell.
	class t_artifact_ai_importance_listbox_index : public t_counted_object
	{
	public:
		enum t_type
		{
			k_artifact,
			k_parchment,
			k_scroll
		};

		t_artifact_type get_artifact() const
		{
			return m_artifact;
		}
		t_spell get_spell() const
		{
			return m_spell;
		}
		t_type get_type() const
		{
			return m_type;
		}
		void set_artifact(t_artifact_type artifact)
		{
			m_type = k_artifact;
			m_artifact = artifact;
		}
		void set_parchment(t_spell spell)
		{
			m_type = k_parchment;
			m_spell = spell;
		}
		void set_scroll(t_spell spell)
		{
			m_type = k_scroll;
			m_spell = spell;
		}
		void set_spell(t_type type, t_spell spell)
		{
			m_type = type;
			m_spell = spell;
		}

	private:
		t_type          m_type;
		t_artifact_type m_artifact;
		t_spell         m_spell;
	}; // SIZE(t_artifact_ai_importance_listbox_index, 0x14)

	typedef t_counted_ptr<t_artifact_ai_importance_listbox_index> t_artifact_ai_importance_listbox_index_ptr;

	inline bool operator==(t_artifact_ai_importance_listbox_index const& left,
	                       t_artifact_ai_importance_listbox_index const& right)
	{
		if (left.get_type() != right.get_type())
			return false;
		if (left.get_type() == t_artifact_ai_importance_listbox_index::k_artifact)
			return left.get_artifact() == right.get_artifact();
		return left.get_spell() == right.get_spell();
	}

	// Lets the user add an artifact to one of the maps.
	class t_artifact_ai_importance_dialog : public CDialog
	{
	public:
		t_artifact_ai_importance_dialog(CWnd* parent, t_artifact_ai_importance_map& artifacts,
		                                t_spell_ai_importance_map& parchments, t_spell_ai_importance_map& scrolls);

		t_artifact_ai_importance_listbox_index_ptr get_index() const // of what was added
		{
			return m_index;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_artifact_double_clicked();
		DECLARE_MESSAGE_MAP()

	private:
		CListBox                                   m_artifact_list;
		CComboBox                                  m_importance_box;
		t_artifact_ai_importance_listbox_index_ptr m_index;
		t_artifact_ai_importance_map&              m_artifacts;
		t_dialog_template                          m_template;
		t_spell_ai_importance_map&                 m_parchments;
		t_spell_ai_importance_map&                 m_scrolls;
	}; // SIZE(t_artifact_ai_importance_dialog, 0xe8)

	BEGIN_MESSAGE_MAP(t_artifact_ai_importance_dialog, CDialog)
		ON_LBN_DBLCLK(IDC_ARTIFACT_LIST, on_artifact_double_clicked)
	END_MESSAGE_MAP()

	VA(0x004e9bf0, 0x178)
	t_artifact_ai_importance_dialog::t_artifact_ai_importance_dialog(CWnd* parent, t_artifact_ai_importance_map& artifacts,
	                                                                 t_spell_ai_importance_map& parchments,
	                                                                 t_spell_ai_importance_map& scrolls)
		: m_artifacts(artifacts), m_parchments(parchments), m_scrolls(scrolls)
	{
		t_dialog_template_data data(IDD_ARTIFACT_AI_IMPORTANCE);

		translate(data, "artifact_ai_importance");
		data.create_template(m_template);
		InitModalIndirect(m_template.get(), parent);
	}

	VA(0x004e9e20, 0x2e)
	void t_artifact_ai_importance_dialog::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_ARTIFACT_LIST, m_artifact_list);
		DDX_Control(pDX, IDC_AI_IMPORTANCE, m_importance_box);
	}

	VA(0x004e9e50, 0x223)
	BOOL t_artifact_ai_importance_dialog::OnInitDialog()
	{
		CDialog::OnInitDialog();

		bool has_artifacts = false;

		for (t_artifact_type type = t_artifact_type(0); type < k_artifact_type_count; type = t_artifact_type(type + 1))
		{
			if (is_cut(type))
				continue;
			if (type == k_artifact_parchment || type == k_artifact_scroll)
			{
				t_spell_ai_importance_map& spells = type == k_artifact_parchment ? m_parchments : m_scrolls;
				bool                       has_free_spell = false;

				for (t_spell spell = t_spell(0); !has_free_spell && spell != k_spell_count; spell = t_spell(spell + 1))
				{
					if (spell_is(spell, k_spell_property_teachable) && spells.find(spell) == spells.end())
						has_free_spell = true;
				}
				if (!has_free_spell)
					continue;
			}
			else
			{
				if (m_artifacts.find(type) != m_artifacts.end())
					continue;
			}
			insert_item(m_artifact_list, get_artifact_type_name(type), type);
			has_artifacts = true;
		}
		if (!has_artifacts)
		{
			MessageBox(k_no_more_artifacts_for_ai_importance_str.c_str(), 0, MB_ICONWARNING);
			EndDialog(IDCANCEL);
		}
		else
		{
			m_artifact_list.SetCurSel(0);
			insert_item(m_importance_box, k_ai_importance_high_str, k_ai_importance_high);
			insert_item(m_importance_box, k_ai_importance_vital_str, k_ai_importance_vital);
			select_item(m_importance_box, k_ai_importance_high);
		}
		return true;
	}

	VA(0x004ea080, 0x272)
	void t_artifact_ai_importance_dialog::OnOK()
	{
		int index = m_artifact_list.GetCurSel();

		if (index != LB_ERR)
		{
			t_artifact_type type = static_cast<t_artifact_type>(m_artifact_list.GetItemData(index));

			index = m_importance_box.GetCurSel();
			if (index != CB_ERR)
			{
				t_ai_importance importance = static_cast<t_ai_importance>(m_importance_box.GetItemData(index));

				if (type == k_artifact_parchment || type == k_artifact_scroll)
				{
					t_spell_ai_importance_map& spells = type == k_artifact_parchment ? m_parchments : m_scrolls;
					std::bitset<k_spell_count> allowed_spells;

					allowed_spells.set();
					for (t_spell_ai_importance_map::iterator used = spells.begin(); used != spells.end(); ++used)
						allowed_spells.reset(used->first);
					for (t_spell spell = t_spell(0); spell < k_spell_count; spell = t_spell(spell + 1))
					{
						if (!spell_is(spell, k_spell_property_teachable))
							allowed_spells.reset(spell);
					}
					if (allowed_spells.any())
					{
						spell = k_spell_none;
						if (select_spell(this, spell, allowed_spells))
						{
							t_spell_ai_importance_map::iterator position
								= spells.insert(t_spell_ai_importance_map::value_type(spell, importance)).first;

							m_index = new t_artifact_ai_importance_listbox_index;
							if (type == k_artifact_scroll)
								m_index->set_spell(t_artifact_ai_importance_listbox_index::k_scroll, position->first);
							else
								m_index->set_spell(t_artifact_ai_importance_listbox_index::k_parchment, position->first);
							CDialog::OnOK();
							return;
						}
					}
				}
				else
				{
					t_artifact_ai_importance_map::iterator position
						= m_artifacts.insert(t_artifact_ai_importance_map::value_type(type, importance)).first;

					m_index = new t_artifact_ai_importance_listbox_index;
					m_index->set_artifact(position->first);
					CDialog::OnOK();
					return;
				}
			}
		}
		EndDialog(IDCANCEL);
	}

	VA(0x004ea330, 0x27)
	void t_artifact_ai_importance_dialog::on_artifact_double_clicked()
	{
		if (m_artifact_list.GetCurSel() != LB_ERR)
			OnOK();
	}

	// The artifacts that the computer's players want more than others.
	class t_artifact_ai_importance_page : public CPropertyPage
	{
	public:
		t_artifact_ai_importance_page(t_editor_adventure_map& map);

		bool is_changed() const
		{
			return m_changed;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_add_clicked();
		afx_msg void on_artifact_double_clicked();
		afx_msg void on_edit_clicked();
		afx_msg void on_high_selected();
		afx_msg void on_remove_clicked();
		afx_msg void on_selection_changed();
		afx_msg void on_vital_selected();
		afx_msg int  OnVKeyToItem(UINT nKey, CListBox* pListBox, UINT nIndex);
		DECLARE_MESSAGE_MAP()

	private:
		void fill_list();
		void select(t_artifact_ai_importance_listbox_index_ptr const& index);
		void set_importance(t_ai_importance importance); // of the selected artifact
		void show_importance_menu(int x, int y);
		void update_buttons()
		{
			bool is_selected = m_artifact_list.GetCurSel() != LB_ERR;

			m_edit_button.EnableWindow(is_selected);
			m_remove_button.EnableWindow(is_selected);
		}

		CListBox                                                m_artifact_list;
		CButton                                                 m_edit_button;
		CButton                                                 m_remove_button;
		t_editor_adventure_map&                                 m_map;
		t_artifact_ai_importance_map                            m_artifacts;
		t_dialog_template                                       m_template;
		std::vector<t_artifact_ai_importance_listbox_index_ptr> m_indices; // of the lines of the list
		bool                                                    m_changed;
		t_spell_ai_importance_map                               m_parchments;
		t_spell_ai_importance_map                               m_scrolls;
	}; // SIZE(t_artifact_ai_importance_page, 0x18c)

	BEGIN_MESSAGE_MAP(t_artifact_ai_importance_page, CPropertyPage)
		ON_LBN_DBLCLK(IDC_AI_IMPORTANCE_LIST, on_artifact_double_clicked)
		ON_LBN_SELCHANGE(IDC_AI_IMPORTANCE_LIST, on_selection_changed)
		ON_BN_CLICKED(IDC_ADD_AI_IMPORTANCE, on_add_clicked)
		ON_BN_CLICKED(IDC_EDIT_BUTTON, on_edit_clicked)
		ON_BN_CLICKED(IDC_REMOVE_BUTTON, on_remove_clicked)
		ON_COMMAND(ID_AI_IMPORTANCE_HIGH, on_high_selected)
		ON_COMMAND(ID_AI_IMPORTANCE_VITAL, on_vital_selected)
		ON_WM_VKEYTOITEM()
	END_MESSAGE_MAP()

	VA(0x004ea370, 0x19d)
	t_artifact_ai_importance_page::t_artifact_ai_importance_page(t_editor_adventure_map& map)
		: m_map(map), m_artifacts(map.get_artifact_ai_importance_map()), m_changed(false),
		  m_parchments(map.get_parchment_ai_importance_map()), m_scrolls(map.get_scroll_ai_importance_map())
	{
		create_dialog_template(IDD_MAP_PROPERTIES_ARTIFACT_AI_IMPORTANCE, "map_properties_artifact_ai_importance", m_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_template.get();
	}

	VA(0x004ea9c0, 0x8a3)
	void t_artifact_ai_importance_page::fill_list()
	{
		t_redraw_lock lock(m_artifact_list);

		m_artifact_list.ResetContent();
		m_indices.clear();
		m_indices.reserve(m_artifacts.size() + m_parchments.size() + m_scrolls.size());

		t_artifact_ai_importance_listbox_index_ptr index;

		for (t_artifact_ai_importance_map::const_iterator i = m_artifacts.begin(); i != m_artifacts.end(); ++i)
		{
			std::string text = replace_keywords(k_artifact_ai_importance_format_str, "%artifact", get_artifact_type_name(i->first), "%importance",
			                                    i->second == k_ai_importance_high ? k_ai_importance_high_str
			                                                                      : k_ai_importance_vital_str);

			index = new t_artifact_ai_importance_listbox_index;
			index->set_artifact(i->first);
			m_indices.push_back(index);
			insert_item(m_artifact_list, text, m_indices.size() - 1);
		}

		std::auto_ptr<t_editor_artifact> parchment = create_artifact(k_artifact_parchment);
		t_editor_spell_artifact*         spell_parchment = dynamic_cast<t_editor_spell_artifact*>(parchment.get());

		if (!spell_parchment)
			return;
		for (t_spell_ai_importance_map::const_iterator j = m_parchments.begin(); j != m_parchments.end(); ++j)
		{
			spell_parchment->set_spell(j->first);

			std::string text = replace_keywords(k_artifact_ai_importance_format_str, "%artifact", spell_parchment->get_name(), "%importance",
			                                    j->second == k_ai_importance_high ? k_ai_importance_high_str
			                                                                      : k_ai_importance_vital_str);

			index = new t_artifact_ai_importance_listbox_index;
			index->set_parchment(j->first);
			m_indices.push_back(index);
			insert_item(m_artifact_list, text, m_indices.size() - 1);
		}

		std::auto_ptr<t_editor_artifact> scroll = create_artifact(k_artifact_scroll);
		t_editor_spell_artifact*         spell_scroll = dynamic_cast<t_editor_spell_artifact*>(scroll.get());

		if (!spell_scroll)
			return;
		for (t_spell_ai_importance_map::const_iterator k = m_scrolls.begin(); k != m_scrolls.end(); ++k)
		{
			spell_scroll->set_spell(k->first);

			std::string text = replace_keywords(k_artifact_ai_importance_format_str, "%artifact", spell_scroll->get_name(), "%importance",
			                                    k->second == k_ai_importance_high ? k_ai_importance_high_str
			                                                                      : k_ai_importance_vital_str);

			index = new t_artifact_ai_importance_listbox_index;
			index->set_scroll(k->first);
			m_indices.push_back(index);
			insert_item(m_artifact_list, text, m_indices.size() - 1);
		}
	}

	VA(0x004eb290, 0x1c6)
	void t_artifact_ai_importance_page::set_importance(t_ai_importance importance)
	{
		int selection = m_artifact_list.GetCurSel();

		if (selection == LB_ERR)
			return;

		t_artifact_ai_importance_listbox_index_ptr index;

		index = m_indices[m_artifact_list.GetItemData(selection)];
		if (index->get_type() == t_artifact_ai_importance_listbox_index::k_artifact)
		{
			t_artifact_ai_importance_map::iterator position = m_artifacts.find(index->get_artifact());

			if (position == m_artifacts.end())
				return;
			if (position->second == importance)
				return;
			position->second = importance;
		}
		else
		{
			t_spell                    spell = index->get_spell();
			t_spell_ai_importance_map& spells
				= index->get_type() == t_artifact_ai_importance_listbox_index::k_parchment ? m_parchments : m_scrolls;
			t_spell_ai_importance_map::iterator position = spells.find(spell);

			if (position == spells.end())
				return;
			if (position->second == importance)
				return;
			position->second = importance;
		}
		fill_list();
		select(index);
	}

	VA(0x004eb460, 0xfe)
	void t_artifact_ai_importance_page::show_importance_menu(int x, int y)
	{
		CMenu menu;

		if (menu.CreatePopupMenu()
		    && menu.AppendMenu(MF_STRING, ID_AI_IMPORTANCE_HIGH, k_ai_importance_high_str.c_str())
		    && menu.AppendMenu(MF_STRING, ID_AI_IMPORTANCE_VITAL, k_ai_importance_vital_str.c_str()))
			menu.TrackPopupMenu(TPM_LEFTALIGN, x, y, this);
	}

	VA(0x004eb560, 0x43)
	void t_artifact_ai_importance_page::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_AI_IMPORTANCE_LIST, m_artifact_list);
		DDX_Control(pDX, IDC_EDIT_BUTTON, m_edit_button);
		DDX_Control(pDX, IDC_REMOVE_BUTTON, m_remove_button);
	}

	VA(0x004eb5b0, 0x12e)
	void t_artifact_ai_importance_page::on_add_clicked()
	{
		t_artifact_ai_importance_dialog dialog(this, m_artifacts, m_parchments, m_scrolls);

		if (dialog.DoModal() == IDOK)
		{
			fill_list();
			select(dialog.get_index());
		}
	}

	VA(0x004eb700, 0x2e)
	void t_artifact_ai_importance_page::on_edit_clicked()
	{
		CRect rect;

		m_edit_button.GetWindowRect(&rect);
		show_importance_menu(rect.left, rect.bottom);
	}

	VA(0x004eb730, 0x8)
	void t_artifact_ai_importance_page::on_high_selected()
	{
		set_importance(k_ai_importance_high);
	}

	VA(0x004eb740, 0x8)
	void t_artifact_ai_importance_page::on_vital_selected()
	{
		set_importance(k_ai_importance_vital);
	}

	VA(0x004eb750, 0x46)
	void t_artifact_ai_importance_page::on_artifact_double_clicked()
	{
		if (m_artifact_list.GetCurSel() != LB_ERR)
		{
			CPoint point;

			if (GetCursorPos(&point))
				show_importance_menu(point.x, point.y);
		}
	}

	VA(0x004eb7a0, 0x4b)
	void t_artifact_ai_importance_page::on_selection_changed()
	{
		update_buttons();
	}

	VA(0x004eb7f0, 0x25a)
	void t_artifact_ai_importance_page::on_remove_clicked()
	{
		int selection = m_artifact_list.GetCurSel();

		if (selection == LB_ERR)
			return;

		t_artifact_ai_importance_listbox_index_ptr index;

		index = m_indices[m_artifact_list.GetItemData(selection)];

		int neighbor_selection = selection + 1;

		if (neighbor_selection >= m_artifact_list.GetCount())
			neighbor_selection = selection - 1;

		t_artifact_ai_importance_listbox_index_ptr neighbor;

		if (neighbor_selection >= 0)
			neighbor = m_indices[m_artifact_list.GetItemData(neighbor_selection)];
		switch (index->get_type())
		{
		case t_artifact_ai_importance_listbox_index::k_artifact:
			m_artifacts.erase(index->get_artifact());
			break;
		case t_artifact_ai_importance_listbox_index::k_parchment:
			m_parchments.erase(index->get_spell());
			break;
		case t_artifact_ai_importance_listbox_index::k_scroll:
			m_scrolls.erase(index->get_spell());
			break;
		}
		fill_list();
		select(neighbor);
	}

	VA(0x004eba50, 0x77)
	BOOL t_artifact_ai_importance_page::OnInitDialog()
	{
		CPropertyPage::OnInitDialog();
		fill_list();
		m_artifact_list.SetCurSel(0);
		update_buttons();
		m_changed = false;
		return true;
	}

	VA(0x004ebad0, 0x185)
	void t_artifact_ai_importance_page::OnOK()
	{
		CPropertyPage::OnOK();

		t_artifact_ai_importance_map const& artifacts = m_map.get_artifact_ai_importance_map();

		if (artifacts != m_artifacts)
		{
			m_changed = true;
			m_map.set_artifact_ai_importance_map(m_artifacts);
		}

		t_spell_ai_importance_map const& parchments = m_map.get_parchment_ai_importance_map();

		if (parchments != m_parchments)
		{
			m_changed = true;
			m_map.set_parchment_ai_importance_map(m_parchments);
		}

		t_spell_ai_importance_map const& scrolls = m_map.get_scroll_ai_importance_map();

		if (scrolls != m_scrolls)
		{
			m_changed = true;
			m_map.set_scroll_ai_importance_map(m_scrolls);
		}
	}

	VA(0x004ebc60, 0x29)
	int t_artifact_ai_importance_page::OnVKeyToItem(UINT nKey, CListBox* pListBox, UINT nIndex)
	{
		if (nKey == VK_DELETE)
			on_remove_clicked();
		return CPropertyPage::OnVKeyToItem(nKey, pListBox, nIndex);
	}

	VA(0x004ebc90, 0x146)
	void t_artifact_ai_importance_page::select(t_artifact_ai_importance_listbox_index_ptr const& index)
	{
		if (index == 0)
		{
			m_artifact_list.SetCurSel(-1);
			update_buttons();
			return;
		}

		int i;
		int count;

		for (i = 0, count = m_artifact_list.GetCount(); i < count; i++)
		{
			t_artifact_ai_importance_listbox_index const& other = *m_indices[m_artifact_list.GetItemData(i)];

			if (other == *index)
				break;
		}
		if (i < count)
			m_artifact_list.SetCurSel(i);
		else
			m_artifact_list.SetCurSel(-1);
		update_buttons();
	}

	enum t_map_event_category
	{
		k_map_event_category_timed,
		k_map_event_category_triggerable,
		k_map_event_category_continuous,
		k_map_event_category_placed,

		k_map_event_category_count
	};

	std::string get_map_event_category_name(t_map_event_category category);

	// The events that belong to the whole map.
	class t_events_page : public CPropertyPage
	{
	public:
		t_events_page(t_editor_adventure_map& map, t_edit_script_context_info const& context);

		bool is_changed() const
		{
			return m_changed;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_category_selected();
		DECLARE_MESSAGE_MAP()

	private:
		void create_event_lists();
		void init_category_box();

		t_dialog_template                                m_template;
		t_editor_adventure_map&                          m_map;
		t_edit_script_context_info const&                m_context;
		bool                                             m_changed;
		t_editor_adventure_map::t_timed_event_list       m_timed_events;
		t_editor_adventure_map::t_triggerable_event_list m_triggerable_events;
		t_editor_adventure_map::t_continuous_event_list  m_continuous_events;
		t_editor_adventure_map::t_placed_event_list      m_placed_events;
		int                                              m_category; // the list that can be seen
		CComboBox                                        m_category_box;
		t_owned_ptr<CDialog>                             m_event_lists[k_map_event_category_count];
	}; // SIZE(t_events_page, 0x12c)

	BEGIN_MESSAGE_MAP(t_events_page, CPropertyPage)
		ON_CBN_SELCHANGE(IDC_EVENT_CATEGORY, on_category_selected)
	END_MESSAGE_MAP()

	VA(0x004ebdf0, 0x1c1)
	t_events_page::t_events_page(t_editor_adventure_map& map, t_edit_script_context_info const& context)
		: m_map(map), m_context(context), m_changed(false)
	{
		create_dialog_template(IDD_MAP_PROPERTIES_EVENTS, "map_properties_events", m_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_template.get();
	}

	VA(0x004ec270, 0x19)
	void t_events_page::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_EVENT_CATEGORY, m_category_box);
	}

	VA(0x004ec290, 0x2bf)
	BOOL t_events_page::OnInitDialog()
	{
		m_changed = false;
		m_timed_events = m_map.get_timed_events();
		m_triggerable_events = m_map.get_triggerable_events();
		m_continuous_events = m_map.get_continuous_events();
		m_placed_events = m_map.get_placed_events();

		BOOL result = CPropertyPage::OnInitDialog();

		init_category_box();
		create_event_lists();
		return result;
	}

	VA(0x004ec550, 0x2b7)
	void t_events_page::OnOK()
	{
		CPropertyPage::OnOK();
		for (int i = 0; i < k_map_event_category_count; i++)
			m_event_lists[i]->UpdateData();
		if (m_timed_events != m_map.get_timed_events())
		{
			m_changed = true;
			m_map.swap_timed_events(m_timed_events);
		}
		if (m_triggerable_events != m_map.get_triggerable_events())
		{
			m_changed = true;
			m_map.swap_triggerable_events(m_triggerable_events);
		}
		if (m_continuous_events != m_map.get_continuous_events())
		{
			m_changed = true;
			m_map.swap_continuous_events(m_continuous_events);
		}
		if (m_placed_events != m_map.get_placed_events())
		{
			m_changed = true;
			m_map.swap_placed_events(m_placed_events);
		}
	}

	VA(0x004ecbe0, 0x4fc)
	void t_events_page::create_event_lists()
	{
		typedef t_timed_event_list_dialog<t_editor_global_timed_event>       t_timed_event_list;
		typedef t_named_event_list_dialog<t_editor_global_triggerable_event> t_triggerable_event_list;
		typedef t_named_event_list_dialog<t_editor_global_continuous_event>  t_continuous_event_list;
		typedef t_named_event_list_dialog<t_editor_global_placed_event>      t_placed_event_list;

		CWnd* placeholder = GetDlgItem(IDC_PANE);
		CRect rect;

		placeholder->GetWindowRect(&rect);
		ScreenToClient(&rect);
		m_event_lists[k_map_event_category_timed].reset(new t_timed_event_list(
			IDD_TIMED_EVENT_LIST, "event_list", this, k_script_context_global, m_context, m_timed_events));
		m_event_lists[k_map_event_category_timed]->SetWindowPos(placeholder, rect.left, rect.top, rect.Width(), rect.Height(),
		                                                        SWP_HIDEWINDOW);
		m_event_lists[k_map_event_category_triggerable].reset(new t_triggerable_event_list(
			IDD_NAMED_EVENT_LIST, "event_list", this, k_script_context_global, m_context, m_triggerable_events));
		m_event_lists[k_map_event_category_triggerable]->SetWindowPos(placeholder, rect.left, rect.top, rect.Width(),
		                                                              rect.Height(), SWP_HIDEWINDOW);
		m_event_lists[k_map_event_category_continuous].reset(new t_continuous_event_list(
			IDD_NAMED_EVENT_LIST, "event_list", this, k_script_context_global, m_context, m_continuous_events));
		m_event_lists[k_map_event_category_continuous]->SetWindowPos(placeholder, rect.left, rect.top, rect.Width(),
		                                                             rect.Height(), SWP_HIDEWINDOW);
		m_event_lists[k_map_event_category_placed].reset(new t_placed_event_list(
			IDD_NAMED_EVENT_LIST, "event_list", this, k_script_context_adv_object, m_context, m_placed_events));
		m_event_lists[k_map_event_category_placed]->SetWindowPos(placeholder, rect.left, rect.top, rect.Width(), rect.Height(),
		                                                         SWP_HIDEWINDOW);
		placeholder->DestroyWindow();
		m_event_lists[m_category]->ShowWindow(SW_SHOW);
	}

	VA(0x004ed140, 0x64)
	void t_events_page::on_category_selected()
	{
		int category = m_category_box.GetItemData(m_category_box.GetCurSel());

		if (category != m_category)
		{
			m_event_lists[category]->ShowWindow(SW_SHOW);
			m_event_lists[m_category]->ShowWindow(SW_HIDE);
			m_category = category;
		}
	}

	VA(0x004ed1b0, 0xa6)
	void t_events_page::init_category_box()
	{
		for (int i = 0; i < k_map_event_category_count; i++)
			insert_item(m_category_box, get_map_event_category_name(static_cast<t_map_event_category>(i)), i);
		m_category = k_map_event_category_timed;
		select_item(m_category_box, k_map_event_category_timed);
	}

	VA(0x004ed260, 0x130)
	std::string get_map_event_category_name(t_map_event_category category)
	{
		static t_external_string const* const k_names[k_map_event_category_count] = {
			&k_event_category_timed_str,
			&k_event_category_triggerable_str,
			&k_event_category_continuous_str,
			&k_event_category_placed_str,
		};

		return *k_names[category];
	}

	// The amount of a material that an obelisk gives.
	class t_material_reward_dialog : public CDialog
	{
	public:
		t_material_reward_dialog(CWnd* parent, t_editor_obelisk_reward& reward, bool is_edit);

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_amount_changed();
		DECLARE_MESSAGE_MAP()

	private:
		CEdit                    m_amount_edit;
		CComboBox                m_material_box;
		CButton                  m_ok_button;
		t_dialog_template        m_template;
		t_editor_obelisk_reward& m_reward;
	}; // SIZE(t_material_reward_dialog, 0x118)

	BEGIN_MESSAGE_MAP(t_material_reward_dialog, CDialog)
		ON_EN_CHANGE(IDC_REWARD_AMOUNT, on_amount_changed)
	END_MESSAGE_MAP()

	VA(0x004ed3a0, 0x18b)
	t_material_reward_dialog::t_material_reward_dialog(CWnd* parent, t_editor_obelisk_reward& reward, bool is_edit)
		: m_reward(reward)
	{
		t_dialog_template_data data(IDD_OBELISK_MATERIAL_REWARD);

		translate(data, "obelisk_material_reward_properties");
		if (is_edit)
			data.set_title(k_material_reward_edit_title_str);
		else
			data.set_title(k_material_reward_create_title_str);
		data.create_template(m_template);
		InitModalIndirect(m_template.get(), parent);
	}

	VA(0x004ed5d0, 0x3d)
	void t_material_reward_dialog::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_REWARD_AMOUNT, m_amount_edit);
		DDX_Control(pDX, IDC_REWARD_MATERIAL, m_material_box);
		DDX_Control(pDX, IDOK, m_ok_button);
	}

	VA(0x004ed610, 0x7a)
	void t_material_reward_dialog::on_amount_changed()
	{
		CString text;

		m_amount_edit.GetWindowText(text);
		if (atoi(text) <= 0)
			m_ok_button.EnableWindow(false);
		else
			m_ok_button.EnableWindow(true);
	}

	VA(0x004ed690, 0x116)
	BOOL t_material_reward_dialog::OnInitDialog()
	{
		CDialog::OnInitDialog();

		int selection = 0;

		for (int i = 0; i < k_material_count; i++)
		{
			int index = m_material_box.AddString(get_material_name(static_cast<t_material>(i)).c_str());

			m_material_box.SetItemData(index, i);
			if (i == m_reward.get_material())
				selection = index;
		}
		m_material_box.SetCurSel(selection);
		m_amount_edit.SetWindowText(format_string("%u", m_reward.get_amount()).c_str());
		return true;
	}

	VA(0x004ed7b0, 0xae)
	void t_material_reward_dialog::OnOK()
	{
		CDialog::OnOK();

		int index = m_material_box.GetCurSel();

		if (index >= 0)
		{
			t_material material = static_cast<t_material>(m_material_box.GetItemData(index));
			CString    text;

			m_amount_edit.GetWindowText(text);
			m_reward.set_material(material, atol(text));
		}
	}

	// What the obelisks of each color give, and how many of them have to be visited for it.
	class t_obelisk_page : public CPropertyPage
	{
	public:
		t_obelisk_page(t_editor_adventure_map& map);

		bool is_changed() const
		{
			return m_changed;
		}
		bool validate(CPropertySheet& sheet); // shows what is wrong

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_add_artifact_clicked();
		afx_msg void on_add_material_clicked();
		afx_msg void on_color_selected();
		afx_msg void on_custom_rewards_clicked();
		afx_msg void on_delete_clicked();
		afx_msg void on_edit_clicked();
		afx_msg void on_needed_count_changed();
		afx_msg void on_needed_count_clicked();
		afx_msg void on_reward_selected();
		DECLARE_MESSAGE_MAP()

	private:
		// By a number, so that the lines of the list can stand for them.
		typedef std::map<unsigned, t_editor_obelisk_reward> t_reward_map;

		bool delete_reward();
		void edit_reward();
		void select_color(int color);
		void show_color();
		void update_controls();

		CButton                       m_add_artifact_button;
		CButton                       m_add_material_button;
		CComboBox                     m_color_box;
		CButton                       m_custom_rewards_button;
		CButton                       m_delete_button;
		CButton                       m_edit_button;
		CButton                       m_needed_count_button;
		CEdit                         m_needed_count_edit;
		t_listbox_with_delete_handler m_reward_list;
		bool                          m_has_custom_rewards[k_obelisk_color_count];
		int                           m_color;
		t_dialog_template             m_template;
		t_editor_adventure_map&       m_map;
		bool                          m_changed;
		bool                          m_has_needed_count[k_obelisk_color_count];
		int                           m_needed_counts[k_obelisk_color_count];
		t_reward_map                  m_rewards[k_obelisk_color_count];
	}; // SIZE(t_obelisk_page, 0x3c4)

	BEGIN_MESSAGE_MAP(t_obelisk_page, CPropertyPage)
		ON_BN_CLICKED(IDC_ADD_ARTIFACT_REWARD, on_add_artifact_clicked)
		ON_BN_CLICKED(IDC_ADD_MATERIAL_REWARD, on_add_material_clicked)
		ON_BN_CLICKED(IDC_CUSTOM_REWARDS, on_custom_rewards_clicked)
		ON_BN_CLICKED(IDC_DELETE_REWARD, on_delete_clicked)
		ON_BN_CLICKED(IDC_EDIT_REWARD, on_edit_clicked)
		ON_BN_CLICKED(IDC_HAS_NEEDED_COUNT, on_needed_count_clicked)
		ON_EN_CHANGE(IDC_NEEDED_COUNT, on_needed_count_changed)
		ON_LBN_SELCHANGE(IDC_REWARD_LIST, on_reward_selected)
		ON_LBN_SELCANCEL(IDC_REWARD_LIST, on_reward_selected)
		ON_LBN_DBLCLK(IDC_REWARD_LIST, on_edit_clicked)
		ON_CBN_SELCHANGE(IDC_OBELISK_COLOR, on_color_selected)
	END_MESSAGE_MAP()

	VA(0x004ed870, 0x2f4)
	t_obelisk_page::t_obelisk_page(t_editor_adventure_map& map) : m_color(0), m_map(map), m_changed(false)
	{
		m_reward_list.set_delete_handler(bound_handler(*this, &t_obelisk_page::on_delete_clicked));
		for (int color = 0; color < k_obelisk_color_count; color++)
		{
			t_editor_obelisk_data const& data = m_map.get_obelisk_data(static_cast<t_obelisk_color>(color));
			unsigned                     number = 1;

			m_has_custom_rewards[color] = data.has_custom_rewards();
			for (t_editor_obelisk_data::t_reward_list::const_iterator reward = data.get_rewards().begin();
			     reward != data.get_rewards().end(); ++reward)
			{
				m_rewards[color].insert(t_reward_map::value_type(number, *reward));
				number++;
			}
			m_has_needed_count[color] = data.has_needed_count();
			if (m_has_needed_count[color])
				m_needed_counts[color] = data.get_needed_count();
			else
				m_needed_counts[color] = 1;
		}
		create_dialog_template(IDD_MAP_PROPERTIES_OBELISKS, "map_properties_obelisks", m_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_template.get();
	}

	VA(0x004edf00, 0x1c5)
	void t_obelisk_page::show_color()
	{
		bool        has_needed_count = m_has_needed_count[m_color];
		std::string text = format_string("%d", m_needed_counts[m_color]);

		m_needed_count_edit.SetWindowText(text.c_str());
		m_needed_count_button.SetCheck(has_needed_count);
		m_needed_count_edit.EnableWindow(has_needed_count);
		m_reward_list.ResetContent();
		for (t_reward_map::iterator reward = m_rewards[m_color].begin(); reward != m_rewards[m_color].end(); ++reward)
		{
			int index = m_reward_list.AddString(reward->second.get_description().c_str());

			m_reward_list.SetItemData(index, reward->first);
		}
		if (!m_rewards[m_color].empty())
			m_reward_list.SetCurSel(0);
		m_custom_rewards_button.SetCheck(m_has_custom_rewards[m_color]);
		update_controls();
	}

	VA(0x004ee0d0, 0xaf)
	void t_obelisk_page::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_ADD_ARTIFACT_REWARD, m_add_artifact_button);
		DDX_Control(pDX, IDC_ADD_MATERIAL_REWARD, m_add_material_button);
		DDX_Control(pDX, IDC_OBELISK_COLOR, m_color_box);
		DDX_Control(pDX, IDC_CUSTOM_REWARDS, m_custom_rewards_button);
		DDX_Control(pDX, IDC_DELETE_REWARD, m_delete_button);
		DDX_Control(pDX, IDC_EDIT_REWARD, m_edit_button);
		DDX_Control(pDX, IDC_HAS_NEEDED_COUNT, m_needed_count_button);
		DDX_Control(pDX, IDC_NEEDED_COUNT, m_needed_count_edit);
		DDX_Control(pDX, IDC_REWARD_LIST, m_reward_list);
	}

	VA(0x004ee180, 0xfe)
	bool t_obelisk_page::delete_reward()
	{
		int index = m_reward_list.GetCurSel();

		if (index < 0)
			return false;

		t_reward_map&          rewards = m_rewards[m_color];
		unsigned               number = m_reward_list.GetItemData(index);
		t_reward_map::iterator reward = rewards.find(number);

		if (reward == rewards.end())
			return false;
		rewards.erase(reward);
		m_reward_list.DeleteString(index);
		if (index > 0)
			m_reward_list.SetCurSel(index - 1);
		else
			m_reward_list.SetCurSel(index);
		update_controls();
		return true;
	}

	VA(0x004ee280, 0x30f)
	void t_obelisk_page::edit_reward()
	{
		int index = m_reward_list.GetCurSel();

		if (index < 0)
			return;

		t_reward_map&          rewards = m_rewards[m_color];
		unsigned               number = m_reward_list.GetItemData(index);
		t_reward_map::iterator reward = rewards.find(number);

		if (reward == rewards.end())
			return;

		bool is_changed;

		if (reward->second.get_type() == k_obelisk_reward_artifact)
		{
			std::auto_ptr<t_editor_artifact> artifact = reward->second.get_artifact()->clone();
			int                              amount = reward->second.get_amount();

			is_changed = edit_editor_artifact(this, artifact, amount);
			if (is_changed)
				reward->second.set_artifact(artifact, amount);
		}
		else
		{
			t_material_reward_dialog dialog(this, reward->second, true);

			is_changed = dialog.DoModal() == IDOK;
		}
		if (is_changed)
		{
			int new_index = m_reward_list.InsertString(index, reward->second.get_description().c_str());

			m_reward_list.SetItemData(new_index, reward->first);
			m_reward_list.DeleteString(index + 1);
			m_reward_list.SetCurSel(new_index);
		}
	}

	VA(0x004ee660, 0xd0)
	void t_obelisk_page::update_controls()
	{
		if (m_custom_rewards_button.GetCheck() != 0)
		{
			m_reward_list.EnableWindow(true);
			m_add_artifact_button.EnableWindow(true);
			m_add_material_button.EnableWindow(true);
			if (!m_rewards[m_color].empty() && m_reward_list.GetCurSel() >= 0)
			{
				m_delete_button.EnableWindow(true);
				m_edit_button.EnableWindow(true);
				return;
			}
		}
		else
		{
			m_reward_list.EnableWindow(false);
			m_add_artifact_button.EnableWindow(false);
			m_add_material_button.EnableWindow(false);
		}
		m_delete_button.EnableWindow(false);
		m_edit_button.EnableWindow(false);
	}

	VA(0x004ee730, 0x5)
	void t_obelisk_page::on_delete_clicked()
	{
		delete_reward();
	}

	inline void t_obelisk_page::select_color(int color)
	{
		int index = color;

		if (m_color_box.GetItemData(index) != color)
		{
			int count = m_color_box.GetCount();

			for (index = 0; index < count; index++)
			{
				if (m_color_box.GetItemData(index) == color)
					break;
			}
			if (index == count)
				index = 0;
		}
		m_color_box.SetCurSel(index);
		m_color = color;
		show_color();
	}

	VA(0x004ee740, 0x21c)
	bool t_obelisk_page::validate(CPropertySheet& sheet)
	{
		for (int color = 0; color < k_obelisk_color_count; color++)
		{
			if (m_has_custom_rewards[color] && m_rewards[color].empty())
			{
				sheet.SetActivePage(this);
				MessageBox(k_error_obelisk_no_reward_str.c_str(), 0, MB_ICONERROR);
				select_color(color);
				m_reward_list.SetFocus();
				return false;
			}
			if (m_has_needed_count[color] && (m_needed_counts[color] <= 0 || m_needed_counts[color] >= USHRT_MAX))
			{
				char const* message;

				if (m_needed_counts[color] <= 0)
					message = k_error_obelisk_needed_too_low_str.c_str();
				else
					message = k_error_obelisk_needed_too_high_str.c_str();
				sheet.SetActivePage(this);
				MessageBox(message, 0, MB_ICONERROR);
				select_color(color);
				m_needed_count_edit.SetFocus();
				return false;
			}
		}
		return true;
	}

	VA(0x004ee960, 0xaf)
	BOOL t_obelisk_page::OnInitDialog()
	{
		CPropertyPage::OnInitDialog();

		int selection = 0;

		for (int i = 0; i < k_obelisk_color_count; i++)
		{
			int index = m_color_box.AddString(k_obelisk_color_names[i]->c_str());

			m_color_box.SetItemData(index, i);
			if (i == m_color)
				selection = index;
		}
		m_color_box.SetCurSel(selection);
		show_color();
		return true;
	}

	VA(0x004eea10, 0x21c)
	void t_obelisk_page::OnOK()
	{
		CPropertyPage::OnOK();
		for (int i = 0; i < k_obelisk_color_count; i++)
		{
			t_obelisk_color              color = static_cast<t_obelisk_color>(i);
			t_editor_obelisk_data const& data = const_cast<t_editor_adventure_map const&>(m_map).get_obelisk_data(color);

			if (m_has_custom_rewards[i])
			{
				t_editor_obelisk_data::t_reward_list rewards;

				for (t_reward_map::iterator reward = m_rewards[i].begin(); reward != m_rewards[i].end(); ++reward)
					rewards.push_back(reward->second);

				bool is_different;

				if (!data.has_custom_rewards() || data.get_rewards().size() != rewards.size())
					is_different = true;
				else
				{
					is_different = false;

					t_editor_obelisk_data::t_reward_list::const_iterator old_reward = data.get_rewards().begin();

					for (t_editor_obelisk_data::t_reward_list::iterator new_reward = rewards.begin();
					     !is_different && new_reward != rewards.end(); ++new_reward)
					{
						if (!(*old_reward == *new_reward))
							is_different = true;
						++old_reward;
					}
				}
				if (is_different)
				{
					m_changed = true;
					m_map.get_obelisk_data(color).set_rewards(rewards);
				}
			}
			else if (data.has_custom_rewards())
			{
				m_changed = true;
				m_map.get_obelisk_data(color).set_default_rewards(color);
			}
			if (m_has_needed_count[i])
			{
				unsigned short needed_count = m_needed_counts[i];

				if (const_cast<t_editor_adventure_map const&>(m_map).get_obelisk_data(color).get_needed_count() != needed_count)
				{
					m_changed = true;
					m_map.get_obelisk_data(color).set_needed_count(needed_count);
				}
			}
			else
			{
				if (const_cast<t_editor_adventure_map const&>(m_map).get_obelisk_data(color).has_needed_count())
				{
					m_changed = true;
					m_map.get_obelisk_data(color).clear_needed_count();
				}
			}
		}
	}

	VA(0x004eec30, 0x29f)
	void t_obelisk_page::on_add_artifact_clicked()
	{
		int                              amount;
		std::auto_ptr<t_editor_artifact> artifact = create_editor_artifact(this, amount);

		if (artifact.get() != 0)
		{
			t_editor_obelisk_reward reward(artifact, amount);
			unsigned                number;

			if (m_rewards[m_color].empty())
				number = 1;
			else
			{
				t_reward_map::iterator last = m_rewards[m_color].end();

				last--;
				number = last->first + 1;
			}
			m_rewards[m_color].insert(t_reward_map::value_type(number, reward));

			std::string description = reward.get_description();
			int         index = m_reward_list.AddString(description.c_str());

			if (index < 0)
			{
				m_rewards[m_color].erase(number);
				return;
			}
			m_reward_list.SetItemData(index, number);
			m_reward_list.SetCurSel(index);
			m_reward_list.SetTopIndex(index);
			update_controls();
		}
	}

	VA(0x004eef50, 0x314)
	void t_obelisk_page::on_add_material_clicked()
	{
		t_editor_obelisk_reward  reward(k_gold, 3000);
		t_material_reward_dialog dialog(this, reward, false);

		if (dialog.DoModal() == IDOK)
		{
			unsigned number;

			if (m_rewards[m_color].empty())
				number = 1;
			else
			{
				t_reward_map::iterator last = m_rewards[m_color].end();

				last--;
				number = last->first + 1;
			}
			m_rewards[m_color].insert(t_reward_map::value_type(number, reward));

			std::string description = reward.get_description();
			int         index = m_reward_list.AddString(description.c_str());

			if (index < 0)
			{
				m_rewards[m_color].erase(number);
				return;
			}
			m_reward_list.SetItemData(index, number);
			m_reward_list.SetCurSel(index);
			m_reward_list.SetTopIndex(index);
			update_controls();
		}
	}

	VA(0x004ef270, 0x57)
	void t_obelisk_page::on_color_selected()
	{
		int index = m_color_box.GetCurSel();

		if (index < 0)
		{
			index = 0;
			m_color_box.SetCurSel(0);
		}
		m_color = m_color_box.GetItemData(index);
		show_color();
	}

	VA(0x004ef2d0, 0x34)
	void t_obelisk_page::on_custom_rewards_clicked()
	{
		m_has_custom_rewards[m_color] = m_custom_rewards_button.GetCheck() != 0;
		update_controls();
	}

	VA(0x004ef310, 0x5)
	void t_obelisk_page::on_edit_clicked()
	{
		edit_reward();
	}

	VA(0x004ef320, 0x49)
	void t_obelisk_page::on_needed_count_clicked()
	{
		bool has_needed_count = m_needed_count_button.GetCheck() != 0;

		m_has_needed_count[m_color] = has_needed_count;
		m_needed_count_edit.EnableWindow(has_needed_count);
	}

	VA(0x004ef370, 0x75)
	void t_obelisk_page::on_needed_count_changed()
	{
		CString text;

		m_needed_count_edit.GetWindowText(text);
		m_needed_counts[m_color] = atoi(text);
	}

	VA(0x004ef3f0, 0x5)
	void t_obelisk_page::on_reward_selected()
	{
		update_controls();
	}
}

bool edit_adventure_map(CWnd* parent, t_editor_adventure_map& map, t_edit_script_context_info const& context)
{
	t_artifact_ai_importance_page* a = new t_artifact_ai_importance_page(map);
	t_events_page*                 b = new t_events_page(map, context);
	t_obelisk_page*                c = new t_obelisk_page(map);

	return a->is_changed() || b->is_changed() || c->is_changed();
}
