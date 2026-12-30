#include "stdafx.h"

#include "edit_quest_site.h"

#include "campaign_editor_strings.h"
#include "convert_newlines.h"
#include "create_script_action.h"
#include "create_script_expression.h"
#include "dialog_template_data.h"
#include "edit_adv_object_context.h"
#include "editor_quest_origin_site.h"
#include "mfc_control_item_insert_failure.h"
#include "owned_ptr.h"
#include "replace_keywords.h"
#include "resource.h"

// Evidence: the names of the pages, the sheets and the traits stand in the type information. The
// names of the functions and of the members are ours.
namespace
{
	// Evidence: the original loads the new script's table after getting the old
	// script, as for expressions. The comparison operator is inferred.
	inline bool operator==(t_editor_script_action const& left, t_editor_script_action const& right)
	{
		return left.equals(right);
	}

	VA(0x0052c8e0, 0x101)
	std::string get_sheet_title(std::string const& type_name)
	{
		return replace_keywords(k_object_properties_fmt_str, "%type_name", type_name);
	}

	// The name of the place and what the quest log says of it.
	class t_general_page : public CPropertyPage
	{
	public:
		t_general_page(t_editor_quest_origin_site& site);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();

	private:
		t_dialog_template           m_dialog_template;
		t_editor_quest_origin_site& m_site;
		bool                        m_modified;
		CEdit                       m_name_edit;
		CEdit                       m_quest_log_entry_edit;
	}; // SIZE(t_general_page, 0x110)

	VA(0x0052c9f0, 0x145)
	t_general_page::t_general_page(t_editor_quest_origin_site& site)
		: CPropertyPage(IDD_QUEST_SITE_PROPERTIES), m_site(site), m_modified(false)
	{
		create_dialog_template(IDD_QUEST_SITE_PROPERTIES, "quest_site_properties_general", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	VA(0x0052cbd0, 0x31)
	void t_general_page::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_NAME, m_name_edit);
		DDX_Control(pDX, IDC_QUEST_LOG_ENTRY, m_quest_log_entry_edit);
	}

	VA(0x0052cc10, 0xb6)
	BOOL t_general_page::OnInitDialog()
	{
		m_modified = false;

		BOOL result = CPropertyPage::OnInitDialog();

		set_window_text(m_name_edit, m_site.get_custom_name());
		set_window_text(m_quest_log_entry_edit, add_carriage_returns(m_site.get_quest_log_entry()));
		return result;
	}

	VA(0x0052ccd0, 0x1cf)
	void t_general_page::OnOK()
	{
		CPropertyPage::OnOK();

		std::string name = get_window_text(m_name_edit);

		if (name != m_site.get_custom_name())
		{
			m_modified = true;
			m_site.set_custom_name(name);
		}

		std::string quest_log_entry = remove_carriage_returns(get_window_text(m_quest_log_entry_edit));

		if (quest_log_entry != m_site.get_quest_log_entry())
		{
			m_modified = true;
			m_site.set_quest_log_entry(quest_log_entry);
		}
	}

	// One of the texts that the place shows.
	class t_message_page_base : public CPropertyPage
	{
	public:
		t_message_page_base(std::string const& title);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void               DoDataExchange(CDataExchange* pDX);
		virtual BOOL               OnInitDialog();
		virtual void               OnOK();
		virtual std::string const& get_message() const = 0;
		virtual void               set_message(std::string const& message) = 0;

	private:
		t_dialog_template m_dialog_template;
		bool              m_modified;
		CEdit             m_message_edit;
	}; // SIZE(t_message_page_base, 0xd0)

	VA(0x0052cea0, 0x19a)
	t_message_page_base::t_message_page_base(std::string const& title) : m_modified(false)
	{
		t_dialog_template_data data(IDD_QUEST_SITE_MESSAGE);

		data.set_title(replace_keywords(data.get_title(), "%title", title));
		data.create_template(m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	VA(0x0052d0c0, 0x19)
	void t_message_page_base::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_QUEST_MESSAGE, m_message_edit);
	}

