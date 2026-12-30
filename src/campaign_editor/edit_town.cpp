#include "stdafx.h"

#include "edit_town.h"

#include <memory>

#include "ai_data_property_page.h"
#include "army_troops_dialog.h"
#include "building_traits.h"
#include "campaign_editor_strings.h"
#include "complex_scriptable_properties_events_page.h"
#include "dialog_template_data.h"
#include "disabled_check_listbox.h"
#include "edit_adv_object_context.h"
#include "editor_army_troops.h"
#include "editor_building_traits.h"
#include "editor_player_name.h"
#include "editor_town.h"
#include "enum_operators.h"
#include "external_string.h"
#include "format_string.h"
#include "handler.h"
#include "is_blank.h"
#include "mfc_control_item_insert_failure.h"
#include "owned_ptr.h"
#include "random_town_building_traits.h"
#include "replace_keywords.h"
#include "resource.h"
#include "shared_ptr.h"
#include "skill_properties.h"
#include "spell_properties.h"
#include "town_properties.h"
#include "town_school_skills.h"

// Evidence: the names of the tables are constants of this object, at 0x0073c400. The names of the
// members are ours.
template <>
struct t_complex_scriptable_traits<t_editor_town_base>
{
	enum
	{
		k_events_page_id = IDD_TOWN_EVENTS,
		k_built_in_event_list_id = IDD_TOWN_BUILT_IN_EVENT_LIST,
		k_timed_event_list_id = IDD_TOWN_TIMED_EVENT_LIST,
		k_named_event_list_id = IDD_TOWN_NAMED_EVENT_LIST,

		k_built_in_event_count = k_town_scriptable_event_count
	};

	static char const k_events_page_table_name[];
	static char const k_built_in_event_list_table_name[];
	static char const k_timed_event_list_table_name[];
	static char const k_named_event_list_table_name[];

	static std::string const& get_built_in_event_name(int event)
	{
		static t_external_string const* const k_names[k_built_in_event_count] = {
			&k_town_event_begin_combat_str,
			&k_town_event_lose_combat_str,
			&k_town_event_win_combat_str,
			&k_town_event_entered_str,
		};

		return *k_names[event];
	}
	static t_script_context get_script_context() // of the events that are not built in
	{
		return k_script_context_town;
	}
};

char const t_complex_scriptable_traits<t_editor_town_base>::k_events_page_table_name[] = "properties_events";
char const t_complex_scriptable_traits<t_editor_town_base>::k_built_in_event_list_table_name[] = "built_in_event_list";
char const t_complex_scriptable_traits<t_editor_town_base>::k_timed_event_list_table_name[] = "event_list";
char const t_complex_scriptable_traits<t_editor_town_base>::k_named_event_list_table_name[] = "event_list";

// Evidence: the names of the classes stand in the type information. The names of the functions and
// of the members are ours.
namespace
{
	typedef t_editor_town_base::t_building_state  t_building_state;
	typedef t_editor_town_base::t_building_states t_building_states;

	// A town cannot keep a blank name: the sheet cannot be closed with OK before.
	class t_general_page_client
	{
	public:
		virtual void disable_ok_button() = 0;
		virtual void enable_ok_button() = 0;

	protected:
		~t_general_page_client()
		{
		}
	}; // SIZE(t_general_page_client, 0x4)

	class t_general_page_base : public CPropertyPage
	{
	public:
		t_general_page_base(t_general_page_client& client, t_editor_town_base& object, t_edit_adv_object_context const& context);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void        DoDataExchange(CDataExchange* pDX);
		virtual BOOL        OnInitDialog();
		virtual void        OnOK();
		virtual std::string get_alignment_text() const = 0;
		afx_msg void        on_change_name();
		afx_msg void        on_custom_garrison_clicked();
		afx_msg void        on_custom_name_clicked();
		afx_msg void        OnDestroy();
		DECLARE_MESSAGE_MAP()

		void set_modified()
		{
			m_modified = true;
		}

	private:
		void        init_garrison_dialog();
		std::string get_given_name() const; // empty if the game chooses the name
		void        init_owner_box();
		void        read_garrison();
		void        read_name();
		void        init_alignment_text();
		void        init_name_controls();

		t_general_page_client&            m_client;
		t_editor_town_base&               m_object;
		t_edit_adv_object_context const&  m_context;
		t_dialog_template                 m_dialog_template;
		bool                              m_modified;
		t_player_color                    m_owner;
		std::string                       m_name; // kept while the game chooses the name
		bool                              m_has_valid_name;
		bool                              m_has_custom_name;
		bool                              m_has_custom_garrison;
		t_owned_ptr<t_editor_army_troops> m_garrison; // the one that the dialog changes
		CStatic                           m_alignment_text;

	protected:
		CButton   m_link_button; // the kind of the town is that of a player
		CComboBox m_linked_player_box;

	private:
		CComboBox                         m_owner_box;
		CEdit                             m_name_edit;
		CButton                           m_custom_name_button;
		CButton                           m_custom_garrison_button;
		t_owned_ptr<t_army_troops_dialog> m_troops_dialog;
	}; // SIZE(t_general_page_base, 0x264)

	BEGIN_MESSAGE_MAP(t_general_page_base, CPropertyPage)
		ON_EN_CHANGE(IDC_NAME, on_change_name)
		ON_BN_CLICKED(IDC_CUSTOM_TOWN_GARRISON, on_custom_garrison_clicked)
		ON_BN_CLICKED(IDC_CUSTOM_TOWN_NAME, on_custom_name_clicked)
		ON_WM_DESTROY()
	END_MESSAGE_MAP()

	VA(0x005331b0, 0x1c0)
	t_general_page_base::t_general_page_base(t_general_page_client& client, t_editor_town_base& object,
	                                         t_edit_adv_object_context const& context)
		: m_client(client), m_object(object), m_context(context), m_modified(false)
	{
		create_dialog_template(IDD_TOWN_PROPERTIES, "town_properties_general", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	VA(0x005334d0, 0xb2)
	void t_general_page_base::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_ALIGNMENT, m_alignment_text);
		DDX_Control(pDX, IDC_LINK_TOWN_TO_PLAYER, m_link_button);
		DDX_Control(pDX, IDC_LINK_PLAYER_COLOR, m_linked_player_box);
		DDX_Control(pDX, IDC_OWNER, m_owner_box);
		DDX_Control(pDX, IDC_NAME, m_name_edit);
		DDX_Control(pDX, IDC_CUSTOM_TOWN_NAME, m_custom_name_button);
		DDX_Control(pDX, IDC_CUSTOM_TOWN_GARRISON, m_custom_garrison_button);
		if (pDX->m_bSaveAndValidate && m_has_custom_garrison && !m_troops_dialog->UpdateData())
			pDX->Fail();
	}

	VA(0x00533590, 0x192)
	BOOL t_general_page_base::OnInitDialog()
	{
		m_modified = false;
		m_owner = m_object.get_owner();
		read_name();
		m_has_custom_name = !m_name.empty();
		read_garrison();
		CPropertyPage::OnInitDialog();
		init_alignment_text();
		init_owner_box();
		init_name_controls();
		init_garrison_dialog();
		return TRUE;
	}

	VA(0x00533730, 0x234)
	void t_general_page_base::OnOK()
	{
		CPropertyPage::OnOK();

		bool is_garrison_changed;

		if (m_has_custom_garrison)
		{
			t_editor_army_troops const* garrison = m_object.get_garrison();

			is_garrison_changed = garrison == NULL || !(*m_garrison == *garrison);
		}
		else
			is_garrison_changed = m_object.get_garrison() != NULL;

		t_player_color owner = static_cast<t_player_color>(m_owner_box.GetItemData(m_owner_box.GetCurSel()));
		std::string    name;

		get_given_name().swap(name);
		m_modified = m_modified || is_garrison_changed || owner != m_object.get_owner() || name != m_object.get_given_name();
		m_object.set_owner(owner);
		m_object.set_given_name(name);
		if (is_garrison_changed)
		{
			std::auto_ptr<t_editor_army_troops> garrison;

			if (m_has_custom_garrison)
				garrison = std::auto_ptr<t_editor_army_troops>(new t_editor_army_troops(*m_garrison));
			m_object.set_garrison(garrison);
		}
	}

