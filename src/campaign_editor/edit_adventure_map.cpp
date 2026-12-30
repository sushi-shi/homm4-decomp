#include "stdafx.h"

#include "edit_adventure_map.h"

#include <list>
#include <map>
#include <vector>

#include "artifact_ai_importance_map.h"
#include "artifact_properties.h"
#include "artifact_set.h"
#include "bitmap_group.h"
#include "bitmap_group_cache.h"
#include "bool_array.h"
#include "ai_importance.h"
#include "campaign_editor_strings.h"
#include "convert_newlines.h"
#include "counted_ptr.h"
#include "create_editor_artifact.h"
#include "default_heroes.h"
#include "dialog_template_data.h"
#include "edit_global_event.h"
#include "editor_adventure_map.h"
#include "editor_artifact.h"
#include "editor_global_event.h"
#include "editor_obelisk_data.h"
#include "editor_team_list.h"
#include "elements_of.h"
#include "enum_operators.h"
#include "external_string.h"
#include "focus_rect_static.h"
#include "format_string.h"
#include "handler.h"
#include "hero_class.h"
#include "hero_portrait.h"
#include "implicit_cast.h"
#include "listbox_with_delete_handler.h"
#include "material_names.h"
#include "mfc_control_item_insert_failure.h"
#include "mfc_dc_state.h"
#include "mfc_dib_section.h"
#include "named_event_list_dialog.h"
#include "obelisk_color_names.h"
#include "owned_ptr.h"
#include "player_color.h"
#include "replace_keywords.h"
#include "resource.h"
#include "scenario_cut_scene_id.h"
#include "script_context_type.h"
#include "select_spell.h"
#include "skill_properties.h"
#include "skill_set.h"
#include "spell_ai_importance_map.h"
#include "spell_properties.h"
#include "static_vector.h"
#include "timed_event_list_dialog.h"
#include "town_properties.h"
#include "town_type.h"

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
			window.SetRedraw(FALSE);
		}
		~t_redraw_lock()
		{
			m_window.SetRedraw();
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
		t_dialog_template                          m_dialog_template;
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
		data.create_template(m_dialog_template);
		InitModalIndirect(m_dialog_template.get(), parent);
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

		for (t_artifact_type type = t_artifact_type(0); type < k_artifact_type_count; enum_incr(type))
		{
			if (is_cut(type))
				continue;
			if (type == k_artifact_parchment || type == k_artifact_scroll)
			{
				t_spell_ai_importance_map& spells = type == k_artifact_parchment ? m_parchments : m_scrolls;
				bool                       has_free_spell = false;

				for (t_spell spell = t_spell(0); !has_free_spell && spell != k_spell_count; enum_incr(spell))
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
			MessageBox(k_no_more_artifacts_for_ai_importance_str.c_str(), NULL, MB_ICONWARNING);
			EndDialog(IDCANCEL);
		}
		else
		{
			m_artifact_list.SetCurSel(0);
			insert_item(m_importance_box, k_ai_importance_high_str, k_ai_importance_high);
			insert_item(m_importance_box, k_ai_importance_vital_str, k_ai_importance_vital);
			select_item(m_importance_box, k_ai_importance_high);
		}
		return TRUE;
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
					for (t_spell_ai_importance_map::iterator used = spells.begin(); used != spells.end(); used++)
						allowed_spells.reset(used->first);
					for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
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

		bool is_modified() const
		{
			return m_modified;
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
		t_dialog_template                                       m_dialog_template;
		std::vector<t_artifact_ai_importance_listbox_index_ptr> m_indices; // of the lines
		bool                                                    m_modified;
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
		: m_map(map), m_artifacts(map.get_artifact_ai_importance_map()), m_modified(false),
		  m_parchments(map.get_parchment_ai_importance_map()), m_scrolls(map.get_scroll_ai_importance_map())
	{
		create_dialog_template(IDD_MAP_PROPERTIES_ARTIFACT_AI_IMPORTANCE, "map_properties_artifact_ai_importance", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	VA(0x004ea9c0, 0x8a3)
	void t_artifact_ai_importance_page::fill_list()
	{
		t_redraw_lock lock(m_artifact_list);

		m_artifact_list.ResetContent();
		m_indices.clear();
		m_indices.reserve(m_artifacts.size() + m_parchments.size() + m_scrolls.size());

		t_artifact_ai_importance_listbox_index_ptr index;

		t_artifact_ai_importance_map::iterator i;

		for (i = m_artifacts.begin(); i != m_artifacts.end(); i++)
		{
			std::string text = replace_keywords(k_artifact_ai_importance_format_str, "%artifact", get_artifact_type_name(i->first),
			                                    "%importance",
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
		for (t_spell_ai_importance_map::const_iterator j = m_parchments.begin(); j != m_parchments.end(); j++)
		{
			spell_parchment->set_spell(j->first);

			std::string text = replace_keywords(k_artifact_ai_importance_format_str, "%artifact", spell_parchment->get_name(),
			                                    "%importance",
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
		for (j = m_scrolls.begin(); j != m_scrolls.end(); j++)
		{
			spell_scroll->set_spell(j->first);

			std::string text = replace_keywords(k_artifact_ai_importance_format_str, "%artifact", spell_scroll->get_name(),
			                                    "%importance",
			                                    j->second == k_ai_importance_high ? k_ai_importance_high_str
			                                                                      : k_ai_importance_vital_str);

			index = new t_artifact_ai_importance_listbox_index;
			index->set_scroll(j->first);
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
			t_artifact_type                        artifact = index->get_artifact();
			t_artifact_ai_importance_map::iterator position = m_artifacts.find(artifact);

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
		m_modified = false;
		return TRUE;
	}

	VA(0x004ebad0, 0x185)
	void t_artifact_ai_importance_page::OnOK()
	{
		CPropertyPage::OnOK();

		t_artifact_ai_importance_map const& artifacts = m_map.get_artifact_ai_importance_map();

		if (artifacts != m_artifacts)
		{
			m_modified = true;
			m_map.set_artifact_ai_importance_map(m_artifacts);
		}

		t_spell_ai_importance_map const& parchments = m_map.get_parchment_ai_importance_map();

		if (parchments != m_parchments)
		{
			m_modified = true;
			m_map.set_parchment_ai_importance_map(m_parchments);
		}

		t_spell_ai_importance_map const& scrolls = m_map.get_scroll_ai_importance_map();

		if (scrolls != m_scrolls)
		{
			m_modified = true;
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
		if (index == NULL)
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

	// Evidence: the table at 0x734bfc stands among the tables of the virtual functions, where the
	// compiler puts that of an inline function.
	VA(0x004ed260, 0x130)
	inline std::string get_map_event_category_name(t_map_event_category category)
	{
		static t_external_string const* const k_names[k_map_event_category_count] = {
			&k_event_category_timed_str,
			&k_event_category_triggerable_str,
			&k_event_category_continuous_str,
			&k_event_category_placed_str,
		};

		return *k_names[category];
	}

	// The events that belong to the whole map.
	class t_events_page : public CPropertyPage
	{
	public:
		t_events_page(t_editor_adventure_map& map, t_edit_script_context_info const& context);

		bool is_modified() const
		{
			return m_modified;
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

		t_dialog_template                                m_dialog_template;
		t_editor_adventure_map&                          m_map;
		t_edit_script_context_info const&                m_context;
		bool                                             m_modified;
		t_editor_adventure_map::t_timed_event_list       m_timed_events;
		t_editor_adventure_map::t_triggerable_event_list m_triggerable_events;
		t_editor_adventure_map::t_continuous_event_list  m_continuous_events;
		t_editor_adventure_map::t_placed_event_list      m_placed_events;
		t_map_event_category                             m_category; // the list that can be seen
		CComboBox                                        m_category_box;
		t_owned_ptr<CDialog>                             m_event_lists[k_map_event_category_count];
	}; // SIZE(t_events_page, 0x12c)

	BEGIN_MESSAGE_MAP(t_events_page, CPropertyPage)
		ON_CBN_SELCHANGE(IDC_EVENT_CATEGORY, on_category_selected)
	END_MESSAGE_MAP()

	VA(0x004ebdf0, 0x1c1)
	t_events_page::t_events_page(t_editor_adventure_map& map, t_edit_script_context_info const& context)
		: m_map(map), m_context(context), m_modified(false)
	{
		create_dialog_template(IDD_MAP_PROPERTIES_EVENTS, "map_properties_events", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	VA(0x004ec270, 0x19)
	void t_events_page::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_EVENT_CATEGORY, m_category_box);
	}

	VA(0x004ec290, 0x2bf)
	BOOL t_events_page::OnInitDialog()
	{
		m_modified = false;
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
			m_modified = true;
			m_map.swap_timed_events(m_timed_events);
		}
		if (m_triggerable_events != m_map.get_triggerable_events())
		{
			m_modified = true;
			m_map.swap_triggerable_events(m_triggerable_events);
		}
		if (m_continuous_events != m_map.get_continuous_events())
		{
			m_modified = true;
			m_map.swap_continuous_events(m_continuous_events);
		}
		if (m_placed_events != m_map.get_placed_events())
		{
			m_modified = true;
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
		t_map_event_category category = static_cast<t_map_event_category>(m_category_box.GetItemData(m_category_box.GetCurSel()));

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
		for (t_map_event_category category = k_map_event_category_timed; category < k_map_event_category_count;
		     enum_incr(category))
			insert_item(m_category_box, get_map_event_category_name(category), category);
		m_category = k_map_event_category_timed;
		select_item(m_category_box, k_map_event_category_timed);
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
		t_dialog_template        m_dialog_template;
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
		data.create_template(m_dialog_template);
		InitModalIndirect(m_dialog_template.get(), parent);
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
			m_ok_button.EnableWindow(FALSE);
		else
			m_ok_button.EnableWindow();
	}

	VA(0x004ed690, 0x116)
	BOOL t_material_reward_dialog::OnInitDialog()
	{
		CDialog::OnInitDialog();

		int selection = 0;

		for (t_material material = k_gold; material < k_material_count; enum_incr(material))
		{
			int index = m_material_box.AddString(get_material_name(material).c_str());

			m_material_box.SetItemData(index, material);
			if (material == m_reward.get_material())
				selection = index;
		}
		m_material_box.SetCurSel(selection);

		std::string text = format_string("%u", m_reward.get_amount());

		m_amount_edit.SetWindowText(text.c_str());
		return TRUE;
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

	// What the obelisks of each color give, and how many of them have to be visited for it. The
	// user reads "Oracles" for them.
	class t_obelisk_page : public CPropertyPage
	{
	public:
		t_obelisk_page(t_editor_adventure_map& map);

		bool is_modified() const
		{
			return m_modified;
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
		// By a number of the page's own, which the lines of the list keep as their data.
		typedef std::map<unsigned, t_editor_obelisk_reward> t_reward_map;

		bool delete_reward();
		void edit_reward();
		bool has_custom_rewards() const
		{
			return m_has_custom_rewards[m_color];
		}
		t_reward_map& get_rewards()
		{
			return m_rewards[m_color];
		}
		unsigned get_unused_reward_id();
		void select_color(t_obelisk_color color);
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
		t_obelisk_color               m_color;
		t_dialog_template             m_dialog_template;
		t_editor_adventure_map&       m_map;
		bool                          m_modified;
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
	t_obelisk_page::t_obelisk_page(t_editor_adventure_map& map) : m_color(k_obelisk_gold), m_map(map), m_modified(false)
	{
		m_reward_list.set_delete_handler(bound_handler(*this, &t_obelisk_page::on_delete_clicked));
		for (t_obelisk_color color = k_obelisk_gold; color < k_obelisk_color_count; enum_incr(color))
		{
			t_editor_obelisk_data const& data = static_cast<t_editor_adventure_map const&>(m_map).get_obelisk_data(color);
			unsigned reward_id = 1;

			m_has_custom_rewards[color] = data.has_custom_rewards();
			for (t_editor_obelisk_data::t_reward_list::const_iterator reward = data.get_reward_list().begin();
			     reward != data.get_reward_list().end(); ++reward)
			{
				m_rewards[color].insert(t_reward_map::value_type(reward_id, *reward));
				reward_id++;
			}
			m_has_needed_count[color] = data.has_needed_count();
			if (m_has_needed_count[color])
				m_needed_counts[color] = data.get_needed_count();
			else
				m_needed_counts[color] = 1;
		}
		create_dialog_template(IDD_MAP_PROPERTIES_OBELISKS, "map_properties_obelisks", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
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
		for (t_reward_map::iterator reward = get_rewards().begin(); reward != get_rewards().end(); reward++)
		{
			std::string description = reward->second.get_description();
			int         index = m_reward_list.AddString(description.c_str());

			m_reward_list.SetItemData(index, reward->first);
		}
		if (!get_rewards().empty())
			m_reward_list.SetCurSel(0);
		m_custom_rewards_button.SetCheck(has_custom_rewards());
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

		t_reward_map&          rewards = get_rewards();
		unsigned               reward_id = m_reward_list.GetItemData(index);
		t_reward_map::iterator reward = rewards.find(reward_id);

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

		t_reward_map&          rewards = get_rewards();
		unsigned               reward_id = m_reward_list.GetItemData(index);
		t_reward_map::iterator reward = rewards.find(reward_id);

		if (reward == rewards.end())
			return;

		bool was_edited;

		if (reward->second.get_type() == k_obelisk_reward_artifact)
		{
			std::auto_ptr<t_editor_artifact> artifact = reward->second.get_artifact()->clone();
			int                              amount = reward->second.get_amount();

			if (edit_editor_artifact(this, artifact, amount))
			{
				reward->second.set_artifact(t_editor_obelisk_reward::t_artifact_ptr(artifact), amount);
				was_edited = true;
			}
			else
				was_edited = false;
		}
		else
		{
			t_material_reward_dialog dialog(this, reward->second, true);

			was_edited = dialog.DoModal() == IDOK;
		}
		if (was_edited)
		{
			std::string description = reward->second.get_description();
			int         new_index = m_reward_list.InsertString(index, description.c_str());

			m_reward_list.SetItemData(new_index, reward->first);
			m_reward_list.DeleteString(index + 1);
			m_reward_list.SetCurSel(new_index);
		}
	}

	VA(0x004ee660, 0xd0)
	void t_obelisk_page::update_controls()
	{
		if (m_custom_rewards_button.GetCheck() != BST_UNCHECKED)
		{
			m_reward_list.EnableWindow();
			m_add_artifact_button.EnableWindow();
			m_add_material_button.EnableWindow();
			if (get_rewards().empty())
			{
				m_delete_button.EnableWindow(FALSE);
				m_edit_button.EnableWindow(FALSE);
			}
			else if (m_reward_list.GetCurSel() < 0)
			{
				m_delete_button.EnableWindow(FALSE);
				m_edit_button.EnableWindow(FALSE);
			}
			else
			{
				m_delete_button.EnableWindow();
				m_edit_button.EnableWindow();
			}
		}
		else
		{
			m_reward_list.EnableWindow(FALSE);
			m_add_artifact_button.EnableWindow(FALSE);
			m_add_material_button.EnableWindow(FALSE);
			m_delete_button.EnableWindow(FALSE);
			m_edit_button.EnableWindow(FALSE);
		}
	}

	VA(0x004ee730, 0x5)
	void t_obelisk_page::on_delete_clicked()
	{
		delete_reward();
	}

	inline void t_obelisk_page::select_color(t_obelisk_color color)
	{
		int index;

		if (m_color_box.GetItemData(color) == color)
			index = color;
		else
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
		for (t_obelisk_color color = k_obelisk_gold; color < k_obelisk_color_count; enum_incr(color))
		{
			if (m_has_custom_rewards[color] && m_rewards[color].empty())
			{
				sheet.SetActivePage(this);
				MessageBox(k_error_obelisk_no_reward_str.c_str(), NULL, MB_ICONERROR);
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
				MessageBox(message, NULL, MB_ICONERROR);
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

		for (t_obelisk_color color = k_obelisk_gold; color < k_obelisk_color_count; enum_incr(color))
		{
			int index = m_color_box.AddString(k_obelisk_color_names[color]->c_str());

			m_color_box.SetItemData(index, color);
			if (color == m_color)
				selection = index;
		}
		m_color_box.SetCurSel(selection);
		show_color();
		return TRUE;
	}

	// Evidence: naming the comparison gives the iterator of the new rewards
	// priority over this in VC6. The spelling of the loop is a choice.
	VA(0x004eea10, 0x21c)
	void t_obelisk_page::OnOK()
	{
		CPropertyPage::OnOK();

		int i;

		for (i = 0; i < k_obelisk_color_count; i++)
		{
			t_obelisk_color              color = static_cast<t_obelisk_color>(i);
			t_editor_obelisk_data const& data = implicit_cast<t_editor_adventure_map const&>(m_map).get_obelisk_data(color);

			if (m_has_custom_rewards[i])
			{
				t_editor_obelisk_data::t_reward_list rewards;

				for (t_reward_map::const_iterator reward = m_rewards[i].begin(); reward != m_rewards[i].end(); ++reward)
					rewards.push_back(reward->second);

				bool is_different;

				if (!data.has_custom_rewards() || data.get_reward_list().size() != rewards.size())
					is_different = true;
				else
				{
					is_different = false;

					t_editor_obelisk_data::t_reward_list::const_iterator old_reward = data.get_reward_list().begin();

					for (t_editor_obelisk_data::t_reward_list::const_iterator new_reward = rewards.begin();
					     !is_different && new_reward != rewards.end(); new_reward++)
					{
						bool equal = *old_reward == *new_reward;

						if (!equal)
							is_different = true;
						old_reward++;
					}
				}
				if (is_different)
				{
					m_modified = true;
					m_map.get_obelisk_data(color).set_reward_list(rewards);
				}
			}
			else if (data.has_custom_rewards())
			{
				m_modified = true;
				m_map.get_obelisk_data(color).set_reward_list_to_defaults(color);
			}
			if (m_has_needed_count[i])
			{
				unsigned short needed_count = m_needed_counts[i];

				if (implicit_cast<t_editor_adventure_map const&>(m_map).get_obelisk_data(color).get_needed_count() != needed_count)
				{
					m_modified = true;
					m_map.get_obelisk_data(color).set_needed_count(needed_count);
				}
			}
			else if (implicit_cast<t_editor_adventure_map const&>(m_map).get_obelisk_data(color).has_needed_count())
			{
				m_modified = true;
				m_map.get_obelisk_data(color).clear_needed_count();
			}
		}
	}

	inline unsigned t_obelisk_page::get_unused_reward_id()
	{
		t_reward_map& rewards = get_rewards();

		if (rewards.empty())
			return 1;

		t_reward_map::iterator last = rewards.end();

		last--;
		return last->first + 1;
	}

	VA(0x004eec30, 0x29f)
	void t_obelisk_page::on_add_artifact_clicked()
	{
		int                              amount;
		std::auto_ptr<t_editor_artifact> artifact = create_editor_artifact(this, amount);

		if (artifact.get() != NULL)
		{
			t_editor_obelisk_reward reward(t_editor_obelisk_reward::t_artifact_ptr(artifact), amount);
			unsigned                reward_id = get_unused_reward_id();

			get_rewards().insert(t_reward_map::value_type(reward_id, reward));

			std::string description = reward.get_description();
			int         index = m_reward_list.AddString(description.c_str());

			if (index < 0)
			{
				get_rewards().erase(reward_id);
				return;
			}
			m_reward_list.SetItemData(index, reward_id);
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
			unsigned reward_id = get_unused_reward_id();

			get_rewards().insert(t_reward_map::value_type(reward_id, reward));

			std::string description = reward.get_description();
			int         index = m_reward_list.AddString(description.c_str());

			if (index < 0)
			{
				get_rewards().erase(reward_id);
				return;
			}
			m_reward_list.SetItemData(index, reward_id);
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
		m_color = static_cast<t_obelisk_color>(m_color_box.GetItemData(index));
		show_color();
	}

	VA(0x004ef2d0, 0x34)
	void t_obelisk_page::on_custom_rewards_clicked()
	{
		m_has_custom_rewards[m_color] = m_custom_rewards_button.GetCheck() != BST_UNCHECKED;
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
		bool has_needed_count = m_needed_count_button.GetCheck() != BST_UNCHECKED;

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

	// The name, the difficulty and the descriptions. The sheet hears of it when the name is empty
	// and when it is not any more: a map without a name cannot be left with OK.
	class t_general_page : public CPropertyPage
	{
	public:
		t_general_page(t_editor_adventure_map& map, t_handler name_entered_handler, t_handler name_cleared_handler);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual void OnOK();
		afx_msg void on_name_changed();
		DECLARE_MESSAGE_MAP()

	private:
		// Chosen for the match, not proven: OnOK() has room for two calls more, these are the two
		// values that the dialog keeps in another type than the map.
		t_difficulty get_difficulty() const
		{
			return static_cast<t_difficulty>(m_difficulty);
		}
		bool get_multiplayer() const
		{
			return m_is_multiplayer != 0;
		}

		CString                 m_name;
		int                     m_difficulty;
		CString                 m_description;
		CString                 m_carryover_description;
		BOOL                    m_is_multiplayer;
		t_handler               m_name_entered_handler;
		t_dialog_template       m_dialog_template;
		t_handler               m_name_cleared_handler;
		t_editor_adventure_map& m_map;
		bool                    m_modified;
	}; // SIZE(t_general_page, 0xb4)

	BEGIN_MESSAGE_MAP(t_general_page, CPropertyPage)
		ON_EN_CHANGE(IDC_NAME, on_name_changed)
	END_MESSAGE_MAP()

	VA(0x004ef410, 0x258)
	t_general_page::t_general_page(t_editor_adventure_map& map, t_handler name_entered_handler,
	                               t_handler name_cleared_handler)
		: m_name_entered_handler(name_entered_handler), m_name_cleared_handler(name_cleared_handler), m_map(map),
		  m_modified(false)
	{
		m_name = m_map.get_map_name().c_str();
		m_difficulty = m_map.get_map_difficulty();
		m_description = add_carriage_returns(m_map.get_map_description()).c_str();
		m_carryover_description = add_carriage_returns(m_map.get_carryover_description()).c_str();
		m_is_multiplayer = map.get_is_multiplayer();
		create_dialog_template(IDD_MAP_PROPERTIES_GENERAL, "map_properties_general", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	VA(0x004ef750, 0x67)
	void t_general_page::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Text(pDX, IDC_NAME, m_name);
		DDX_Radio(pDX, IDC_MAP_DIFFICULTY, m_difficulty);
		DDX_Text(pDX, IDC_MAP_DESCRIPTION, m_description);
		DDX_Text(pDX, IDC_CARRYOVER_DESCRIPTION, m_carryover_description);
		DDX_Check(pDX, IDC_MULTIPLAYER, m_is_multiplayer);
	}

	VA(0x004ef7c0, 0x41)
	void t_general_page::on_name_changed()
	{
		UpdateData();
		if (m_name.IsEmpty())
			m_name_cleared_handler();
		else
			m_name_entered_handler();
	}

	VA(0x004ef810, 0x2f9)
	void t_general_page::OnOK()
	{
		CPropertyPage::OnOK();

		std::string  name = m_name;
		std::string  description = remove_carriage_returns(std::string(m_description));
		std::string  carryover_description = remove_carriage_returns(std::string(m_carryover_description));
		t_difficulty difficulty;
		bool         is_multiplayer;

		if (name != m_map.get_map_name())
		{
			m_modified = true;
			m_map.set_map_name(name);
		}
		difficulty = get_difficulty();
		if (difficulty != m_map.get_map_difficulty())
		{
			m_modified = true;
			m_map.set_map_difficulty(difficulty);
		}
		if (description != m_map.get_map_description())
		{
			m_modified = true;
			m_map.set_map_description(description);
		}
		if (carryover_description != m_map.get_carryover_description())
		{
			m_modified = true;
			m_map.set_carryover_description(carryover_description);
		}
		is_multiplayer = get_multiplayer();
		if (is_multiplayer != m_map.get_is_multiplayer())
		{
			m_modified = true;
			m_map.set_is_multiplayer(is_multiplayer);
		}
	}

	// The texts that tell the player how the map is won and lost.
	class t_winloss_page : public CPropertyPage
	{
	public:
		t_winloss_page(t_editor_adventure_map& map);

		bool is_modified() const
		{
			return m_modified;
		}
		bool validate(CPropertySheet& sheet);

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_customize_clicked();
		DECLARE_MESSAGE_MAP()

	private:
		CButton                 m_enable_standard_victory_button;
		CButton                 m_loss_customize_button;
		CEdit                   m_loss_edit;
		CButton                 m_victory_customize_button;
		CEdit                   m_victory_edit;
		t_dialog_template       m_dialog_template;
		t_editor_adventure_map& m_map;
		bool                    m_modified;
	}; // SIZE(t_winloss_page, 0x1c4)

	BEGIN_MESSAGE_MAP(t_winloss_page, CPropertyPage)
		ON_BN_CLICKED(IDC_LOSS_CUSTOMIZE, on_customize_clicked)
		ON_BN_CLICKED(IDC_VICTORY_CUSTOMIZE, on_customize_clicked)
	END_MESSAGE_MAP()

	VA(0x004efb20, 0x18e)
	t_winloss_page::t_winloss_page(t_editor_adventure_map& map) : m_map(map), m_modified(false)
	{
		// Dead in retail (never used): the page shows the descriptions that OnInitDialog reads.
		std::string description = add_carriage_returns(map.get_map_description());

		create_dialog_template(IDD_MAP_PROPERTIES_WINLOSS, "map_properties_winloss", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	VA(0x004efd70, 0x67)
	void t_winloss_page::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_ENABLE_STANDARD_VICTORY, m_enable_standard_victory_button);
		DDX_Control(pDX, IDC_LOSS_CUSTOMIZE, m_loss_customize_button);
		DDX_Control(pDX, IDC_LOSS_CONDITION, m_loss_edit);
		DDX_Control(pDX, IDC_VICTORY_CUSTOMIZE, m_victory_customize_button);
		DDX_Control(pDX, IDC_VICTORY_CONDITION, m_victory_edit);
	}

	VA(0x004efde0, 0x20a)
	BOOL t_winloss_page::OnInitDialog()
	{
		CPropertyPage::OnInitDialog();
		m_enable_standard_victory_button.SetCheck(m_map.is_standard_victory_condition_enabled() ? BST_CHECKED : BST_UNCHECKED);
		m_loss_customize_button.SetCheck(m_map.get_custom_loss_condition_enabled() ? BST_CHECKED : BST_UNCHECKED);

		std::string loss_condition = add_carriage_returns(m_map.get_loss_condition());

		m_loss_edit.SetWindowText(loss_condition.c_str());
		m_victory_customize_button.SetCheck(m_map.get_custom_victory_condition_enabled() ? BST_CHECKED : BST_UNCHECKED);

		std::string victory_condition = add_carriage_returns(m_map.get_victory_condition());

		m_victory_edit.SetWindowText(victory_condition.c_str());
		m_loss_edit.EnableWindow(m_loss_customize_button.GetCheck() != BST_UNCHECKED);
		m_victory_edit.EnableWindow(m_victory_customize_button.GetCheck() != BST_UNCHECKED);
		return TRUE;
	}

	VA(0x004efff0, 0x3a8)
	void t_winloss_page::OnOK()
	{
		CPropertyPage::OnOK();

		bool is_standard_victory_enabled = m_enable_standard_victory_button.GetCheck() != BST_UNCHECKED;

		if (is_standard_victory_enabled != m_map.is_standard_victory_condition_enabled())
		{
			m_modified = true;
			m_map.enable_standard_victory_condition(is_standard_victory_enabled);
		}
		if (m_loss_customize_button.GetCheck() != BST_UNCHECKED)
		{
			CString text;

			m_loss_edit.GetWindowText(text);

			std::string loss_condition = remove_carriage_returns(std::string(text));

			if (!m_map.get_custom_loss_condition_enabled() || m_map.get_loss_condition() != loss_condition)
			{
				m_modified = true;
				m_map.set_loss_condition(loss_condition);
			}
		}
		else if (m_map.get_custom_loss_condition_enabled())
		{
			m_modified = true;
			m_map.clear_custom_loss_condition();
		}
		if (m_victory_customize_button.GetCheck() != BST_UNCHECKED)
		{
			CString text;

			m_victory_edit.GetWindowText(text);

			std::string victory_condition = remove_carriage_returns(std::string(text));

			if (!m_map.get_custom_victory_condition_enabled() || m_map.get_victory_condition() != victory_condition)
			{
				m_modified = true;
				m_map.set_victory_condition(victory_condition);
			}
		}
		else if (m_map.get_custom_victory_condition_enabled())
		{
			m_modified = true;
			m_map.clear_custom_victory_condition();
		}
	}

	VA(0x004f03a0, 0x57)
	void t_winloss_page::on_customize_clicked()
	{
		m_loss_edit.EnableWindow(m_loss_customize_button.GetCheck() != BST_UNCHECKED);
		m_victory_edit.EnableWindow(m_victory_customize_button.GetCheck() != BST_UNCHECKED);
	}

	// A text of the author's own may not be empty.
	VA(0x004f0400, 0x1e6)
	bool t_winloss_page::validate(CPropertySheet& sheet)
	{
		if (m_hWnd != NULL)
		{
			if (m_loss_customize_button.GetCheck() != BST_UNCHECKED)
			{
				CString text;

				m_loss_edit.GetWindowText(text);
				text.TrimLeft();
				text.TrimRight();
				if (text.IsEmpty())
				{
					sheet.SetActivePage(this);
					MessageBox(k_error_map_no_loss_condition_str.c_str(), NULL, MB_ICONERROR);
					m_loss_edit.SetFocus();
					return false;
				}
			}
			if (m_victory_customize_button.GetCheck() != BST_UNCHECKED)
			{
				CString text;

				m_victory_edit.GetWindowText(text);
				text.TrimLeft();
				text.TrimRight();
				if (text.IsEmpty())
				{
					sheet.SetActivePage(this);
					MessageBox(k_error_map_no_victory_condition_str.c_str(), NULL, MB_ICONERROR);
					m_victory_edit.SetFocus();
					return false;
				}
			}
		}
		return true;
	}

	// Who may play a color, with which towns and up to which level of the heroes. The page keeps
	// the data of all six and shows those of one.
	class t_player_page : public CPropertyPage
	{
	public:
		t_player_page(t_editor_adventure_map& map);

		bool is_modified() const
		{
			return m_modified;
		}
		bool validate(CPropertySheet& sheet);

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_option_clicked();
		afx_msg void on_player_selected();
		DECLARE_MESSAGE_MAP()

	private:
		typedef t_editor_player_info::t_alignment_set t_alignment_set;

		void disable_controls();
		void show_player(t_player_color color);
		void store_player();
		void update_controls();

		CComboBox               m_ai_importance_box;
		CButton                 m_alignment_buttons[k_town_type_count];
		CButton                 m_custom_alignments_button;
		BOOL                    m_human_check;
		BOOL                    m_max_level_check;
		CEdit                   m_max_level_edit;
		CComboBox               m_player_box;
		t_ai_importance         m_ai_importance[k_max_players];
		t_alignment_set         m_alignments[k_max_players];
		bool                    m_has_custom_alignments[k_max_players];
		bool                    m_is_present[k_max_players];
		bool                    m_can_be_human[k_max_players];
		unsigned short          m_max_level[k_max_players];
		bool                    m_has_max_level[k_max_players];
		t_alignment_set         m_legal_alignments[k_max_players];
		t_player_color          m_player; // k_max_players if the map has none
		t_dialog_template       m_dialog_template;
		t_editor_adventure_map& m_map;
		bool                    m_modified;
	}; // SIZE(t_player_page, 0x368)

	BEGIN_MESSAGE_MAP(t_player_page, CPropertyPage)
		ON_BN_CLICKED(IDC_ALIGNMENT_CHAOS, on_option_clicked)
		ON_BN_CLICKED(IDC_ALIGNMENT_DEATH, on_option_clicked)
		ON_BN_CLICKED(IDC_ALIGNMENT_LIFE, on_option_clicked)
		ON_BN_CLICKED(IDC_ALIGNMENT_MIGHT, on_option_clicked)
		ON_BN_CLICKED(IDC_ALIGNMENT_NATURE, on_option_clicked)
		ON_BN_CLICKED(IDC_ALIGNMENT_ORDER, on_option_clicked)
		ON_BN_CLICKED(IDC_CUSTOM_ALIGNMENTS, on_option_clicked)
		ON_BN_CLICKED(IDC_HAS_MAX_LEVEL, on_option_clicked)
		ON_CBN_SELCHANGE(IDC_CHOICE_PLAYER, on_player_selected)
	END_MESSAGE_MAP()

	inline void t_player_page::disable_controls()
	{
		for (CWnd* control = GetWindow(GW_CHILD); control != NULL; control = control->GetNextWindow())
			control->EnableWindow(FALSE);
	}

	VA(0x004f0600, 0x22f)
	t_player_page::t_player_page(t_editor_adventure_map& map)
		: m_human_check(FALSE), m_max_level_check(FALSE), m_map(map), m_modified(false)
	{
		for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
		{
			if (m_map.is_player_present(color))
			{
				t_editor_player_info const& info
					= implicit_cast<t_editor_adventure_map const&>(m_map).get_player_info(color);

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
		create_dialog_template(IDD_MAP_PROPERTIES_PLAYER, "map_properties_player", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	VA(0x004f0900, 0x1c3)
	void t_player_page::store_player()
	{
		if (m_hWnd != NULL)
		{
			UpdateData();
			for (int i = 0; i < k_town_type_count; i++)
				m_alignments[m_player][i] = m_alignment_buttons[i].GetCheck() != BST_UNCHECKED;
			m_has_custom_alignments[m_player] = m_custom_alignments_button.GetCheck() != BST_UNCHECKED;
			m_can_be_human[m_player] = m_human_check != 0;
			m_has_max_level[m_player] = m_max_level_check != 0;

			CString text;

			m_max_level_edit.GetWindowText(text);
			m_max_level[m_player] = atoi(text);
			m_ai_importance[m_player]
				= static_cast<t_ai_importance>(m_ai_importance_box.GetItemData(m_ai_importance_box.GetCurSel()));
		}
	}

	VA(0x004f0ad0, 0xe5)
	void t_player_page::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_CUSTOM_ALIGNMENTS, m_custom_alignments_button);
		DDX_Control(pDX, IDC_AI_IMPORTANCE, m_ai_importance_box);
		DDX_Check(pDX, IDC_HUMAN_CHECKBOX, m_human_check);
		DDX_Check(pDX, IDC_HAS_MAX_LEVEL, m_max_level_check);
		DDX_Control(pDX, IDC_MAX_LEVEL, m_max_level_edit);
		DDX_Control(pDX, IDC_CHOICE_PLAYER, m_player_box);
		DDX_Control(pDX, IDC_ALIGNMENT_CHAOS, m_alignment_buttons[k_town_chaos]);
		DDX_Control(pDX, IDC_ALIGNMENT_DEATH, m_alignment_buttons[k_town_death]);
		DDX_Control(pDX, IDC_ALIGNMENT_LIFE, m_alignment_buttons[k_town_life]);
		DDX_Control(pDX, IDC_ALIGNMENT_MIGHT, m_alignment_buttons[k_town_might]);
		DDX_Control(pDX, IDC_ALIGNMENT_NATURE, m_alignment_buttons[k_town_nature]);
		DDX_Control(pDX, IDC_ALIGNMENT_ORDER, m_alignment_buttons[k_town_order]);
	}

	// Of the alignments that the author allows two have to be left.
	VA(0x004f0bc0, 0x1e0)
	void t_player_page::update_controls()
	{
		int i;

		if (m_player == k_max_players)
		{
			disable_controls();
			return;
		}
		if (m_legal_alignments[m_player].count() <= 1)
		{
			m_custom_alignments_button.EnableWindow(FALSE);
			for (i = 0; i < k_town_type_count; i++)
				m_alignment_buttons[i].EnableWindow(FALSE);
		}
		else
		{
			m_custom_alignments_button.EnableWindow();
			if (m_custom_alignments_button.GetCheck() != BST_UNCHECKED)
			{
				int count = 0;

				for (i = 0; i < k_town_type_count; i++)
				{
					if (m_legal_alignments[m_player].test(i))
					{
						m_alignment_buttons[i].EnableWindow();
						if (m_alignment_buttons[i].GetCheck() != BST_UNCHECKED)
							count++;
					}
					else
						m_alignment_buttons[i].EnableWindow(FALSE);
				}
				if (count <= 1)
				{
					for (i = 0; i < k_town_type_count; i++)
					{
						if (m_legal_alignments[m_player].test(i) && m_alignment_buttons[i].GetCheck() != BST_UNCHECKED)
							m_alignment_buttons[i].EnableWindow(FALSE);
					}
				}
			}
			else
			{
				for (i = 0; i < k_town_type_count; i++)
					m_alignment_buttons[i].EnableWindow(FALSE);
			}
		}
		m_max_level_edit.EnableWindow(m_max_level_check);
	}

	VA(0x004f0da0, 0x13)
	void t_player_page::on_option_clicked()
	{
		UpdateData();
		update_controls();
	}

	VA(0x004f0dc0, 0x41)
	void t_player_page::on_player_selected()
	{
		t_player_color color = static_cast<t_player_color>(m_player_box.GetItemData(m_player_box.GetCurSel()));

		store_player();
		show_player(color);
	}

	VA(0x004f0e10, 0x223)
	BOOL t_player_page::OnInitDialog()
	{
		int  i;
		bool has_players;

		CPropertyPage::OnInitDialog();
		for (i = 0; i < k_town_type_count; i++)
			m_alignment_buttons[i].SetWindowText(get_alignment_name(static_cast<t_town_type>(i)).c_str());
		has_players = false;
		for (i = 0; i < k_max_players; i++)
		{
			if (m_is_present[i])
			{
				has_players = true;

				std::string name = get_player_color_name(static_cast<t_player_color>(i));
				int         index = m_player_box.AddString(name.c_str());

				if (index >= 0)
					m_player_box.SetItemData(index, i);
			}
		}
		if (has_players)
		{
			insert_item(m_ai_importance_box, k_ai_importance_normal_str, k_ai_importance_normal);
			insert_item(m_ai_importance_box, k_ai_importance_high_str, k_ai_importance_high);
			insert_item(m_ai_importance_box, k_ai_importance_vital_str, k_ai_importance_vital);
			select_item(m_ai_importance_box, k_ai_importance_normal);
			show_player(static_cast<t_player_color>(m_player_box.GetItemData(0)));
		}
		else
		{
			int index = m_player_box.AddString(k_no_players_str.c_str());

			m_player_box.SetItemData(index, k_max_players);
			disable_controls();
			m_player = k_max_players;
		}
		m_player_box.SetCurSel(0);
		return TRUE;
	}

	VA(0x004f1040, 0x1b2)
	void t_player_page::OnOK()
	{
		CPropertyPage::OnOK();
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
									m_modified = true;
							}
							else
								m_modified = true;
							info.set_alignments(m_alignments[color]);
						}
						else
						{
							if (info.get_alignments_customized())
								m_modified = true;
							info.clear_custom_alignments();
						}
					}
					if (m_can_be_human[color] != info.can_be_human())
					{
						m_modified = true;
						info.set_can_be_human(m_can_be_human[color]);
					}
					if (m_has_max_level[color])
					{
						if (!info.has_max_level() || info.get_max_level() != m_max_level[color])
						{
							m_modified = true;
							info.set_max_level(m_max_level[color]);
						}
					}
					else if (info.has_max_level())
					{
						m_modified = true;
						info.clear_max_level();
					}
					if (info.get_ai_importance() != m_ai_importance[color])
					{
						info.set_ai_importance(m_ai_importance[color]);
						m_modified = true;
					}
				}
			}
		}
	}

	VA(0x004f1200, 0x1ba)
	void t_player_page::show_player(t_player_color color)
	{
		m_player = color;
		for (int i = 0; i < k_town_type_count; i++)
			m_alignment_buttons[i].SetCheck(m_alignments[m_player][i]);
		if (m_legal_alignments[m_player].count() <= 1)
			m_custom_alignments_button.SetCheck(BST_UNCHECKED);
		else
			m_custom_alignments_button.SetCheck(m_has_custom_alignments[m_player]);
		select_item(m_ai_importance_box, m_ai_importance[m_player]);
		m_human_check = m_can_be_human[m_player];
		m_max_level_check = m_has_max_level[m_player];

		CString text;

		text.Format("%u", m_max_level[m_player]);
		m_max_level_edit.SetWindowText(text);
		UpdateData(FALSE);
		update_controls();
	}

	// One of the players has to be for a human, and a greatest level may not be zero.
	VA(0x004f13c0, 0x169)
	bool t_player_page::validate(CPropertySheet& sheet)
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
					sheet.SetActivePage(this);
					MessageBox(k_error_player_max_level_too_low_str.c_str(), NULL, MB_ICONERROR);

					int count = m_player_box.GetCount();

					for (int i = 0; i < count; i++)
					{
						if (m_player_box.GetItemData(i) == color)
						{
							m_player_box.SetCurSel(i);
							break;
						}
					}
					show_player(color);
					m_max_level_edit.SetFocus();
					return false;
				}
			}
		}
		if (has_players && !has_humans)
		{
			sheet.SetActivePage(this);
			MessageBox(k_error_player_no_humans_str.c_str(), NULL, MB_ICONERROR);
			GetDlgItem(IDC_HUMAN_CHECKBOX)->SetFocus();
			return false;
		}
		return true;
	}

	int const k_max_teams = 5;

	// Which players play together. The buttons of a player stand in one line, one for each team. A
	// click on the player's name goes to the button of this line that is pressed.
	class t_teams_page : public CPropertyPage
	{
	public:
		t_teams_page(t_editor_adventure_map& map);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_option_clicked();
		afx_msg void on_player_1_kill_focus();
		afx_msg void on_player_2_kill_focus();
		afx_msg void on_player_3_kill_focus();
		afx_msg void on_player_4_kill_focus();
		afx_msg void on_player_5_kill_focus();
		afx_msg void on_player_6_kill_focus();
		afx_msg void on_player_1_clicked();
		afx_msg void on_player_2_clicked();
		afx_msg void on_player_3_clicked();
		afx_msg void on_player_4_clicked();
		afx_msg void on_player_5_clicked();
		afx_msg void on_player_6_clicked();
		afx_msg void on_player_1_set_focus();
		afx_msg void on_player_2_set_focus();
		afx_msg void on_player_3_set_focus();
		afx_msg void on_player_4_set_focus();
		afx_msg void on_player_5_set_focus();
		afx_msg void on_player_6_set_focus();
		DECLARE_MESSAGE_MAP()

	private:
		void update_controls();

		int get_team_count() const;

		CButton                 m_enable_button;
		CButton                 m_number_teams_buttons[k_max_teams];
		t_focus_rect_static     m_player_labels[k_max_players];
		CButton                 m_team_buttons[k_max_teams][k_max_players];
		t_dialog_template       m_dialog_template;
		t_editor_adventure_map& m_map;
		bool                    m_modified;
	}; // SIZE(t_teams_page, 0xa88)

	BEGIN_MESSAGE_MAP(t_teams_page, CPropertyPage)
		ON_BN_CLICKED(IDC_ENABLE_TEAMS, on_option_clicked)
		ON_BN_CLICKED(IDC_TEAM_COUNT_1, on_option_clicked)
		ON_BN_CLICKED(IDC_TEAM_COUNT_2, on_option_clicked)
		ON_BN_CLICKED(IDC_TEAM_COUNT_3, on_option_clicked)
		ON_BN_CLICKED(IDC_TEAM_COUNT_4, on_option_clicked)
		ON_BN_CLICKED(IDC_TEAM_COUNT_5, on_option_clicked)
		ON_BN_CLICKED(IDC_PLAYER_1_LABEL, on_player_1_clicked)
		ON_BN_CLICKED(IDC_PLAYER_2_LABEL, on_player_2_clicked)
		ON_BN_CLICKED(IDC_PLAYER_3_LABEL, on_player_3_clicked)
		ON_BN_CLICKED(IDC_PLAYER_4_LABEL, on_player_4_clicked)
		ON_BN_CLICKED(IDC_PLAYER_5_LABEL, on_player_5_clicked)
		ON_BN_CLICKED(IDC_PLAYER_6_LABEL, on_player_6_clicked)
		ON_BN_SETFOCUS(IDC_PLAYER_1_TEAM_1, on_player_1_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_1_TEAM_2, on_player_1_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_1_TEAM_3, on_player_1_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_1_TEAM_4, on_player_1_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_1_TEAM_5, on_player_1_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_2_TEAM_1, on_player_2_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_2_TEAM_2, on_player_2_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_2_TEAM_3, on_player_2_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_2_TEAM_4, on_player_2_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_2_TEAM_5, on_player_2_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_3_TEAM_1, on_player_3_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_3_TEAM_2, on_player_3_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_3_TEAM_3, on_player_3_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_3_TEAM_4, on_player_3_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_3_TEAM_5, on_player_3_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_4_TEAM_1, on_player_4_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_4_TEAM_2, on_player_4_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_4_TEAM_3, on_player_4_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_4_TEAM_4, on_player_4_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_4_TEAM_5, on_player_4_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_5_TEAM_1, on_player_5_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_5_TEAM_2, on_player_5_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_5_TEAM_3, on_player_5_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_5_TEAM_4, on_player_5_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_5_TEAM_5, on_player_5_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_6_TEAM_1, on_player_6_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_6_TEAM_2, on_player_6_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_6_TEAM_3, on_player_6_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_6_TEAM_4, on_player_6_set_focus)
		ON_BN_SETFOCUS(IDC_PLAYER_6_TEAM_5, on_player_6_set_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_1_TEAM_1, on_player_1_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_1_TEAM_2, on_player_1_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_1_TEAM_3, on_player_1_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_1_TEAM_4, on_player_1_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_1_TEAM_5, on_player_1_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_2_TEAM_1, on_player_2_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_2_TEAM_2, on_player_2_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_2_TEAM_3, on_player_2_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_2_TEAM_4, on_player_2_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_2_TEAM_5, on_player_2_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_3_TEAM_1, on_player_3_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_3_TEAM_2, on_player_3_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_3_TEAM_3, on_player_3_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_3_TEAM_4, on_player_3_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_3_TEAM_5, on_player_3_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_4_TEAM_1, on_player_4_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_4_TEAM_2, on_player_4_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_4_TEAM_3, on_player_4_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_4_TEAM_4, on_player_4_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_4_TEAM_5, on_player_4_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_5_TEAM_1, on_player_5_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_5_TEAM_2, on_player_5_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_5_TEAM_3, on_player_5_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_5_TEAM_4, on_player_5_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_5_TEAM_5, on_player_5_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_6_TEAM_1, on_player_6_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_6_TEAM_2, on_player_6_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_6_TEAM_3, on_player_6_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_6_TEAM_4, on_player_6_kill_focus)
		ON_BN_KILLFOCUS(IDC_PLAYER_6_TEAM_5, on_player_6_kill_focus)
	END_MESSAGE_MAP()

	VA(0x004f1540, 0x17f)
	t_teams_page::t_teams_page(t_editor_adventure_map& map) : m_map(map), m_modified(false)
	{
		create_dialog_template(IDD_MAP_PROPERTIES_TEAMS, "map_properties_teams", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	VA(0x004f17e0, 0x301)
	void t_teams_page::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_ENABLE_TEAMS, m_enable_button);
		DDX_Control(pDX, IDC_TEAM_COUNT_1, m_number_teams_buttons[0]);
		DDX_Control(pDX, IDC_TEAM_COUNT_2, m_number_teams_buttons[1]);
		DDX_Control(pDX, IDC_TEAM_COUNT_3, m_number_teams_buttons[2]);
		DDX_Control(pDX, IDC_TEAM_COUNT_4, m_number_teams_buttons[3]);
		DDX_Control(pDX, IDC_TEAM_COUNT_5, m_number_teams_buttons[4]);
		DDX_Control(pDX, IDC_PLAYER_1_LABEL, m_player_labels[k_player_red]);
		DDX_Control(pDX, IDC_PLAYER_2_LABEL, m_player_labels[k_player_blue]);
		DDX_Control(pDX, IDC_PLAYER_3_LABEL, m_player_labels[k_player_green]);
		DDX_Control(pDX, IDC_PLAYER_4_LABEL, m_player_labels[k_player_orange]);
		DDX_Control(pDX, IDC_PLAYER_5_LABEL, m_player_labels[k_player_purple]);
		DDX_Control(pDX, IDC_PLAYER_6_LABEL, m_player_labels[k_player_teal]);
		DDX_Control(pDX, IDC_PLAYER_1_TEAM_1, m_team_buttons[0][k_player_red]);
		DDX_Control(pDX, IDC_PLAYER_2_TEAM_1, m_team_buttons[0][k_player_blue]);
		DDX_Control(pDX, IDC_PLAYER_3_TEAM_1, m_team_buttons[0][k_player_green]);
		DDX_Control(pDX, IDC_PLAYER_4_TEAM_1, m_team_buttons[0][k_player_orange]);
		DDX_Control(pDX, IDC_PLAYER_5_TEAM_1, m_team_buttons[0][k_player_purple]);
		DDX_Control(pDX, IDC_PLAYER_6_TEAM_1, m_team_buttons[0][k_player_teal]);
		DDX_Control(pDX, IDC_PLAYER_1_TEAM_2, m_team_buttons[1][k_player_red]);
		DDX_Control(pDX, IDC_PLAYER_2_TEAM_2, m_team_buttons[1][k_player_blue]);
		DDX_Control(pDX, IDC_PLAYER_3_TEAM_2, m_team_buttons[1][k_player_green]);
		DDX_Control(pDX, IDC_PLAYER_4_TEAM_2, m_team_buttons[1][k_player_orange]);
		DDX_Control(pDX, IDC_PLAYER_5_TEAM_2, m_team_buttons[1][k_player_purple]);
		DDX_Control(pDX, IDC_PLAYER_6_TEAM_2, m_team_buttons[1][k_player_teal]);
		DDX_Control(pDX, IDC_PLAYER_1_TEAM_3, m_team_buttons[2][k_player_red]);
		DDX_Control(pDX, IDC_PLAYER_2_TEAM_3, m_team_buttons[2][k_player_blue]);
		DDX_Control(pDX, IDC_PLAYER_3_TEAM_3, m_team_buttons[2][k_player_green]);
		DDX_Control(pDX, IDC_PLAYER_4_TEAM_3, m_team_buttons[2][k_player_orange]);
		DDX_Control(pDX, IDC_PLAYER_5_TEAM_3, m_team_buttons[2][k_player_purple]);
		DDX_Control(pDX, IDC_PLAYER_6_TEAM_3, m_team_buttons[2][k_player_teal]);
		DDX_Control(pDX, IDC_PLAYER_1_TEAM_4, m_team_buttons[3][k_player_red]);
		DDX_Control(pDX, IDC_PLAYER_2_TEAM_4, m_team_buttons[3][k_player_blue]);
		DDX_Control(pDX, IDC_PLAYER_3_TEAM_4, m_team_buttons[3][k_player_green]);
		DDX_Control(pDX, IDC_PLAYER_4_TEAM_4, m_team_buttons[3][k_player_orange]);
		DDX_Control(pDX, IDC_PLAYER_5_TEAM_4, m_team_buttons[3][k_player_purple]);
		DDX_Control(pDX, IDC_PLAYER_6_TEAM_4, m_team_buttons[3][k_player_teal]);
		DDX_Control(pDX, IDC_PLAYER_1_TEAM_5, m_team_buttons[4][k_player_red]);
		DDX_Control(pDX, IDC_PLAYER_2_TEAM_5, m_team_buttons[4][k_player_blue]);
		DDX_Control(pDX, IDC_PLAYER_3_TEAM_5, m_team_buttons[4][k_player_green]);
		DDX_Control(pDX, IDC_PLAYER_4_TEAM_5, m_team_buttons[4][k_player_orange]);
		DDX_Control(pDX, IDC_PLAYER_5_TEAM_5, m_team_buttons[4][k_player_purple]);
		DDX_Control(pDX, IDC_PLAYER_6_TEAM_5, m_team_buttons[4][k_player_teal]);
	}

	VA(0x004f1af0, 0x284)
	void t_teams_page::update_controls()
	{
		int player_count = m_map.get_player_count();

		if (player_count <= 1)
		{
			m_enable_button.EnableWindow(FALSE);
			m_enable_button.SetCheck(BST_UNCHECKED);
		}
		else
			m_enable_button.EnableWindow();
		if (m_enable_button.GetCheck() != BST_UNCHECKED)
		{
			for (CWnd* control = m_enable_button.GetNextWindow(); control != NULL; control = control->GetNextWindow())
				control->EnableWindow();

			int i;
			int team_count = 0;

			for (i = 0; i < player_count - 1; i++)
			{
				if (m_number_teams_buttons[i].GetCheck() != BST_UNCHECKED)
					team_count = i + 1;
				m_number_teams_buttons[i].EnableWindow();
			}
			for (; i < ELEMENTS_OF(m_number_teams_buttons); i++)
				m_number_teams_buttons[i].EnableWindow(FALSE);
			if (team_count == 0)
			{
				m_number_teams_buttons[0].SetCheck(BST_CHECKED);
				team_count = 1;
			}
			for (i = 0; i < k_max_players; i++)
			{
				bool is_present = m_map.is_player_present(static_cast<t_player_color>(i));
				bool has_team = false;

				for (int team = 0; team < k_max_teams; team++)
				{
					if (team < team_count && is_present)
					{
						m_team_buttons[team][i].EnableWindow();
						has_team = has_team || m_team_buttons[team][i].GetCheck() != BST_UNCHECKED;
					}
					else
					{
						m_team_buttons[team][i].EnableWindow(FALSE);
						m_team_buttons[team][i].SetCheck(BST_UNCHECKED);
					}
				}
				if (is_present && !has_team)
					m_team_buttons[0][i].SetCheck(BST_CHECKED);
				m_player_labels[i].EnableWindow(is_present);
			}
		}
		else
		{
			for (CWnd* control = m_enable_button.GetNextWindow(); control != NULL; control = control->GetNextWindow())
			{
				control->EnableWindow(FALSE);

				CButton* button = dynamic_cast<CButton*>(control);

				if (button != NULL)
					button->SetCheck(BST_UNCHECKED);
			}
		}
	}

	VA(0x004f1d80, 0x5)
	void t_teams_page::on_option_clicked()
	{
		update_controls();
	}

	VA(0x004f1d90, 0xe)
	void t_teams_page::on_player_1_kill_focus()
	{
		m_player_labels[k_player_red].show_focus_rect(false);
	}

	VA(0x004f1da0, 0xe)
	void t_teams_page::on_player_2_kill_focus()
	{
		m_player_labels[k_player_blue].show_focus_rect(false);
	}

	VA(0x004f1db0, 0xe)
	void t_teams_page::on_player_3_kill_focus()
	{
		m_player_labels[k_player_green].show_focus_rect(false);
	}

	VA(0x004f1dc0, 0xe)
	void t_teams_page::on_player_4_kill_focus()
	{
		m_player_labels[k_player_orange].show_focus_rect(false);
	}

	VA(0x004f1dd0, 0xe)
	void t_teams_page::on_player_5_kill_focus()
	{
		m_player_labels[k_player_purple].show_focus_rect(false);
	}

	VA(0x004f1de0, 0xe)
	void t_teams_page::on_player_6_kill_focus()
	{
		m_player_labels[k_player_teal].show_focus_rect(false);
	}

	VA(0x004f1df0, 0x2a)
	void t_teams_page::on_player_1_clicked()
	{
		GotoDlgCtrl(&m_player_labels[k_player_red]);
		NextDlgCtrl();
	}

	VA(0x004f1e20, 0x2a)
	void t_teams_page::on_player_2_clicked()
	{
		GotoDlgCtrl(&m_player_labels[k_player_blue]);
		NextDlgCtrl();
	}

	VA(0x004f1e50, 0x2a)
	void t_teams_page::on_player_3_clicked()
	{
		GotoDlgCtrl(&m_player_labels[k_player_green]);
		NextDlgCtrl();
	}

	VA(0x004f1e80, 0x2a)
	void t_teams_page::on_player_4_clicked()
	{
		GotoDlgCtrl(&m_player_labels[k_player_orange]);
		NextDlgCtrl();
	}

	VA(0x004f1eb0, 0x2a)
	void t_teams_page::on_player_5_clicked()
	{
		GotoDlgCtrl(&m_player_labels[k_player_purple]);
		NextDlgCtrl();
	}

	VA(0x004f1ee0, 0x2a)
	void t_teams_page::on_player_6_clicked()
	{
		GotoDlgCtrl(&m_player_labels[k_player_teal]);
		NextDlgCtrl();
	}

	VA(0x004f1f10, 0xe)
	void t_teams_page::on_player_1_set_focus()
	{
		m_player_labels[k_player_red].show_focus_rect(true);
	}

	VA(0x004f1f20, 0xe)
	void t_teams_page::on_player_2_set_focus()
	{
		m_player_labels[k_player_blue].show_focus_rect(true);
	}

	VA(0x004f1f30, 0xe)
	void t_teams_page::on_player_3_set_focus()
	{
		m_player_labels[k_player_green].show_focus_rect(true);
	}

	VA(0x004f1f40, 0xe)
	void t_teams_page::on_player_4_set_focus()
	{
		m_player_labels[k_player_orange].show_focus_rect(true);
	}

	VA(0x004f1f50, 0xe)
	void t_teams_page::on_player_5_set_focus()
	{
		m_player_labels[k_player_purple].show_focus_rect(true);
	}

	VA(0x004f1f60, 0xe)
	void t_teams_page::on_player_6_set_focus()
	{
		m_player_labels[k_player_teal].show_focus_rect(true);
	}

	VA(0x004f1f70, 0x342)
	BOOL t_teams_page::OnInitDialog()
	{
		int i;

		CPropertyPage::OnInitDialog();
		for (i = 0; i < k_max_players; i++)
		{
			std::string text = replace_keywords(k_team_player_format_str, "%number", format_string("%d", i + 1), "%color",
			                                    get_player_color_name(static_cast<t_player_color>(i)));

			m_player_labels[i].SetWindowText(text.c_str());
		}
		if (m_map.get_player_count() > 1)
		{
			if (m_map.has_player_teams())
			{
				m_enable_button.SetCheck(BST_CHECKED);

				t_editor_team_list const& teams = m_map.get_teams();

				m_number_teams_buttons[teams.size() - 1].SetCheck(BST_CHECKED);
				for (i = 0; i < k_max_players; i++)
				{
					if (m_map.is_player_present(static_cast<t_player_color>(i)))
					{
						t_editor_team_list::const_iterator team;

						for (team = teams.begin(); team != teams.end(); team++)
						{
							if ((*team)[i])
							{
								m_team_buttons[team - teams.begin()][i].SetCheck(BST_CHECKED);
								break;
							}
						}
						if (team == teams.end())
							m_team_buttons[0][i].SetCheck(BST_CHECKED);
					}
				}
			}
			else
				m_enable_button.SetCheck(BST_UNCHECKED);
		}
		update_controls();
		return TRUE;
	}

	// Chosen for the match, not proven: OnOK() calls the same functions as the original only when
	// this loop stands in one of its own.
	inline int t_teams_page::get_team_count() const
	{
		int i;
		int count;

		for (i = 0; i < ELEMENTS_OF(m_number_teams_buttons); i++)
		{
			if (m_number_teams_buttons[i].GetCheck() != BST_UNCHECKED)
			{
				count = i + 1;
				break;
			}
		}
		if (i == ELEMENTS_OF(m_number_teams_buttons))
			count = i;
		return count;
	}

	// Evidence: the named team counts and ends are choices. They give VC6 room to
	// inline both construction and set() for the single-player team below.
	VA(0x004f22c0, 0x373)
	void t_teams_page::OnOK()
	{
		CPropertyPage::OnOK();
		if (m_enable_button.GetCheck() != BST_UNCHECKED)
		{
			t_editor_team_list teams;
			int                team_count = get_team_count();

			teams.resize(team_count);
			for (t_player_color player = k_player_red; player < k_max_players; enum_incr(player))
			{
				if (m_map.is_player_present(player))
				{
					for (int team = 0; team < team_count; team++)
					{
						if (m_team_buttons[team][player].GetCheck() != BST_UNCHECKED)
						{
							teams[team][player] = true;
							break;
						}
					}
				}
			}
			for (size_t i = 0; i < teams.size();)
			{
				if (!teams[i].none())
					i++;
				else
					teams.erase(teams.begin() + i);
			}

			t_editor_team_list const& old_teams = m_map.get_teams();
			size_t                    old_count = old_teams.size();
			size_t                    new_count = teams.size();

			if (old_count != new_count)
				m_modified = true;
			else
			{
				t_editor_team_list::const_iterator team;
				t_editor_team_list::const_iterator end = teams.end();

				for (team = teams.begin(); !m_modified && team != end; team++)
				{
					t_editor_team_list::const_iterator old_team;
					bool                               is_found = false;
					t_editor_team_list::const_iterator old_end = old_teams.end();

					for (old_team = old_teams.begin(); !is_found && old_team != old_end; old_team++)
					{
						if (*team == *old_team)
							is_found = true;
					}
					if (!is_found)
						m_modified = true;
				}
			}
			if (m_modified)
				m_map.set_teams(teams);
		}
		else if (m_map.has_player_teams())
		{
			m_modified = true;

			t_editor_team_list teams;

			for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
			{
				if (m_map.is_player_present(color))
				{
					t_editor_team team(color);

					teams.push_back(team);
				}
			}
			m_map.set_teams(teams);
		}
	}

	// Which heroes can appear on the map, by their portraits. At least one of each class and sex
	// has to be left: the last one cannot be unchecked.
	class t_allowed_heroes_page : public CPropertyPage
	{
	public:
		t_allowed_heroes_page(t_editor_adventure_map& map);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_custom_clicked();
		DECLARE_MESSAGE_MAP()

	private:
		void update_controls();

		CCheckListBox           m_allowed_list;
		CButton                 m_custom_button;
		t_dialog_template       m_dialog_template;
		t_editor_adventure_map& m_map;
		bool                    m_modified;
	}; // SIZE(t_allowed_heroes_page, 0x118)

	BEGIN_MESSAGE_MAP(t_allowed_heroes_page, CPropertyPage)
		ON_BN_CLICKED(IDC_CUSTOM_ALLOWED, on_custom_clicked)
		ON_CLBN_CHKCHANGE(IDC_ALLOWED_LIST, on_custom_clicked)
	END_MESSAGE_MAP()

	VA(0x004f2650, 0x141)
	t_allowed_heroes_page::t_allowed_heroes_page(t_editor_adventure_map& map) : m_map(map), m_modified(false)
	{
		create_dialog_template(IDD_MAP_PROPERTIES_ALLOWED, "map_properties_allowed_heroes", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	// Evidence: folded with the equal function of t_allowed_spells_page at 0x004f30f0.
	void t_allowed_heroes_page::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_ALLOWED_LIST, m_allowed_list);
		DDX_Control(pDX, IDC_CUSTOM_ALLOWED, m_custom_button);
	}

	VA(0x004f2850, 0x206)
	BOOL t_allowed_heroes_page::OnInitDialog()
	{
		CPropertyPage::OnInitDialog();
		m_custom_button.SetCheck(m_map.get_allowed_heroes_customized() ? BST_CHECKED : BST_UNCHECKED);

		t_bool_array const& allowed_heroes = m_map.get_allowed_heroes();
		t_default_hero_list hero_list;

		for (t_hero_class hero_class = k_hero_class_knight; hero_class < k_hero_class_basic_count; enum_incr(hero_class))
		{
			bool is_male = false;

			do
			{
				std::vector<t_default_hero>           heroes = hero_list.get_unused(hero_class, is_male);
				std::vector<t_default_hero>::iterator hero;

				for (hero = heroes.begin(); hero != heroes.end(); hero++)
				{
					int index = m_allowed_list.InsertString(-1, hero->name.c_str());

					m_allowed_list.SetItemData(index, hero->portrait_id);
					m_allowed_list.SetCheck(index, allowed_heroes[hero->portrait_id] ? BST_CHECKED : BST_UNCHECKED);
				}
				is_male = !is_male;
			} while (is_male);
		}
		update_controls();
		return TRUE;
	}

	VA(0x004f2ab0, 0x2c3)
	void t_allowed_heroes_page::OnOK()
	{
		if (m_custom_button.GetCheck() != BST_UNCHECKED)
		{
			t_bool_array      allowed_heroes;
			std::vector<bool> is_listed; // the others have no name of their own
			int               count;
			int               i;

			allowed_heroes.resize(get_hero_portrait_count());
			is_listed.resize(get_hero_portrait_count());
			count = m_allowed_list.GetCount();
			for (i = 0; i < count; i++)
			{
				int portrait_id = m_allowed_list.GetItemData(i);

				is_listed[portrait_id] = true;
				allowed_heroes[portrait_id] = m_allowed_list.GetCheck(i) != BST_UNCHECKED;
			}
			if (!m_map.get_allowed_heroes_customized())
				m_modified = true;
			else
			{
				t_bool_array const& old_heroes = m_map.get_allowed_heroes();

				for (i = 0; !m_modified && i < allowed_heroes.size(); i++)
				{
					if (is_listed[i] && allowed_heroes[i] != old_heroes[i])
						m_modified = true;
				}
			}
			if (m_modified)
				m_map.set_allowed_heroes(allowed_heroes);
		}
		else if (m_map.get_allowed_heroes_customized())
		{
			m_modified = true;
			m_map.clear_allowed_heroes();
		}
	}

	VA(0x004f2d80, 0x163)
	void t_allowed_heroes_page::update_controls()
	{
		int count = m_allowed_list.GetCount();
		int i;

		if (m_custom_button.GetCheck() == BST_UNCHECKED)
		{
			for (i = 0; i < count; i++)
				m_allowed_list.Enable(i, FALSE);
		}
		else
		{
			int counts[k_hero_class_basic_count][2];

			memset(counts, 0, sizeof(counts));
			for (i = 0; i < count; i++)
			{
				if (m_allowed_list.GetCheck(i) != BST_UNCHECKED)
				{
					int biography_id = get_default_biography_id_from_portrait_id(m_allowed_list.GetItemData(i));

					if (biography_id >= 0)
						counts[get_default_hero_class(biography_id)][get_default_is_male(biography_id)]++;
				}
			}
			for (i = 0; i < count; i++)
			{
				int biography_id = get_default_biography_id_from_portrait_id(m_allowed_list.GetItemData(i));

				m_allowed_list.Enable(i, biography_id < 0
				                     || counts[get_default_hero_class(biography_id)][get_default_is_male(biography_id)] > 1
				                     || m_allowed_list.GetCheck(i) == BST_UNCHECKED);
			}
		}
	}

	VA(0x004f2ef0, 0x5)
	void t_allowed_heroes_page::on_custom_clicked()
	{
		update_controls();
	}

	// Which spells the heroes can learn on the map.
	class t_allowed_spells_page : public CPropertyPage
	{
	public:
		t_allowed_spells_page(t_editor_adventure_map& map);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_custom_clicked();
		DECLARE_MESSAGE_MAP()

	private:
		void update_controls();

		CCheckListBox           m_allowed_list;
		CButton                 m_custom_button;
		t_dialog_template       m_dialog_template;
		t_editor_adventure_map& m_map;
		bool                    m_modified;
	}; // SIZE(t_allowed_spells_page, 0x118)

	BEGIN_MESSAGE_MAP(t_allowed_spells_page, CPropertyPage)
		ON_BN_CLICKED(IDC_CUSTOM_ALLOWED, on_custom_clicked)
	END_MESSAGE_MAP()

	VA(0x004f2f10, 0x141)
	t_allowed_spells_page::t_allowed_spells_page(t_editor_adventure_map& map) : m_map(map), m_modified(false)
	{
		create_dialog_template(IDD_MAP_PROPERTIES_ALLOWED, "map_properties_allowed_spells", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	VA(0x004f30f0, 0x31)
	void t_allowed_spells_page::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_ALLOWED_LIST, m_allowed_list);
		DDX_Control(pDX, IDC_CUSTOM_ALLOWED, m_custom_button);
	}

	inline void t_allowed_spells_page::update_controls()
	{
		int  count = m_allowed_list.GetCount();
		bool is_custom = m_custom_button.GetCheck() != BST_UNCHECKED;

		for (int i = 0; i < count; i++)
			m_allowed_list.Enable(i, is_custom);
	}

	VA(0x004f3130, 0x1f9)
	BOOL t_allowed_spells_page::OnInitDialog()
	{
		CPropertyPage::OnInitDialog();
		m_custom_button.SetCheck(m_map.get_allowed_spells_customized() ? BST_CHECKED : BST_UNCHECKED);

		t_editor_adventure_map::t_spell_set const& allowed_spells = m_map.get_allowed_spells();

		for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
		{
			if (spell_is(spell, k_spell_property_teachable))
			{
				std::string name = get_spell_name(spell);
				int         index = m_allowed_list.AddString(name.c_str());

				m_allowed_list.SetItemData(index, spell);
				m_allowed_list.SetCheck(index, allowed_spells[spell] ? BST_CHECKED : BST_UNCHECKED);
			}
		}
		update_controls();
		return TRUE;
	}

	VA(0x004f3330, 0x1b1)
	void t_allowed_spells_page::OnOK()
	{
		if (m_custom_button.GetCheck() != BST_UNCHECKED)
		{
			t_editor_adventure_map::t_spell_set allowed_spells = ~t_editor_adventure_map::t_spell_set();
			int count = m_allowed_list.GetCount();

			for (int i = 0; i < count; i++)
			{
				int spell = m_allowed_list.GetItemData(i);

				allowed_spells.set(spell, m_allowed_list.GetCheck(i) != BST_UNCHECKED);
			}
			if (!m_map.get_allowed_spells_customized() || m_map.get_allowed_spells() != allowed_spells)
			{
				m_modified = true;
				m_map.set_allowed_spells(allowed_spells);
			}
		}
		else if (m_map.get_allowed_spells_customized())
		{
			m_modified = true;
			m_map.clear_allowed_spells();
		}
	}

	// Evidence: folded with the equal function of t_allowed_artifacts_page at 0x004f3f90.
	void t_allowed_spells_page::on_custom_clicked()
	{
		update_controls();
	}

	// Which skills the heroes can learn on the map.
	class t_allowed_skills_page : public CPropertyPage
	{
	public:
		t_allowed_skills_page(t_editor_adventure_map& map);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_custom_clicked();
		DECLARE_MESSAGE_MAP()

	private:
		void update_controls();

		CCheckListBox           m_allowed_list;
		CButton                 m_custom_button;
		t_dialog_template       m_dialog_template;
		t_editor_adventure_map& m_map;
		bool                    m_modified;
	}; // SIZE(t_allowed_skills_page, 0x118)

	BEGIN_MESSAGE_MAP(t_allowed_skills_page, CPropertyPage)
		ON_BN_CLICKED(IDC_CUSTOM_ALLOWED, on_custom_clicked)
	END_MESSAGE_MAP()

	VA(0x004f3500, 0x141)
	t_allowed_skills_page::t_allowed_skills_page(t_editor_adventure_map& map) : m_map(map), m_modified(false)
	{
		create_dialog_template(IDD_MAP_PROPERTIES_ALLOWED, "map_properties_allowed_skills", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	// Evidence: folded with the equal function of t_allowed_spells_page at 0x004f30f0.
	void t_allowed_skills_page::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_ALLOWED_LIST, m_allowed_list);
		DDX_Control(pDX, IDC_CUSTOM_ALLOWED, m_custom_button);
	}

	inline void t_allowed_skills_page::update_controls()
	{
		int  count = m_allowed_list.GetCount();
		bool is_custom = m_custom_button.GetCheck() != BST_UNCHECKED;

		for (int i = 0; i < count; i++)
			m_allowed_list.Enable(i, is_custom);
	}

	VA(0x004f36e0, 0x1dd)
	BOOL t_allowed_skills_page::OnInitDialog()
	{
		CPropertyPage::OnInitDialog();
		m_custom_button.SetCheck(m_map.get_allowed_skills_customized() ? BST_CHECKED : BST_UNCHECKED);

		t_skill_set const& allowed_skills = m_map.get_allowed_skills();

		for (t_skill_type skill = t_skill_type(0); skill < k_skill_type_count; enum_incr(skill))
		{
			std::string name = get_name(skill);
			int         index = m_allowed_list.AddString(name.c_str());

			m_allowed_list.SetItemData(index, skill);
			m_allowed_list.SetCheck(index, allowed_skills[skill] ? BST_CHECKED : BST_UNCHECKED);
		}
		update_controls();
		return TRUE;
	}

	VA(0x004f38c0, 0x164)
	void t_allowed_skills_page::OnOK()
	{
		if (m_custom_button.GetCheck() != BST_UNCHECKED)
		{
			t_skill_set allowed_skills;
			int count = m_allowed_list.GetCount();

			for (int i = 0; i < count; i++)
			{
				int skill = m_allowed_list.GetItemData(i);

				allowed_skills.set(skill, m_allowed_list.GetCheck(i) != BST_UNCHECKED);
			}
			if (!m_map.get_allowed_skills_customized() || m_map.get_allowed_skills() != allowed_skills)
			{
				m_modified = true;
				m_map.set_allowed_skills(allowed_skills);
			}
		}
		else if (m_map.get_allowed_skills_customized())
		{
			m_modified = true;
			m_map.clear_allowed_skills();
		}
	}

	// Evidence: folded with the equal function of t_allowed_artifacts_page at 0x004f3f90.
	void t_allowed_skills_page::on_custom_clicked()
	{
		update_controls();
	}

	// Which artifacts can appear on the map.
	class t_allowed_artifacts_page : public CPropertyPage
	{
	public:
		t_allowed_artifacts_page(t_editor_adventure_map& map);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_custom_clicked();
		DECLARE_MESSAGE_MAP()

	private:
		void update_controls();

		CCheckListBox           m_allowed_list;
		CButton                 m_custom_button;
		t_dialog_template       m_dialog_template;
		t_editor_adventure_map& m_map;
		bool                    m_modified;
	}; // SIZE(t_allowed_artifacts_page, 0x118)

	BEGIN_MESSAGE_MAP(t_allowed_artifacts_page, CPropertyPage)
		ON_BN_CLICKED(IDC_CUSTOM_ALLOWED, on_custom_clicked)
	END_MESSAGE_MAP()

	VA(0x004f3a40, 0x141)
	t_allowed_artifacts_page::t_allowed_artifacts_page(t_editor_adventure_map& map) : m_map(map), m_modified(false)
	{
		create_dialog_template(IDD_MAP_PROPERTIES_ALLOWED, "map_properties_allowed_artifacts", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	// Evidence: folded with the equal function of t_allowed_spells_page at 0x004f30f0.
	void t_allowed_artifacts_page::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_ALLOWED_LIST, m_allowed_list);
		DDX_Control(pDX, IDC_CUSTOM_ALLOWED, m_custom_button);
	}

	inline void t_allowed_artifacts_page::update_controls()
	{
		int  count = m_allowed_list.GetCount();
		bool is_custom = m_custom_button.GetCheck() != BST_UNCHECKED;

		for (int i = 0; i < count; i++)
			m_allowed_list.Enable(i, is_custom);
	}

	VA(0x004f3c20, 0x1f4)
	BOOL t_allowed_artifacts_page::OnInitDialog()
	{
		CPropertyPage::OnInitDialog();
		m_custom_button.SetCheck(m_map.get_allowed_artifacts_customized() ? BST_CHECKED : BST_UNCHECKED);

		t_artifact_set const& allowed_artifacts = m_map.get_allowed_artifacts();

		for (t_artifact_type artifact = t_artifact_type(0); artifact < k_artifact_type_count; enum_incr(artifact))
		{
			if (!is_cut(artifact))
			{
				std::string name = ::get_name(artifact, false);
				int         index = m_allowed_list.AddString(name.c_str());

				m_allowed_list.SetItemData(index, artifact);
				m_allowed_list.SetCheck(index, allowed_artifacts[artifact] ? BST_CHECKED : BST_UNCHECKED);
			}
		}
		update_controls();
		return TRUE;
	}

	VA(0x004f3e20, 0x167)
	void t_allowed_artifacts_page::OnOK()
	{
		if (m_custom_button.GetCheck() != BST_UNCHECKED)
		{
			t_artifact_set allowed_artifacts;
			int count = m_allowed_list.GetCount();

			for (int i = 0; i < count; i++)
			{
				int artifact = m_allowed_list.GetItemData(i);

				allowed_artifacts.set(artifact, m_allowed_list.GetCheck(i) != BST_UNCHECKED);
			}
			if (!m_map.get_allowed_artifacts_customized() || m_map.get_allowed_artifacts() != allowed_artifacts)
			{
				m_modified = true;
				m_map.set_allowed_artifacts(allowed_artifacts);
			}
		}
		else if (m_map.get_allowed_artifacts_customized())
		{
			m_modified = true;
			m_map.clear_allowed_artifacts();
		}
	}

	VA(0x004f3f90, 0x66)
	void t_allowed_artifacts_page::on_custom_clicked()
	{
		update_controls();
	}

	// The small picture of a cut scene, or a plain area without one. It keeps all
	// pictures in its own size.
	class t_cut_scene_image_static : public CStatic
	{
	public:
		t_cut_scene_image_static();

		// k_scenario_cut_scene_image_count for none
		void set_image(t_scenario_cut_scene_image_id id)
		{
			if (id != m_image_id)
			{
				m_image_id = id;
				if (IsWindowEnabled())
					Invalidate(FALSE);
			}
		}

	protected:
		virtual void PreSubclassWindow();
		afx_msg void OnEnable(BOOL bEnable);
		afx_msg void OnPaint();
		afx_msg void OnSize(UINT nType, int cx, int cy);
		DECLARE_MESSAGE_MAP()

	private:
		void load_images();
		void stretch_bitmap(CBitmap* source, CSize const& source_size, CBitmap* destination,
		                    CSize const& destination_size);

		t_scenario_cut_scene_image_id                                            m_image_id;
		t_static_vector<t_owned_ptr<CBitmap>, k_scenario_cut_scene_image_count> m_images;
	}; // SIZE(t_cut_scene_image_static, 0x168)

	BEGIN_MESSAGE_MAP(t_cut_scene_image_static, CStatic)
		ON_WM_ENABLE()
		ON_WM_PAINT()
		ON_WM_SIZE()
	END_MESSAGE_MAP()

	t_cut_scene_image_static::t_cut_scene_image_static()
		: m_image_id(k_scenario_cut_scene_image_count)
	{
	}

	VA(0x004f40c0, 0x17d)
	t_bitmap_group_cache& get_small_image(t_scenario_cut_scene_image_id id)
	{
		static t_owned_ptr<t_bitmap_group_cache> caches[k_scenario_cut_scene_image_count];
		static bool                              initialized = false;

		if (!initialized)
		{
			for (t_scenario_cut_scene_image_id image_id = t_scenario_cut_scene_image_id(0);
			     image_id < k_scenario_cut_scene_image_count; enum_incr(image_id))
			{
				if (is_available(image_id))
					caches[image_id].reset(new t_bitmap_group_cache("campaign_splashscreens.192x154." + get_resource_name(image_id)));
			}
			initialized = true;
		}
		return *caches[id];
	}

	inline CSize get_client_size(CWnd const& window)
	{
		CRect rect;

		window.GetClientRect(&rect);
		return CSize(rect.Width(), rect.Height());
	}

	VA(0x004f4270, 0x2e3)
	void t_cut_scene_image_static::load_images()
	{
		CClientDC dc(this);
		CSize     size = get_client_size(*this);

		for (t_scenario_cut_scene_image_id id = t_scenario_cut_scene_image_id(0); id < k_scenario_cut_scene_image_count;
		     enum_incr(id))
		{
			if (!is_available(id))
				continue;

			t_owned_ptr<CBitmap>         bitmap;
			t_cached_ptr<t_bitmap_group> group = get_small_image(id).get();

			if (group != NULL && !group->empty())
			{
				t_bitmap_layer const* layer = group->front().get();

				if (layer != NULL)
				{
					bitmap.reset(new CBitmap);
					if (bitmap->CreateCompatibleBitmap(&dc, size.cx, size.cy))
					{
						CSize                             image_size(layer->get_width(), layer->get_height());
						t_mfc_dib_section<unsigned short> image(image_size.cx, image_size.cy);

						layer->draw_to(image);
						stretch_bitmap(&image, image_size, bitmap.get(), size);
					}
					else
						bitmap.reset();
				}
			}
			m_images[id].swap(bitmap);
		}
	}

	VA(0x004f4560, 0x1a)
	void t_cut_scene_image_static::OnEnable(BOOL bEnable)
	{
		CStatic::OnEnable(bEnable);
		Invalidate(FALSE);
	}

	VA(0x004f4580, 0x1b6)
	void t_cut_scene_image_static::OnPaint()
	{
		CPaintDC dc(this);
		CSize    size = get_client_size(*this);
		bool     is_enabled = IsWindowEnabled() != 0;
		CBitmap* bitmap = NULL;

		if (is_enabled && m_image_id < k_scenario_cut_scene_image_count)
			bitmap = m_images[m_image_id].get();
		if (bitmap != NULL)
		{
			CDC image_dc;

			if (!image_dc.CreateCompatibleDC(&dc))
				return;

			t_dc_selection<CBitmap> selection(image_dc, bitmap);

			dc.BitBlt(0, 0, size.cx, size.cy, &image_dc, 0, 0, SRCCOPY);
		}
		else
		{
			CBrush                 brush(GetSysColor(is_enabled ? COLOR_WINDOW : COLOR_BTNFACE));
			t_dc_selection<CBrush> selection(dc, &brush);

			dc.PatBlt(0, 0, size.cx, size.cy, PATCOPY);
		}
	}

	VA(0x004f4740, 0x13)
	void t_cut_scene_image_static::OnSize(UINT nType, int cx, int cy)
	{
		CStatic::OnSize(nType, cx, cy);
		load_images();
	}

	VA(0x004f4760, 0x11)
	void t_cut_scene_image_static::PreSubclassWindow()
	{
		CStatic::PreSubclassWindow();
		load_images();
	}

	// Evidence: CDC's function at 0x006c6c1e calls SetStretchBltMode through the import at
	// 0x0071e114. Its instructions outside the fields also match SetROP2.
	VA(0x004f4780, 0x1cf)
	void t_cut_scene_image_static::stretch_bitmap(CBitmap* source, CSize const& source_size, CBitmap* destination,
	                                              CSize const& destination_size)
	{
		CDC source_dc;
		CDC destination_dc;

		{
			CClientDC dc(this);

			if (!source_dc.CreateCompatibleDC(&dc) || !destination_dc.CreateCompatibleDC(&dc))
				return;
		}

		t_dc_selection<CBitmap> source_selection(source_dc, source);
		t_dc_selection<CBitmap> destination_selection(destination_dc, destination);
		int                     old_mode = destination_dc.SetStretchBltMode(COLORONCOLOR);

		destination_dc.StretchBlt(0, 0, destination_size.cx, destination_size.cy, &source_dc, 0, 0, source_size.cx,
		                          source_size.cy, SRCCOPY);
		destination_dc.SetStretchBltMode(old_mode);
	}

	// The scene in front of the map or after it: a picture, a voice and a text.
	class t_cut_scene_info_page_base : public CPropertyPage
	{
	public:
		t_cut_scene_info_page_base(t_editor_adventure_map& map, std::string const& title);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		virtual t_editor_scenario_cut_scene_info const* get_info(t_editor_adventure_map const& map) const = 0;
		virtual void set_info(t_editor_adventure_map& map, std::auto_ptr<t_editor_scenario_cut_scene_info> info) const = 0;
		afx_msg void on_enable_clicked();
		afx_msg void on_image_changed();
		DECLARE_MESSAGE_MAP()

	private:
		t_scenario_cut_scene_image_id get_image_id() const
		{
			int index = m_image_list.GetCurSel();

			return static_cast<t_scenario_cut_scene_image_id>(m_image_list.GetItemData(index));
		}
		t_scenario_cut_scene_voice_over_id get_voice_over_id() const
		{
			int index = m_voice_over_box.GetCurSel();

			return static_cast<t_scenario_cut_scene_voice_over_id>(m_voice_over_box.GetItemData(index));
		}

		t_editor_adventure_map&  m_map;
		t_dialog_template        m_dialog_template;
		bool                     m_modified;
		bool                     m_is_enabled;
		CButton                  m_enable_button;
		CListBox                 m_image_list;
		t_cut_scene_image_static m_image;
		CComboBox                m_voice_over_box;
		CEdit                    m_message_edit;
	}; // SIZE(t_cut_scene_info_page_base, 0x2f0)

	BEGIN_MESSAGE_MAP(t_cut_scene_info_page_base, CPropertyPage)
		ON_BN_CLICKED(IDC_ENABLE_CUT_SCENE, on_enable_clicked)
		ON_LBN_SELCHANGE(IDC_CUT_SCENE_IMAGE_LIST, on_image_changed)
	END_MESSAGE_MAP()

	VA(0x004f4960, 0x1b3)
	t_cut_scene_info_page_base::t_cut_scene_info_page_base(t_editor_adventure_map& map, std::string const& title)
		: m_map(map), m_modified(false)
	{
		t_dialog_template_data data(IDD_MAP_PROPERTIES_CUT_SCENE);

		translate(data, "map_properties_cut_scene");
		data.set_title(title);
		data.create_template(m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	VA(0x004f4c30, 0x67)
	void t_cut_scene_info_page_base::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_ENABLE_CUT_SCENE, m_enable_button);
		DDX_Control(pDX, IDC_CUT_SCENE_IMAGE_LIST, m_image_list);
		DDX_Control(pDX, IDC_CUT_SCENE_IMAGE, m_image);
		DDX_Control(pDX, IDC_CUT_SCENE_VOICE_OVER, m_voice_over_box);
		DDX_Control(pDX, IDC_CUT_SCENE_MESSAGE, m_message_edit);
	}

	VA(0x004f4ca0, 0x1c1)
	BOOL t_cut_scene_info_page_base::OnInitDialog()
	{
		m_modified = false;

		t_editor_scenario_cut_scene_info const* info = get_info(m_map);

		m_is_enabled = info != NULL;

		BOOL result = CPropertyPage::OnInitDialog();

		for (t_scenario_cut_scene_image_id image_id = t_scenario_cut_scene_image_id(0);
		     image_id < k_scenario_cut_scene_image_count; enum_incr(image_id))
		{
			if (is_available(image_id))
				insert_item(m_image_list, ::get_name(image_id), image_id);
		}
		insert_item(m_voice_over_box, k_none_str, k_scenario_cut_scene_voice_over_none);
		for (t_scenario_cut_scene_voice_over_id voice_over_id = t_scenario_cut_scene_voice_over_id(0);
		     voice_over_id < k_scenario_cut_scene_voice_over_count; enum_incr(voice_over_id))
		{
			if (is_available(voice_over_id))
				insert_item(m_voice_over_box, ::get_name(voice_over_id), voice_over_id);
		}
		m_enable_button.SetCheck(m_is_enabled);
		if (m_is_enabled)
		{
			select_item(m_image_list, info->get_image_id());
			m_image.set_image(info->get_image_id());
			select_item(m_voice_over_box, info->get_voice_over_id());
			set_window_text(m_message_edit, add_carriage_returns(info->get_text()));
		}
		else
		{
			m_image_list.EnableWindow(FALSE);
			m_image.EnableWindow(FALSE);
			m_voice_over_box.EnableWindow(FALSE);
			m_message_edit.EnableWindow(FALSE);
		}
		return result;
	}

	VA(0x004f4e70, 0x219)
	void t_cut_scene_info_page_base::OnOK()
	{
		CPropertyPage::OnOK();

		std::auto_ptr<t_editor_scenario_cut_scene_info> info;

		if (m_is_enabled)
			info = std::auto_ptr<t_editor_scenario_cut_scene_info>(new t_editor_scenario_cut_scene_info(
				remove_carriage_returns(get_window_text(m_message_edit)), get_image_id(), get_voice_over_id()));

		t_editor_scenario_cut_scene_info const* old_info = get_info(m_map);

		if (old_info != NULL ? info.get() == NULL || *info != *old_info : info.get() != NULL)
			m_modified = true;
		if (is_modified())
			set_info(m_map, info);
	}

	VA(0x004f5090, 0x1ca)
	void t_cut_scene_info_page_base::on_enable_clicked()
	{
		m_is_enabled = !m_is_enabled;
		m_enable_button.SetCheck(m_is_enabled);
		m_image_list.EnableWindow(m_is_enabled);
		m_image.EnableWindow(m_is_enabled);
		m_voice_over_box.EnableWindow(m_is_enabled);
		m_message_edit.EnableWindow(m_is_enabled);
		if (m_is_enabled)
		{
			m_image_list.SetCurSel(0);
			m_image.set_image(static_cast<t_scenario_cut_scene_image_id>(m_image_list.GetItemData(0)));
			m_voice_over_box.SetCurSel(0);
		}
		else
		{
			m_image_list.SetCurSel(-1);
			m_image.set_image(k_scenario_cut_scene_image_count);
			m_voice_over_box.SetCurSel(-1);
			set_window_text(m_message_edit, std::string());
		}
	}

	VA(0x004f5260, 0x5c)
	void t_cut_scene_info_page_base::on_image_changed()
	{
		m_image.set_image(get_image_id());
	}

	class t_prologue_info_page : public t_cut_scene_info_page_base
	{
	public:
		t_prologue_info_page(t_editor_adventure_map& map);

	protected:
		virtual t_editor_scenario_cut_scene_info const* get_info(t_editor_adventure_map const& map) const;
		virtual void set_info(t_editor_adventure_map& map, std::auto_ptr<t_editor_scenario_cut_scene_info> info) const;
	}; // SIZE(t_prologue_info_page, 0x2f0)

	t_prologue_info_page::t_prologue_info_page(t_editor_adventure_map& map)
		: t_cut_scene_info_page_base(map, k_adventure_map_prologue_page_title_str)
	{
	}

	VA(0x004f53d0, 0xc)
	t_editor_scenario_cut_scene_info const* t_prologue_info_page::get_info(t_editor_adventure_map const& map) const
	{
		return map.get_prologue();
	}

	VA(0x004f53e0, 0x50)
	void t_prologue_info_page::set_info(t_editor_adventure_map&                         map,
	                                    std::auto_ptr<t_editor_scenario_cut_scene_info> info) const
	{
		map.set_prologue(info);
	}

	class t_epilogue_info_page : public t_cut_scene_info_page_base
	{
	public:
		t_epilogue_info_page(t_editor_adventure_map& map);

	protected:
		virtual t_editor_scenario_cut_scene_info const* get_info(t_editor_adventure_map const& map) const;
		virtual void set_info(t_editor_adventure_map& map, std::auto_ptr<t_editor_scenario_cut_scene_info> info) const;
	}; // SIZE(t_epilogue_info_page, 0x2f0)

	t_epilogue_info_page::t_epilogue_info_page(t_editor_adventure_map& map)
		: t_cut_scene_info_page_base(map, k_adventure_map_epilogue_page_title_str)
	{
	}

	VA(0x004f5540, 0xc)
	t_editor_scenario_cut_scene_info const* t_epilogue_info_page::get_info(t_editor_adventure_map const& map) const
	{
		return map.get_epilogue();
	}

	VA(0x004f5550, 0x50)
	void t_epilogue_info_page::set_info(t_editor_adventure_map&                         map,
	                                    std::auto_ptr<t_editor_scenario_cut_scene_info> info) const
	{
		map.set_epilogue(info);
	}

	// The artifacts that heroes can bring into the map from the one before it, and take
	// with them into the next.
	class t_carryover_artifacts_page : public CPropertyPage
	{
	public:
		t_carryover_artifacts_page(t_editor_adventure_map& map);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();

	private:
		t_dialog_template       m_dialog_template;
		t_editor_adventure_map& m_map;
		bool                    m_modified;
		CCheckListBox           m_in_list;
		CCheckListBox           m_out_list;
	}; // SIZE(t_carryover_artifacts_page, 0x120)

	VA(0x004f55a0, 0x14c)
	t_carryover_artifacts_page::t_carryover_artifacts_page(t_editor_adventure_map& map) : m_map(map), m_modified(false)
	{
		create_dialog_template(IDD_MAP_PROPERTIES_CARRYOVER_ARTIFACTS, "carryover_artifacts_page", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	VA(0x004f5780, 0x31)
	void t_carryover_artifacts_page::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_CARRYOVER_IN_ARTIFACTS, m_in_list);
		DDX_Control(pDX, IDC_CARRYOVER_OUT_ARTIFACTS, m_out_list);
	}

	void fill_artifact_list(CCheckListBox& list, t_artifact_set const& artifacts);

	VA(0x004f57c0, 0x47)
	BOOL t_carryover_artifacts_page::OnInitDialog()
	{
		m_modified = false;

		BOOL result = CPropertyPage::OnInitDialog();

		fill_artifact_list(m_in_list, m_map.get_carryover_in_artifacts());
		fill_artifact_list(m_out_list, m_map.get_carryover_out_artifacts());
		return result;
	}

	inline t_artifact_set get_checked_artifacts(CCheckListBox& list)
	{
		t_artifact_set artifacts;
		int            count = list.GetCount();

		for (int i = 0; i < count; i++)
		{
			int artifact = list.GetItemData(i);

			artifacts[artifact] = list.GetCheck(i) != BST_UNCHECKED;
		}
		return artifacts;
	}

	VA(0x004f5810, 0x21e)
	void t_carryover_artifacts_page::OnOK()
	{
		CPropertyPage::OnOK();

		t_artifact_set artifacts = get_checked_artifacts(m_in_list);

		if (artifacts != m_map.get_carryover_in_artifacts())
		{
			m_modified = true;
			m_map.set_carryover_in_artifacts(artifacts);
		}
		artifacts = get_checked_artifacts(m_out_list);
		if (artifacts != m_map.get_carryover_out_artifacts())
		{
			m_modified = true;
			m_map.set_carryover_out_artifacts(artifacts);
		}
	}

	VA(0x004f5a30, 0x19a)
	void fill_artifact_list(CCheckListBox& list, t_artifact_set const& artifacts)
	{
		for (t_artifact_type artifact = t_artifact_type(0); artifact < k_artifact_type_count; enum_incr(artifact))
		{
			if (!is_cut(artifact))
			{
				int index = insert_item(list, ::get_name(artifact, false), artifact);

				list.SetCheck(index, artifacts.test(artifact));
			}
		}
	}

	// All pages. OK is off while the map has no name.
	class t_map_properties_sheet : public CPropertySheet
	{
	public:
		t_map_properties_sheet(CWnd* parent, t_editor_adventure_map& map, t_edit_script_context_info const& context,
		                       bool has_carryover);
		~t_map_properties_sheet();

		bool is_modified() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);

	private:
		void on_name_entered();
		void on_name_cleared();

		t_owned_ptr<t_allowed_artifacts_page>       m_allowed_artifacts_page;
		t_owned_ptr<t_allowed_heroes_page>          m_allowed_heroes_page;
		t_owned_ptr<t_allowed_skills_page>          m_allowed_skills_page;
		t_owned_ptr<t_allowed_spells_page>          m_allowed_spells_page;
		t_owned_ptr<t_events_page>                  m_events_page;
		t_owned_ptr<t_general_page>                 m_general_page;
		t_owned_ptr<t_obelisk_page>                 m_obelisk_page;
		t_owned_ptr<t_player_page>                  m_player_page;
		t_owned_ptr<t_teams_page>                   m_teams_page;
		t_owned_ptr<t_winloss_page>                 m_winloss_page;
		t_owned_ptr<t_prologue_info_page>           m_prologue_page;
		t_owned_ptr<t_epilogue_info_page>           m_epilogue_page;
		t_owned_ptr<t_carryover_artifacts_page>     m_carryover_artifacts_page; // or null
		t_owned_ptr<t_artifact_ai_importance_page>  m_artifact_ai_importance_page;
		CButton                                     m_ok_button;
		bool                                        m_name_is_empty;
	}; // SIZE(t_map_properties_sheet, 0x100)

	VA(0x004f5bd0, 0x4c0)
	t_map_properties_sheet::t_map_properties_sheet(CWnd* parent, t_editor_adventure_map& map,
	                                               t_edit_script_context_info const& context, bool has_carryover)
		: CPropertySheet(k_map_properties_str.c_str(), parent),
		  m_allowed_artifacts_page(new t_allowed_artifacts_page(map)),
		  m_allowed_heroes_page(new t_allowed_heroes_page(map)),
		  m_allowed_skills_page(new t_allowed_skills_page(map)),
		  m_allowed_spells_page(new t_allowed_spells_page(map)),
		  m_events_page(new t_events_page(map, context)),
		  m_obelisk_page(new t_obelisk_page(map)),
		  m_player_page(new t_player_page(map)),
		  m_teams_page(new t_teams_page(map)),
		  m_winloss_page(new t_winloss_page(map)),
		  m_prologue_page(new t_prologue_info_page(map)),
		  m_epilogue_page(new t_epilogue_info_page(map)),
		  m_artifact_ai_importance_page(new t_artifact_ai_importance_page(map)),
		  m_name_is_empty(false)
	{
		m_general_page.reset(new t_general_page(map, bound_handler(*this, &t_map_properties_sheet::on_name_entered),
		                                        bound_handler(*this, &t_map_properties_sheet::on_name_cleared)));
		if (has_carryover)
			m_carryover_artifacts_page.reset(new t_carryover_artifacts_page(map));
		m_psh.dwFlags |= PSH_NOAPPLYNOW;
		AddPage(m_general_page.get());
		AddPage(m_winloss_page.get());
		AddPage(m_player_page.get());
		AddPage(m_teams_page.get());
		AddPage(m_events_page.get());
		AddPage(m_obelisk_page.get());
		AddPage(m_allowed_heroes_page.get());
		AddPage(m_allowed_spells_page.get());
		AddPage(m_allowed_skills_page.get());
		AddPage(m_allowed_artifacts_page.get());
		AddPage(m_prologue_page.get());
		AddPage(m_epilogue_page.get());
		AddPage(m_artifact_ai_importance_page.get());
		if (m_carryover_artifacts_page.get() != NULL)
			AddPage(m_carryover_artifacts_page.get());
	}

	VA(0x004f60b0, 0x189)
	t_map_properties_sheet::~t_map_properties_sheet()
	{
	}

	VA(0x004f6240, 0x16)
	void t_map_properties_sheet::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDOK, m_ok_button);
	}

	VA(0x004f6260, 0x105)
	bool t_map_properties_sheet::is_modified() const
	{
		return m_events_page->is_modified() || m_obelisk_page->is_modified() || m_general_page->is_modified()
		       || m_winloss_page->is_modified() || m_player_page->is_modified() || m_teams_page->is_modified()
		       || m_allowed_heroes_page->is_modified() || m_allowed_spells_page->is_modified()
		       || m_allowed_skills_page->is_modified() || m_allowed_artifacts_page->is_modified()
		       || m_prologue_page->is_modified() || m_epilogue_page->is_modified()
		       || m_artifact_ai_importance_page->is_modified()
		       || (m_carryover_artifacts_page.get() != NULL && m_carryover_artifacts_page->is_modified());
	}

	// The same initialization as the campaign property sheet binds the OK button.
	BOOL t_map_properties_sheet::OnInitDialog()
	{
		BOOL result = CPropertySheet::OnInitDialog();

		UpdateData(FALSE);
		return result;
	}

	VA(0x004f6370, 0x61)
	BOOL t_map_properties_sheet::OnCommand(WPARAM wParam, LPARAM lParam)
	{
		if (LOWORD(wParam) == IDOK && HIWORD(wParam) == BN_CLICKED
		    && (!m_winloss_page->validate(*this) || !m_player_page->validate(*this) || !m_obelisk_page->validate(*this)))
			return TRUE;
		return CPropertySheet::OnCommand(wParam, lParam);
	}

	VA(0x004f63e0, 0x1f)
	void t_map_properties_sheet::on_name_entered()
	{
		if (m_name_is_empty)
		{
			m_name_is_empty = false;
			m_ok_button.EnableWindow();
		}
	}

	VA(0x004f6400, 0x1f)
	void t_map_properties_sheet::on_name_cleared()
	{
		if (!m_name_is_empty)
		{
			m_name_is_empty = true;
			m_ok_button.EnableWindow(FALSE);
		}
	}
}

VA(0x004f6420, 0x8b)
bool edit_adventure_map(CWnd* parent, t_editor_adventure_map& map, t_edit_script_context_info const& context,
                        bool has_carryover)
{
	t_map_properties_sheet sheet(parent, map, context, has_carryover);

	return sheet.DoModal() == IDOK && sheet.is_modified();
}