	// Retail bug: this page returns its cleared change flag without setting
	// the focus. The other pages return the result from CPropertyPage.
	VA(0x0052d0e0, 0x8e)
	BOOL t_message_page_base::OnInitDialog()
	{
		m_modified = false;
		CPropertyPage::OnInitDialog();
		set_window_text(m_message_edit, add_carriage_returns(get_message()));
		return m_modified;
	}

	VA(0x0052d170, 0x11c)
	void t_message_page_base::OnOK()
	{
		CPropertyPage::OnOK();

		std::string message = remove_carriage_returns(get_window_text(m_message_edit));

		if (message != get_message())
		{
			m_modified = true;
			set_message(message);
		}
	}

	template <class t_traits>
	class t_message_page : public t_message_page_base
	{
	public:
		typedef typename t_traits::t_site t_site;

		t_message_page(t_site& site);

	protected:
		virtual std::string const& get_message() const;
		virtual void set_message(std::string const& message);

	private:
		t_site& m_site;
	}; // SIZE(t_message_page, 0xd4)

	template <class t_traits>
	t_message_page<t_traits>::t_message_page(t_site& site)
		: t_message_page_base(t_traits::get_title()), m_site(site)
	{
	}

	template <class t_traits>
	std::string const& t_message_page<t_traits>::get_message() const
	{
		return t_traits::get_message(m_site);
	}

	template <class t_traits>
	void t_message_page<t_traits>::set_message(std::string const& message)
	{
		t_traits::set_message(m_site, message);
	}

	struct t_proposal_message_traits
	{
		typedef t_editor_quest_origin_site t_site;

		static std::string const& get_message(t_site const& site)
		{
			return site.get_proposal_message();
		}
		static std::string const& get_title()
		{
			return k_quest_proposal_message_str;
		}
		static void set_message(t_site& site, std::string const& message)
		{
			site.set_proposal_message(message);
		}
	};

	struct t_progress_message_traits
	{
		typedef t_editor_quest_origin_site t_site;

		static std::string const& get_message(t_site const& site)
		{
			return site.get_progress_message();
		}
		static std::string const& get_title()
		{
			return k_quest_progress_message_str;
		}
		static void set_message(t_site& site, std::string const& message)
		{
			site.set_progress_message(message);
		}
	};

	struct t_completion_question_traits
	{
		typedef t_editor_quest_site t_site;

		static std::string const& get_message(t_site const& site)
		{
			return site.get_completion_question();
		}
		static std::string const& get_title()
		{
			return k_quest_completion_question_str;
		}
		static void set_message(t_site& site, std::string const& message)
		{
			site.set_completion_question(message);
		}
	};

	struct t_completed_message_traits
	{
		typedef t_editor_seers_hut t_site;

		static std::string const& get_message(t_site const& site)
		{
			return site.get_completed_message();
		}
		static std::string const& get_title()
		{
			return k_quest_completed_message_str;
		}
		static void set_message(t_site& site, std::string const& message)
		{
			site.set_completed_message(message);
		}
	};

	// What makes the quest a completed one.
	class t_completion_condition_page : public CPropertyPage
	{
	public:
		t_completion_condition_page(t_editor_quest_origin_site& site, t_script_context script_context,
		                            t_edit_adv_object_context const& context);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();

	private:
		t_dialog_template                             m_dialog_template;
		t_editor_quest_origin_site&                   m_site;
		t_script_context                              m_script_context;
		t_edit_adv_object_context const&              m_context;
		bool                                          m_modified;
		t_owned_ptr<t_script_boolean_expression_pane> m_condition_pane;
	}; // SIZE(t_completion_condition_page, 0xa4)