	VA(0x00533970, 0xc3)
	void t_general_page_base::read_garrison()
	{
		m_garrison.reset(new t_editor_army_troops);

		t_editor_army_troops const* garrison = m_object.get_garrison();

		if (garrison != NULL)
		{
			m_has_custom_garrison = true;
			*m_garrison = *garrison;
		}
		else
			m_has_custom_garrison = false;
	}

	// Chosen for the match, not proven: read the name and its validity here.
	//
	// Evidence: the random town at 0x5344f0 calls init_alignment_text. Moving the two
	// assignments to OnInitDialog inlines it. Moving the custom-name test here
	// changes the base page at 0x533590.
	void t_general_page_base::read_name()
	{
		m_name = m_object.get_given_name();
		m_has_valid_name = true;
	}

	VA(0x00533a40, 0x15a)
	void t_general_page_base::on_change_name()
	{
		if (!m_name_edit.IsWindowEnabled())
			return;

		bool had_valid_name = m_has_valid_name;

		get_window_text(m_name_edit).swap(m_name);
		m_has_valid_name = !is_blank(m_name);
		if (m_has_valid_name)
		{
			if (!had_valid_name)
				m_client.enable_ok_button();
		}
		else if (had_valid_name)
			m_client.disable_ok_button();
	}

	VA(0x00533ba0, 0x44)
	void t_general_page_base::on_custom_garrison_clicked()
	{
		m_has_custom_garrison = !m_has_custom_garrison;
		m_custom_garrison_button.SetCheck(m_has_custom_garrison);
		m_troops_dialog->EnableWindow(m_has_custom_garrison);
	}

	VA(0x00533bf0, 0xc8)
	void t_general_page_base::on_custom_name_clicked()
	{
		m_has_custom_name = !m_has_custom_name;
		m_custom_name_button.SetCheck(m_has_custom_name);
		if (m_has_custom_name)
		{
			if (!m_has_valid_name)
				m_client.disable_ok_button();
			set_window_text(m_name_edit, m_name);
			m_name_edit.EnableWindow();
			GotoDlgCtrl(&m_name_edit);
		}
		else
		{
			m_name_edit.EnableWindow(FALSE);
			set_window_text(m_name_edit, k_unknown_str);
			if (!m_has_valid_name)
				m_client.enable_ok_button();
		}
	}

	VA(0x00533cc0, 0x27)
	void t_general_page_base::OnDestroy()
	{
		m_troops_dialog.reset();
		CPropertyPage::OnDestroy();
	}

	VA(0x00533cf0, 0xba)
	std::string t_general_page_base::get_given_name() const
	{
		std::string result;

		if (m_has_custom_name)
			result = m_name;
		return result;
	}

	VA(0x00533db0, 0x81)
	void t_general_page_base::init_alignment_text()
	{
		set_window_text(m_alignment_text, get_alignment_text());
	}

	VA(0x00533e40, 0xcd)
	void t_general_page_base::init_garrison_dialog()
	{
		m_troops_dialog.reset(new t_army_troops_dialog(IDD_TOWN_TROOPS, this, *m_garrison, m_context, false));
		replace_dlg_item(*this, IDC_PANE, *m_troops_dialog);
		m_custom_garrison_button.SetCheck(m_has_custom_garrison);
		if (!m_has_custom_garrison)
			m_troops_dialog->EnableWindow(FALSE);
	}

	VA(0x00533f10, 0x6f)
	void t_general_page_base::init_name_controls()
	{
		if (m_has_custom_name)
			set_window_text(m_name_edit, m_name);
		else
		{
			m_name_edit.EnableWindow(FALSE);
			set_window_text(m_name_edit, k_unknown_str);
		}
		m_custom_name_button.SetCheck(m_has_custom_name);
	}

	VA(0x00533f80, 0x106)
	void t_general_page_base::init_owner_box()
	{
		insert_item(m_owner_box, get_editor_player_name(k_player_gray), k_player_gray);
		for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
			insert_item(m_owner_box, get_editor_player_name(color), color);
		select_item(m_owner_box, m_owner);
		m_owner_box.EnableWindow(m_context.has_players());
	}

	class t_town_general_page : public t_general_page_base
	{
	public:
		t_town_general_page(t_general_page_client& client, t_editor_town& object, t_edit_adv_object_context const& context)
			: t_general_page_base(client, object, context), m_object(object)
		{
		}

	protected:
		virtual BOOL        OnInitDialog();
		virtual std::string get_alignment_text() const;

	private:
		t_editor_town& m_object;
	}; // SIZE(t_town_general_page, 0x268)

	VA(0x00534090, 0x1fb)
	std::string t_town_general_page::get_alignment_text() const
	{
		t_town_type type = m_object.get_type();

		return replace_keywords(k_town_alignment_fmt_str, "%town_type", get_town_type_name(type), "%alignment",
		                        get_alignment_name(type));
	}

	VA(0x00534290, 0xfe)
	BOOL t_town_general_page::OnInitDialog()
	{
		t_general_page_base::OnInitDialog();
		m_link_button.ShowWindow(SW_HIDE);
		m_linked_player_box.ShowWindow(SW_HIDE);
		return TRUE;
	}

	class t_random_town_general_page : public t_general_page_base
	{
	public:
		t_random_town_general_page(t_general_page_client& client, t_editor_random_town& object,
		                           t_edit_adv_object_context const& context)
			: t_general_page_base(client, object, context), m_object(object)
		{
		}

	protected:
		virtual BOOL        OnInitDialog();
		virtual void        OnOK();
		virtual std::string get_alignment_text() const;
		afx_msg void        on_link_clicked();
		DECLARE_MESSAGE_MAP()

	private:
		t_editor_random_town& m_object;
	}; // SIZE(t_random_town_general_page, 0x268)

	BEGIN_MESSAGE_MAP(t_random_town_general_page, t_general_page_base)
		ON_BN_CLICKED(IDC_LINK_TOWN_TO_PLAYER, on_link_clicked)
	END_MESSAGE_MAP()

	VA(0x005343a0, 0x14b)
	std::string t_random_town_general_page::get_alignment_text() const
	{
		return k_unknown_str;
	}

	VA(0x005344f0, 0x195)
	BOOL t_random_town_general_page::OnInitDialog()
	{
		t_general_page_base::OnInitDialog();
		m_link_button.ShowWindow(SW_SHOW);
		m_linked_player_box.ShowWindow(SW_SHOW);
		for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
		{
			std::string name = get_player_color_name(color);
			int         index = m_linked_player_box.AddString(name.c_str());

			m_linked_player_box.SetItemData(index, color);
			if (color == m_object.get_linked_player())
				m_linked_player_box.SetCurSel(index);
		}
		if (m_object.get_linked_player() == k_player_gray)
			m_linked_player_box.SetCurSel(0);
		m_link_button.SetCheck(m_object.get_link_type() == k_link_player);
		on_link_clicked();
		return TRUE;
	}

	VA(0x00534690, 0x98)
	void t_random_town_general_page::OnOK()
	{
		t_general_page_base::OnOK();
		if (m_link_button.GetCheck() != BST_UNCHECKED)
		{
			if (m_object.get_link_type() != k_link_player)
				set_modified();

			t_player_color player =
				static_cast<t_player_color>(m_linked_player_box.GetItemData(m_linked_player_box.GetCurSel()));

			if (player != m_object.get_linked_player())
				set_modified();
			m_object.set_linked_player(player);
		}
		else if (m_object.get_link_type() != k_link_none)
		{
			set_modified();
			m_object.set_link_type(k_link_none);
		}
	}

	VA(0x00534730, 0x3b)
	void t_random_town_general_page::on_link_clicked()
	{
		if (m_link_button.GetCheck() != BST_UNCHECKED)
			m_linked_player_box.EnableWindow();
		else
			m_linked_player_box.EnableWindow(FALSE);
	}

	int const k_building_state_count = t_editor_town_base::k_building_disabled + 1;

	class t_building_tree_control;

