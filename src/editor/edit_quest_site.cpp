#include "precompiled.h"

#include "edit_object.h"

#include <memory>
#include <string>
#include <utility>

#include "campaign_editor_strings.h"
#include "edit_adv_object_context.h"
#include "editor_layout.h"
#include "editor_quest_origin_site.h"
#include "inventory.h"
#include "replace_keywords.h"
#include "scripts.h"

namespace
{
	using namespace dialogs;

	inline bool operator==(t_editor_script_action const& left, t_editor_script_action const& right)
	{
		return left.equals(right);
	}

	std::string remove_carriage_returns(std::string text)
	{
		std::erase(text, '\r');
		return text;
	}

	// The name of the place and what the quest log says of it.
	class t_general_page : public editor::t_object_page
	{
	public:
		explicit t_general_page(t_editor_quest_origin_site& site);

	protected:
		void onInit() override;
		void onOK() override;

	private:
		t_editor_quest_origin_site& m_site;
		Edit& m_name_edit;
		Edit& m_quest_log_entry_edit;
	};

	t_general_page::t_general_page(t_editor_quest_origin_site& site)
		: t_object_page(IDD_QUEST_SITE_PROPERTIES), m_site(site), m_name_edit(get<Edit>(IDC_NAME)),
		  m_quest_log_entry_edit(get<Edit>(IDC_QUEST_LOG_ENTRY))
	{
		editor::translate_dialog(*this);
	}

	void t_general_page::onInit()
	{
		Page::onInit();
		m_name_edit.setText(m_site.get_custom_name());
		m_quest_log_entry_edit.setText(m_site.get_quest_log_entry());
	}

	void t_general_page::onOK()
	{
		Page::onOK();

		std::string name = m_name_edit.text();

		if (name != m_site.get_custom_name())
		{
			m_changed = true;
			m_site.set_custom_name(name);
		}

		std::string quest_log_entry = remove_carriage_returns(m_quest_log_entry_edit.text());

		if (quest_log_entry != m_site.get_quest_log_entry())
		{
			m_changed = true;
			m_site.set_quest_log_entry(quest_log_entry);
		}
	}

	// One of the texts that the place shows.
	class t_message_page_base : public editor::t_object_page
	{
	public:
		explicit t_message_page_base(std::string const& title);

	protected:
		void onInit() override;
		void onOK() override;
		virtual std::string const& get_message() const = 0;
		virtual void set_message(std::string const& message) = 0;

	private:
		Edit& m_message_edit;
	};

	t_message_page_base::t_message_page_base(std::string const& title)
		: t_object_page(IDD_QUEST_SITE_MESSAGE), m_message_edit(get<Edit>(IDC_QUEST_MESSAGE))
	{
		setText(replace_keywords(text(), "%title", title));
	}

	void t_message_page_base::onInit()
	{
		Page::onInit();
		m_message_edit.setText(get_message());
	}

	void t_message_page_base::onOK()
	{
		Page::onOK();

		std::string message = remove_carriage_returns(m_message_edit.text());

		if (message != get_message())
		{
			m_changed = true;
			set_message(message);
		}
	}

	template <class t_traits>
	class t_message_page : public t_message_page_base
	{
	public:
		typedef typename t_traits::t_site t_site;

		explicit t_message_page(t_site& site);

	protected:
		std::string const& get_message() const override;
		void set_message(std::string const& message) override;

	private:
		t_site& m_site;
	};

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
	class t_completion_condition_page : public editor::t_object_page
	{
	public:
		t_completion_condition_page(t_editor_quest_origin_site& site, t_script_context script_context,
		                            t_edit_adv_object_context const& context);

	protected:
		bool onLeave() override;
		void onInit() override;
		void onOK() override;

	private:
		t_editor_quest_origin_site& m_site;
		t_script_context m_script_context;
		t_edit_adv_object_context const& m_context;
		std::unique_ptr<editor::t_condition_pane> m_condition_pane;
	};

