// The places that give a quest, a page for each thing that they say and do:
//
//     quest gate    general, script of every visit, proposal, progress, requirement
//     quest guard   the same, the question at the end and the script of the end
//     seer's hut    the same, and the message after the end
#include "precompiled.h"

#include "edit_object.h"

#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "campaign_editor_strings.h"
#include "edit_adv_object_context.h"
#include "editor_layout.h"
#include "editor_quest_origin_site.h"
#include "inventory.h"
#include "scripts.h"

namespace
{
	using namespace dialogs;

	std::string typed_lines(Control const& edit)
	{
		auto text = edit.text();

		std::erase(text, '\r');
		return text;
	}

	// The name of the place and what the quest log says of it.
	class t_general_page : public editor::t_object_page
	{
	public:
		explicit t_general_page(t_editor_quest_origin_site& site) : t_object_page(IDD_QUEST_SITE_PROPERTIES), m_site(site)
		{
			editor::translate_dialog(*this);
		}

	private:
		t_editor_quest_origin_site& m_site;

		void onInit() override
		{
			Dialog::onInit();
			control(IDC_NAME).setText(m_site.get_custom_name());
			control(IDC_QUEST_LOG_ENTRY).setText(m_site.get_quest_log_entry());
		}

		void onOK() override
		{
			auto const& name = control(IDC_NAME).text();
			auto entry = typed_lines(control(IDC_QUEST_LOG_ENTRY));

			if (name != m_site.get_custom_name())
			{
				m_site.set_custom_name(name);
				m_changed = true;
			}
			if (entry != m_site.get_quest_log_entry())
			{
				m_site.set_quest_log_entry(entry);
				m_changed = true;
			}
		}
	};

	// One of the texts that the place shows.
	class t_message_page : public editor::t_object_page
	{
	public:
		t_message_page(std::string const& title, std::string const& message, std::function<void(std::string const&)> set_message)
			: t_object_page(IDD_QUEST_SITE_MESSAGE), m_message(message), m_set_message(std::move(set_message))
		{
			setText(title);
		}

	private:
		std::string m_message;
		std::function<void(std::string const&)> m_set_message;

		void onInit() override
		{
			Dialog::onInit();
			control(IDC_QUEST_MESSAGE).setText(m_message);
		}

		void onOK() override
		{
			auto message = typed_lines(control(IDC_QUEST_MESSAGE));

			if (message == m_message)
				return;
			m_set_message(message);
			m_changed = true;
		}
	};

	// What makes the quest a completed one, or one of the scripts of the place.
	template <class t_value>
	class t_script_page : public editor::t_object_page
	{
	public:
		using t_make_pane = std::unique_ptr<editor::t_script_pane<t_value>>(t_value const&, t_script_context,
		                                                                    t_edit_script_context_info const&);
		using t_set = std::function<void(std::unique_ptr<t_value>)>;

		// The place keeps the old value until the sheet is accepted.
		t_script_page(i32 id, t_make_pane& make_pane, t_value const& old, t_set set, t_script_context where,
		              t_edit_script_context_info const& context)
			: t_object_page(id), m_make_pane(make_pane), m_old(old), m_set(std::move(set)), m_where(where), m_context(context)
		{
		}

	private:
		t_make_pane& m_make_pane;
		t_value const& m_old;
		t_set m_set;
		t_script_context m_where;
		t_edit_script_context_info const& m_context;
		std::unique_ptr<editor::t_script_pane<t_value>> m_pane;

		// Not before the page shows: another page may have named a variable meanwhile.
		void onInit() override
		{
			m_pane = m_make_pane(m_old, m_where, m_context);
			editor::place_panel(*this, IDC_PANE, *m_pane);
		}

		bool onLeave() override { return m_pane->apply(); }

		void onOK() override
		{
			auto value = m_pane->value();

			if (value->equals(m_old))
				return;
			m_set(std::move(value));
			m_changed = true;
		}
	};

	// The pages that all three places have. Those of the others come behind them.
	class t_quest_sheet : public Sheet
	{
	public:
		t_quest_sheet(t_editor_quest_origin_site& site, t_edit_adv_object_context const& context)
			: Sheet(editor::properties_title(site)), m_context(context), m_where(site.get_script_context())
		{
			add(std::make_unique<t_general_page>(site));
			add_script(k_triggered_script_str, site.get_triggered_script(),
			           [&site](auto script) { site.set_triggered_script(std::move(script)); });
			add_message(k_quest_proposal_message_str, site.get_proposal_message(),
			            [&site](auto const& message) { site.set_proposal_message(message); });
			add_message(k_quest_progress_message_str, site.get_progress_message(),
			            [&site](auto const& message) { site.set_progress_message(message); });

			auto page = std::make_unique<t_script_page<t_editor_script_boolean_expression>>(
				IDD_QUEST_SITE_CONDITION, editor::condition_pane, site.get_completion_condition(),
				[&site](auto condition) { site.set_completion_condition(std::move(condition)); }, m_where, context);

			editor::translate_dialog(*page);
			add(std::move(page));
		}

		void add_message(std::string const& title, std::string const& message,
		                 std::function<void(std::string const&)> set_message)
		{
			add(std::make_unique<t_message_page>(title, message, std::move(set_message)));
		}

		void add_script(std::string const& title, t_editor_script_action const& script,
		                std::function<void(std::unique_ptr<t_editor_script_action>)> set_script)
		{
			auto page = std::make_unique<t_script_page<t_editor_script_action>>(
				IDD_QUEST_SITE_SCRIPT, editor::action_pane, script, std::move(set_script), m_where, m_context);

			page->setText(title);
			add(std::move(page));
		}

		// True if the player accepted another quest.
		bool edit()
		{
			return run() == IDOK && std::any_of(m_quest.begin(), m_quest.end(), [](auto const& page) { return page->changed(); });
		}

	private:
		t_edit_adv_object_context const& m_context;
		t_script_context m_where;
		std::vector<std::unique_ptr<editor::t_object_page>> m_quest;

		void add(std::unique_ptr<editor::t_object_page> page)
		{
			addPage(*page);
			m_quest.push_back(std::move(page));
		}
	};

	void add_completion(t_quest_sheet& sheet, t_editor_quest_site& site)
	{
		sheet.add_message(k_quest_completion_question_str, site.get_completion_question(),
		                  [&site](auto const& question) { site.set_completion_question(question); });
		sheet.add_script(k_quest_completion_script_str, site.get_completion_script(),
		                 [&site](auto script) { site.set_completion_script(std::move(script)); });
	}
}

namespace editor
{
	bool edit(t_editor_quest_gate& gate, t_edit_adv_object_context const& context)
	{
		t_quest_sheet sheet(gate, context);

		return sheet.edit();
	}

	bool edit(t_editor_quest_guard& guard, t_edit_adv_object_context const& context)
	{
		t_quest_sheet sheet(guard, context);

		add_completion(sheet, guard);
		return sheet.edit();
	}

	bool edit(t_editor_seers_hut& hut, t_edit_adv_object_context const& context)
	{
		t_quest_sheet sheet(hut, context);

		add_completion(sheet, hut);
		sheet.add_message(k_quest_completed_message_str, hut.get_completed_message(),
		                  [&hut](auto const& message) { hut.set_completed_message(message); });
		return sheet.edit();
	}
}