	// Hears of every click that changes the state of a building.
	class t_building_tree_control_client
	{
	public:
		virtual void on_state_changed(t_building_tree_control& tree, HTREEITEM item,
		                              t_building_state old_state, t_building_state new_state) = 0;

	protected:
		~t_building_tree_control_client()
		{
		}
	}; // SIZE(t_building_tree_control_client, 0x4)

	// The buildings of a town. Each stands below the one that it needs, and has three states: a
	// click brings the next one.
	class t_building_tree_control : public CTreeCtrl
	{
	public:
		t_building_tree_control(t_building_tree_control_client& client);

		HTREEITEM        find_item(DWORD data, HTREEITEM parent = TVI_ROOT) const;
		t_building_state get_state(HTREEITEM item) const
		{
			TVITEM tree_item;

			tree_item.mask = TVIF_HANDLE | TVIF_STATE;
			tree_item.hItem = item;
			tree_item.stateMask = TVIS_STATEIMAGEMASK;
			GetItem(&tree_item);
			return static_cast<t_building_state>(tree_item.state / INDEXTOSTATEIMAGEMASK(1) - 1);
		}
		HTREEITEM insert_item(HTREEITEM parent, std::string const& text, DWORD data);
		void      set_state(HTREEITEM item, t_building_state state)
		{
			TVITEM tree_item;

			tree_item.mask = TVIF_HANDLE | TVIF_STATE;
			tree_item.hItem = item;
			tree_item.stateMask = TVIS_STATEIMAGEMASK;
			tree_item.state = INDEXTOSTATEIMAGEMASK(state + 1);
			SetItem(&tree_item);
		}

	protected:
		virtual void PreSubclassWindow();
		afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
		afx_msg void OnLButtonDblClk(UINT nFlags, CPoint point);
		DECLARE_MESSAGE_MAP()

	private:
		void select_next_state(HTREEITEM item);

		t_building_tree_control_client& m_client;
	}; // SIZE(t_building_tree_control, 0x40)

	BEGIN_MESSAGE_MAP(t_building_tree_control, CTreeCtrl)
		ON_WM_LBUTTONDOWN()
		ON_WM_LBUTTONDBLCLK()
	END_MESSAGE_MAP()

	HICON load_small_icon(UINT id)
	{
		int width = ::GetSystemMetrics(SM_CXSMICON);
		int height = ::GetSystemMetrics(SM_CYSMICON);

		return static_cast<HICON>(
			::LoadImage(AfxGetResourceHandle(), MAKEINTRESOURCE(id), IMAGE_ICON, width, height, LR_DEFAULTCOLOR));
	}

	// The pictures of the states.
	//
	// Evidence: the function that destroys the list stands in front of the
	// constructor of the control.
	CImageList& get_state_images()
	{
		static CImageList images;
		static bool       is_initialized = false;

		if (!is_initialized)
		{
			int width = ::GetSystemMetrics(SM_CXSMICON);
			int height = ::GetSystemMetrics(SM_CYSMICON);

			images.Create(width, height, ILC_MASK, k_building_state_count + 1, 0);
			images.Add(load_small_icon(IDI_CHECK_NONE)); // a state of 0 has no picture
			images.Add(load_small_icon(IDI_CHECK_LISTBOX_UNCHECKED));
			images.Add(load_small_icon(IDI_CHECK_LISTBOX_CHECKED));
			images.Add(load_small_icon(IDI_CHECK_LISTBOX_DISABLED));
			is_initialized = true;
		}
		return images;
	}

	t_building_tree_control::t_building_tree_control(t_building_tree_control_client& client)
		: m_client(client)
	{
	}

	VA(0x005347c0, 0x176)
	void t_building_tree_control::PreSubclassWindow()
	{
		CTreeCtrl::PreSubclassWindow();
		SetImageList(&get_state_images(), TVSIL_STATE);
	}

	VA(0x00534940, 0x67)
	HTREEITEM t_building_tree_control::find_item(DWORD data, HTREEITEM parent) const
	{
		for (HTREEITEM item = GetChildItem(parent); item != NULL; item = GetNextSiblingItem(item))
		{
			if (GetItemData(item) == data)
				return item;

			HTREEITEM result = find_item(data, item);

			if (result != NULL)
				return result;
		}
		return NULL;
	}

	inline HTREEITEM t_building_tree_control::insert_item(HTREEITEM parent, std::string const& text, DWORD data)
	{
		TVINSERTSTRUCT insertion;

		insertion.hParent = parent;
		insertion.hInsertAfter = TVI_LAST;
		insertion.item.mask = TVIF_TEXT | TVIF_PARAM | TVIF_STATE;

		char const* string = text.c_str();

		insertion.item.pszText = const_cast<char*>(string);
		insertion.item.cchTextMax = text.size();
		insertion.item.stateMask = TVIS_STATEIMAGEMASK;
		insertion.item.state = INDEXTOSTATEIMAGEMASK(t_editor_town_base::k_building_not_built + 1);
		insertion.item.lParam = data;
		return InsertItem(&insertion);
	}

	VA(0x005349b0, 0xba)
	void t_building_tree_control::OnLButtonDown(UINT nFlags, CPoint point)
	{
		CTreeCtrl::OnLButtonDown(nFlags, point);

		UINT      hit_flags;
		HTREEITEM item = HitTest(point, &hit_flags);

		if (item != NULL && (hit_flags & TVHT_ONITEMSTATEICON))
			select_next_state(item);
	}

	VA(0x00534a70, 0xc8)
	void t_building_tree_control::OnLButtonDblClk(UINT nFlags, CPoint point)
	{
		UINT      hit_flags;
		HTREEITEM item = HitTest(point, &hit_flags);

		if (item != NULL && (hit_flags & TVHT_ONITEMSTATEICON))
			select_next_state(item);
		else
			CTreeCtrl::OnLButtonDblClk(nFlags, point);
	}

	inline void t_building_tree_control::select_next_state(HTREEITEM item)
	{
		t_building_state old_state = get_state(item);
		t_building_state new_state = enum_add(old_state, 1);

		if (new_state >= k_building_state_count)
			new_state = t_editor_town_base::k_building_not_built;
		set_state(item, new_state);
		m_client.on_state_changed(*this, item, old_state, new_state);
	}

	class t_building_page_base : public CPropertyPage, private t_building_tree_control_client
	{
	public:
		t_building_page_base(t_editor_town_base& object);

		bool is_modified() const
		{
			return m_modified;
		}

		virtual void on_state_changed(t_building_tree_control& tree, HTREEITEM item,
		                              t_building_state old_state, t_building_state new_state);

	protected:
		virtual void               DoDataExchange(CDataExchange* pDX);
		virtual BOOL               OnInitDialog();
		virtual void               OnOK();
		virtual t_town_building    get_alternative_building(t_town_building building) const = 0;
		virtual std::string        get_building_name(t_town_building building) const = 0;
		virtual t_town_building    get_base_building(t_town_building building) const = 0;
		virtual bool               has_building(t_town_building building) const = 0;
		afx_msg void               on_custom_buildings_clicked();
		afx_msg void               on_has_fort_clicked();
		DECLARE_MESSAGE_MAP()

	private:
		void                             add_buildings(t_town_building base_building, HTREEITEM parent);
		void                             clear_states(HTREEITEM parent);
		std::auto_ptr<t_building_states> get_states() const; // NULL for the usual buildings
		void                             get_states(t_building_states& states, HTREEITEM parent) const;
		void                             on_building_built(HTREEITEM item);
		void                             on_building_removed(HTREEITEM item);
		void                             set_states(t_building_states const& states, HTREEITEM parent);

		t_editor_town_base&     m_object;
		t_dialog_template       m_dialog_template;
		bool                    m_modified;
		bool                    m_has_custom_buildings;
		bool                    m_has_fort; // among the usual buildings
		CButton                 m_custom_buildings_button;
		CButton                 m_fort_button;
		t_building_tree_control m_building_tree;
	}; // SIZE(t_building_page_base, 0x154)

	BEGIN_MESSAGE_MAP(t_building_page_base, CPropertyPage)
		ON_BN_CLICKED(IDC_CUSTOM_BUILDINGS, on_custom_buildings_clicked)
		ON_BN_CLICKED(IDC_HAS_FORT, on_has_fort_clicked)
	END_MESSAGE_MAP()