	t_completion_condition_page::t_completion_condition_page(t_editor_quest_origin_site& site, t_script_context script_context,
	                                                         t_edit_adv_object_context const& context)
		: t_object_page(IDD_QUEST_SITE_CONDITION), m_site(site), m_script_context(script_context), m_context(context)
	{
		editor::translate_dialog(*this);
	}

	bool t_completion_condition_page::onLeave()
	{
		return m_condition_pane->apply();
	}

	void t_completion_condition_page::onInit()
	{
		Page::onInit();
		m_condition_pane = editor::condition_pane(m_site.get_completion_condition(), m_script_context, m_context);
		editor::place_panel(*this, IDC_PANE, *m_condition_pane);
	}

	void t_completion_condition_page::onOK()
	{
		Page::onOK();

		std::unique_ptr<t_editor_script_boolean_expression> condition = m_condition_pane->value();

		if (!(*condition == m_site.get_completion_condition()))
		{
			m_changed = true;
			m_site.set_completion_condition(std::move(condition));
		}
	}

	// One of the scripts of the place.
	class t_script_page_base : public editor::t_object_page
	{
	public:
		t_script_page_base(std::string const& title, t_script_context script_context, t_edit_adv_object_context const& context);

	protected:
		bool onLeave() override;
		void onInit() override;
		void onOK() override;
		virtual t_editor_script_action const& get_script() const = 0;
		virtual void set_script(std::unique_ptr<t_editor_script_action> script) = 0;

	private:
		t_script_context m_script_context;
		t_edit_adv_object_context const& m_context;
		std::unique_ptr<editor::t_action_pane> m_script_pane;
	};

	t_script_page_base::t_script_page_base(std::string const& title, t_script_context script_context,
	                                       t_edit_adv_object_context const& context)
		: t_object_page(IDD_QUEST_SITE_SCRIPT), m_script_context(script_context), m_context(context)
	{
		setText(replace_keywords(text(), "%title", title));
	}

	bool t_script_page_base::onLeave()
	{
		return m_script_pane->apply();
	}

	void t_script_page_base::onInit()
	{
		Page::onInit();
		m_script_pane = editor::action_pane(get_script(), m_script_context, m_context);
		editor::place_panel(*this, IDC_PANE, *m_script_pane);
	}

	void t_script_page_base::onOK()
	{
		Page::onOK();

		std::unique_ptr<t_editor_script_action> script = m_script_pane->value();

		if (!(*script == get_script()))
		{
			m_changed = true;
			set_script(std::move(script));
		}
	}

	template <class t_traits>
	class t_script_page : public t_script_page_base
	{
	public:
		typedef typename t_traits::t_site t_site;

		t_script_page(t_site& site, t_script_context script_context, t_edit_adv_object_context const& context);

	protected:
		t_editor_script_action const& get_script() const override;
		void set_script(std::unique_ptr<t_editor_script_action> script) override;