	VA(0x0052d290, 0x129)
	t_completion_condition_page::t_completion_condition_page(t_editor_quest_origin_site& site, t_script_context script_context,
	                                                         t_edit_adv_object_context const& context)
		: m_site(site), m_script_context(script_context), m_context(context), m_modified(false)
	{
		create_dialog_template(IDD_QUEST_SITE_CONDITION, "completion_condition_page", m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	VA(0x0052d450, 0x26)
	void t_completion_condition_page::DoDataExchange(CDataExchange* pDX)
	{
		if (pDX->m_bSaveAndValidate && !m_condition_pane->UpdateData())
			pDX->Fail();
	}

	VA(0x0052d480, 0x61)
	BOOL t_completion_condition_page::OnInitDialog()
	{
		m_modified = false;

		BOOL result = CPropertyPage::OnInitDialog();

		m_condition_pane = create_script_expression_pane(this, m_script_context, m_context, m_site.get_completion_condition());
		replace_dlg_item(*this, IDC_PANE, *m_condition_pane);
		return result;
	}

	VA(0x0052d4f0, 0xb3)
	void t_completion_condition_page::OnOK()
	{
		CPropertyPage::OnOK();

		std::auto_ptr<t_editor_script_boolean_expression> condition = m_condition_pane->get_expression();

		if (!(*condition == m_site.get_completion_condition()))
		{
			m_modified = true;
			m_site.set_completion_condition(condition);
		}
	}

	// One of the scripts of the place.
	class t_script_page_base : public CPropertyPage
	{
	public:
		t_script_page_base(std::string const& title, t_script_context script_context, t_edit_adv_object_context const& context);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void                          DoDataExchange(CDataExchange* pDX);
		virtual BOOL                          OnInitDialog();
		virtual void                          OnOK();
		virtual t_editor_script_action const& get_script() const = 0;
		virtual void                          set_script(std::auto_ptr<t_editor_script_action> script) = 0;

	private:
		t_script_context                  m_script_context;
		t_edit_adv_object_context const&  m_context;
		t_dialog_template                 m_dialog_template;
		bool                              m_modified;
		t_owned_ptr<t_script_action_pane> m_script_pane;
	}; // SIZE(t_script_page_base, 0xa0)

	VA(0x0052d5b0, 0x19f)
	t_script_page_base::t_script_page_base(std::string const& title, t_script_context script_context,
	                                       t_edit_adv_object_context const& context)
		: m_script_context(script_context), m_context(context), m_modified(false)
	{
		t_dialog_template_data data(IDD_QUEST_SITE_SCRIPT);

		data.set_title(replace_keywords(data.get_title(), "%title", title));
		data.create_template(m_dialog_template);
		m_psp.dwFlags |= PSP_DLGINDIRECT;
		m_psp.pResource = m_dialog_template.get();
	}

	// Evidence: folded with the equal function of
	// t_script_event_properties_script_page at 0x00628220.
	void t_script_page_base::DoDataExchange(CDataExchange* pDX)
	{
		if (pDX->m_bSaveAndValidate && !m_script_pane->UpdateData())
			pDX->Fail();
	}

	VA(0x0052d7e0, 0x60)
	BOOL t_script_page_base::OnInitDialog()
	{
		m_modified = false;

		BOOL result = CPropertyPage::OnInitDialog();

		m_script_pane = create_script_action_pane(this, m_script_context, m_context, get_script());
		replace_dlg_item(*this, IDC_PANE, *m_script_pane);
		return result;
	}

	VA(0x0052d840, 0xb1)
	void t_script_page_base::OnOK()
	{
		CPropertyPage::OnOK();

		std::auto_ptr<t_editor_script_action> script = m_script_pane->get_action();

		if (!(*script == get_script()))
		{
			m_modified = true;
			set_script(script);
		}
	}

	template <class t_traits>
	class t_script_page : public t_script_page_base
	{
	public:
		typedef typename t_traits::t_site t_site;

		t_script_page(t_site& site, t_script_context script_context, t_edit_adv_object_context const& context);

	protected:
		virtual t_editor_script_action const& get_script() const;
		virtual void set_script(std::auto_ptr<t_editor_script_action> script);

	private:
		t_site& m_site;
	}; // SIZE(t_script_page, 0xa4)

	template <class t_traits>
	t_script_page<t_traits>::t_script_page(t_site& site, t_script_context script_context, t_edit_adv_object_context const& context)
		: t_script_page_base(t_traits::get_title(), script_context, context), m_site(site)
	{
	}

	template <class t_traits>
	t_editor_script_action const& t_script_page<t_traits>::get_script() const
	{
		return t_traits::get_script(m_site);
	}

	template <class t_traits>
	void t_script_page<t_traits>::set_script(std::auto_ptr<t_editor_script_action> script)
	{
		t_traits::set_script(m_site, script);
	}

	struct t_triggered_script_traits
	{
		typedef t_editor_quest_origin_site t_site;

		static t_editor_script_action const& get_script(t_site const& site)
		{
			return site.get_triggered_script();
		}
		static std::string const& get_title()
		{
			return k_triggered_script_str;
		}
		static void set_script(t_site& site, std::auto_ptr<t_editor_script_action> script)
		{
			site.set_triggered_script(script);
		}
	};

	struct t_completion_script_traits
	{
		typedef t_editor_quest_site t_site;

		static t_editor_script_action const& get_script(t_site const& site)
		{
			return site.get_completion_script();
		}
		static std::string const& get_title()
		{
			return k_quest_completion_script_str;
		}
		static void set_script(t_site& site, std::auto_ptr<t_editor_script_action> script)
		{
			site.set_completion_script(script);
		}
	};

	class t_quest_origin_site_properties_sheet : public CPropertySheet
	{
	public:
		t_quest_origin_site_properties_sheet(CWnd* parent, t_editor_quest_origin_site& site,
		                                     t_edit_adv_object_context const& context, t_script_context script_context);
		~t_quest_origin_site_properties_sheet();

		bool is_modified() const
		{
			return m_general_page->is_modified() || m_triggered_script_page->is_modified() || m_proposal_message_page->is_modified()
			       || m_progress_message_page->is_modified() || m_completion_condition_page->is_modified();
		}

	private:
		t_owned_ptr<t_general_page>                              m_general_page;
		t_owned_ptr< t_script_page<t_triggered_script_traits> >  m_triggered_script_page;
		t_owned_ptr< t_message_page<t_proposal_message_traits> > m_proposal_message_page;
		t_owned_ptr< t_message_page<t_progress_message_traits> > m_progress_message_page;
		t_owned_ptr<t_completion_condition_page>                 m_completion_condition_page;
	}; // SIZE(t_quest_origin_site_properties_sheet, 0x9c)

	VA(0x0052d900, 0x265)
	t_quest_origin_site_properties_sheet::t_quest_origin_site_properties_sheet(CWnd* parent, t_editor_quest_origin_site& site,
	                                                                           t_edit_adv_object_context const& context,
	                                                                           t_script_context script_context)
		: CPropertySheet(get_sheet_title(site.get_name()).c_str(), parent), m_general_page(new t_general_page(site)),
		  m_triggered_script_page(new t_script_page<t_triggered_script_traits>(site, script_context, context)),
		  m_proposal_message_page(new t_message_page<t_proposal_message_traits>(site)),
		  m_progress_message_page(new t_message_page<t_progress_message_traits>(site)),
		  m_completion_condition_page(new t_completion_condition_page(site, script_context, context))
	{
		m_psh.dwFlags |= PSH_NOAPPLYNOW;
		AddPage(m_general_page.get());
		AddPage(m_triggered_script_page.get());
		AddPage(m_proposal_message_page.get());
		AddPage(m_progress_message_page.get());
		AddPage(m_completion_condition_page.get());
	}

	VA(0x0052db90, 0xfc)
	t_quest_origin_site_properties_sheet::~t_quest_origin_site_properties_sheet()
	{
		RemovePage(m_completion_condition_page.get());
		RemovePage(m_progress_message_page.get());
		RemovePage(m_proposal_message_page.get());
		RemovePage(m_triggered_script_page.get());
		RemovePage(m_general_page.get());
	}

	class t_quest_gate_properties_sheet : public t_quest_origin_site_properties_sheet
	{
	public:
		t_quest_gate_properties_sheet(CWnd* parent, t_editor_quest_gate& gate, t_edit_adv_object_context const& context);
	}; // SIZE(t_quest_gate_properties_sheet, 0x9c)

	t_quest_gate_properties_sheet::t_quest_gate_properties_sheet(CWnd* parent, t_editor_quest_gate& gate,
	                                                             t_edit_adv_object_context const& context)
		: t_quest_origin_site_properties_sheet(parent, gate, context, k_script_context_quest_gate)
	{
	}

	class t_quest_site_properties_sheet : public t_quest_origin_site_properties_sheet
	{
	public:
		t_quest_site_properties_sheet(CWnd* parent, t_editor_quest_site& site, t_edit_adv_object_context const& context,
		                              t_script_context script_context);
		~t_quest_site_properties_sheet();

		bool is_modified() const
		{
			return t_quest_origin_site_properties_sheet::is_modified() || m_completion_question_page->is_modified()
			       || m_completion_script_page->is_modified();
		}

	private:
		t_owned_ptr< t_message_page<t_completion_question_traits> > m_completion_question_page;
		t_owned_ptr< t_script_page<t_completion_script_traits> >    m_completion_script_page;
	}; // SIZE(t_quest_site_properties_sheet, 0xa4)

	VA(0x0052dcc0, 0x12e)
	t_quest_site_properties_sheet::t_quest_site_properties_sheet(CWnd* parent, t_editor_quest_site& site,
	                                                             t_edit_adv_object_context const& context,
	                                                             t_script_context script_context)
		: t_quest_origin_site_properties_sheet(parent, site, context, script_context),
		  m_completion_question_page(new t_message_page<t_completion_question_traits>(site)),
		  m_completion_script_page(new t_script_page<t_completion_script_traits>(site, script_context, context))
	{
		AddPage(m_completion_question_page.get());
		AddPage(m_completion_script_page.get());
	}

	VA(0x0052de10, 0x90)
	t_quest_site_properties_sheet::~t_quest_site_properties_sheet()
	{
		RemovePage(m_completion_script_page.get());
		RemovePage(m_completion_question_page.get());
	}

	class t_quest_guard_properties_sheet : public t_quest_site_properties_sheet
	{
	public:
		t_quest_guard_properties_sheet(CWnd* parent, t_editor_quest_guard& guard, t_edit_adv_object_context const& context);
	}; // SIZE(t_quest_guard_properties_sheet, 0xa4)

	t_quest_guard_properties_sheet::t_quest_guard_properties_sheet(CWnd* parent, t_editor_quest_guard& guard,
	                                                               t_edit_adv_object_context const& context)
		: t_quest_site_properties_sheet(parent, guard, context, k_script_context_quest_guard)
	{
	}

	class t_seers_hut_properties_sheet : public t_quest_site_properties_sheet
	{
	public:
		t_seers_hut_properties_sheet(CWnd* parent, t_editor_seers_hut& hut, t_edit_adv_object_context const& context);
		~t_seers_hut_properties_sheet();

		bool is_modified() const
		{
			return t_quest_site_properties_sheet::is_modified() || m_completed_message_page->is_modified();
		}

	private:
		t_owned_ptr< t_message_page<t_completed_message_traits> > m_completed_message_page;
	}; // SIZE(t_seers_hut_properties_sheet, 0xa8)

	t_seers_hut_properties_sheet::t_seers_hut_properties_sheet(CWnd* parent, t_editor_seers_hut& hut,
	                                                           t_edit_adv_object_context const& context)
		: t_quest_site_properties_sheet(parent, hut, context, k_script_context_seers_hut),
		  m_completed_message_page(new t_message_page<t_completed_message_traits>(hut))
	{
		AddPage(m_completed_message_page.get());
	}

	VA(0x0052df70, 0xc2)
	t_seers_hut_properties_sheet::~t_seers_hut_properties_sheet()
	{
		RemovePage(m_completed_message_page.get());
	}
}

VA(0x0052e040, 0xcb)
bool edit_quest_site(CWnd* parent, t_editor_quest_gate& object, t_edit_adv_object_context const& context)
{
	t_quest_gate_properties_sheet sheet(parent, object, context);

	return sheet.DoModal() == IDOK && sheet.is_modified();
}

VA(0x0052e110, 0x15f)
bool edit_quest_site(CWnd* parent, t_editor_quest_guard& object, t_edit_adv_object_context const& context)
{
	t_quest_guard_properties_sheet sheet(parent, object, context);

	return sheet.DoModal() == IDOK && sheet.is_modified();
}

VA(0x0052e270, 0x1e2)
bool edit_quest_site(CWnd* parent, t_editor_seers_hut& object, t_edit_adv_object_context const& context)
{
	t_seers_hut_properties_sheet sheet(parent, object, context);

	return sheet.DoModal() == IDOK && sheet.is_modified();
}