	VA(0x00534b50, 0x17a)
	t_building_page_base::t_building_page_base(t_editor_town_base& object)
		: m_object(object), m_modified(false), m_building_tree(*this)
	{
		create_dialog_template(IDD_TOWN_BUILDINGS, "town_properties_buildings", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	VA(0x00534da0, 0x43)
	void t_building_page_base::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_CUSTOM_BUILDINGS, m_custom_buildings_button);
		DDX_Control(pDX, IDC_HAS_FORT, m_fort_button);
		DDX_Control(pDX, IDC_BUILDING_TREE, m_building_tree);
	}

	VA(0x00534df0, 0x165)
	BOOL t_building_page_base::OnInitDialog()
	{
		m_modified = false;

		t_building_states const* states = m_object.get_buildings();

		m_has_custom_buildings = states != NULL;
		m_has_fort = m_object.get_fort();
		CPropertyPage::OnInitDialog();
		add_buildings(k_building_none, TVI_ROOT);
		m_building_tree.EnsureVisible(m_building_tree.GetChildItem(TVI_ROOT));
		if (m_has_custom_buildings)
		{
			m_custom_buildings_button.SetCheck(BST_CHECKED);
			m_fort_button.EnableWindow(FALSE);
			set_states(*states, TVI_ROOT);
		}
		else
		{
			m_fort_button.SetCheck(m_has_fort);
			m_building_tree.EnableWindow(FALSE);
		}
		return TRUE;
	}

	bool are_different(t_building_states const* states, t_building_states const* other_states)
	{
		if ((states != NULL) != (other_states != NULL))
			return true;
		if (states == NULL)
			return false;
		return *states != *other_states;
	}

	VA(0x00534f60, 0x11b)
	void t_building_page_base::OnOK()
	{
		CPropertyPage::OnOK();

		std::auto_ptr<t_building_states> states = get_states();
		t_building_states const*         new_states = states.get();
		t_building_states const*         old_states = m_object.get_buildings();

		if (are_different(new_states, old_states))
		{
			m_modified = true;
			m_object.set_buildings(states);
		}
		if (m_object.get_buildings() == NULL && m_has_fort != m_object.get_fort())
		{
			m_modified = true;
			m_object.set_fort(m_has_fort);
		}
	}

	VA(0x00535080, 0xef)
	void t_building_page_base::on_state_changed(t_building_tree_control& tree, HTREEITEM item,
	                                             t_building_state old_state, t_building_state new_state)
	{
		if (new_state == t_editor_town_base::k_building_built)
			on_building_built(item);
		else if (old_state == t_editor_town_base::k_building_built)
			on_building_removed(item);
	}

	// A building needs the one above it, and may exclude another one.
	VA(0x00535170, 0x21c)
	void t_building_page_base::on_building_built(HTREEITEM item)
	{
		HTREEITEM parent = m_building_tree.GetParentItem(item);

		if (parent != NULL && m_building_tree.get_state(parent) != t_editor_town_base::k_building_built)
		{
			m_building_tree.set_state(parent, t_editor_town_base::k_building_built);
			on_building_built(parent);
		}

		t_town_building building = static_cast<t_town_building>(m_building_tree.GetItemData(item));
		t_town_building alternative = get_alternative_building(building);

		if (alternative != k_building_none)
		{
			HTREEITEM alternative_item = m_building_tree.find_item(alternative);

			if (m_building_tree.get_state(alternative_item) == t_editor_town_base::k_building_built)
			{
				m_building_tree.set_state(alternative_item, t_editor_town_base::k_building_not_built);
				on_building_removed(alternative_item);
			}
		}
	}

	VA(0x00535390, 0xf9)
	void t_building_page_base::on_custom_buildings_clicked()
	{
		m_has_custom_buildings = !m_has_custom_buildings;
		m_custom_buildings_button.SetCheck(m_has_custom_buildings);
		if (m_has_custom_buildings)
		{
			m_has_fort = false;
			m_fort_button.SetCheck(BST_UNCHECKED);
		}
		else
			clear_states(TVI_ROOT);
		m_fort_button.EnableWindow(!m_has_custom_buildings);
		m_building_tree.EnableWindow(m_has_custom_buildings);
	}

	// No building can stay without the one above it.
	VA(0x00535490, 0xbb)
	void t_building_page_base::on_building_removed(HTREEITEM item)
	{
		for (HTREEITEM child = m_building_tree.GetChildItem(item); child != NULL; child = m_building_tree.GetNextSiblingItem(child))
		{
			if (m_building_tree.get_state(child) == t_editor_town_base::k_building_built)
			{
				m_building_tree.set_state(child, t_editor_town_base::k_building_not_built);
				on_building_removed(child);
			}
		}
	}

	VA(0x00535550, 0x2c)
	void t_building_page_base::on_has_fort_clicked()
	{
		m_has_fort = !m_has_fort;
		m_fort_button.SetCheck(m_has_fort);
	}

	VA(0x00535580, 0x10e)
	void t_building_page_base::add_buildings(t_town_building base_building, HTREEITEM parent)
	{
		for (t_town_building building = k_building_village_hall; building < k_town_building_count; enum_incr(building))
		{
			if (building != k_building_village_hall && has_building(building) && get_base_building(building) == base_building)
			{
				HTREEITEM item = m_building_tree.insert_item(parent, get_building_name(building), building);

				add_buildings(building, item);
				m_building_tree.Expand(item, TVE_EXPAND);
			}
		}
	}

	VA(0x00535690, 0x82)
	void t_building_page_base::clear_states(HTREEITEM parent)
	{
		for (HTREEITEM item = m_building_tree.GetChildItem(parent); item != NULL; item = m_building_tree.GetNextSiblingItem(item))
		{
			m_building_tree.set_state(item, t_editor_town_base::k_building_not_built);
			clear_states(item);
		}
	}

	VA(0x00535720, 0x140)
	std::auto_ptr<t_building_states> t_building_page_base::get_states() const
	{
		std::auto_ptr<t_building_states> states;

		if (m_has_custom_buildings)
		{
			states = std::auto_ptr<t_building_states>(new t_building_states(t_editor_town_base::k_building_not_built));
			get_states(*states, TVI_ROOT);
		}
		return states;
	}

	VA(0x00535860, 0x9a)
	void t_building_page_base::get_states(t_building_states& states, HTREEITEM parent) const
	{
		for (HTREEITEM item = m_building_tree.GetChildItem(parent); item != NULL; item = m_building_tree.GetNextSiblingItem(item))
		{
			t_town_building building = static_cast<t_town_building>(m_building_tree.GetItemData(item));

			states[building] = m_building_tree.get_state(item);
			get_states(states, item);
		}
	}

	VA(0x00535900, 0x99)
	void t_building_page_base::set_states(t_building_states const& states, HTREEITEM parent)
	{
		for (HTREEITEM item = m_building_tree.GetChildItem(parent); item != NULL; item = m_building_tree.GetNextSiblingItem(item))
		{
			t_town_building building = static_cast<t_town_building>(m_building_tree.GetItemData(item));

			m_building_tree.set_state(item, states[building]);
			set_states(states, item);
		}
	}

	class t_town_building_page : public t_building_page_base
	{
	public:
		t_town_building_page(t_editor_town& object);

	protected:
		virtual t_town_building get_alternative_building(t_town_building building) const;
		virtual std::string     get_building_name(t_town_building building) const;
		virtual t_town_building get_base_building(t_town_building building) const;
		virtual bool            has_building(t_town_building building) const;

	private:
		t_editor_town& m_object;
	}; // SIZE(t_town_building_page, 0x158)

	t_town_building_page::t_town_building_page(t_editor_town& object)
		: t_building_page_base(object), m_object(object)
	{
	}

	VA(0x00535a60, 0x19)
	t_town_building t_town_building_page::get_alternative_building(t_town_building building) const
	{
		return ::get_alternative_building(m_object.get_type(), building);
	}

	VA(0x00535a80, 0x140)
	std::string t_town_building_page::get_building_name(t_town_building building) const
	{
		return get_traits(m_object.get_type(), building).name;
	}