	private:
		t_site& m_site;
	};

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
	void t_script_page<t_traits>::set_script(std::unique_ptr<t_editor_script_action> script)
	{
		t_traits::set_script(m_site, std::move(script));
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
		static void set_script(t_site& site, std::unique_ptr<t_editor_script_action> script)
		{
			site.set_triggered_script(std::move(script));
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
		static void set_script(t_site& site, std::unique_ptr<t_editor_script_action> script)
		{
			site.set_completion_script(std::move(script));
		}
	};

	class t_quest_origin_site_properties_sheet : public Sheet
	{
	public:
		t_quest_origin_site_properties_sheet(t_editor_quest_origin_site& site, t_edit_adv_object_context const& context,
		                                     t_script_context script_context);

		bool is_modified() const
		{
			return m_general_page.changed() || m_triggered_script_page.changed() || m_proposal_message_page.changed()
			       || m_progress_message_page.changed() || m_completion_condition_page.changed();
		}

	private:
		t_general_page m_general_page;
		t_script_page<t_triggered_script_traits> m_triggered_script_page;
		t_message_page<t_proposal_message_traits> m_proposal_message_page;
		t_message_page<t_progress_message_traits> m_progress_message_page;
		t_completion_condition_page m_completion_condition_page;
	};

	t_quest_origin_site_properties_sheet::t_quest_origin_site_properties_sheet(t_editor_quest_origin_site& site,
	                                                                           t_edit_adv_object_context const& context,
	                                                                           t_script_context script_context)
		: Sheet(editor::properties_title(site)), m_general_page(site), m_triggered_script_page(site, script_context, context),
		  m_proposal_message_page(site), m_progress_message_page(site), m_completion_condition_page(site, script_context, context)
	{
		addPage(m_general_page);
		addPage(m_triggered_script_page);
		addPage(m_proposal_message_page);
		addPage(m_progress_message_page);
		addPage(m_completion_condition_page);
	}

	class t_quest_gate_properties_sheet : public t_quest_origin_site_properties_sheet
	{
	public:
		t_quest_gate_properties_sheet(t_editor_quest_gate& gate, t_edit_adv_object_context const& context);
	};

	t_quest_gate_properties_sheet::t_quest_gate_properties_sheet(t_editor_quest_gate& gate, t_edit_adv_object_context const& context)
		: t_quest_origin_site_properties_sheet(gate, context, k_script_context_quest_gate)
	{
	}

	class t_quest_site_properties_sheet : public t_quest_origin_site_properties_sheet
	{
	public:
		t_quest_site_properties_sheet(t_editor_quest_site& site, t_edit_adv_object_context const& context,
		                              t_script_context script_context);

		bool is_modified() const
		{
			return t_quest_origin_site_properties_sheet::is_modified() || m_completion_question_page.changed()
			       || m_completion_script_page.changed();
		}

	private:
		t_message_page<t_completion_question_traits> m_completion_question_page;
		t_script_page<t_completion_script_traits> m_completion_script_page;
	};

	t_quest_site_properties_sheet::t_quest_site_properties_sheet(t_editor_quest_site& site, t_edit_adv_object_context const& context,
	                                                             t_script_context script_context)
		: t_quest_origin_site_properties_sheet(site, context, script_context), m_completion_question_page(site),
		  m_completion_script_page(site, script_context, context)
	{
		addPage(m_completion_question_page);
		addPage(m_completion_script_page);
	}

	class t_quest_guard_properties_sheet : public t_quest_site_properties_sheet
	{
	public:
		t_quest_guard_properties_sheet(t_editor_quest_guard& guard, t_edit_adv_object_context const& context);
	};

	t_quest_guard_properties_sheet::t_quest_guard_properties_sheet(t_editor_quest_guard& guard,
	                                                               t_edit_adv_object_context const& context)
		: t_quest_site_properties_sheet(guard, context, k_script_context_quest_guard)
	{
	}

	class t_seers_hut_properties_sheet : public t_quest_site_properties_sheet
	{
	public:
		t_seers_hut_properties_sheet(t_editor_seers_hut& hut, t_edit_adv_object_context const& context);

		bool is_modified() const { return t_quest_site_properties_sheet::is_modified() || m_completed_message_page.changed(); }

	private:
		t_message_page<t_completed_message_traits> m_completed_message_page;
	};

	t_seers_hut_properties_sheet::t_seers_hut_properties_sheet(t_editor_seers_hut& hut, t_edit_adv_object_context const& context)
		: t_quest_site_properties_sheet(hut, context, k_script_context_seers_hut), m_completed_message_page(hut)
	{
		addPage(m_completed_message_page);
	}
}

namespace editor
{
	bool edit(t_editor_quest_gate& object, t_edit_adv_object_context const& context)
	{
		t_quest_gate_properties_sheet sheet(object, context);

		return sheet.run() == IDOK && sheet.is_modified();
	}

	bool edit(t_editor_quest_guard& object, t_edit_adv_object_context const& context)
	{
		t_quest_guard_properties_sheet sheet(object, context);

		return sheet.run() == IDOK && sheet.is_modified();
	}

	bool edit(t_editor_seers_hut& object, t_edit_adv_object_context const& context)
	{
		t_seers_hut_properties_sheet sheet(object, context);

		return sheet.run() == IDOK && sheet.is_modified();
	}
}