	VA(0x00535bc0, 0x19)
	t_town_building t_town_building_page::get_base_building(t_town_building building) const
	{
		return ::get_base_building(m_object.get_type(), building);
	}

	VA(0x00535be0, 0x1f)
	bool t_town_building_page::has_building(t_town_building building) const
	{
		return town_has_building(m_object.get_type(), building);
	}

	class t_random_town_building_page : public t_building_page_base
	{
	public:
		t_random_town_building_page(t_editor_random_town& object);

	protected:
		virtual t_town_building get_alternative_building(t_town_building building) const;
		virtual std::string     get_building_name(t_town_building building) const;
		virtual t_town_building get_base_building(t_town_building building) const;
		virtual bool            has_building(t_town_building building) const;
	}; // SIZE(t_random_town_building_page, 0x154)

	t_random_town_building_page::t_random_town_building_page(t_editor_random_town& object)
		: t_building_page_base(object)
	{
	}

	VA(0x00535cc0, 0xc)
	t_town_building t_random_town_building_page::get_alternative_building(t_town_building building) const
	{
		return get_random_town_alternative_building(building);
	}

	VA(0x00535cd0, 0x12e)
	std::string t_random_town_building_page::get_building_name(t_town_building building) const
	{
		return get_random_town_building_name(building);
	}

	VA(0x00535e00, 0xc)
	t_town_building t_random_town_building_page::get_base_building(t_town_building building) const
	{
		return get_random_town_base_building(building);
	}

	VA(0x00535e10, 0xc)
	bool t_random_town_building_page::has_building(t_town_building building) const
	{
		return random_town_has_building(building);
	}

	// The buildings that teach spells.
	enum t_spell_building
	{
		k_spell_building_mage_guild,
		k_spell_building_first_library, // the magic of the alignment in front of the town's
		k_spell_building_second_library, // the magic of the alignment behind it

		k_spell_building_count
	};

	inline void enable_all_items(CCheckListBox& list)
	{
		int count = list.GetCount();

		for (int i = 0; i < count; i++)
			list.Enable(i);
	}

	inline void disable_checked_items(CCheckListBox& list)
	{
		int count = list.GetCount();

		for (int i = 0; i < count; i++)
			if (list.GetCheck(i) != BST_UNCHECKED)
				list.Enable(i, FALSE);
	}

	inline void disable_unchecked_items(CCheckListBox& list)
	{
		int count = list.GetCount();

		for (int i = 0; i < count; i++)
			if (list.GetCheck(i) == BST_UNCHECKED)
				list.Enable(i, FALSE);
	}

	class t_spells_page : public CPropertyPage
	{
	public:
		t_spells_page(t_editor_town& object);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_potential_spell_clicked();
		afx_msg void on_required_spell_clicked();
		afx_msg void on_selection_changed();
		DECLARE_MESSAGE_MAP()

	private:
		t_spell_building get_selected_building() const
		{
			return static_cast<t_spell_building>(m_building_box.GetItemData(m_building_box.GetCurSel()));
		}
		int get_selected_level() const
		{
			return m_level_box.GetItemData(m_level_box.GetCurSel());
		}
		int get_spell_count() const // that the building teaches
		{
			return get_mage_guild_spell_count(get_selected_level(), get_selected_building() != k_spell_building_mage_guild);
		}

		void init_building_box();
		void init_level_box();
		void init_spell_lists();
		void read_potential_spell(int index);
		void read_required_spell(int index);
		void show_spells();

		t_editor_town&             m_object;
		t_dialog_template          m_dialog_template;
		bool                       m_modified;
		t_editor_town::t_spell_set m_required_spells;
		t_editor_town::t_spell_set m_potential_spells;
		CComboBox                  m_building_box;
		CComboBox                  m_level_box;
		CCheckListBox              m_required_spell_list;
		CCheckListBox              m_potential_spell_list;
	}; // SIZE(t_spells_page, 0x1c8)

	BEGIN_MESSAGE_MAP(t_spells_page, CPropertyPage)
		ON_CLBN_CHKCHANGE(IDC_POTENTIAL_SPELLS, on_potential_spell_clicked)
		ON_CLBN_CHKCHANGE(IDC_REQUIRED_SPELLS, on_required_spell_clicked)
		ON_CBN_SELCHANGE(IDC_MAGE_GUILD_BUILDING, on_selection_changed)
		ON_CBN_SELCHANGE(IDC_SPELL_LEVEL, on_selection_changed)
	END_MESSAGE_MAP()

	// Evidence: the table stands behind the message map of t_town_sheet_base, among the virtual
	// tables (0x0073c6b8), so it is that of an inline function. But the code stands here and not
	// behind init_building_box, which alone calls it. What needed the function here is not known.
	VA(0x00535e30, 0x130)
	inline std::string get_spell_building_name(t_spell_building building)
	{
		static t_external_string const* const k_names[k_spell_building_count] = {
			&k_town_properties_spell_mage_guild_str,
			&k_town_properties_spell_first_library_str,
			&k_town_properties_spell_second_library_str,
		};

		return *k_names[building];
	}

	VA(0x00535f60, 0x19d)
	t_spells_page::t_spells_page(t_editor_town& object)
		: m_object(object), m_modified(false)
	{
		create_dialog_template(IDD_TOWN_SPELLS, "town_properties_spells", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	VA(0x005361b0, 0x55)
	void t_spells_page::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_MAGE_GUILD_BUILDING, m_building_box);
		DDX_Control(pDX, IDC_SPELL_LEVEL, m_level_box);
		DDX_Control(pDX, IDC_REQUIRED_SPELLS, m_required_spell_list);
		DDX_Control(pDX, IDC_POTENTIAL_SPELLS, m_potential_spell_list);
	}

	VA(0x00536210, 0x5e)
	BOOL t_spells_page::OnInitDialog()
	{
		m_modified = false;
		m_required_spells = m_object.get_required_spells();
		m_potential_spells = m_object.get_potential_spells();
		CPropertyPage::OnInitDialog();
		init_building_box();
		init_level_box();
		init_spell_lists();
		show_spells();
		return TRUE;
	}

	VA(0x00536270, 0x8a)
	void t_spells_page::OnOK()
	{
		CPropertyPage::OnOK();
		if (m_required_spells != m_object.get_required_spells() || m_potential_spells != m_object.get_potential_spells())
		{
			m_modified = true;
			m_object.set_required_spells(m_required_spells);
			m_object.set_potential_spells(m_potential_spells);
		}
	}

	VA(0x00536300, 0xaf)
	void t_spells_page::on_potential_spell_clicked()
	{
		int index = m_potential_spell_list.GetCurSel();

		read_potential_spell(index);

		t_spell spell = static_cast<t_spell>(m_potential_spell_list.GetItemData(index));

		if (!m_potential_spells[spell] && m_required_spells[spell])
		{
			index = find_item(m_required_spell_list, spell);
			m_required_spell_list.SetCheck(index, BST_UNCHECKED);
			read_required_spell(index);
		}
	}

	VA(0x005363b0, 0xaf)
	void t_spells_page::on_required_spell_clicked()
	{
		int index = m_required_spell_list.GetCurSel();

		read_required_spell(index);

		t_spell spell = static_cast<t_spell>(m_required_spell_list.GetItemData(index));

		if (m_required_spells[spell] && !m_potential_spells[spell])
		{
			index = find_item(m_potential_spell_list, spell);
			m_potential_spell_list.SetCheck(index, BST_CHECKED);
			read_potential_spell(index);
		}
	}

	// The town must keep enough spells: the last ones cannot be unchecked.
	VA(0x00536460, 0x229)
	void t_spells_page::read_potential_spell(int index)
	{
		t_spell spell = static_cast<t_spell>(m_potential_spell_list.GetItemData(index));

		if (m_potential_spell_list.GetCheck(index) != BST_UNCHECKED)
		{
			if (m_potential_spells[spell])
				return;
			m_potential_spells.set(spell);
			enable_all_items(m_potential_spell_list);
		}
		else
		{
			if (!m_potential_spells[spell])
				return;
			m_potential_spells.reset(spell);

			int spell_count = get_spell_count();
			int potential_count = 0;
			int item_count = m_potential_spell_list.GetCount();
			int i;

			for (i = 0; i < item_count; i++)
				if (m_potential_spells[m_potential_spell_list.GetItemData(i)])
					potential_count++;
			if (potential_count == spell_count)
				disable_checked_items(m_potential_spell_list);
		}
	}

	VA(0x00536690, 0x11)
	void t_spells_page::on_selection_changed()
	{
		init_spell_lists();
		show_spells();
	}

	// The town cannot be asked for more spells than it teaches.
	VA(0x005366b0, 0x233)
	void t_spells_page::read_required_spell(int index)
	{
		t_spell spell = static_cast<t_spell>(m_required_spell_list.GetItemData(index));

		if (m_required_spell_list.GetCheck(index) != BST_UNCHECKED)
		{
			if (m_required_spells[spell])
				return;
			m_required_spells.set(spell);

			int spell_count = get_spell_count();
			int required_count = 0;
			int item_count = m_required_spell_list.GetCount();
			int i;

			for (i = 0; i < item_count; i++)
				if (m_required_spells[m_required_spell_list.GetItemData(i)])
					required_count++;
			if (required_count == spell_count)
				disable_unchecked_items(m_required_spell_list);
		}
		else
		{
			if (!m_required_spells[spell])
				return;
			m_required_spells.reset(spell);
			enable_all_items(m_required_spell_list);
		}
	}

	VA(0x005368f0, 0x172)
	void t_spells_page::init_spell_lists()
	{
		t_spell_building building = get_selected_building();
		int              level = get_selected_level();

		m_required_spell_list.ResetContent();
		m_potential_spell_list.ResetContent();

		t_town_type town_type = m_object.get_type();
		t_town_type alignment;

		if (building == k_spell_building_mage_guild)
			alignment = town_type;
		else if (building == k_spell_building_first_library)
		{
			if (town_type == k_town_life)
				alignment = k_town_nature;
			else
				alignment = enum_subtract(town_type, 1);
		}
		else
		{
			if (town_type == k_town_nature)
				alignment = k_town_life;
			else
				alignment = enum_add(town_type, 1);
		}
		for (t_spell spell = k_spell_acid; spell < k_spell_count; enum_incr(spell))
		{
			if (spell_is(spell, k_spell_property_teachable) && get_spell_alignment(spell) == alignment
			    && get_spell_level(spell) == level)
			{
				std::string name = get_spell_name(spell);

				insert_item(m_required_spell_list, name, spell);
				insert_item(m_potential_spell_list, name, spell);
			}
		}
	}

	VA(0x00536a70, 0xa6)
	void t_spells_page::init_level_box()
	{
		for (int level = 1; level <= k_spell_level_count; level++)
			insert_item(m_level_box, format_string("%i", level), level);
		select_item(m_level_box, 1);
	}

	VA(0x00536b20, 0x98)
	void t_spells_page::init_building_box()
	{
		for (t_spell_building building = k_spell_building_mage_guild; building < k_spell_building_count; enum_incr(building))
			insert_item(m_building_box, get_spell_building_name(building), building);
		select_item(m_building_box, k_spell_building_mage_guild);
	}

	VA(0x00536bc0, 0x1f9)
	void t_spells_page::show_spells()
	{
		int required_count = 0;
		int potential_count = 0;
		int item_count = m_required_spell_list.GetCount();
		int i;

		for (i = 0; i < item_count; i++)
		{
			bool is_required = m_required_spells[m_required_spell_list.GetItemData(i)];

			m_required_spell_list.SetCheck(i, is_required);
			if (is_required)
				required_count++;

			bool is_potential = m_potential_spells[m_potential_spell_list.GetItemData(i)];

			m_potential_spell_list.SetCheck(i, is_potential);
			if (is_potential)
				potential_count++;
		}

		int spell_count = get_spell_count();

		if (required_count == spell_count)
			disable_unchecked_items(m_required_spell_list);
		if (potential_count == spell_count)
			disable_checked_items(m_potential_spell_list);
	}

	// How many skills a school teaches.
	int const k_town_school_skill_count = 4;

	class t_skills_page_base : public CPropertyPage
	{
	public:
		t_skills_page_base(t_editor_town_base& object, t_skill_set const& possible_skills, std::string const& table_name);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		virtual void update_controls() = 0;
		afx_msg void on_skills_changed();
		DECLARE_MESSAGE_MAP()

	private:
		t_skill_set const&  m_possible_skills;
		t_editor_town_base& m_object;
		t_dialog_template   m_dialog_template;
		bool                m_modified;

	protected:
		CButton                  m_custom_skills_button;
		t_disabled_check_listbox m_skill_list;
	}; // SIZE(t_skills_page_base, 0x11c)

	BEGIN_MESSAGE_MAP(t_skills_page_base, CPropertyPage)
		ON_BN_CLICKED(IDC_CUSTOM_SKILLS, on_skills_changed)
		ON_CLBN_CHKCHANGE(IDC_TOWN_SKILLS, on_skills_changed)
	END_MESSAGE_MAP()

	VA(0x00536dd0, 0xb2)
	t_skills_page_base::t_skills_page_base(t_editor_town_base& object, t_skill_set const& possible_skills,
	                                       std::string const& table_name)
		: m_possible_skills(possible_skills), m_object(object), m_modified(false)
	{
		create_dialog_template(IDD_TOWN_SKILLS, table_name, m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	VA(0x00536f20, 0x31)
	void t_skills_page_base::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_CUSTOM_SKILLS, m_custom_skills_button);
		DDX_Control(pDX, IDC_TOWN_SKILLS, m_skill_list);
	}

	VA(0x00536f60, 0x1c4)
	BOOL t_skills_page_base::OnInitDialog()
	{
		CPropertyPage::OnInitDialog();

		t_skill_set const& allowed_skills = m_object.get_allowed_skills();
		t_skill_set const& required_skills = m_object.get_required_skills();

		for (t_skill_type skill = k_skill_tactics; skill < k_skill_type_count; enum_incr(skill))
		{
			if (!m_possible_skills[skill])
				continue;

			std::string name = get_name(skill);
			int         index = m_skill_list.AddString(name.c_str());

			if (index >= 0)
			{
				m_skill_list.SetItemData(index, skill);
				if (required_skills[skill])
					m_skill_list.set_checked(index);
				else if (allowed_skills[skill])
					m_skill_list.set_unchecked(index);
				else
					m_skill_list.set_disabled(index);
			}
		}
		m_custom_skills_button.SetCheck(m_object.has_custom_skills());
		update_controls();
		return TRUE;
	}

	VA(0x00537130, 0x1ff)
	void t_skills_page_base::OnOK()
	{
		CPropertyPage::OnOK();

		bool has_custom_skills = m_custom_skills_button.GetCheck() != BST_UNCHECKED;

		if (has_custom_skills != m_object.has_custom_skills())
		{
			m_modified = true;
			m_object.set_custom_skills(has_custom_skills);
		}

		t_skill_set allowed_skills;
		t_skill_set required_skills;
		int         count = m_skill_list.GetCount();

		for (int i = 0; i < count; i++)
		{
			t_skill_type skill = static_cast<t_skill_type>(m_skill_list.GetItemData(i));

			if (m_skill_list.is_checked(i))
			{
				allowed_skills.set(skill);
				required_skills.set(skill);
			}
			else if (!m_skill_list.is_disabled(i))
				allowed_skills.set(skill);
		}
		if (allowed_skills != m_object.get_allowed_skills())
		{
			if (has_custom_skills)
				m_modified = true;
			m_object.set_allowed_skills(allowed_skills);
		}
		if (required_skills != m_object.get_required_skills())
		{
			if (has_custom_skills)
				m_modified = true;
			m_object.set_required_skills(required_skills);
		}
	}

	VA(0x00537330, 0x8)
	void t_skills_page_base::on_skills_changed()
	{
		update_controls();
	}

	class t_town_skills_page : public t_skills_page_base
	{
	public:
		t_town_skills_page(t_editor_town& object)
			: t_skills_page_base(object, get_possible_town_school_skills(object.get_type()),
		                         object.get_type() == k_town_order ? "town_properties_skills_academy"
		                                                           : "town_properties_skills_haven")
		{
		}

	protected:
		virtual void update_controls();
	}; // SIZE(t_town_skills_page, 0x11c)

	VA(0x00537340, 0xde)
	void t_town_skills_page::update_controls()
	{
		m_skill_list.EnableWindow(m_custom_skills_button.GetCheck() != BST_UNCHECKED);

		int count = m_skill_list.GetCount();
		int allowed_count = 0;
		int required_count = 0;
		int i;

		for (i = 0; i < count; i++)
		{
			if (m_skill_list.is_checked(i))
			{
				allowed_count++;
				required_count++;
			}
			else if (!m_skill_list.is_disabled(i))
				allowed_count++;
			m_skill_list.Enable(i);
		}
		if (allowed_count <= k_town_school_skill_count)
		{
			for (i = 0; i < count; i++)
				if (!m_skill_list.is_disabled(i))
					m_skill_list.Enable(i, FALSE);
		}
		else if (required_count >= k_town_school_skill_count)
		{
			for (i = 0; i < count; i++)
				if (!m_skill_list.is_checked(i))
					m_skill_list.Enable(i, FALSE);
		}
	}

	class t_random_town_skills_page : public t_skills_page_base
	{
	public:
		t_random_town_skills_page(t_editor_random_town& object);

	protected:
		virtual void update_controls();

	private:
		static t_skill_set const& get_possible_skills();
	}; // SIZE(t_random_town_skills_page, 0x11c)

	t_random_town_skills_page::t_random_town_skills_page(t_editor_random_town& object)
		: t_skills_page_base(object, get_possible_skills(), "town_properties_skills_random")
	{
	}

	// Nobody knows yet which of the two schools the town has: there must be enough skills for both.
	VA(0x005374b0, 0x35d)
	void t_random_town_skills_page::update_controls()
	{
		m_skill_list.EnableWindow(m_custom_skills_button.GetCheck() != BST_UNCHECKED);

		t_skill_set const& order_skills = get_possible_town_school_skills(k_town_order);
		t_skill_set const& life_skills = get_possible_town_school_skills(k_town_life);
		int                count = m_skill_list.GetCount();
		int                allowed_order_count = 0;
		int                required_order_count = 0;
		int                allowed_life_count = 0;
		int                required_life_count = 0;
		int                i;

		for (i = 0; i < count; i++)
		{
			t_skill_type skill = static_cast<t_skill_type>(m_skill_list.GetItemData(i));

			if (m_skill_list.is_checked(i))
			{
				if (order_skills[skill])
				{
					allowed_order_count++;
					required_order_count++;
				}
				if (life_skills[skill])
				{
					allowed_life_count++;
					required_life_count++;
				}
			}
			else if (!m_skill_list.is_disabled(i))
			{
				if (order_skills[skill])
					allowed_order_count++;
				if (life_skills[skill])
					allowed_life_count++;
			}
			m_skill_list.Enable(i);
		}
		if (allowed_order_count <= k_town_school_skill_count)
		{
			for (i = 0; i < count; i++)
				if (!m_skill_list.is_disabled(i) && order_skills[m_skill_list.GetItemData(i)])
					m_skill_list.Enable(i, FALSE);
		}
		else if (required_order_count >= k_town_school_skill_count)
		{
			for (i = 0; i < count; i++)
				if (!m_skill_list.is_checked(i) && order_skills[m_skill_list.GetItemData(i)])
					m_skill_list.Enable(i, FALSE);
		}
		if (allowed_life_count <= k_town_school_skill_count)
		{
			for (i = 0; i < count; i++)
				if (!m_skill_list.is_disabled(i) && life_skills[m_skill_list.GetItemData(i)])
					m_skill_list.Enable(i, FALSE);
		}
		else if (required_life_count >= k_town_school_skill_count)
		{
			for (i = 0; i < count; i++)
				if (!m_skill_list.is_checked(i) && life_skills[m_skill_list.GetItemData(i)])
					m_skill_list.Enable(i, FALSE);
		}
	}

	t_skill_set const& t_random_town_skills_page::get_possible_skills()
	{
		static t_skill_set const skills =
			get_possible_town_school_skills(k_town_order) | get_possible_town_school_skills(k_town_life);

		return skills;
	}

	// The context of the town's scripts: that of the sheet, and the kind of the town.
	class t_script_context_info_decorator : public t_edit_script_context_info
	{
	public:
		t_script_context_info_decorator(t_edit_script_context_info const& context, t_town_type town_type)
			: m_context(context), m_town_type(town_type)
		{
		}

		virtual void                     add_boolean_variable_name(std::string const& name) const;
		virtual void                     add_numeric_variable_name(std::string const& name) const;
		virtual t_editor_name_set const& get_boolean_variable_names() const;
		virtual t_editor_name_set const& get_deletion_marker_names() const;
		virtual t_editor_name_set const& get_hero_names() const;
		virtual t_editor_name_set const& get_numeric_variable_names() const;
		virtual t_editor_name_set const& get_town_names() const;
		virtual t_town_type              get_town_type() const;
		virtual t_editor_name_set const& get_triggerable_event_names() const;

	private:
		t_edit_script_context_info const& m_context;
		t_town_type                       m_town_type;
	}; // SIZE(t_script_context_info_decorator, 0xc)

	VA(0x00537820, 0xf)
	void t_script_context_info_decorator::add_boolean_variable_name(std::string const& name) const
	{
		m_context.add_boolean_variable_name(name);
	}

	VA(0x00537830, 0x10)
	void t_script_context_info_decorator::add_numeric_variable_name(std::string const& name) const
	{
		m_context.add_numeric_variable_name(name);
	}

	VA(0x00537840, 0x8)
	t_editor_name_set const& t_script_context_info_decorator::get_boolean_variable_names() const
	{
		return m_context.get_boolean_variable_names();
	}

	VA(0x00537850, 0x8)
	t_editor_name_set const& t_script_context_info_decorator::get_deletion_marker_names() const
	{
		return m_context.get_deletion_marker_names();
	}

	VA(0x00537860, 0x8)
	t_editor_name_set const& t_script_context_info_decorator::get_hero_names() const
	{
		return m_context.get_hero_names();
	}

	VA(0x00537870, 0x8)
	t_editor_name_set const& t_script_context_info_decorator::get_numeric_variable_names() const
	{
		return m_context.get_numeric_variable_names();
	}

	VA(0x00537880, 0x8)
	t_editor_name_set const& t_script_context_info_decorator::get_town_names() const
	{
		return m_context.get_town_names();
	}

	// Evidence: folded with the equal get_patrol_info of editor_random_monster at 0x00537890.
	t_town_type t_script_context_info_decorator::get_town_type() const
	{
		return m_town_type;
	}

	VA(0x005378a0, 0x8)
	t_editor_name_set const& t_script_context_info_decorator::get_triggerable_event_names() const
	{
		return m_context.get_triggerable_event_names();
	}

	// The page needs its context in its constructor.
	class t_events_page_base
	{
	protected:
		t_events_page_base(t_edit_script_context_info const& context, t_town_type town_type)
			: m_context(context, town_type)
		{
		}

		t_script_context_info_decorator m_context;
	}; // SIZE(t_events_page_base, 0xc)

	class t_events_page : private t_events_page_base, public t_complex_scriptable_properties_events_page<t_editor_town_base>
	{
	public:
		t_events_page(t_editor_town_base& object, t_edit_script_context_info const& context, t_town_type town_type);
	}; // SIZE(t_events_page, 0x208)

	t_events_page::t_events_page(t_editor_town_base& object, t_edit_script_context_info const& context, t_town_type town_type)
		: t_events_page_base(context, town_type),
		  t_complex_scriptable_properties_events_page<t_editor_town_base>(object, t_events_page_base::m_context)
	{
	}

	class t_town_sheet_base : public CPropertySheet, protected t_general_page_client
	{
	public:
		t_town_sheet_base(CWnd* parent, t_editor_town_base& object, t_edit_adv_object_context const& context,
		                  t_town_type town_type, t_shared_ptr<t_general_page_base> general_page,
		                  t_shared_ptr<t_building_page_base> building_page, t_shared_ptr<t_skills_page_base> skills_page);
		virtual ~t_town_sheet_base();

		bool is_modified() const
		{
			return m_general_page->is_modified() || m_building_page->is_modified() || m_events_page->is_modified()
			       || m_ai_data_page->is_modified() || (m_skills_page.get() != NULL && m_skills_page->is_modified());
		}

		virtual void disable_ok_button();
		virtual void enable_ok_button();

	protected:
		virtual BOOL OnInitDialog();
		afx_msg void OnDestroy();
		DECLARE_MESSAGE_MAP()

	private:
		t_shared_ptr<t_general_page_base>    m_general_page;
		t_shared_ptr<t_building_page_base>   m_building_page;
		t_shared_ptr<t_skills_page_base>     m_skills_page; // NULL for a town without a school
		t_owned_ptr<t_events_page>           m_events_page;
		t_owned_ptr<t_ai_data_property_page> m_ai_data_page;
		CWnd*                                m_ok_button; // NULL without a window
		int                                  m_ok_button_disable_count;
	}; // SIZE(t_town_sheet_base, 0xc0)

	BEGIN_MESSAGE_MAP(t_town_sheet_base, CPropertySheet)
		ON_WM_CREATE()
		ON_WM_DESTROY()
	END_MESSAGE_MAP()

	VA(0x00537a60, 0x363)
	t_town_sheet_base::t_town_sheet_base(CWnd* parent, t_editor_town_base& object, t_edit_adv_object_context const& context,
	                                     t_town_type town_type, t_shared_ptr<t_general_page_base> general_page,
	                                     t_shared_ptr<t_building_page_base> building_page,
	                                     t_shared_ptr<t_skills_page_base>   skills_page)
		: CPropertySheet(replace_keywords(k_object_properties_fmt_str, "%type_name", object.get_name()).c_str(), parent),
		  m_general_page(general_page), m_building_page(building_page), m_skills_page(skills_page),
		  m_events_page(new t_events_page(object, context, town_type)),
		  m_ai_data_page(
			  new t_ai_data_property_page(object.get_ai_importance(), bound_handler(object, &t_editor_town_base::set_ai_importance))),
		  m_ok_button(NULL), m_ok_button_disable_count(0)
	{
		m_psh.dwFlags |= PSH_NOAPPLYNOW;
		AddPage(m_general_page.get());
		AddPage(m_building_page.get());
		if (m_skills_page.get() != NULL)
			AddPage(m_skills_page.get());
		AddPage(m_events_page.get());
		AddPage(m_ai_data_page.get());
	}

	VA(0x00537e20, 0x18f)
	t_town_sheet_base::~t_town_sheet_base()
	{
		RemovePage(m_ai_data_page.get());
		RemovePage(m_events_page.get());
		if (m_skills_page.get() != NULL)
			RemovePage(m_skills_page.get());
		RemovePage(m_building_page.get());
		RemovePage(m_general_page.get());
	}

	VA(0x00537fb0, 0x13)
	void t_town_sheet_base::OnDestroy()
	{
		m_ok_button = NULL;
		m_ok_button_disable_count = 0;
		CPropertySheet::OnDestroy();
	}

	VA(0x00537fd0, 0x1e)
	BOOL t_town_sheet_base::OnInitDialog()
	{
		CPropertySheet::OnInitDialog();
		m_ok_button = GetDlgItem(IDOK);
		return TRUE;
	}

	VA(0x00537ff0, 0x14)
	void t_town_sheet_base::enable_ok_button()
	{
		if (--m_ok_button_disable_count == 0)
			m_ok_button->EnableWindow();
	}

	VA(0x00538010, 0x17)
	void t_town_sheet_base::disable_ok_button()
	{
		if (m_ok_button_disable_count++ == 0)
			m_ok_button->EnableWindow(FALSE);
	}

	class t_town_sheet : public t_town_sheet_base
	{
	public:
		t_town_sheet(CWnd* parent, t_editor_town& object, t_edit_adv_object_context const& context);
		virtual ~t_town_sheet()
		{
			if (m_spells_page.get() != NULL)
				RemovePage(m_spells_page.get());
		}

		bool is_modified() const
		{
			return t_town_sheet_base::is_modified() || (m_spells_page.get() != NULL && m_spells_page->is_modified());
		}

	private:
		t_shared_ptr<t_building_page_base> create_building_page(t_editor_town& object);
		t_shared_ptr<t_general_page_base>  create_general_page(t_editor_town&                   object,
		                                                       t_edit_adv_object_context const& context);
		t_shared_ptr<t_skills_page_base>   create_skills_page(t_editor_town& object);

		t_owned_ptr<t_spells_page> m_spells_page; // NULL for a town of might
	}; // SIZE(t_town_sheet, 0xc4)

	VA(0x00538030, 0x122)
	t_town_sheet::t_town_sheet(CWnd* parent, t_editor_town& object, t_edit_adv_object_context const& context)
		: t_town_sheet_base(parent, object, context, object.get_type(), create_general_page(object, context),
	                        create_building_page(object), create_skills_page(object))
	{
		if (object.get_type() != k_town_might)
		{
			m_spells_page.reset(new t_spells_page(object));
			AddPage(m_spells_page.get());
		}
	}

	VA(0x00538200, 0x7e)
	t_shared_ptr<t_building_page_base> t_town_sheet::create_building_page(t_editor_town& object)
	{
		return new t_town_building_page(object);
	}

	VA(0x00538280, 0x90)
	t_shared_ptr<t_general_page_base> t_town_sheet::create_general_page(t_editor_town&                   object,
	                                                                    t_edit_adv_object_context const& context)
	{
		return new t_town_general_page(*this, object, context);
	}

	VA(0x00538470, 0x164)
	t_shared_ptr<t_skills_page_base> t_town_sheet::create_skills_page(t_editor_town& object)
	{
		if (get_possible_town_school_skills(object.get_type()).any())
			return new t_town_skills_page(object);
		return t_shared_ptr<t_skills_page_base>();
	}

	class t_random_town_sheet : public t_town_sheet_base
	{
	public:
		t_random_town_sheet(CWnd* parent, t_editor_random_town& object, t_edit_adv_object_context const& context);

	private:
		t_shared_ptr<t_building_page_base> create_building_page(t_editor_random_town& object);
		t_shared_ptr<t_general_page_base>  create_general_page(t_editor_random_town&            object,
		                                                       t_edit_adv_object_context const& context);
		t_shared_ptr<t_skills_page_base>   create_skills_page(t_editor_random_town& object);
	}; // SIZE(t_random_town_sheet, 0xc0)

	VA(0x00538670, 0xa5)
	t_random_town_sheet::t_random_town_sheet(CWnd* parent, t_editor_random_town& object, t_edit_adv_object_context const& context)
		: t_town_sheet_base(parent, object, context, k_town_none, create_general_page(object, context),
	                        create_building_page(object), create_skills_page(object))
	{
	}

	VA(0x00538750, 0x7c)
	t_shared_ptr<t_building_page_base> t_random_town_sheet::create_building_page(t_editor_random_town& object)
	{
		return new t_random_town_building_page(object);
	}

	VA(0x005387d0, 0x90)
	t_shared_ptr<t_general_page_base> t_random_town_sheet::create_general_page(t_editor_random_town&            object,
	                                                                           t_edit_adv_object_context const& context)
	{
		return new t_random_town_general_page(*this, object, context);
	}

	VA(0x005389c0, 0x166)
	t_shared_ptr<t_skills_page_base> t_random_town_sheet::create_skills_page(t_editor_random_town& object)
	{
		return new t_random_town_skills_page(object);
	}
}

VA(0x00538b30, 0x130)
bool edit_town(CWnd* parent, t_editor_town& object, t_edit_adv_object_context const& context)
{
	t_town_sheet sheet(parent, object, context);

	return sheet.DoModal() == IDOK && sheet.is_modified();
}

VA(0x00538c60, 0xc5)
bool edit_town(CWnd* parent, t_editor_random_town& object, t_edit_adv_object_context const& context)
{
	t_random_town_sheet sheet(parent, object, context);

	return sheet.DoModal() == IDOK && sheet.is_modified();
}
