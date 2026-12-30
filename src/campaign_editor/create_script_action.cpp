#include "stdafx.h"

#include "create_script_action.h"

#include <algorithm>
#include <bitset>
#include <ctype.h>

#include "army_troops_dialog.h"
#include "artifact_list_dialog.h"
#include "building_traits.h"
#include "campaign_editor_strings.h"
#include "convert_newlines.h"
#include "create_script_expression.h"
#include "creature_traits.h"
#include "dialog_template_data.h"
#include "drag_listbox.h"
#include "edit_script_context_info.h"
#include "editor_building_traits.h"
#include "editor_player_name.h"
#include "editor_script_action_subtypes.h"
#include "editor_script_expression_traits.h"
#include "editor_script_target_names.h"
#include "enum_operators.h"
#include "external_string.h"
#include "installed_expansion.h"
#include "mfc_control_item_insert_failure.h"
#include "mfc_dc_state.h"
#include "mfc_screen_rect.h"
#include "owned_ptr.h"
#include "random_town_building_traits.h"
#include "resource.h"
// Evidence: the original has a copy of k_pi in front of the names of the actions (0x727678).
// Another header may have brought it.
#include "screen_point.h"
#include "skill_properties.h"
#include "spell_properties.h"
#include "static_vector.h"

// Evidence: the dialog classes and the factory for each action type occur in the
// type information. The resource templates identify their controls. The names
// of the methods and data members are inferred.
namespace
{
	t_external_string const* const k_action_names[k_script_action_type_count] = {
		&k_script_action_build_building_str,
		&k_script_action_change_owner_str,
		&k_script_action_clear_loss_condition_text_str,
		&k_script_action_clear_loss_message_str,
		&k_script_action_clear_victory_condition_text_str,
		&k_script_action_clear_victory_message_str,
		&k_script_action_combat_str,
		&k_script_action_conditional_str,
		&k_script_action_decrease_cur_spell_points_str,
		&k_script_action_decrease_damage_str,
		&k_script_action_decrease_luck_str,
		&k_script_action_decrease_max_hit_points_str,
		&k_script_action_decrease_max_spell_points_str,
		&k_script_action_decrease_morale_str,
		&k_script_action_decrease_population_str,
		&k_script_action_decrease_speed_str,
		&k_script_action_delete_adv_objects_str,
		&k_script_action_disable_std_victory_condition_str,
		&k_script_action_display_text_str,
		&k_script_action_enable_std_victory_condition_str,
		&k_script_action_give_artifacts_str,
		&k_script_action_give_creatures_str,
		&k_script_action_give_materials_str,
		&k_script_action_give_skill_str,
		&k_script_action_give_spell_str,
		&k_script_action_increase_cur_movement_str,
		&k_script_action_increase_cur_spell_points_str,
		&k_script_action_increase_damage_str,
		&k_script_action_increase_experience_str,
		&k_script_action_increase_experience_level_str,
		&k_script_action_increase_luck_str,
		&k_script_action_increase_max_hit_points_str,
		&k_script_action_increase_max_spell_points_str,
		&k_script_action_increase_morale_str,
		&k_script_action_increase_population_str,
		&k_script_action_increase_skill_str,
		&k_script_action_increase_speed_str,
		&k_script_action_no_op_str,
		&k_script_action_lose_str,
		&k_script_action_question_str,
		&k_script_action_remove_script_str,
		&k_script_action_remove_this_adv_object_str,
		&k_script_action_sequence_str,
		&k_script_action_set_boolean_variable_str,
		&k_script_action_set_loss_condition_text_str,
		&k_script_action_set_loss_message_str,
		&k_script_action_set_numeric_variable_str,
		&k_script_action_set_victory_condition_text_str,
		&k_script_action_set_victory_message_str,
		&k_script_action_take_artifacts_str,
		&k_script_action_take_creatures_str,
		&k_script_action_take_materials_str,
		&k_script_action_trigger_event_str,
		&k_script_action_win_str,
	};

	// The action itself is made when the containing dialog has accepted its controls.
	// The context and the containing dialog each restrict which actions are offered.
	typedef std::bitset<k_script_action_type_count> t_action_set;

	inline t_action_set const& all_actions()
	{
		static t_action_set const actions = t_action_set().set();

		return actions;
	}

	std::auto_ptr<t_editor_script_action> create_script_action(CWnd* parent, t_script_context script_context,
	                                                          t_edit_script_context_info const& context,
	                                                          t_script_action_type type, t_action_set const& allowed);
	bool edit_script_action(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
	                        t_owned_ptr<t_editor_script_action>& action, t_action_set const& allowed);

	bool edit_script_action(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
	                        t_owned_ptr<t_editor_script_action>& action)
	{
		return edit_script_action(parent, script_context, context, action, all_actions());
	}

	class t_action_dialog : public CDialog
	{
	public:
		class t_create_failure : public std::exception
		{
		public:
			virtual char const* what() const;
		};

		virtual std::auto_ptr<t_editor_script_action> get_action() const = 0;

	protected:
		void create(UINT id, char const* table, CWnd* parent);

	private:
		t_dialog_template m_dialog_template;
	}; // SIZE(t_action_dialog, 0x60)

	char const* t_action_dialog::t_create_failure::what() const
	{
		return "";
	}

	VA(0x0049a590, 0x104)
	void t_action_dialog::create(UINT id, char const* table, CWnd* parent)
	{
		create_dialog_template(id, table, m_dialog_template);
		if (!CreateIndirect(m_dialog_template.get(), parent))
			throw t_create_failure();
	}

	template <class t_target>
	class t_targeted_action_dialog : public t_action_dialog
	{
	protected:
		explicit t_targeted_action_dialog(t_script_context script_context);
		t_targeted_action_dialog(t_script_context script_context, t_target target);

		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

		t_target get_target() const
		{
			return m_target;
		}

	private:
		void init_target_box();

		t_script_context m_script_context;
		t_target         m_target;
		CComboBox        m_target_box;
	}; // SIZE(t_targeted_action_dialog, 0xa4)

	// Evidence: the dialogs for the actions and for the expressions both fit the comparison with
	// false. A negation costs the inliner 3 less, which changes ten factories of the two files.
	template <class t_target>
	t_targeted_action_dialog<t_target>::t_targeted_action_dialog(t_script_context script_context)
		: m_script_context(script_context), m_target(static_cast<t_target>(0))
	{
		while (is_valid(m_script_context, m_target) == false)
			enum_incr(m_target);
	}

	template <class t_target>
	t_targeted_action_dialog<t_target>::t_targeted_action_dialog(t_script_context script_context, t_target target)
		: m_script_context(script_context), m_target(target)
	{
	}

	template <class t_target>
	void t_targeted_action_dialog<t_target>::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_SCRIPT_TARGET, m_target_box);
		if (pDX->m_bSaveAndValidate)
			m_target = static_cast<t_target>(m_target_box.GetItemData(m_target_box.GetCurSel()));
	}

	template <class t_target>
	BOOL t_targeted_action_dialog<t_target>::OnInitDialog()
	{
		BOOL result = CDialog::OnInitDialog();

		init_target_box();
		return result;
	}

	template <class t_target>
	void t_targeted_action_dialog<t_target>::init_target_box()
	{
		for (t_target target = static_cast<t_target>(0); target < t_script_target_count<t_target>::k_count;
		     enum_incr(target))
			if (is_valid(m_script_context, target))
				insert_item(m_target_box, get_target_name(target), target);
		select_item(m_target_box, m_target);
	}

	class t_player_action_dialog_base : public t_targeted_action_dialog<t_script_player_target>
	{
	protected:
		explicit t_player_action_dialog_base(t_script_context script_context);
		t_player_action_dialog_base(t_script_context script_context, t_editor_script_player_action_base const& action);
	};

	t_player_action_dialog_base::t_player_action_dialog_base(t_script_context script_context)
		: t_targeted_action_dialog<t_script_player_target>(script_context)
	{
	}

	t_player_action_dialog_base::t_player_action_dialog_base(t_script_context script_context,
	                                                         t_editor_script_player_action_base const& action)
		: t_targeted_action_dialog<t_script_player_target>(script_context, action.get_target())
	{
	}

	template <t_script_action_type t_type>
	class t_simple_player_action_dialog : public t_player_action_dialog_base
	{
		typedef t_editor_script_simple_player_action<t_type> t_action;

	public:
		t_simple_player_action_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_simple_player_action_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                              t_action const& action);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;
	};

	template <t_script_action_type t_type>
	t_simple_player_action_dialog<t_type>::t_simple_player_action_dialog(CWnd* parent, t_script_context script_context,
	                                                                     t_edit_script_context_info const& context)
		: t_player_action_dialog_base(script_context)
	{
		create(IDD_SCRIPT_SIMPLE_PLAYER_ACTION, "script_simple_player_action", parent);
	}

	template <t_script_action_type t_type>
	t_simple_player_action_dialog<t_type>::t_simple_player_action_dialog(CWnd* parent, t_script_context script_context,
	                                                                     t_edit_script_context_info const& context,
	                                                                     t_action const& action)
		: t_player_action_dialog_base(script_context, action)
	{
		create(IDD_SCRIPT_SIMPLE_PLAYER_ACTION, "script_simple_player_action", parent);
	}

	template <t_script_action_type t_type>
	std::auto_ptr<t_editor_script_action> t_simple_player_action_dialog<t_type>::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(new t_action(get_target()));
	}

	// Evidence: the type information names this class. The table of t_simple_action_dialog is
	// set before the window is created, so a constructor of the base cannot create it. The
	// function is a choice.
	class t_simple_action_dialog_base : public t_action_dialog
	{
	protected:
		void create(CWnd* parent)
		{
			t_action_dialog::create(IDD_SCRIPT_SIMPLE, "", parent);
		}
	};

	template <t_script_action_type t_type>
	class t_simple_action_dialog : public t_simple_action_dialog_base
	{
		typedef t_editor_script_simple_action<t_type> t_action;

	public:
		t_simple_action_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_simple_action_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                       t_action const& action);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;
	};

	template <t_script_action_type t_type>
	t_simple_action_dialog<t_type>::t_simple_action_dialog(CWnd* parent, t_script_context script_context,
	                                                       t_edit_script_context_info const& context)
	{
		create(parent);
	}

	template <t_script_action_type t_type>
	t_simple_action_dialog<t_type>::t_simple_action_dialog(CWnd* parent, t_script_context script_context,
	                                                       t_edit_script_context_info const& context, t_action const& action)
	{
		create(parent);
	}

	template <t_script_action_type t_type>
	std::auto_ptr<t_editor_script_action> t_simple_action_dialog<t_type>::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(new t_action());
	}

	class t_set_player_message_dialog_base : public t_player_action_dialog_base
	{
	protected:
		explicit t_set_player_message_dialog_base(t_script_context script_context);
		t_set_player_message_dialog_base(t_script_context script_context,
		                                 t_editor_script_set_player_message_base const& action);

		std::string const& get_text() const
		{
			return m_text;
		}
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		std::string m_text;
		CEdit       m_text_edit;
	}; // SIZE(t_set_player_message_dialog_base, 0xf0)

	t_set_player_message_dialog_base::t_set_player_message_dialog_base(t_script_context script_context)
		: t_player_action_dialog_base(script_context)
	{
	}

	t_set_player_message_dialog_base::t_set_player_message_dialog_base(t_script_context script_context,
	                                                                   t_editor_script_set_player_message_base const& action)
		: t_player_action_dialog_base(script_context, action), m_text(action.get_text())
	{
	}

	VA(0x0049a830, 0x139)
	void t_set_player_message_dialog_base::DoDataExchange(CDataExchange* pDX)
	{
		t_player_action_dialog_base::DoDataExchange(pDX);
		DDX_Control(pDX, IDC_SCRIPT_PLAYER_MESSAGE, m_text_edit);
		if (pDX->m_bSaveAndValidate)
			remove_carriage_returns(get_window_text(m_text_edit)).swap(m_text);
	}

	VA(0x0049a970, 0xfb)
	BOOL t_set_player_message_dialog_base::OnInitDialog()
	{
		BOOL result = t_player_action_dialog_base::OnInitDialog();

		set_window_text(m_text_edit, add_carriage_returns(m_text));
		return result;
	}

	template <t_script_action_type t_type>
	class t_set_player_message_dialog : public t_set_player_message_dialog_base
	{
		typedef t_editor_script_set_player_message<t_type> t_action;

	public:
		t_set_player_message_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_set_player_message_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                            t_action const& action);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;
	};

	template <t_script_action_type t_type>
	t_set_player_message_dialog<t_type>::t_set_player_message_dialog(CWnd* parent, t_script_context script_context,
	                                                                 t_edit_script_context_info const& context)
		: t_set_player_message_dialog_base(script_context)
	{
		create(IDD_SCRIPT_SET_CONDITION_TEXT, "script_set_condition_text", parent);
	}

	template <t_script_action_type t_type>
	t_set_player_message_dialog<t_type>::t_set_player_message_dialog(CWnd* parent, t_script_context script_context,
	                                                                 t_edit_script_context_info const& context,
	                                                                 t_action const& action)
		: t_set_player_message_dialog_base(script_context, action)
	{
		create(IDD_SCRIPT_SET_CONDITION_TEXT, "script_set_condition_text", parent);
	}

	template <t_script_action_type t_type>
	std::auto_ptr<t_editor_script_action> t_set_player_message_dialog<t_type>::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(new t_action(get_target(), get_text()));
	}

	class t_branch_action_dialog_base : public t_action_dialog
	{
	protected:
		t_branch_action_dialog_base(t_script_context script_context, t_edit_script_context_info const& context);
		t_branch_action_dialog_base(t_script_context script_context, t_edit_script_context_info const& context,
		                            t_editor_script_branch_action_base const& action);

		t_editor_script_action const& get_false_subaction() const
		{
			return *m_false_subaction;
		}
		t_editor_script_action const& get_true_subaction() const
		{
			return *m_true_subaction;
		}

		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

		afx_msg void on_edit_false();
		afx_msg void on_edit_true();

		DECLARE_MESSAGE_MAP()

	private:
		void edit(t_owned_ptr<t_editor_script_action>& action, CEdit& text);

		t_script_context                    m_script_context;
		t_edit_script_context_info const&   m_context;
		t_owned_ptr<t_editor_script_action>  m_true_subaction;
		t_owned_ptr<t_editor_script_action>  m_false_subaction;
		CEdit                               m_true_text;
		CEdit                               m_false_text;
	}; // SIZE(t_branch_action_dialog_base, 0xe8)

	BEGIN_MESSAGE_MAP(t_branch_action_dialog_base, CDialog)
		ON_BN_CLICKED(IDC_EDIT_FALSE_SUBACTION, on_edit_false)
		ON_BN_CLICKED(IDC_EDIT_TRUE_SUBACTION, on_edit_true)
	END_MESSAGE_MAP()

	VA(0x0049aa80, 0xf3)
	t_branch_action_dialog_base::t_branch_action_dialog_base(t_script_context script_context,
	                                                         t_edit_script_context_info const& context)
		: m_script_context(script_context), m_context(context),
		  m_true_subaction(new t_editor_script_sequence), m_false_subaction(new t_editor_script_sequence)
	{
	}

	VA(0x0049ad30, 0xd1)
	t_branch_action_dialog_base::t_branch_action_dialog_base(t_script_context script_context,
	                                                         t_edit_script_context_info const& context,
	                                                         t_editor_script_branch_action_base const& action)
		: m_script_context(script_context), m_context(context),
		  m_true_subaction(action.get_true_subaction().clone()), m_false_subaction(action.get_false_subaction().clone())
	{
	}

	void t_branch_action_dialog_base::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_TRUE_SUBACTION, m_true_text);
		DDX_Control(pDX, IDC_FALSE_SUBACTION, m_false_text);
	}

	VA(0x0049ae10, 0x165)
	BOOL t_branch_action_dialog_base::OnInitDialog()
	{
		BOOL result = CDialog::OnInitDialog();

		set_window_text(m_true_text, add_carriage_returns(m_true_subaction->get_description(m_context)));
		set_window_text(m_false_text, add_carriage_returns(m_false_subaction->get_description(m_context)));
		return result;
	}

	VA(0x0049afb0, 0x11)
	void t_branch_action_dialog_base::on_edit_false()
	{
		edit(m_false_subaction, m_false_text);
	}

	VA(0x0049afd0, 0xe)
	void t_branch_action_dialog_base::on_edit_true()
	{
		edit(m_true_subaction, m_true_text);
	}

	VA(0x0049afe0, 0x13b)
	void t_branch_action_dialog_base::edit(t_owned_ptr<t_editor_script_action>& action, CEdit& text)
	{
		if (edit_script_action(this, m_script_context, m_context, action))
			set_window_text(text, add_carriage_returns(action->get_description(m_context)));
	}

	class t_conditional_dialog : public t_branch_action_dialog_base
	{
	public:
		t_conditional_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_conditional_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                     t_editor_script_conditional const& action);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

		afx_msg void on_edit_condition();

		DECLARE_MESSAGE_MAP()

	private:
		// Evidence: at 0x0049b6c0 the registers behind the call of the editor are one step behind a
		// direct read of m_context. VC6 gives the result of a getter EAX without counting it. The
		// same in t_set_variable_dialog.
		t_edit_script_context_info const& get_context() const
		{
			return m_context;
		}

		t_script_context                                m_script_context;
		t_edit_script_context_info const&               m_context;
		t_owned_ptr<t_editor_script_boolean_expression> m_condition;
		CEdit                                           m_condition_text;
	}; // SIZE(t_conditional_dialog, 0x130)

	BEGIN_MESSAGE_MAP(t_conditional_dialog, t_branch_action_dialog_base)
		ON_BN_CLICKED(IDC_EDIT_SCRIPT_CONDITION, on_edit_condition)
	END_MESSAGE_MAP()

	VA(0x0049b130, 0x13d)
	t_conditional_dialog::t_conditional_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context)
		: t_branch_action_dialog_base(script_context, context), m_script_context(script_context), m_context(context),
		  m_condition(t_editor_script_expression_traits<t_editor_script_boolean_expression>::default_expression())
	{
		create(IDD_SCRIPT_CONDITIONAL, "script_conditional", parent);
	}

	VA(0x0049b350, 0x15b)
	t_conditional_dialog::t_conditional_dialog(CWnd* parent, t_script_context script_context,
	                                           t_edit_script_context_info const& context,
	                                           t_editor_script_conditional const& action)
		: t_branch_action_dialog_base(script_context, context, action), m_script_context(script_context), m_context(context),
		  m_condition(action.get_condition().clone())
	{
		create(IDD_SCRIPT_CONDITIONAL, "script_conditional", parent);
	}

	VA(0x0049b4b0, 0xc9)
	std::auto_ptr<t_editor_script_action> t_conditional_dialog::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(
			new t_editor_script_conditional(m_condition->clone(), get_true_subaction().clone(), get_false_subaction().clone()));
	}

	VA(0x0049b5a0, 0x40)
	void t_conditional_dialog::DoDataExchange(CDataExchange* pDX)
	{
		t_branch_action_dialog_base::DoDataExchange(pDX);
		DDX_Control(pDX, IDC_SCRIPT_CONDITION, m_condition_text);
	}

	VA(0x0049b5e0, 0xd3)
	BOOL t_conditional_dialog::OnInitDialog()
	{
		BOOL result = t_branch_action_dialog_base::OnInitDialog();

		set_window_text(m_condition_text, add_carriage_returns(m_condition->get_description()));
		return result;
	}

	VA(0x0049b6c0, 0xe5)
	void t_conditional_dialog::on_edit_condition()
	{
		if (edit_script_expression(this, m_script_context, get_context(), m_condition))
			set_window_text(m_condition_text, add_carriage_returns(m_condition->get_description()));
	}

	class t_question_dialog : public t_branch_action_dialog_base
	{
	public:
		t_question_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_question_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                  t_editor_script_question const& action);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		std::string m_text;
		CEdit       m_text_edit;
	}; // SIZE(t_question_dialog, 0x134)

	t_question_dialog::t_question_dialog(CWnd* parent, t_script_context script_context,
	                                     t_edit_script_context_info const& context)
		: t_branch_action_dialog_base(script_context, context)
	{
		create(IDD_SCRIPT_QUESTION, "script_question", parent);
	}

	t_question_dialog::t_question_dialog(CWnd* parent, t_script_context script_context,
	                                     t_edit_script_context_info const& context, t_editor_script_question const& action)
		: t_branch_action_dialog_base(script_context, context, action), m_text(action.get_text())
	{
		create(IDD_SCRIPT_QUESTION, "script_question", parent);
	}

	VA(0x0049b8c0, 0xaf)
	std::auto_ptr<t_editor_script_action> t_question_dialog::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(
			new t_editor_script_question(m_text, get_true_subaction().clone(), get_false_subaction().clone()));
	}

	VA(0x0049b970, 0xe5)
	void t_question_dialog::DoDataExchange(CDataExchange* pDX)
	{
		t_branch_action_dialog_base::DoDataExchange(pDX);
		DDX_Control(pDX, IDC_SCRIPT_QUESTION, m_text_edit);
		if (pDX->m_bSaveAndValidate)
			get_window_text(m_text_edit).swap(m_text);
	}

	VA(0x0049ba60, 0x21)
	BOOL t_question_dialog::OnInitDialog()
	{
		BOOL result = t_branch_action_dialog_base::OnInitDialog();

		set_window_text(m_text_edit, m_text);
		return result;
	}

	// Refuses what cannot stand in the name of a variable, as the class of the
	// expression dialogs does.
	//
	// Dead in retail (never used): t_set_variable_dialog_base has a plain CEdit in its place.
	//
	// Evidence: the message map at 0x007277e0, between those of t_conditional_dialog and
	// t_set_variable_dialog_base, handles WM_CHAR with the function at 0x004b5880. No table or type
	// information of the class is there. LINK merged both copies of the function.
	class t_variable_name_edit : public CEdit
	{
	protected:
		afx_msg void OnChar(UINT ch, UINT repeat, UINT flags);

		DECLARE_MESSAGE_MAP()
	};

	BEGIN_MESSAGE_MAP(t_variable_name_edit, CEdit)
		ON_WM_CHAR()
	END_MESSAGE_MAP()

	void t_variable_name_edit::OnChar(UINT ch, UINT repeat, UINT flags)
	{
		if (isprint(ch) && !is_variable_name_char(static_cast<char>(ch)))
			MessageBeep(-1);
		else
			CEdit::OnChar(ch, repeat, flags);
	}

	class t_set_variable_dialog_base : public t_action_dialog
	{
	protected:
		t_set_variable_dialog_base();
		explicit t_set_variable_dialog_base(t_editor_script_set_variable_base const& action);

		std::string const& get_name() const
		{
			return m_name;
		}

		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

		afx_msg virtual void on_edit_expression() = 0;
		afx_msg void on_kill_focus_name();

		DECLARE_MESSAGE_MAP()

	private:
		virtual bool add_name(std::string const& name) = 0;
		virtual t_editor_name_set const& get_names() const = 0;

		std::string m_name;
		CComboBox   m_name_box;
		CEdit       m_name_edit;
	}; // SIZE(t_set_variable_dialog_base, 0xe8)

	BEGIN_MESSAGE_MAP(t_set_variable_dialog_base, CDialog)
		ON_BN_CLICKED(IDC_EDIT_VARIABLE_EXPRESSION, on_edit_expression)
		ON_CBN_KILLFOCUS(IDC_VARIABLE_NAME, on_kill_focus_name)
	END_MESSAGE_MAP()

	t_set_variable_dialog_base::t_set_variable_dialog_base()
	{
	}

	t_set_variable_dialog_base::t_set_variable_dialog_base(t_editor_script_set_variable_base const& action)
		: m_name(action.get_variable_name())
	{
	}

	VA(0x0049bb70, 0x110)
	void t_set_variable_dialog_base::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_VARIABLE_NAME, m_name_box);
		if (pDX->m_bSaveAndValidate)
		{
			pDX->PrepareCtrl(IDC_VARIABLE_NAME);
			get_window_text(m_name_box).swap(m_name);
			if (!is_valid_variable_name(m_name))
			{
				AfxMessageBox(k_invalid_script_variable_name_str.c_str(), MB_ICONEXCLAMATION);
				pDX->Fail();
			}
			add_name(m_name);
		}
	}

	VA(0x0049bc80, 0xa7)
	BOOL t_set_variable_dialog_base::OnInitDialog()
	{
		BOOL result = CDialog::OnInitDialog();

		m_name_edit.SubclassWindow(m_name_box.GetWindow(GW_CHILD)->m_hWnd);

		t_editor_name_set const& names = get_names();
		t_editor_name_set::const_iterator end = names.end();

		for (t_editor_name_set::const_iterator i = names.begin(); i != end; ++i)
			insert_item(m_name_box, *i, 0);
		set_window_text(m_name_box, m_name);
		return result;
	}

	VA(0x0049bd30, 0x10a)
	void t_set_variable_dialog_base::on_kill_focus_name()
	{
		std::string name;

		get_window_text(m_name_box).swap(name);
		if (is_valid_variable_name(name) && add_name(name))
			insert_item(m_name_box, name, 0);
	}

	template <t_script_action_type t_type, class t_expression>
	class t_set_variable_dialog : public t_set_variable_dialog_base
	{
		typedef t_editor_script_set_variable<t_type, t_expression> t_action;
		typedef t_editor_script_expression_traits<t_expression> t_traits;

	public:
		t_set_variable_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_set_variable_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                      t_action const& action);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual void on_edit_expression();
		virtual BOOL OnInitDialog();

	private:
		t_edit_script_context_info const& get_context() const
		{
			return m_context;
		}

		virtual bool add_name(std::string const& name);
		virtual t_editor_name_set const& get_names() const;

		t_script_context                  m_script_context;
		t_edit_script_context_info const& m_context;
		t_owned_ptr<t_expression>         m_expression;
		CEdit                             m_expression_text;
	}; // SIZE(t_set_variable_dialog, 0x130)

	template <t_script_action_type t_type, class t_expression>
	t_set_variable_dialog<t_type, t_expression>::t_set_variable_dialog(CWnd* parent, t_script_context script_context,
	                                                                   t_edit_script_context_info const& context)
		: m_script_context(script_context), m_context(context), m_expression(t_traits::default_expression())
	{
		create(IDD_SCRIPT_SET_VARIABLE, "script_set_variable", parent);
	}

	template <t_script_action_type t_type, class t_expression>
	t_set_variable_dialog<t_type, t_expression>::t_set_variable_dialog(CWnd* parent, t_script_context script_context,
	                                                                   t_edit_script_context_info const& context,
	                                                                   t_action const& action)
		: t_set_variable_dialog_base(action), m_script_context(script_context),
		  m_context(context), m_expression(action.get_expression().clone())
	{
		create(IDD_SCRIPT_SET_VARIABLE, "script_set_variable", parent);
	}

	template <t_script_action_type t_type, class t_expression>
	std::auto_ptr<t_editor_script_action> t_set_variable_dialog<t_type, t_expression>::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(new t_action(get_name(), m_expression->clone()));
	}

	template <t_script_action_type t_type, class t_expression>
	void t_set_variable_dialog<t_type, t_expression>::DoDataExchange(CDataExchange* pDX)
	{
		t_set_variable_dialog_base::DoDataExchange(pDX);
		DDX_Control(pDX, IDC_VARIABLE_EXPRESSION, m_expression_text);
	}

	template <t_script_action_type t_type, class t_expression>
	BOOL t_set_variable_dialog<t_type, t_expression>::OnInitDialog()
	{
		BOOL result = t_set_variable_dialog_base::OnInitDialog();

		set_window_text(m_expression_text, add_carriage_returns(m_expression->get_description()));
		return result;
	}

	template <t_script_action_type t_type, class t_expression>
	void t_set_variable_dialog<t_type, t_expression>::on_edit_expression()
	{
		if (edit_script_expression(this, m_script_context, get_context(), m_expression))
			set_window_text(m_expression_text, add_carriage_returns(m_expression->get_description()));
	}

	template <t_script_action_type t_type, class t_expression>
	bool t_set_variable_dialog<t_type, t_expression>::add_name(std::string const& name)
	{
		t_editor_name_set const& names = t_traits::get_names(m_context);

		if (names.find(name) == names.end())
		{
			t_traits::add_name(m_context, name);
			return true;
		}
		return false;
	}

	template <t_script_action_type t_type, class t_expression>
	t_editor_name_set const& t_set_variable_dialog<t_type, t_expression>::get_names() const
	{
		return t_traits::get_names(m_context);
	}

	class t_sequence_subaction_listbox;

	class t_sequence_subaction_listbox_client
	{
	public:
		virtual void on_drop(t_sequence_subaction_listbox& listbox, int destination) = 0;

	protected:
		~t_sequence_subaction_listbox_client()
		{
		}
	}; // SIZE(t_sequence_subaction_listbox_client, 0x4)

	class t_sequence_subaction_listbox : public t_drag_listbox
	{
	public:
		explicit t_sequence_subaction_listbox(t_sequence_subaction_listbox_client& client)
			: m_client(client)
		{
		}

		virtual void Dropped(int nSrcIndex, CPoint pt);

	private:
		t_sequence_subaction_listbox_client& m_client;
	}; // SIZE(t_sequence_subaction_listbox, 0x44)

	VA(0x0049be40, 0x44)
	void t_sequence_subaction_listbox::Dropped(int nSrcIndex, CPoint pt)
	{
		DrawInsert(LB_ERR);
		if (nSrcIndex == LB_ERR)
			return;

		int destination = ItemFromPt(pt);

		if (destination != LB_ERR && destination != nSrcIndex)
			m_client.on_drop(*this, destination);
	}

	class t_sequence_dialog_base : public t_action_dialog, private t_sequence_subaction_listbox_client
	{
		typedef t_editor_script_sequence_base::t_action_vector t_action_vector;

	public:
		virtual void on_drop(t_sequence_subaction_listbox& listbox, int destination);

	protected:
		t_sequence_dialog_base(t_script_context script_context, t_edit_script_context_info const& context,
		                       t_action_set const& allowed)
			: m_script_context(script_context), m_context(context), m_allowed(allowed), m_padding(0, 0), m_list(*this)
		{
		}
		VA(0x004a92e0, 0x25c)
		t_sequence_dialog_base(t_script_context script_context, t_edit_script_context_info const& context,
		                       t_action_set const& allowed, t_editor_script_sequence_base const& action)
			: m_script_context(script_context), m_context(context), m_allowed(allowed), m_padding(0, 0), m_list(*this)
		{
			int count = action.get_subaction_count();

			m_subactions.reserve(count);
			for (int i = 0; i < count; ++i)
				m_subactions.push_back(action.get_subaction(i).clone());
		}

		t_action_vector const& get_subactions() const
		{
			return m_subactions;
		}
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

		afx_msg void    on_action_double_clicked();
		afx_msg void    on_edit_clicked();
		afx_msg void    on_new_clicked();
		afx_msg void    on_remove_clicked();
		afx_msg void    on_selection_changed();
		afx_msg HBRUSH  OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
		afx_msg void    OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct);
		afx_msg void    OnMeasureItem(int nIDCtl, LPMEASUREITEMSTRUCT lpMeasureItemStruct);
		afx_msg void    OnSysColorChange();
		afx_msg int     OnVKeyToItem(UINT nKey, CListBox* pListBox, UINT nIndex);

		DECLARE_MESSAGE_MAP()

	private:
		int insert_action(int index, t_editor_script_action const& action)
		{
			return insert_item(m_list, index, add_carriage_returns(action.get_description(m_context)), 0);
		}

		int   add_action(t_editor_script_action const& action);
		CSize get_item_size(CDC& dc, std::string const& text);
		void  draw_panel(CDC& dc, t_screen_rect& rect, bool selected, bool focused);
		void  draw_border(CDC& dc, t_screen_rect& rect);
		void  draw_shadow(CDC& dc, t_screen_rect& rect);
		void  draw_text(CDC& dc, t_screen_rect const& rect, std::string const& text, bool selected);
		void  init_actions();
		void  init_padding();

		// Evidence: 0x0049cf60 reads the rectangle, then the two flags from the last to the
		// first, and stores the rectangle at last. A copy of a CRect in draw_panel and
		// draw_text would call CopyRect.
		void draw_item(CDC& dc, int index, t_screen_rect rect, bool selected, bool focused)
		{
			draw_border(dc, rect);
			draw_shadow(dc, rect);
			draw_panel(dc, rect, selected, focused);
			draw_text(dc, rect, get_item_text(m_list, index), selected);
		}

		static void inset(t_screen_rect& rect, CSize const& amount)
		{
			rect.left += amount.cx;
			rect.right -= amount.cx;
			rect.top += amount.cy;
			rect.bottom -= amount.cy;
		}

		t_script_context                  m_script_context;
		t_edit_script_context_info const& m_context;
		t_action_set const&               m_allowed;
		t_action_vector                   m_subactions;
		CSize                             m_padding;
		t_sequence_subaction_listbox      m_list;
		CBrush                            m_background;
		CButton                           m_edit_button;
		CButton                           m_remove_button;
	}; // SIZE(t_sequence_dialog_base, 0x14c)

	BEGIN_MESSAGE_MAP(t_sequence_dialog_base, t_action_dialog)
		ON_LBN_DBLCLK(IDC_SCRIPT_SUBACTIONS, on_action_double_clicked)
		ON_BN_CLICKED(IDC_EDIT_BUTTON, on_edit_clicked)
		ON_BN_CLICKED(IDC_NEW_BUTTON, on_new_clicked)
		ON_BN_CLICKED(IDC_REMOVE_BUTTON, on_remove_clicked)
		ON_LBN_SELCHANGE(IDC_SCRIPT_SUBACTIONS, on_selection_changed)
		ON_WM_CTLCOLOR()
		ON_WM_DRAWITEM()
		ON_WM_MEASUREITEM()
		ON_WM_SYSCOLORCHANGE()
		ON_WM_VKEYTOITEM()
	END_MESSAGE_MAP()

	// Each row has a raised panel around the action's description. Its height
	// depends on the number of lines in the text.
	CSize const k_border(1, 1);
	CSize const k_shadow(2, 2);
	CSize const k_margin(1, 1);

	VA(0x0049bed0, 0x43)
	void t_sequence_dialog_base::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_SCRIPT_SUBACTIONS, m_list);
		DDX_Control(pDX, IDC_EDIT_BUTTON, m_edit_button);
		DDX_Control(pDX, IDC_REMOVE_BUTTON, m_remove_button);
	}

	VA(0x0049bf20, 0x77)
	BOOL t_sequence_dialog_base::OnInitDialog()
	{
		if (!m_background.CreateSolidBrush(GetSysColor(COLOR_BTNFACE)))
			AfxThrowResourceException();

		BOOL result = CDialog::OnInitDialog();

		init_padding();
		init_actions();
		m_edit_button.EnableWindow(FALSE);
		m_remove_button.EnableWindow(FALSE);
		return result;
	}

	// Evidence: VC6 copies OnInitDialog into that of the dialog for a text (0x0049d9a0), and
	// init_padding with the selection of the font into it. Its budget has room for both only if
	// this loop is one call there.
	void t_sequence_dialog_base::init_actions()
	{
		t_action_vector::iterator const end = m_subactions.end();

		for (t_action_vector::iterator i = m_subactions.begin(); i != end; ++i)
			add_action(**i);
	}

	VA(0x0049bfa0, 0xbf)
	int t_sequence_dialog_base::add_action(t_editor_script_action const& action)
	{
		return insert_item(m_list, add_carriage_returns(action.get_description(m_context)), 0);
	}

	VA(0x0049c060, 0x14c)
	CSize t_sequence_dialog_base::get_item_size(CDC& dc, std::string const& text)
	{
		t_dc_selection<CFont> font(dc, m_list.GetFont());
		CRect rect;

		m_list.GetClientRect(&rect);
		int width = rect.Width() - 2 * (m_padding.cx + k_border.cx + k_margin.cx) - k_shadow.cx;
		CRect bounds(0, 0, width, 0);

		dc.DrawText(text.c_str(), text.size(), &bounds, DT_CALCRECT | DT_NOPREFIX | DT_EXPANDTABS | DT_END_ELLIPSIS);
		return CSize(bounds.Width() + 2 * (m_padding.cx + k_border.cx + k_margin.cx) + k_shadow.cx,
		             bounds.Height() + 2 * (m_padding.cy + k_border.cy + k_margin.cy) + k_shadow.cy);
	}

	VA(0x0049c1b0, 0x1a1)
	void t_sequence_dialog_base::draw_panel(CDC& dc, t_screen_rect& rect, bool selected, bool focused)
	{
		CPen pen(PS_SOLID, 1, GetSysColor(COLOR_WINDOWFRAME));
		t_dc_selection<CPen> select_pen(dc, &pen);
		CBrush brush(GetSysColor(selected ? COLOR_HIGHLIGHT : COLOR_WINDOW));
		t_dc_selection<CBrush> select_brush(dc, &brush);

		dc.Rectangle(rect.left, rect.top, rect.right, rect.bottom);
		inset(rect, k_margin);
		if (focused)
		{
			RECT focus_rect = rect;

			dc.DrawFocusRect(&focus_rect);
		}
		inset(rect, m_padding);
	}

	VA(0x0049c360, 0x14e)
	void t_sequence_dialog_base::draw_border(CDC& dc, t_screen_rect& rect)
	{
		t_dc_selection<CBrush> brush(dc, &m_background);

		dc.PatBlt(rect.left, rect.top, rect.width(), k_border.cy, PATCOPY);
		dc.PatBlt(rect.left, rect.bottom - k_border.cy, rect.width(), k_border.cy, PATCOPY);
		dc.PatBlt(rect.left, rect.top + k_border.cy, k_border.cx, rect.height() - 2 * k_border.cy, PATCOPY);
		dc.PatBlt(rect.right - k_border.cx, rect.top + k_border.cy, k_border.cx,
		          rect.height() - 2 * k_border.cy, PATCOPY);
		inset(rect, k_border);
		dc.PatBlt(rect.left, rect.bottom - k_shadow.cy, k_shadow.cx, k_shadow.cy, PATCOPY);
		dc.PatBlt(rect.right - k_shadow.cx, rect.top, k_shadow.cx, k_shadow.cy, PATCOPY);
	}

	VA(0x0049c4b0, 0x119)
	void t_sequence_dialog_base::draw_shadow(CDC& dc, t_screen_rect& rect)
	{
		CBrush brush(GetSysColor(COLOR_BTNSHADOW));
		t_dc_selection<CBrush> select_brush(dc, &brush);

		dc.PatBlt(rect.left + k_shadow.cx, rect.bottom - k_shadow.cy, rect.width() - k_shadow.cx, k_shadow.cy, PATCOPY);
		dc.PatBlt(rect.right - k_shadow.cx, rect.top + k_shadow.cy, k_shadow.cx,
		          rect.height() - 2 * k_shadow.cy, PATCOPY);
		rect.right -= k_shadow.cx;
		rect.bottom -= k_shadow.cy;
	}

	VA(0x0049c5d0, 0x131)
	void t_sequence_dialog_base::draw_text(CDC& dc, t_screen_rect const& rect, std::string const& text, bool selected)
	{
		t_dc_selection<CFont> font(dc, m_list.GetFont());
		int foreground;
		int background;

		if (selected)
		{
			foreground = COLOR_HIGHLIGHTTEXT;
			background = COLOR_HIGHLIGHT;
		}
		else
		{
			foreground = COLOR_WINDOWTEXT;
			background = COLOR_WINDOW;
		}
		t_dc_text_color text_color(dc, GetSysColor(foreground));
		t_dc_background_color background_color(dc, GetSysColor(background));
		RECT bounds = rect;

		dc.DrawText(text.c_str(), text.size(), &bounds, DT_NOPREFIX | DT_EXPANDTABS | DT_END_ELLIPSIS);
	}

	VA(0x0049c710, 0xc1)
	void t_sequence_dialog_base::init_padding()
	{
		CClientDC dc(&m_list);
		t_dc_selection<CFont> font(dc, m_list.GetFont());
		TEXTMETRIC metrics;

		dc.GetTextMetrics(&metrics);
		m_padding.cx = metrics.tmAveCharWidth / 2;
		m_padding.cy = (metrics.tmHeight - metrics.tmInternalLeading) / 4;
	}

	// Evidence: the second loop is entered without a test (0x0049c900), so it tests at its end.
	// Dropped has left out equal positions.
	VA(0x0049c7e0, 0x229)
	void t_sequence_dialog_base::on_drop(t_sequence_subaction_listbox& listbox, int destination)
	{
		int source = m_list.GetCurSel();
		std::string text;

		get_item_text(m_list, source).swap(text);
		insert_item(m_list, destination >= source ? destination + 1 : destination, text, 0);
		m_list.DeleteString(destination > source ? source : source + 1);
		m_list.SetCurSel(destination);

		t_shared_ptr<t_editor_script_action> action = m_subactions[source];

		if (source < destination)
		{
			do
			{
				m_subactions[source] = m_subactions[source + 1];
				++source;
			} while (source < destination);
		}
		else
		{
			do
			{
				m_subactions[source] = m_subactions[source - 1];
				--source;
			} while (source > destination);
		}
		m_subactions[destination] = action;
	}

	VA(0x0049ca10, 0x27)
	void t_sequence_dialog_base::on_action_double_clicked()
	{
		if (m_list.GetCurSel() != LB_ERR)
			on_edit_clicked();
	}

	VA(0x0049ca40, 0x1e9)
	void t_sequence_dialog_base::on_edit_clicked()
	{
		int index = m_list.GetCurSel();
		t_owned_ptr<t_editor_script_action> action(m_subactions[index].release());
		bool changed;

		try
		{
			changed = edit_script_action(this, m_script_context, m_context, action, m_allowed);
		}
		catch (...)
		{
			m_subactions[index] = action.release();
			throw;
		}
		m_subactions[index] = action.release();
		if (changed)
		{
			insert_action(index + 1, *m_subactions[index]);
			m_list.DeleteString(index);
			m_list.SetCurSel(index);
		}
	}

	VA(0x0049cc30, 0x1bf)
	void t_sequence_dialog_base::on_new_clicked()
	{
		t_shared_ptr<t_editor_script_action> action(create_script_action(this, m_script_context, m_context,
		                                                                k_script_no_op, m_allowed));

		if (action.get() != NULL)
		{
			m_subactions.push_back(action);
			try
			{
				m_list.SetCurSel(add_action(*action));
				on_selection_changed();
			}
			catch (...)
			{
				m_subactions.pop_back();
				throw;
			}
		}
	}

	VA(0x0049cdf0, 0xe7)
	void t_sequence_dialog_base::on_remove_clicked()
	{
		int index = m_list.GetCurSel();

		m_list.DeleteString(index);
		m_subactions.erase(m_subactions.begin() + index);
		int count = m_list.GetCount();

		if (count > 0)
		{
			if (index >= count)
				--index;
			m_list.SetCurSel(index);
		}
		else
		{
			m_edit_button.EnableWindow(FALSE);
			m_remove_button.EnableWindow(FALSE);
		}
	}

	VA(0x0049cee0, 0x3f)
	void t_sequence_dialog_base::on_selection_changed()
	{
		BOOL selected = m_list.GetCurSel() != LB_ERR;

		m_edit_button.EnableWindow(selected);
		m_remove_button.EnableWindow(selected);
	}

	VA(0x0049cf20, 0x34)
	HBRUSH t_sequence_dialog_base::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
	{
		if (pWnd == &m_list)
			return m_background;
		return CDialog::OnCtlColor(pDC, pWnd, nCtlColor);
	}

	VA(0x0049cf60, 0x1a3)
	void t_sequence_dialog_base::OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct)
	{
		CDC dc;

		dc.Attach(lpDrawItemStruct->hDC);
		try
		{
			int index = lpDrawItemStruct->itemID;

			if (index >= 0)
			{
				draw_item(dc, index, to_screen_rect(lpDrawItemStruct->rcItem),
				          (lpDrawItemStruct->itemState & ODS_SELECTED) != 0,
				          (lpDrawItemStruct->itemState & ODS_FOCUS) != 0);
			}
			else
			{
				t_dc_selection<CFont> font(dc, m_list.GetFont());
				TEXTMETRIC metrics;
				CRect rect;

				dc.GetTextMetrics(&metrics);
				rect.CopyRect(&lpDrawItemStruct->rcItem);
				rect.bottom = rect.top + metrics.tmHeight + metrics.tmExternalLeading;
				dc.DrawFocusRect(&rect);
			}
		}
		catch (...)
		{
			dc.Detach();
			throw;
		}
		dc.Detach();
	}

	VA(0x0049d110, 0xc7)
	void t_sequence_dialog_base::OnMeasureItem(int nIDCtl, LPMEASUREITEMSTRUCT lpMeasureItemStruct)
	{
		int index = lpMeasureItemStruct->itemID;
		CClientDC dc(&m_list);
		CSize size = get_item_size(dc, get_item_text(m_list, index));

		lpMeasureItemStruct->itemWidth = size.cx;
		lpMeasureItemStruct->itemHeight = size.cy;
	}

	VA(0x0049d1e0, 0x30)
	void t_sequence_dialog_base::OnSysColorChange()
	{
		m_background.DeleteObject();
		if (!m_background.CreateSolidBrush(GetSysColor(COLOR_BTNFACE)))
			AfxThrowResourceException();
	}

	VA(0x0049d210, 0x132)
	int t_sequence_dialog_base::OnVKeyToItem(UINT nKey, CListBox* pListBox, UINT nIndex)
	{
		if (nKey == VK_DELETE && m_list.GetCurSel() != LB_ERR)
		{
			on_remove_clicked();
			return -2;
		}
		return CDialog::OnVKeyToItem(nKey, pListBox, nIndex);
	}

	class t_sequence_dialog : public t_sequence_dialog_base
	{
	public:
		t_sequence_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_sequence_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                  t_editor_script_sequence const& action);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;
	}; // SIZE(t_sequence_dialog, 0x14c)

	t_sequence_dialog::t_sequence_dialog(CWnd* parent, t_script_context script_context,
	                                     t_edit_script_context_info const& context)
		: t_sequence_dialog_base(script_context, context, all_actions())
	{
		create(IDD_SCRIPT_SEQUENCE, "script_sequence", parent);
	}

	t_sequence_dialog::t_sequence_dialog(CWnd* parent, t_script_context script_context,
	                                     t_edit_script_context_info const& context,
	                                     t_editor_script_sequence const& action)
		: t_sequence_dialog_base(script_context, context, all_actions(), action)
	{
		create(IDD_SCRIPT_SEQUENCE, "script_sequence", parent);
	}

	VA(0x0049d5d0, 0x80)
	std::auto_ptr<t_editor_script_action> t_sequence_dialog::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(new t_editor_script_sequence(get_subactions()));
	}

	class t_display_text_dialog : public t_sequence_dialog_base
	{
	public:
		t_display_text_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_display_text_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                      t_editor_script_display_text const& action);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		static t_action_set const& allowed_actions();

		std::string m_text;
		CEdit       m_text_edit;
	}; // SIZE(t_display_text_dialog, 0x198)

	t_action_set const& t_display_text_dialog::allowed_actions()
	{
		static t_script_action_type const k_types[] = {
			k_script_build_building,
			k_script_decrease_cur_spell_points,
			k_script_decrease_damage,
			k_script_decrease_luck,
			k_script_decrease_max_hit_points,
			k_script_decrease_max_spell_points,
			k_script_decrease_morale,
			k_script_decrease_population,
			k_script_decrease_speed,
			k_script_give_artifacts,
			k_script_give_creatures,
			k_script_give_materials,
			k_script_give_skill,
			k_script_give_spell,
			k_script_increase_cur_movement,
			k_script_increase_cur_spell_points,
			k_script_increase_damage,
			k_script_increase_experience,
			k_script_increase_experience_level,
			k_script_increase_luck,
			k_script_increase_max_hit_points,
			k_script_increase_max_spell_points,
			k_script_increase_morale,
			k_script_increase_population,
			k_script_increase_skill,
			k_script_increase_speed,
			k_script_no_op,
			k_script_take_artifacts,
			k_script_take_creatures,
			k_script_take_materials,
		};
		static t_action_set result;
		static bool initialized = false;

		if (!initialized)
		{
			for (int i = 0; i < sizeof(k_types) / sizeof(k_types[0]); ++i)
				result.set(k_types[i]);
			initialized = true;
		}
		return result;
	}

	t_display_text_dialog::t_display_text_dialog(CWnd* parent, t_script_context script_context,
	                                             t_edit_script_context_info const& context)
		: t_sequence_dialog_base(script_context, context, allowed_actions())
	{
		create(IDD_SCRIPT_DISPLAY_TEXT, "script_display_text", parent);
	}

	t_display_text_dialog::t_display_text_dialog(CWnd* parent, t_script_context script_context,
	                                             t_edit_script_context_info const& context,
	                                             t_editor_script_display_text const& action)
		: t_sequence_dialog_base(script_context, context, allowed_actions(), action), m_text(action.get_text())
	{
		create(IDD_SCRIPT_DISPLAY_TEXT, "script_display_text", parent);
	}

	VA(0x0049d7e0, 0x73)
	std::auto_ptr<t_editor_script_action> t_display_text_dialog::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(new t_editor_script_display_text(m_text, get_subactions()));
	}

	VA(0x0049d860, 0x131)
	void t_display_text_dialog::DoDataExchange(CDataExchange* pDX)
	{
		t_sequence_dialog_base::DoDataExchange(pDX);
		DDX_Control(pDX, IDC_SCRIPT_DISPLAY_TEXT, m_text_edit);
		if (pDX->m_bSaveAndValidate)
			remove_carriage_returns(get_window_text(m_text_edit)).swap(m_text);
	}

	VA(0x0049d9a0, 0x1e1)
	BOOL t_display_text_dialog::OnInitDialog()
	{
		BOOL result = t_sequence_dialog_base::OnInitDialog();

		set_window_text(m_text_edit, add_carriage_returns(m_text));
		return result;
	}

	class t_artifact_action_dialog_base : public t_targeted_action_dialog<t_script_stack_target>
	{
		typedef t_targeted_action_dialog<t_script_stack_target> t_base;
		typedef t_editor_script_artifact_action_base::t_artifact_vector t_artifact_vector;

	protected:
		explicit t_artifact_action_dialog_base(t_script_context script_context);
		t_artifact_action_dialog_base(t_script_context script_context, t_editor_script_artifact_action_base const& action);

		t_artifact_vector const& get_artifacts() const
		{
			return m_artifacts;
		}
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		void init_artifact_list();

		t_artifact_vector                   m_artifacts;
		t_owned_ptr<t_artifact_list_dialog> m_list;
	}; // SIZE(t_artifact_action_dialog_base, 0xb8)

	t_artifact_action_dialog_base::t_artifact_action_dialog_base(t_script_context script_context)
		: t_base(script_context)
	{
	}

	VA(0x0049dcd0, 0x20e)
	t_artifact_action_dialog_base::t_artifact_action_dialog_base(t_script_context script_context,
	                                                             t_editor_script_artifact_action_base const& action)
		: t_base(script_context, action.get_target())
	{
		int count = action.get_artifact_count();

		m_artifacts.reserve(count);
		for (int i = 0; i < count; ++i)
			m_artifacts.push_back(action.get_artifact(i).clone());
	}

	VA(0x0049dee0, 0xd5)
	void t_artifact_action_dialog_base::DoDataExchange(CDataExchange* pDX)
	{
		t_base::DoDataExchange(pDX);
		if (pDX->m_bSaveAndValidate)
		{
			if (!m_list->UpdateData())
				pDX->Fail();
			if (m_artifacts.empty())
			{
				AfxMessageBox(k_script_action_requires_at_least_one_artifact_str.c_str(), MB_ICONEXCLAMATION);
				pDX->m_hWndLastControl = NULL;
				pDX->m_bEditLastControl = FALSE;
				pDX->Fail();
			}
		}
	}

	VA(0x0049dfc0, 0x1e)
	BOOL t_artifact_action_dialog_base::OnInitDialog()
	{
		BOOL result = t_base::OnInitDialog();

		init_artifact_list();
		return result;
	}

	VA(0x0049dfe0, 0x90)
	void t_artifact_action_dialog_base::init_artifact_list()
	{
		m_list.reset(new t_artifact_list_dialog(IDD_SCRIPT_ARTIFACT_LIST, this, m_artifacts));
		replace_dlg_item(*this, IDC_PANE, *m_list);
	}

	template <t_script_action_type t_type>
	class t_artifact_action_dialog : public t_artifact_action_dialog_base
	{
		typedef t_editor_script_artifact_action<t_type> t_action;

	public:
		t_artifact_action_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_artifact_action_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                         t_action const& action);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;
	};

	template <t_script_action_type t_type>
	t_artifact_action_dialog<t_type>::t_artifact_action_dialog(CWnd* parent, t_script_context script_context,
	                                                           t_edit_script_context_info const& context)
		: t_artifact_action_dialog_base(script_context)
	{
		create(IDD_SCRIPT_ARTIFACT_ACTION, "artifact_action", parent);
	}

	template <t_script_action_type t_type>
	t_artifact_action_dialog<t_type>::t_artifact_action_dialog(CWnd* parent, t_script_context script_context,
	                                                           t_edit_script_context_info const& context,
	                                                           t_action const& action)
		: t_artifact_action_dialog_base(script_context, action)
	{
		create(IDD_SCRIPT_ARTIFACT_ACTION, "artifact_action", parent);
	}

	template <t_script_action_type t_type>
	std::auto_ptr<t_editor_script_action> t_artifact_action_dialog<t_type>::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(new t_action(get_target(), get_artifacts()));
	}

	int digit_count(int number)
	{
		int count = 0;

		for (; number != 0; number /= 10)
			++count;
		return count;
	}

	// Values larger than the spin control can reach can still be entered in the edit box.
	template <class t_target>
	class t_adjustment_action_dialog : public t_targeted_action_dialog<t_target>
	{
		typedef t_targeted_action_dialog<t_target> t_base;

	protected:
		t_adjustment_action_dialog(t_script_context script_context, int minimum, int maximum);
		// FLAGGED FOR CLEANUP (accepted for 100%): the references to an enumeration and an int, for
		// the inliner alone. By value the constructor lacks 9 to 11 of its cost, and eleven
		// factories copy other calls. See docs/cleanup/levers.editor.md.
		t_adjustment_action_dialog(t_script_context const& script_context, int minimum, int maximum, t_target target,
		                           int const& adjustment);

		int get_adjustment() const
		{
			return m_adjustment;
		}

		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);

	private:
		int             m_minimum;
		int             m_maximum;
		int             m_adjustment;
		CEdit           m_edit;
		CSpinButtonCtrl m_spin;
	}; // SIZE(t_adjustment_action_dialog, 0x128)

	template <class t_target>
	t_adjustment_action_dialog<t_target>::t_adjustment_action_dialog(t_script_context script_context, int minimum, int maximum)
		: t_base(script_context), m_minimum(minimum), m_maximum(maximum), m_adjustment(minimum)
	{
	}

	template <class t_target>
	t_adjustment_action_dialog<t_target>::t_adjustment_action_dialog(t_script_context const& script_context, int minimum,
	                                                                 int maximum, t_target target, int const& adjustment)
		: t_base(script_context, target), m_minimum(minimum), m_maximum(maximum), m_adjustment(adjustment)
	{
	}

	template <class t_target>
	void t_adjustment_action_dialog<t_target>::DoDataExchange(CDataExchange* pDX)
	{
		t_base::DoDataExchange(pDX);
		DDX_Control(pDX, IDC_SCRIPT_ADJUSTMENT, m_edit);
		DDX_Control(pDX, IDC_SCRIPT_ADJUSTMENT_SPIN, m_spin);
		if (pDX->m_bSaveAndValidate)
			m_adjustment = get_window_int(m_edit, m_minimum, m_maximum);
	}

	template <class t_target>
	BOOL t_adjustment_action_dialog<t_target>::OnInitDialog()
	{
		BOOL result = t_base::OnInitDialog();

		m_edit.LimitText(digit_count(m_maximum));
		m_spin.SetRange(m_minimum, __min(m_maximum, UD_MAXVAL));
		set_window_int(m_edit, m_adjustment);
		return result;
	}

	template <class t_target>
	BOOL t_adjustment_action_dialog<t_target>::OnCommand(WPARAM wParam, LPARAM lParam)
	{
		if (t_base::OnCommand(wParam, lParam))
			return TRUE;
		if (lParam && LOWORD(wParam) == IDC_SCRIPT_ADJUSTMENT && HIWORD(wParam) == EN_KILLFOCUS)
		{
			limit_window_int(m_edit, m_minimum, m_maximum);
			return TRUE;
		}
		return FALSE;
	}

	class t_adjust_hero_attribute_dialog_base : public t_adjustment_action_dialog<t_script_hero_target>
	{
		typedef t_adjustment_action_dialog<t_script_hero_target> t_base;

	protected:
		explicit t_adjust_hero_attribute_dialog_base(t_script_context script_context);
		t_adjust_hero_attribute_dialog_base(t_script_context script_context,
		                                    t_editor_script_adjust_hero_attribute_base const& action);

		bool is_permanent() const
		{
			return m_is_permanent;
		}

		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		bool    m_is_permanent;
		CButton m_next_battle_button;
		CButton m_permanent_button;
	}; // SIZE(t_adjust_hero_attribute_dialog_base, 0x1a4)

	t_adjust_hero_attribute_dialog_base::t_adjust_hero_attribute_dialog_base(t_script_context script_context)
		: t_base(script_context, 1, t_editor_script_adjust_hero_attribute_base::k_maximum_adjustment),
		  m_is_permanent(false)
	{
	}

	t_adjust_hero_attribute_dialog_base::t_adjust_hero_attribute_dialog_base(t_script_context script_context,
	                                                                         t_editor_script_adjust_hero_attribute_base const& action)
		: t_base(script_context, 1, t_editor_script_adjust_hero_attribute_base::k_maximum_adjustment,
		         action.get_target(), action.get_adjustment()),
		  m_is_permanent(action.is_permanent())
	{
	}

	VA(0x0049e230, 0xdc)
	void t_adjust_hero_attribute_dialog_base::DoDataExchange(CDataExchange* pDX)
	{
		t_base::DoDataExchange(pDX);
		DDX_Control(pDX, IDC_SCRIPT_NEXT_BATTLE, m_next_battle_button);
		DDX_Control(pDX, IDC_SCRIPT_PERMANENT, m_permanent_button);
		if (pDX->m_bSaveAndValidate)
			m_is_permanent = m_permanent_button.GetCheck() != BST_UNCHECKED;
	}

	VA(0x0049e310, 0xbf)
	BOOL t_adjust_hero_attribute_dialog_base::OnInitDialog()
	{
		BOOL result = t_base::OnInitDialog();

		CButton& button = m_is_permanent ? m_permanent_button : m_next_battle_button;

		button.SetCheck(BST_CHECKED);
		return result;
	}

	template <t_script_action_type t_type>
	class t_adjust_hero_attribute_dialog : public t_adjust_hero_attribute_dialog_base
	{
		typedef typename t_editor_script_action_class<t_type>::t_class t_action;

	public:
		t_adjust_hero_attribute_dialog(CWnd* parent, t_script_context script_context,
		                               t_edit_script_context_info const& context);
		t_adjust_hero_attribute_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                               t_action const& action);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;
	};

	template <t_script_action_type t_type>
	t_adjust_hero_attribute_dialog<t_type>::t_adjust_hero_attribute_dialog(CWnd* parent, t_script_context script_context,
	                                                                       t_edit_script_context_info const& context)
		: t_adjust_hero_attribute_dialog_base(script_context)
	{
		create(IDD_SCRIPT_ADJUST_HERO_ATTRIBUTE, "adjust_hero_attribute", parent);
	}

	template <t_script_action_type t_type>
	t_adjust_hero_attribute_dialog<t_type>::t_adjust_hero_attribute_dialog(CWnd* parent, t_script_context script_context,
	                                                                       t_edit_script_context_info const& context,
	                                                                       t_action const& action)
		: t_adjust_hero_attribute_dialog_base(script_context, action)
	{
		create(IDD_SCRIPT_ADJUST_HERO_ATTRIBUTE, "adjust_hero_attribute", parent);
	}

	template <t_script_action_type t_type>
	std::auto_ptr<t_editor_script_action> t_adjust_hero_attribute_dialog<t_type>::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(new t_action(get_target(), get_adjustment(), is_permanent()));
	}

	class t_adjust_cur_spell_points_dialog_base : public t_adjustment_action_dialog<t_script_hero_target>
	{
		typedef t_adjustment_action_dialog<t_script_hero_target> t_base;

	protected:
		explicit t_adjust_cur_spell_points_dialog_base(t_script_context script_context);
		t_adjust_cur_spell_points_dialog_base(t_script_context script_context,
		                                      t_editor_script_adjust_cur_spell_points_base const& action);
	}; // SIZE(t_adjust_cur_spell_points_dialog_base, 0x128)

	t_adjust_cur_spell_points_dialog_base::t_adjust_cur_spell_points_dialog_base(t_script_context script_context)
		: t_base(script_context, 1, t_editor_script_adjust_cur_spell_points_base::k_maximum_adjustment)
	{
	}

	t_adjust_cur_spell_points_dialog_base::t_adjust_cur_spell_points_dialog_base(t_script_context script_context,
	                                                                             t_editor_script_adjust_cur_spell_points_base const& action)
		: t_base(script_context, 1, t_editor_script_adjust_cur_spell_points_base::k_maximum_adjustment,
		         action.get_target(), action.get_adjustment())
	{
	}

	template <t_script_action_type t_type>
	class t_adjust_cur_spell_points_dialog : public t_adjust_cur_spell_points_dialog_base
	{
		typedef typename t_editor_script_action_class<t_type>::t_class t_action;

	public:
		t_adjust_cur_spell_points_dialog(CWnd* parent, t_script_context script_context,
		                                 t_edit_script_context_info const& context);
		t_adjust_cur_spell_points_dialog(CWnd* parent, t_script_context script_context,
		                                 t_edit_script_context_info const& context, t_action const& action);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;
	};

	template <t_script_action_type t_type>
	t_adjust_cur_spell_points_dialog<t_type>::t_adjust_cur_spell_points_dialog(CWnd* parent, t_script_context script_context,
	                                                                           t_edit_script_context_info const& context)
		: t_adjust_cur_spell_points_dialog_base(script_context)
	{
		create(IDD_SCRIPT_ADJUST_CUR_SPELL_POINTS, "adjust_cur_spell_points", parent);
	}

	template <t_script_action_type t_type>
	t_adjust_cur_spell_points_dialog<t_type>::t_adjust_cur_spell_points_dialog(CWnd* parent, t_script_context script_context,
	                                                                           t_edit_script_context_info const& context,
	                                                                           t_action const& action)
		: t_adjust_cur_spell_points_dialog_base(script_context, action)
	{
		create(IDD_SCRIPT_ADJUST_CUR_SPELL_POINTS, "adjust_cur_spell_points", parent);
	}

	template <t_script_action_type t_type>
	std::auto_ptr<t_editor_script_action> t_adjust_cur_spell_points_dialog<t_type>::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(new t_action(get_target(), get_adjustment()));
	}

	class t_increase_experience_dialog : public t_adjustment_action_dialog<t_script_hero_target>
	{
		typedef t_adjustment_action_dialog<t_script_hero_target> t_base;

	public:
		t_increase_experience_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_increase_experience_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                             t_editor_script_increase_experience const& action);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;
	}; // SIZE(t_increase_experience_dialog, 0x128)

	t_increase_experience_dialog::t_increase_experience_dialog(CWnd* parent, t_script_context script_context,
	                                                           t_edit_script_context_info const& context)
		: t_base(script_context, 1, t_editor_script_increase_experience::k_maximum_adjustment)
	{
		create(IDD_SCRIPT_INCREASE_EXPERIENCE, "script_increase_experience", parent);
	}

	t_increase_experience_dialog::t_increase_experience_dialog(CWnd* parent, t_script_context script_context,
	                                                           t_edit_script_context_info const& context,
	                                                           t_editor_script_increase_experience const& action)
		: t_base(script_context, 1, t_editor_script_increase_experience::k_maximum_adjustment,
		         action.get_target(), action.get_adjustment())
	{
		create(IDD_SCRIPT_INCREASE_EXPERIENCE, "script_increase_experience", parent);
	}

	VA(0x0049e4f0, 0x48)
	std::auto_ptr<t_editor_script_action> t_increase_experience_dialog::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(new t_editor_script_increase_experience(get_target(), get_adjustment()));
	}

	class t_increase_experience_level_dialog : public t_adjustment_action_dialog<t_script_hero_target>
	{
		typedef t_adjustment_action_dialog<t_script_hero_target> t_base;

	public:
		t_increase_experience_level_dialog(CWnd* parent, t_script_context script_context,
		                                   t_edit_script_context_info const& context);
		t_increase_experience_level_dialog(CWnd* parent, t_script_context script_context,
		                                   t_edit_script_context_info const& context,
		                                   t_editor_script_increase_experience_level const& action);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;
	}; // SIZE(t_increase_experience_level_dialog, 0x128)

	t_increase_experience_level_dialog::t_increase_experience_level_dialog(CWnd* parent, t_script_context script_context,
	                                                                       t_edit_script_context_info const& context)
		: t_base(script_context, 1, t_editor_script_increase_experience_level::k_maximum_adjustment)
	{
		create(IDD_SCRIPT_INCREASE_EXPERIENCE_LEVEL, "script_increase_experience_level", parent);
	}

	t_increase_experience_level_dialog::t_increase_experience_level_dialog(CWnd* parent, t_script_context script_context,
	                                                                       t_edit_script_context_info const& context,
	                                                                       t_editor_script_increase_experience_level const& action)
		: t_base(script_context, 1, t_editor_script_increase_experience_level::k_maximum_adjustment,
		         action.get_target(), action.get_adjustment())
	{
		create(IDD_SCRIPT_INCREASE_EXPERIENCE_LEVEL, "script_increase_experience_level", parent);
	}

	VA(0x0049e5f0, 0x48)
	std::auto_ptr<t_editor_script_action> t_increase_experience_level_dialog::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(new t_editor_script_increase_experience_level(get_target(), get_adjustment()));
	}

	class t_adjust_luck_or_morale_dialog_base : public t_adjustment_action_dialog<t_script_stack_target>
	{
		typedef t_adjustment_action_dialog<t_script_stack_target> t_base;

	protected:
		explicit t_adjust_luck_or_morale_dialog_base(t_script_context script_context);
		t_adjust_luck_or_morale_dialog_base(t_script_context script_context,
		                                    t_editor_script_adjust_luck_or_morale_base const& action);
	}; // SIZE(t_adjust_luck_or_morale_dialog_base, 0x128)

	t_adjust_luck_or_morale_dialog_base::t_adjust_luck_or_morale_dialog_base(t_script_context script_context)
		: t_base(script_context, 1, t_editor_script_adjust_luck_or_morale_base::k_maximum_adjustment)
	{
	}

	t_adjust_luck_or_morale_dialog_base::t_adjust_luck_or_morale_dialog_base(t_script_context script_context,
	                                                                         t_editor_script_adjust_luck_or_morale_base const& action)
		: t_base(script_context, 1, t_editor_script_adjust_luck_or_morale_base::k_maximum_adjustment,
		         action.get_target(), action.get_adjustment())
	{
	}

	template <t_script_action_type t_type>
	class t_adjust_luck_or_morale_dialog : public t_adjust_luck_or_morale_dialog_base
	{
		typedef typename t_editor_script_action_class<t_type>::t_class t_action;

	public:
		t_adjust_luck_or_morale_dialog(CWnd* parent, t_script_context script_context,
		                               t_edit_script_context_info const& context);
		t_adjust_luck_or_morale_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                               t_action const& action);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;
	};

	template <t_script_action_type t_type>
	t_adjust_luck_or_morale_dialog<t_type>::t_adjust_luck_or_morale_dialog(CWnd* parent, t_script_context script_context,
	                                                                       t_edit_script_context_info const& context)
		: t_adjust_luck_or_morale_dialog_base(script_context)
	{
		create(IDD_SCRIPT_ADJUST_LUCK_OR_MORALE, "adjust_luck_or_morale", parent);
	}

	template <t_script_action_type t_type>
	t_adjust_luck_or_morale_dialog<t_type>::t_adjust_luck_or_morale_dialog(CWnd* parent, t_script_context script_context,
	                                                                       t_edit_script_context_info const& context,
	                                                                       t_action const& action)
		: t_adjust_luck_or_morale_dialog_base(script_context, action)
	{
		create(IDD_SCRIPT_ADJUST_LUCK_OR_MORALE, "adjust_luck_or_morale", parent);
	}

	template <t_script_action_type t_type>
	std::auto_ptr<t_editor_script_action> t_adjust_luck_or_morale_dialog<t_type>::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(new t_action(get_target(), get_adjustment()));
	}

	class t_material_action_dialog_base : public t_targeted_action_dialog<t_script_player_target>
	{
		typedef t_targeted_action_dialog<t_script_player_target> t_base;
		typedef t_editor_script_material_action_base::t_materials t_materials;

	protected:
		explicit t_material_action_dialog_base(t_script_context script_context);
		t_material_action_dialog_base(t_script_context script_context, t_editor_script_material_action_base const& action);

		t_materials const& get_materials() const
		{
			return m_materials;
		}
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

		afx_msg void on_kill_focus_crystal();
		afx_msg void on_kill_focus_gems();
		afx_msg void on_kill_focus_gold();
		afx_msg void on_kill_focus_mercury();
		afx_msg void on_kill_focus_ore();
		afx_msg void on_kill_focus_sulfur();
		afx_msg void on_kill_focus_wood();

		DECLARE_MESSAGE_MAP()

	private:
		void limit_amount(t_material material)
		{
			t_material_range range = get_script_material_range(material);

			limit_window_int(m_edits[material], range.minimum, range.maximum);
		}

		t_materials     m_materials;
		CEdit           m_edits[k_material_count];
		CSpinButtonCtrl m_spins[k_material_count];
	}; // SIZE(t_material_action_dialog_base, 0x408)

	VA(0x0049e6d0, 0x1d)
	void t_material_action_dialog_base::on_kill_focus_crystal()
	{
		limit_amount(k_crystal);
	}

	VA(0x0049e6f0, 0x1d)
	void t_material_action_dialog_base::on_kill_focus_gems()
	{
		limit_amount(k_gems);
	}

	VA(0x0049e710, 0x1a)
	void t_material_action_dialog_base::on_kill_focus_gold()
	{
		limit_amount(k_gold);
	}

	VA(0x0049e730, 0x1d)
	void t_material_action_dialog_base::on_kill_focus_mercury()
	{
		limit_amount(k_mercury);
	}

	VA(0x0049e750, 0x1d)
	void t_material_action_dialog_base::on_kill_focus_ore()
	{
		limit_amount(k_ore);
	}

	VA(0x0049e770, 0x1d)
	void t_material_action_dialog_base::on_kill_focus_sulfur()
	{
		limit_amount(k_sulfur);
	}

	VA(0x0049e790, 0x1d)
	void t_material_action_dialog_base::on_kill_focus_wood()
	{
		limit_amount(k_wood);
	}

	BEGIN_MESSAGE_MAP(t_material_action_dialog_base, t_base)
		ON_EN_KILLFOCUS(IDC_SCRIPT_CRYSTAL, on_kill_focus_crystal)
		ON_EN_KILLFOCUS(IDC_SCRIPT_GEMS, on_kill_focus_gems)
		ON_EN_KILLFOCUS(IDC_SCRIPT_GOLD, on_kill_focus_gold)
		ON_EN_KILLFOCUS(IDC_SCRIPT_MERCURY, on_kill_focus_mercury)
		ON_EN_KILLFOCUS(IDC_SCRIPT_ORE, on_kill_focus_ore)
		ON_EN_KILLFOCUS(IDC_SCRIPT_SULFUR, on_kill_focus_sulfur)
		ON_EN_KILLFOCUS(IDC_SCRIPT_WOOD, on_kill_focus_wood)
	END_MESSAGE_MAP()

	struct t_material_control_ids
	{
		int edit;
		int spin;
	};

	t_material_control_ids const k_material_ids[k_material_count] = {
		{IDC_SCRIPT_GOLD, IDC_SCRIPT_GOLD_SPIN},
		{IDC_SCRIPT_WOOD, IDC_SCRIPT_WOOD_SPIN},
		{IDC_SCRIPT_ORE, IDC_SCRIPT_ORE_SPIN},
		{IDC_SCRIPT_CRYSTAL, IDC_SCRIPT_CRYSTAL_SPIN},
		{IDC_SCRIPT_SULFUR, IDC_SCRIPT_SULFUR_SPIN},
		{IDC_SCRIPT_MERCURY, IDC_SCRIPT_MERCURY_SPIN},
		{IDC_SCRIPT_GEMS, IDC_SCRIPT_GEMS_SPIN},
	};

	VA(0x0049e7c0, 0x106)
	t_material_action_dialog_base::t_material_action_dialog_base(t_script_context script_context)
		: t_base(script_context)
	{
		std::fill(m_materials.begin(), m_materials.end(), 0);
	}

	t_material_action_dialog_base::t_material_action_dialog_base(t_script_context script_context,
	                                                             t_editor_script_material_action_base const& action)
		: t_base(script_context, action.get_target()), m_materials(action.get_materials())
	{
	}

	VA(0x0049ea30, 0x117)
	void t_material_action_dialog_base::DoDataExchange(CDataExchange* pDX)
	{
		t_base::DoDataExchange(pDX);
		for (t_material material = k_gold; material < k_material_count; enum_incr(material))
		{
			DDX_Control(pDX, k_material_ids[material].edit, m_edits[material]);
			DDX_Control(pDX, k_material_ids[material].spin, m_spins[material]);
		}
		if (pDX->m_bSaveAndValidate)
		{
			bool has_materials = false;

			for (t_material material = k_gold; material < k_material_count; enum_incr(material))
			{
				t_material_range range = get_script_material_range(material);

				int& amount = m_materials[material];
				amount = get_window_int(m_edits[material], range.minimum, range.maximum);
				if (amount > 0)
					has_materials = true;
			}
			if (!has_materials)
			{
				AfxMessageBox(k_script_action_requires_at_least_one_material_str.c_str(), MB_ICONEXCLAMATION);
				pDX->PrepareEditCtrl(IDC_SCRIPT_GOLD);
				pDX->Fail();
			}
		}
	}

	VA(0x0049eb50, 0xc6)
	BOOL t_material_action_dialog_base::OnInitDialog()
	{
		BOOL result = t_base::OnInitDialog();

		for (t_material material = k_gold; material < k_material_count; enum_incr(material))
		{
			t_material_range range = get_script_material_range(material);

			m_edits[material].LimitText(digit_count(range.maximum));
			m_spins[material].SetRange(range.minimum, __min(range.maximum, UD_MAXVAL));
			set_window_int(m_edits[material], m_materials[material]);
		}
		return result;
	}

	template <t_script_action_type t_type>
	class t_material_action_dialog : public t_material_action_dialog_base
	{
		typedef t_editor_script_material_action<t_type> t_action;

	public:
		t_material_action_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_material_action_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                         t_action const& action);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;
	};

	template <t_script_action_type t_type>
	t_material_action_dialog<t_type>::t_material_action_dialog(CWnd* parent, t_script_context script_context,
	                                                           t_edit_script_context_info const& context)
		: t_material_action_dialog_base(script_context)
	{
		create(IDD_SCRIPT_MATERIAL_ACTION, "script_material_action", parent);
	}

	template <t_script_action_type t_type>
	t_material_action_dialog<t_type>::t_material_action_dialog(CWnd* parent, t_script_context script_context,
	                                                           t_edit_script_context_info const& context,
	                                                           t_action const& action)
		: t_material_action_dialog_base(script_context, action)
	{
		create(IDD_SCRIPT_MATERIAL_ACTION, "script_material_action", parent);
	}

	template <t_script_action_type t_type>
	std::auto_ptr<t_editor_script_action> t_material_action_dialog<t_type>::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(new t_action(get_target(), get_materials()));
	}

	class t_give_spell_dialog : public t_targeted_action_dialog<t_script_hero_target>
	{
		typedef t_targeted_action_dialog<t_script_hero_target> t_base;

	public:
		t_give_spell_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_give_spell_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                    t_editor_script_give_spell const& action);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		void init_spell_box();

		t_spell   m_spell;
		CComboBox m_spell_box;
	}; // SIZE(t_give_spell_dialog, 0xe4)

	t_give_spell_dialog::t_give_spell_dialog(CWnd* parent, t_script_context script_context,
	                                         t_edit_script_context_info const& context)
		: t_base(script_context), m_spell(k_spell_bless)
	{
		create(IDD_SCRIPT_GIVE_SPELL, "script_give_spell", parent);
	}

	t_give_spell_dialog::t_give_spell_dialog(CWnd* parent, t_script_context script_context,
	                                         t_edit_script_context_info const& context,
	                                         t_editor_script_give_spell const& action)
		: t_base(script_context, action.get_target()), m_spell(action.get_spell())
	{
		create(IDD_SCRIPT_GIVE_SPELL, "script_give_spell", parent);
	}

	VA(0x0049ecb0, 0x48)
	std::auto_ptr<t_editor_script_action> t_give_spell_dialog::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(new t_editor_script_give_spell(get_target(), m_spell));
	}

	VA(0x0049ed00, 0x90)
	void t_give_spell_dialog::DoDataExchange(CDataExchange* pDX)
	{
		t_base::DoDataExchange(pDX);
		DDX_Control(pDX, IDC_SCRIPT_SPELL, m_spell_box);
		if (pDX->m_bSaveAndValidate)
			m_spell = static_cast<t_spell>(m_spell_box.GetItemData(m_spell_box.GetCurSel()));
	}

	VA(0x0049ed90, 0x1e)
	BOOL t_give_spell_dialog::OnInitDialog()
	{
		BOOL result = t_base::OnInitDialog();

		init_spell_box();
		return result;
	}

	VA(0x0049edb0, 0xb4)
	void t_give_spell_dialog::init_spell_box()
	{
		for (t_spell spell = k_spell_acid; spell < k_spell_count; enum_incr(spell))
			if (is_teachable(spell))
				insert_item(m_spell_box, get_spell_name(spell), spell);
		select_item(m_spell_box, m_spell);
	}

	class t_increase_cur_movement_dialog : public t_adjustment_action_dialog<t_script_army_target>
	{
		typedef t_adjustment_action_dialog<t_script_army_target> t_base;

	public:
		t_increase_cur_movement_dialog(CWnd* parent, t_script_context script_context,
		                               t_edit_script_context_info const& context);
		t_increase_cur_movement_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                               t_editor_script_increase_cur_movement const& action);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;
	}; // SIZE(t_increase_cur_movement_dialog, 0x128)

	t_increase_cur_movement_dialog::t_increase_cur_movement_dialog(CWnd* parent, t_script_context script_context,
	                                                               t_edit_script_context_info const& context)
		: t_base(script_context, 1, t_editor_script_increase_cur_movement::k_maximum_adjustment)
	{
		create(IDD_SCRIPT_INCREASE_CUR_MOVEMENT, "script_increase_cur_movement", parent);
	}

	t_increase_cur_movement_dialog::t_increase_cur_movement_dialog(CWnd* parent, t_script_context script_context,
	                                                               t_edit_script_context_info const& context,
	                                                               t_editor_script_increase_cur_movement const& action)
		: t_base(script_context, 1, t_editor_script_increase_cur_movement::k_maximum_adjustment,
		         action.get_target(), action.get_adjustment())
	{
		create(IDD_SCRIPT_INCREASE_CUR_MOVEMENT, "script_increase_cur_movement", parent);
	}

	VA(0x0049eff0, 0x48)
	std::auto_ptr<t_editor_script_action> t_increase_cur_movement_dialog::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(new t_editor_script_increase_cur_movement(get_target(), get_adjustment()));
	}

	class t_change_owner_dialog : public t_action_dialog
	{
	public:
		t_change_owner_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_change_owner_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                      t_editor_script_change_owner const& action);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		void init_owner_box();

		t_player_color m_owner;
		CComboBox      m_owner_box;
	}; // SIZE(t_change_owner_dialog, 0xa0)

	t_change_owner_dialog::t_change_owner_dialog(CWnd* parent, t_script_context script_context,
	                                             t_edit_script_context_info const& context)
		: m_owner(k_player_gray)
	{
		create(IDD_SCRIPT_CHANGE_OWNER, "script_change_owner", parent);
	}

	t_change_owner_dialog::t_change_owner_dialog(CWnd* parent, t_script_context script_context,
	                                             t_edit_script_context_info const& context,
	                                             t_editor_script_change_owner const& action)
		: m_owner(action.get_owner_color())
	{
		create(IDD_SCRIPT_CHANGE_OWNER, "script_change_owner", parent);
	}

	VA(0x0049f0d0, 0x3f)
	std::auto_ptr<t_editor_script_action> t_change_owner_dialog::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(new t_editor_script_change_owner(m_owner));
	}

	VA(0x0049f110, 0x4d)
	void t_change_owner_dialog::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_SCRIPT_OWNER, m_owner_box);
		if (pDX->m_bSaveAndValidate)
			m_owner = static_cast<t_player_color>(m_owner_box.GetItemData(m_owner_box.GetCurSel()));
	}

	VA(0x0049f160, 0x17)
	BOOL t_change_owner_dialog::OnInitDialog()
	{
		BOOL result = CDialog::OnInitDialog();

		init_owner_box();
		return result;
	}

	VA(0x0049f180, 0x9e)
	void t_change_owner_dialog::init_owner_box()
	{
		for (t_player_color color = k_player_red; color < k_player_color_count; enum_incr(color))
			insert_item(m_owner_box, get_editor_player_name(color), color);
		select_item(m_owner_box, m_owner);
	}

	class t_increase_skill_dialog : public t_adjustment_action_dialog<t_script_hero_target>
	{
		typedef t_adjustment_action_dialog<t_script_hero_target> t_base;

	public:
		t_increase_skill_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_increase_skill_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                        t_editor_script_increase_skill const& action);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		void init_skill_box();

		t_skill_type m_skill_type;
		CComboBox    m_skill_box;
	}; // SIZE(t_increase_skill_dialog, 0x168)

	t_increase_skill_dialog::t_increase_skill_dialog(CWnd* parent, t_script_context script_context,
	                                                 t_edit_script_context_info const& context)
		: t_base(script_context, 1, k_skill_mastery_count), m_skill_type(k_skill_tactics)
	{
		create(IDD_SCRIPT_INCREASE_SKILL, "script_increase_skill", parent);
	}

	t_increase_skill_dialog::t_increase_skill_dialog(CWnd* parent, t_script_context script_context,
	                                                 t_edit_script_context_info const& context,
	                                                 t_editor_script_increase_skill const& action)
		: t_base(script_context, 1, k_skill_mastery_count, action.get_target(), action.get_adjustment()),
		  m_skill_type(action.get_skill_type())
	{
		create(IDD_SCRIPT_INCREASE_SKILL, "script_increase_skill", parent);
	}

	VA(0x0049f2d0, 0x51)
	std::auto_ptr<t_editor_script_action> t_increase_skill_dialog::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(new t_editor_script_increase_skill(get_target(), m_skill_type, get_adjustment()));
	}

	VA(0x0049f330, 0xd6)
	void t_increase_skill_dialog::DoDataExchange(CDataExchange* pDX)
	{
		t_base::DoDataExchange(pDX);
		DDX_Control(pDX, IDC_SCRIPT_SKILL, m_skill_box);
		if (pDX->m_bSaveAndValidate)
			m_skill_type = static_cast<t_skill_type>(m_skill_box.GetItemData(m_skill_box.GetCurSel()));
	}

	VA(0x0049f410, 0xa1)
	BOOL t_increase_skill_dialog::OnInitDialog()
	{
		BOOL result = t_base::OnInitDialog();

		init_skill_box();
		return result;
	}

	VA(0x0049f4c0, 0xa4)
	void t_increase_skill_dialog::init_skill_box()
	{
		for (t_skill_type i = k_skill_tactics; i < k_skill_type_count; enum_incr(i))
			insert_item(m_skill_box, get_name(i), i);
		select_item(m_skill_box, m_skill_type);
	}

	class t_give_skill_dialog :
		public t_targeted_action_dialog<t_script_hero_target>
	{
		typedef t_targeted_action_dialog<t_script_hero_target> t_base;

	public:
		t_give_skill_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);

		// Chosen for the match, not proven: the body in the class.
		//
		// Evidence: 0x4aaca0 has a copy of this constructor, and the deleting destructor
		// at 0x49f570 shows that at least one of the two is an ordinary function. As one,
		// this text costs 175, the first number at which VC6 keeps no body for copies. A
		// cheaper text would do as well.
		t_give_skill_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                    t_editor_script_give_skill const& action)
			: t_base(script_context, action.get_target()), m_skill_type(action.get_skill_type()),
			  m_mastery(action.get_mastery())
		{
			create(IDD_SCRIPT_GIVE_SKILL, "script_give_skill", parent);
		}

		virtual std::auto_ptr<t_editor_script_action> get_action() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		void init_skill_box();

		t_skill_type     m_skill_type;
		t_skill_mastery  m_mastery;
		CComboBox        m_skill_box;
		CButton          m_mastery_buttons[k_skill_mastery_count];
	}; // SIZE(t_give_skill_dialog, 0x214)

	t_give_skill_dialog::t_give_skill_dialog(CWnd* parent, t_script_context script_context,
	                                         t_edit_script_context_info const& context)
		: t_base(script_context), m_skill_type(k_skill_tactics),
		  m_mastery(k_mastery_basic)
	{
		create(IDD_SCRIPT_GIVE_SKILL, "script_give_skill", parent);
	}

	VA(0x0049f620, 0x51)
	std::auto_ptr<t_editor_script_action> t_give_skill_dialog::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(
			new t_editor_script_give_skill(get_target(), m_skill_type, m_mastery));
	}

	VA(0x0049f680, 0xe2)
	void t_give_skill_dialog::DoDataExchange(CDataExchange* pDX)
	{
		t_base::DoDataExchange(pDX);
		DDX_Control(pDX, IDC_SCRIPT_SKILL, m_skill_box);

		static int const k_ids[k_skill_mastery_count] = {
			IDC_MASTERY_BASIC, IDC_MASTERY_ADVANCED, IDC_MASTERY_EXPERT, IDC_MASTERY_MASTER, IDC_MASTERY_GRANDMASTER
		};

		for (t_skill_mastery i = k_mastery_basic; i < k_skill_mastery_count; enum_incr(i))
			DDX_Control(pDX, k_ids[i], m_mastery_buttons[i]);
		if (pDX->m_bSaveAndValidate)
		{
			m_skill_type = static_cast<t_skill_type>(m_skill_box.GetItemData(m_skill_box.GetCurSel()));

			t_skill_mastery mastery;

			for (mastery = k_mastery_basic; true; enum_incr(mastery))
				if (m_mastery_buttons[mastery].GetCheck() != BST_UNCHECKED)
					break;
			m_mastery = mastery;
		}
	}

	VA(0x0049f770, 0x59)
	BOOL t_give_skill_dialog::OnInitDialog()
	{
		BOOL result = t_base::OnInitDialog();

		init_skill_box();
		for (t_skill_mastery i = k_mastery_basic; i < k_skill_mastery_count; enum_incr(i))
			m_mastery_buttons[i].SetCheck(i == m_mastery ? BST_CHECKED : BST_UNCHECKED);
		return result;
	}

	VA(0x0049f7d0, 0xa4)
	void t_give_skill_dialog::init_skill_box()
	{
		for (t_skill_type i = k_skill_tactics; i < k_skill_type_count; enum_incr(i))
			insert_item(m_skill_box, get_name(i), i);
		select_item(m_skill_box, m_skill_type);
	}

	class t_creature_action_dialog_base : public t_targeted_action_dialog<t_script_army_target>
	{
		typedef t_targeted_action_dialog<t_script_army_target> t_base;

	protected:
		explicit t_creature_action_dialog_base(t_script_context script_context);
		t_creature_action_dialog_base(t_script_context script_context, t_editor_script_creature_action_base const& action);

		t_creature_type get_creature_type() const
		{
			return m_creature_type;
		}
		int get_quantity() const
		{
			return m_quantity;
		}

		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		afx_msg void on_kill_focus_quantity();

		DECLARE_MESSAGE_MAP()

	private:
		void init_creature_box();

		t_creature_type m_creature_type;
		int             m_quantity;
		CComboBox       m_creature_box;
		CEdit           m_quantity_edit;
		CSpinButtonCtrl m_quantity_spin;
	}; // SIZE(t_creature_action_dialog_base, 0x160)

	BEGIN_MESSAGE_MAP(t_creature_action_dialog_base, t_base)
		ON_EN_KILLFOCUS(IDC_CREATURE_QUANTITY, on_kill_focus_quantity)
	END_MESSAGE_MAP()

	t_creature_action_dialog_base::t_creature_action_dialog_base(t_script_context script_context)
		: t_base(script_context), m_creature_type(k_creature_air_elemental), m_quantity(1)
	{
	}

	t_creature_action_dialog_base::t_creature_action_dialog_base(t_script_context script_context,
	                                                             t_editor_script_creature_action_base const& action)
		: t_base(script_context, action.get_target()), m_creature_type(action.get_creature_type()),
		  m_quantity(action.get_quantity())
	{
	}

	VA(0x0049f920, 0xcd)
	void t_creature_action_dialog_base::DoDataExchange(CDataExchange* pDX)
	{
		t_base::DoDataExchange(pDX);
		DDX_Control(pDX, IDC_CREATURE_TYPE, m_creature_box);
		DDX_Control(pDX, IDC_CREATURE_QUANTITY, m_quantity_edit);
		DDX_Control(pDX, IDC_SCRIPT_CREATURE_QUANTITY_SPIN, m_quantity_spin);
		if (pDX->m_bSaveAndValidate)
		{
			m_creature_type = static_cast<t_creature_type>(m_creature_box.GetItemData(m_creature_box.GetCurSel()));
			m_quantity = get_window_int(m_quantity_edit, 1, t_editor_script_creature_action_base::k_maximum_quantity);
		}
	}

	VA(0x0049f9f0, 0x5e)
	BOOL t_creature_action_dialog_base::OnInitDialog()
	{
		BOOL result = t_base::OnInitDialog();

		init_creature_box();
		m_quantity_edit.LimitText(t_editor_script_creature_action_base::k_digit_count);
		m_quantity_spin.SetRange(1, t_editor_script_creature_action_base::k_maximum_quantity);
		set_window_int(m_quantity_edit, m_quantity);
		return result;
	}

	VA(0x0049fa50, 0x16)
	void t_creature_action_dialog_base::on_kill_focus_quantity()
	{
		limit_window_int(m_quantity_edit, 1, t_editor_script_creature_action_base::k_maximum_quantity);
	}

	VA(0x0049fa70, 0xbc)
	void t_creature_action_dialog_base::init_creature_box()
	{
		for (t_creature_type type = k_creature_air_elemental; type < k_creature_count; enum_incr(type))
			if (get_traits(type).expansion <= get_installed_expansion())
				insert_item(m_creature_box, get_creature_name(type, 2, false, false), type);
		select_item(m_creature_box, m_creature_type);
	}

	template <t_script_action_type t_type>
	class t_creature_action_dialog : public t_creature_action_dialog_base
	{
		typedef t_editor_script_creature_action<t_type> t_action;

	public:
		t_creature_action_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_creature_action_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                         t_action const& action);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;
	};

	template <t_script_action_type t_type>
	t_creature_action_dialog<t_type>::t_creature_action_dialog(CWnd* parent, t_script_context script_context,
	                                                           t_edit_script_context_info const& context)
		: t_creature_action_dialog_base(script_context)
	{
		create(IDD_SCRIPT_CREATURE_ACTION, "script_creature_action", parent);
	}

	template <t_script_action_type t_type>
	t_creature_action_dialog<t_type>::t_creature_action_dialog(CWnd* parent, t_script_context script_context,
	                                                           t_edit_script_context_info const& context,
	                                                           t_action const& action)
		: t_creature_action_dialog_base(script_context, action)
	{
		create(IDD_SCRIPT_CREATURE_ACTION, "script_creature_action", parent);
	}

	template <t_script_action_type t_type>
	std::auto_ptr<t_editor_script_action> t_creature_action_dialog<t_type>::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(new t_action(get_target(), get_creature_type(), get_quantity()));
	}

	class t_delete_adv_objects_dialog : public t_action_dialog
	{
	public:
		t_delete_adv_objects_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_delete_adv_objects_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                            t_editor_script_delete_adv_objects const& action);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		t_edit_script_context_info const& m_context;
		std::string                       m_name;
		CComboBox                         m_name_box;
	}; // SIZE(t_delete_adv_objects_dialog, 0xb0)

	t_delete_adv_objects_dialog::t_delete_adv_objects_dialog(CWnd* parent, t_script_context script_context,
	                                                         t_edit_script_context_info const& context)
		: m_context(context)
	{
		create(IDD_SCRIPT_DELETE_ADV_OBJECTS, "script_delete_adv_objects", parent);
	}

	t_delete_adv_objects_dialog::t_delete_adv_objects_dialog(CWnd* parent, t_script_context script_context,
	                                                         t_edit_script_context_info const& context,
	                                                         t_editor_script_delete_adv_objects const& action)
		: m_context(context), m_name(action.get_marker_name())
	{
		create(IDD_SCRIPT_DELETE_ADV_OBJECTS, "script_delete_adv_objects", parent);
	}

	VA(0x0049fbf0, 0x91)
	std::auto_ptr<t_editor_script_action> t_delete_adv_objects_dialog::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(new t_editor_script_delete_adv_objects(m_name));
	}

	VA(0x0049fcb0, 0xaf)
	void t_delete_adv_objects_dialog::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_SCRIPT_DELETION_MARKER_NAME, m_name_box);
		if (pDX->m_bSaveAndValidate)
			get_window_text(m_name_box).swap(m_name);
	}

	VA(0x0049fd60, 0x81)
	BOOL t_delete_adv_objects_dialog::OnInitDialog()
	{
		BOOL result = CDialog::OnInitDialog();
		t_editor_name_set const& names = m_context.get_deletion_marker_names();
		t_editor_name_set::const_iterator end = names.end();

		for (t_editor_name_set::const_iterator i = names.begin(); i != end; ++i)
			insert_item(m_name_box, *i, 0);
		set_window_text(m_name_box, m_name);
		return result;
	}

	class t_trigger_event_dialog : public t_action_dialog
	{
	public:
		t_trigger_event_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_trigger_event_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                       t_editor_script_trigger_event const& action);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		t_edit_script_context_info const& m_context;
		std::string                       m_name;
		CComboBox                         m_name_box;
	}; // SIZE(t_trigger_event_dialog, 0xb0)

	t_trigger_event_dialog::t_trigger_event_dialog(CWnd* parent, t_script_context script_context,
	                                               t_edit_script_context_info const& context)
		: m_context(context)
	{
		create(IDD_SCRIPT_TRIGGER_EVENT, "script_trigger_event", parent);
	}

	t_trigger_event_dialog::t_trigger_event_dialog(CWnd* parent, t_script_context script_context,
	                                               t_edit_script_context_info const& context,
	                                               t_editor_script_trigger_event const& action)
		: m_context(context), m_name(action.get_event_name())
	{
		create(IDD_SCRIPT_TRIGGER_EVENT, "script_trigger_event", parent);
	}

	VA(0x0049feb0, 0x91)
	std::auto_ptr<t_editor_script_action> t_trigger_event_dialog::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(new t_editor_script_trigger_event(m_name));
	}

	VA(0x0049ffa0, 0xaf)
	void t_trigger_event_dialog::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_EVENT_NAME, m_name_box);
		if (pDX->m_bSaveAndValidate)
			get_window_text(m_name_box).swap(m_name);
	}

	VA(0x004a0050, 0x81)
	BOOL t_trigger_event_dialog::OnInitDialog()
	{
		BOOL result = CDialog::OnInitDialog();
		t_editor_name_set const& names = m_context.get_triggerable_event_names();
		t_editor_name_set::const_iterator end = names.end();

		for (t_editor_name_set::const_iterator i = names.begin(); i != end; ++i)
			insert_item(m_name_box, *i, 0);
		set_window_text(m_name_box, m_name);
		return result;
	}

	class t_adjust_population_dialog_base : public t_action_dialog
	{
	protected:
		explicit t_adjust_population_dialog_base(t_edit_script_context_info const& context);
		t_adjust_population_dialog_base(t_edit_script_context_info const& context,
		                                t_editor_script_adjust_population_base const& action);

		void create(CWnd* parent);

		int get_dwelling_number() const
		{
			return m_dwelling_number;
		}
		int get_adjustment() const
		{
			return m_adjustment;
		}

		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		afx_msg void on_kill_focus_adjustment();

		DECLARE_MESSAGE_MAP()

	private:
		t_edit_script_context_info const& m_context;
		int                               m_dwelling_number;
		int                               m_adjustment;
		CComboBox                         m_dwelling_box;
		CEdit                             m_edit;
		CSpinButtonCtrl                   m_spin;
	}; // SIZE(t_adjust_population_dialog_base, 0x120)

	BEGIN_MESSAGE_MAP(t_adjust_population_dialog_base, t_action_dialog)
		ON_EN_KILLFOCUS(IDC_SCRIPT_ADJUSTMENT, on_kill_focus_adjustment)
	END_MESSAGE_MAP()

	t_adjust_population_dialog_base::t_adjust_population_dialog_base(t_edit_script_context_info const& context)
		: m_context(context), m_dwelling_number(0), m_adjustment(1)
	{
	}

	t_adjust_population_dialog_base::t_adjust_population_dialog_base(t_edit_script_context_info const& context,
	                                                                 t_editor_script_adjust_population_base const& action)
		: m_context(context), m_dwelling_number(action.get_dwelling_number()), m_adjustment(action.get_adjustment())
	{
	}

	// Evidence: the name of the template stands at 0x7ea2b4, behind the type information of
	// this class and in front of the next dialog. So an ordinary function of the base names it
	// and not the class template.
	void t_adjust_population_dialog_base::create(CWnd* parent)
	{
		t_action_dialog::create(IDD_SCRIPT_ADJUST_POPULATION, "adjust_population", parent);
	}

	VA(0x004a0170, 0x87)
	void t_adjust_population_dialog_base::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_SCRIPT_DWELLING, m_dwelling_box);
		DDX_Control(pDX, IDC_SCRIPT_ADJUSTMENT, m_edit);
		DDX_Control(pDX, IDC_SCRIPT_ADJUSTMENT_SPIN, m_spin);
		if (pDX->m_bSaveAndValidate)
		{
			m_dwelling_number = m_dwelling_box.GetItemData(m_dwelling_box.GetCurSel());
			m_adjustment = get_window_int(m_edit, 1, t_editor_script_adjust_population_base::k_maximum_adjustment);
		}
	}

	VA(0x004a0200, 0x9a)
	BOOL t_adjust_population_dialog_base::OnInitDialog()
	{
		BOOL result = CDialog::OnInitDialog();
		t_town_type town = m_context.get_town_type();

		for (int i = 0; i < t_editor_script_adjust_population_base::k_dwelling_count; ++i)
		{
			t_town_building dwelling = enum_add(k_building_dwelling_1, i);

			insert_item(m_dwelling_box, get_building_name(town, dwelling), i);
		}
		select_item(m_dwelling_box, m_dwelling_number);
		m_edit.LimitText(t_editor_script_adjust_population_base::k_digit_count);
		m_spin.SetRange(1, t_editor_script_adjust_population_base::k_maximum_adjustment);
		set_window_int(m_edit, m_adjustment);
		return result;
	}

	VA(0x004a02a0, 0x16)
	void t_adjust_population_dialog_base::on_kill_focus_adjustment()
	{
		limit_window_int(m_edit, 1, t_editor_script_adjust_population_base::k_maximum_adjustment);
	}

	template <t_script_action_type t_type>
	class t_adjust_population_dialog : public t_adjust_population_dialog_base
	{
		typedef t_editor_script_adjust_population<t_type> t_action;

	public:
		t_adjust_population_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_adjust_population_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                           t_action const& action);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;
	};

	template <t_script_action_type t_type>
	t_adjust_population_dialog<t_type>::t_adjust_population_dialog(CWnd* parent, t_script_context script_context,
	                                                               t_edit_script_context_info const& context)
		: t_adjust_population_dialog_base(context)
	{
		create(parent);
	}

	template <t_script_action_type t_type>
	t_adjust_population_dialog<t_type>::t_adjust_population_dialog(CWnd* parent, t_script_context script_context,
	                                                               t_edit_script_context_info const& context,
	                                                               t_action const& action)
		: t_adjust_population_dialog_base(context, action)
	{
		create(parent);
	}

	template <t_script_action_type t_type>
	std::auto_ptr<t_editor_script_action> t_adjust_population_dialog<t_type>::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(new t_action(get_dwelling_number(), get_adjustment()));
	}

	class t_build_building_dialog : public t_action_dialog
	{
	public:
		t_build_building_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_build_building_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                        t_editor_script_build_building const& action);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		bool has_building(t_town_type town, t_town_building building) const
		{
			if (town != k_town_none)
				return town_has_building(town, building);
			return random_town_has_building(building);
		}

		t_edit_script_context_info const& m_context;
		t_town_building                   m_building;
		CComboBox                         m_building_box;
	}; // SIZE(t_build_building_dialog, 0xa4)

	t_build_building_dialog::t_build_building_dialog(CWnd* parent, t_script_context script_context,
	                                                 t_edit_script_context_info const& context)
		: m_context(context), m_building(k_building_village_hall)
	{
		t_town_type town = m_context.get_town_type();

		while (!has_building(town, m_building))
			enum_incr(m_building);
		create(IDD_SCRIPT_BUILD_BUILDING, "script_build_building", parent);
	}

	t_build_building_dialog::t_build_building_dialog(CWnd* parent, t_script_context script_context,
	                                                 t_edit_script_context_info const& context,
	                                                 t_editor_script_build_building const& action)
		: m_context(context), m_building(action.get_building())
	{
		create(IDD_SCRIPT_BUILD_BUILDING, "script_build_building", parent);
	}

	VA(0x004a0340, 0x3f)
	std::auto_ptr<t_editor_script_action> t_build_building_dialog::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(new t_editor_script_build_building(m_building));
	}

	VA(0x004a0380, 0x4d)
	void t_build_building_dialog::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_SCRIPT_BUILDING, m_building_box);
		if (pDX->m_bSaveAndValidate)
			m_building = static_cast<t_town_building>(m_building_box.GetItemData(m_building_box.GetCurSel()));
	}

	VA(0x004a03d0, 0x77)
	BOOL t_build_building_dialog::OnInitDialog()
	{
		BOOL result = CDialog::OnInitDialog();
		t_town_type town = m_context.get_town_type();

		for (t_town_building building = k_building_village_hall; building < k_town_building_count; enum_incr(building))
			if (has_building(town, building))
				insert_item(m_building_box, get_building_name(town, building), building);
		select_item(m_building_box, m_building);
		return result;
	}

	class t_combat_target_dialog : public CDialog
	{
	public:
		t_combat_target_dialog(CWnd* parent, t_script_context script_context, t_script_army_target& target);

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		void init_target_box();

		t_script_context       m_script_context;
		t_script_army_target&  m_target;
		CComboBox             m_target_box;
	}; // SIZE(t_combat_target_dialog, 0xa0)

	t_combat_target_dialog::t_combat_target_dialog(CWnd* parent, t_script_context script_context, t_script_army_target& target)
		: m_script_context(script_context), m_target(target)
	{
		if (Create(IDD_SCRIPT_COMBAT_TARGET, parent) == FALSE)
			throw t_action_dialog::t_create_failure();
	}

	VA(0x004a04c0, 0x4f)
	void t_combat_target_dialog::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_SCRIPT_TARGET, m_target_box);
		if (pDX->m_bSaveAndValidate)
			m_target = static_cast<t_script_army_target>(m_target_box.GetItemData(m_target_box.GetCurSel()));
	}

	VA(0x004a0510, 0x17)
	BOOL t_combat_target_dialog::OnInitDialog()
	{
		BOOL result = CDialog::OnInitDialog();

		init_target_box();
		return result;
	}

	VA(0x004a0530, 0xa7)
	void t_combat_target_dialog::init_target_box()
	{
		for (t_script_army_target target = k_script_army_target_this; target < k_script_army_target_count;
		     enum_incr(target))
			if (is_valid(m_script_context, target))
				insert_item(m_target_box, get_target_name(target), target);
		select_item(m_target_box, m_target);
	}

	class t_combat_troops_dialog : public CDialog
	{
	public:
		t_combat_troops_dialog(CWnd* parent, t_edit_script_context_info const& context, t_editor_army_troops& troops);

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		void init_troops_dialog();

		t_edit_script_context_info const& m_context;
		t_editor_army_troops&             m_troops;
		t_owned_ptr<t_army_troops_dialog> m_dialog;
	}; // SIZE(t_combat_troops_dialog, 0x68)

	t_combat_troops_dialog::t_combat_troops_dialog(CWnd* parent, t_edit_script_context_info const& context,
	                                               t_editor_army_troops& troops)
		: m_context(context), m_troops(troops)
	{
		if (Create(IDD_SCRIPT_COMBAT_TROOPS, parent) == FALSE)
			throw t_action_dialog::t_create_failure();
	}

	// Evidence: behind Fail the code goes on to the test of the same stack, so the message
	// stands inside of the search.
	VA(0x004a0660, 0x70)
	void t_combat_troops_dialog::DoDataExchange(CDataExchange* pDX)
	{
		if (pDX->m_bSaveAndValidate)
		{
			if (!m_dialog->UpdateData())
				pDX->Fail();
			for (int i = 0; ; ++i)
			{
				if (i >= t_editor_army_troops::k_stack_count)
				{
					AfxMessageBox(k_script_action_requires_at_least_one_stack_str.c_str(), MB_ICONEXCLAMATION);
					pDX->Fail();
				}
				if (m_troops.get_stack(i) != NULL)
					break;
			}
		}
	}

	VA(0x004a06d0, 0x17)
	BOOL t_combat_troops_dialog::OnInitDialog()
	{
		BOOL result = CDialog::OnInitDialog();

		init_troops_dialog();
		return result;
	}

	VA(0x004a06f0, 0x8a)
	void t_combat_troops_dialog::init_troops_dialog()
	{
		m_dialog.reset(new t_army_troops_dialog(IDD_COMBAT_TROOPS, this, m_troops, m_context, true));
		replace_dlg_item(*this, IDC_PANE, *m_dialog);
	}

	class t_combat_subaction_dialog : public CDialog
	{
	public:
		t_combat_subaction_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                          t_owned_ptr<t_editor_script_action>& victory, t_owned_ptr<t_editor_script_action>& defeat);

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		afx_msg void on_edit_defeat();
		afx_msg void on_edit_victory();

		DECLARE_MESSAGE_MAP()

	private:
		void edit(t_owned_ptr<t_editor_script_action>& action, CEdit& text);
		void init_actions();

		t_dialog_template                     m_dialog_template;
		t_script_context                      m_script_context;
		t_edit_script_context_info const&     m_context;
		t_owned_ptr<t_editor_script_action>&  m_victory;
		t_owned_ptr<t_editor_script_action>&  m_defeat;
		CEdit                                 m_victory_text;
		CEdit                                 m_defeat_text;
	}; // SIZE(t_combat_subaction_dialog, 0xe8)

	BEGIN_MESSAGE_MAP(t_combat_subaction_dialog, CDialog)
		ON_BN_CLICKED(IDC_EDIT_FALSE_SUBACTION, on_edit_defeat)
		ON_BN_CLICKED(IDC_EDIT_TRUE_SUBACTION, on_edit_victory)
	END_MESSAGE_MAP()

	VA(0x004a0790, 0x143)
	t_combat_subaction_dialog::t_combat_subaction_dialog(CWnd* parent, t_script_context script_context,
	                                                     t_edit_script_context_info const& context,
	                                                     t_owned_ptr<t_editor_script_action>& victory,
	                                                     t_owned_ptr<t_editor_script_action>& defeat)
		: m_script_context(script_context), m_context(context), m_victory(victory), m_defeat(defeat)
	{
		create_dialog_template(IDD_SCRIPT_COMBAT_SUBACTIONS, "script_combat_subactions", m_dialog_template);
		if (!CreateIndirect(m_dialog_template.get(), parent))
			throw t_action_dialog::t_create_failure();
	}

	VA(0x004a0970, 0x2e)
	void t_combat_subaction_dialog::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_TRUE_SUBACTION, m_victory_text);
		DDX_Control(pDX, IDC_FALSE_SUBACTION, m_defeat_text);
	}

	VA(0x004a09a0, 0x17)
	BOOL t_combat_subaction_dialog::OnInitDialog()
	{
		BOOL result = CDialog::OnInitDialog();

		init_actions();
		return result;
	}

	VA(0x004a09c0, 0x11)
	void t_combat_subaction_dialog::on_edit_defeat()
	{
		edit(m_defeat, m_defeat_text);
	}

	VA(0x004a09e0, 0xe)
	void t_combat_subaction_dialog::on_edit_victory()
	{
		edit(m_victory, m_victory_text);
	}

	VA(0x004a09f0, 0x13b)
	void t_combat_subaction_dialog::edit(t_owned_ptr<t_editor_script_action>& action, CEdit& text)
	{
		if (edit_script_action(this, m_script_context, m_context, action))
			set_window_text(text, add_carriage_returns(action->get_description(m_context)));
	}

	VA(0x004a0b30, 0x15b)
	void t_combat_subaction_dialog::init_actions()
	{
		set_window_text(m_victory_text, add_carriage_returns(m_victory->get_description(m_context)));
		set_window_text(m_defeat_text, add_carriage_returns(m_defeat->get_description(m_context)));
	}

	class t_combat_dialog : public t_action_dialog
	{
	public:
		t_combat_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_combat_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                t_editor_script_combat const& action);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		afx_msg void on_tab_selected(NMHDR* header, LRESULT* result);

		DECLARE_MESSAGE_MAP()

	private:
		enum t_page
		{
			k_target,
			k_troops,
			k_subactions,
			k_page_count
		};

		void init_pages();
		t_script_context                    m_script_context;
		t_edit_script_context_info const&   m_context;
		t_script_army_target                m_target;
		t_editor_army_troops                m_opponents;
		t_owned_ptr<t_editor_script_action> m_victory;
		t_owned_ptr<t_editor_script_action> m_defeat;
		t_page                              m_page;
		t_owned_ptr<CDialog>                m_pages[k_page_count];
		CTabCtrl                            m_tabs;
	}; // SIZE(t_combat_dialog, 0xdc)

	BEGIN_MESSAGE_MAP(t_combat_dialog, t_action_dialog)
		ON_NOTIFY(TCN_SELCHANGE, IDC_SCRIPT_COMBAT_TABS, on_tab_selected)
	END_MESSAGE_MAP()

	VA(0x004a0ca0, 0x1f1)
	t_combat_dialog::t_combat_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context)
		: m_script_context(script_context), m_context(context), m_target(k_script_army_target_this),
		  m_victory(new t_editor_script_sequence), m_defeat(new t_editor_script_sequence)
	{
		while (!is_valid(m_script_context, m_target))
			enum_incr(m_target);
		create(IDD_SCRIPT_COMBAT, "script_combat", parent);
	}

	VA(0x004a0f70, 0x1ae)
	t_combat_dialog::t_combat_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
	                                 t_editor_script_combat const& action)
		: m_script_context(script_context), m_context(context), m_target(action.get_target()),
		  m_opponents(action.get_opponents()), m_victory(action.get_true_subaction().clone()),
		  m_defeat(action.get_false_subaction().clone())
	{
		create(IDD_SCRIPT_COMBAT, "script_combat", parent);
	}

	VA(0x004a1120, 0xb8)
	std::auto_ptr<t_editor_script_action> t_combat_dialog::get_action() const
	{
		return std::auto_ptr<t_editor_script_action>(
			new t_editor_script_combat(m_target, m_opponents, m_victory->clone(), m_defeat->clone()));
	}

	VA(0x004a11e0, 0x4b)
	void t_combat_dialog::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_SCRIPT_COMBAT_TABS, m_tabs);
		if (pDX->m_bSaveAndValidate)
		{
			for (t_page page = k_target; page < k_page_count; enum_incr(page))
				if (!m_pages[page]->UpdateData())
					pDX->Fail();
		}
	}

	VA(0x004a1230, 0xf4)
	BOOL t_combat_dialog::OnInitDialog()
	{
		static t_external_string const* const k_labels[k_page_count] = {
			&k_script_combat_target_tab_label_str,
			&k_script_combat_troops_tab_label_str,
			&k_script_combat_subaction_tab_label_str
		};
		BOOL result = CDialog::OnInitDialog();

		init_pages();
		for (t_page page = k_target; page < k_page_count; enum_incr(page))
		{
			TCITEM item;

			item.mask = TCIF_TEXT | TCIF_PARAM;
			item.pszText = const_cast<char*>(k_labels[page]->c_str());
			item.lParam = page;
			m_tabs.InsertItem(m_tabs.GetItemCount(), &item);
		}

		m_page = k_target;
		int index = 0;

		for (;; ++index)
		{
			TCITEM tab;

			tab.mask = TCIF_PARAM;
			m_tabs.GetItem(index, &tab);
			if (tab.lParam == m_page)
				break;
		}
		m_tabs.SetCurSel(index);
		m_pages[m_page]->ShowWindow(SW_SHOW);
		return result;
	}

	VA(0x004a1330, 0x25b)
	void t_combat_dialog::init_pages()
	{
		CWnd* place = GetDlgItem(IDC_PANE);
		CRect rect;

		place->GetWindowRect(&rect);
		ScreenToClient(&rect);
		m_pages[k_target].reset(new t_combat_target_dialog(this, m_script_context, m_target));
		m_pages[k_target]->SetWindowPos(place, rect.left, rect.top, rect.Width(), rect.Height(), SWP_HIDEWINDOW);
		m_pages[k_troops].reset(new t_combat_troops_dialog(this, m_context, m_opponents));
		m_pages[k_troops]->SetWindowPos(place, rect.left, rect.top, rect.Width(), rect.Height(), SWP_HIDEWINDOW);
		m_pages[k_subactions].reset(new t_combat_subaction_dialog(this, m_script_context, m_context, m_victory, m_defeat));
		m_pages[k_subactions]->SetWindowPos(place, rect.left, rect.top, rect.Width(), rect.Height(), SWP_HIDEWINDOW);
		place->DestroyWindow();
	}

	VA(0x004a15b0, 0x7b)
	void t_combat_dialog::on_tab_selected(NMHDR* header, LRESULT* result)
	{
		int index = m_tabs.GetCurSel();
		TCITEM tab;

		tab.mask = TCIF_PARAM;
		m_tabs.GetItem(index, &tab);
		t_page page = static_cast<t_page>(tab.lParam);

		if (page != m_page)
		{
			m_pages[page]->ShowWindow(SW_SHOW);
			m_pages[m_page]->ShowWindow(SW_HIDE);
			m_page = page;
		}
	}

	class t_action_dialog_factory
	{
	public:
		virtual std::auto_ptr<t_action_dialog> create(CWnd* parent, t_script_context script_context,
		                                              t_edit_script_context_info const& context) const = 0;
		virtual std::auto_ptr<t_action_dialog> create(CWnd* parent, t_script_context script_context,
		                                              t_edit_script_context_info const& context,
		                                              t_editor_script_action const& action) const = 0;

	protected:
		~t_action_dialog_factory()
		{
		}
	};

	template <t_script_action_type t_type>
	struct t_action_dialog_class;

	template <>
	struct t_action_dialog_class<k_script_build_building>
	{
		typedef t_build_building_dialog t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_change_owner>
	{
		typedef t_change_owner_dialog t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_clear_loss_condition_text>
	{
		typedef t_simple_player_action_dialog<k_script_clear_loss_condition_text> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_clear_loss_message>
	{
		typedef t_simple_player_action_dialog<k_script_clear_loss_message> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_clear_victory_condition_text>
	{
		typedef t_simple_player_action_dialog<k_script_clear_victory_condition_text> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_clear_victory_message>
	{
		typedef t_simple_player_action_dialog<k_script_clear_victory_message> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_combat>
	{
		typedef t_combat_dialog t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_conditional>
	{
		typedef t_conditional_dialog t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_decrease_cur_spell_points>
	{
		typedef t_adjust_cur_spell_points_dialog<k_script_decrease_cur_spell_points> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_decrease_damage>
	{
		typedef t_adjust_hero_attribute_dialog<k_script_decrease_damage> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_decrease_luck>
	{
		typedef t_adjust_luck_or_morale_dialog<k_script_decrease_luck> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_decrease_max_hit_points>
	{
		typedef t_adjust_hero_attribute_dialog<k_script_decrease_max_hit_points> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_decrease_max_spell_points>
	{
		typedef t_adjust_hero_attribute_dialog<k_script_decrease_max_spell_points> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_decrease_morale>
	{
		typedef t_adjust_luck_or_morale_dialog<k_script_decrease_morale> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_decrease_population>
	{
		typedef t_adjust_population_dialog<k_script_decrease_population> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_decrease_speed>
	{
		typedef t_adjust_hero_attribute_dialog<k_script_decrease_speed> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_delete_adv_objects>
	{
		typedef t_delete_adv_objects_dialog t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_disable_std_victory_condition>
	{
		typedef t_simple_player_action_dialog<k_script_disable_std_victory_condition> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_display_text>
	{
		typedef t_display_text_dialog t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_enable_std_victory_condition>
	{
		typedef t_simple_player_action_dialog<k_script_enable_std_victory_condition> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_give_artifacts>
	{
		typedef t_artifact_action_dialog<k_script_give_artifacts> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_give_creatures>
	{
		typedef t_creature_action_dialog<k_script_give_creatures> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_give_materials>
	{
		typedef t_material_action_dialog<k_script_give_materials> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_give_skill>
	{
		typedef t_give_skill_dialog t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_give_spell>
	{
		typedef t_give_spell_dialog t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_increase_cur_movement>
	{
		typedef t_increase_cur_movement_dialog t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_increase_cur_spell_points>
	{
		typedef t_adjust_cur_spell_points_dialog<k_script_increase_cur_spell_points> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_increase_damage>
	{
		typedef t_adjust_hero_attribute_dialog<k_script_increase_damage> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_increase_experience>
	{
		typedef t_increase_experience_dialog t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_increase_experience_level>
	{
		typedef t_increase_experience_level_dialog t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_increase_luck>
	{
		typedef t_adjust_luck_or_morale_dialog<k_script_increase_luck> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_increase_max_hit_points>
	{
		typedef t_adjust_hero_attribute_dialog<k_script_increase_max_hit_points> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_increase_max_spell_points>
	{
		typedef t_adjust_hero_attribute_dialog<k_script_increase_max_spell_points> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_increase_morale>
	{
		typedef t_adjust_luck_or_morale_dialog<k_script_increase_morale> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_increase_population>
	{
		typedef t_adjust_population_dialog<k_script_increase_population> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_increase_skill>
	{
		typedef t_increase_skill_dialog t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_increase_speed>
	{
		typedef t_adjust_hero_attribute_dialog<k_script_increase_speed> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_no_op>
	{
		typedef t_simple_action_dialog<k_script_no_op> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_lose>
	{
		typedef t_simple_player_action_dialog<k_script_lose> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_question>
	{
		typedef t_question_dialog t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_remove_script>
	{
		typedef t_simple_action_dialog<k_script_remove_script> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_remove_this_adv_object>
	{
		typedef t_simple_action_dialog<k_script_remove_this_adv_object> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_sequence>
	{
		typedef t_sequence_dialog t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_set_boolean_variable>
	{
		typedef t_set_variable_dialog<k_script_set_boolean_variable, t_editor_script_boolean_expression> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_set_loss_condition_text>
	{
		typedef t_set_player_message_dialog<k_script_set_loss_condition_text> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_set_loss_message>
	{
		typedef t_set_player_message_dialog<k_script_set_loss_message> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_set_numeric_variable>
	{
		typedef t_set_variable_dialog<k_script_set_numeric_variable, t_editor_script_numeric_expression> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_set_victory_condition_text>
	{
		typedef t_set_player_message_dialog<k_script_set_victory_condition_text> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_set_victory_message>
	{
		typedef t_set_player_message_dialog<k_script_set_victory_message> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_take_artifacts>
	{
		typedef t_artifact_action_dialog<k_script_take_artifacts> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_take_creatures>
	{
		typedef t_creature_action_dialog<k_script_take_creatures> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_take_materials>
	{
		typedef t_material_action_dialog<k_script_take_materials> t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_trigger_event>
	{
		typedef t_trigger_event_dialog t_dialog;
	};

	template <>
	struct t_action_dialog_class<k_script_win>
	{
		typedef t_simple_player_action_dialog<k_script_win> t_dialog;
	};

	template <t_script_action_type t_type>
	class t_action_subtype_dialog_factory : public t_action_dialog_factory
	{
		typedef typename t_action_dialog_class<t_type>::t_dialog t_dialog;
		typedef typename t_editor_script_action_class<t_type>::t_class t_action;

	public:
		virtual std::auto_ptr<t_action_dialog> create(CWnd* parent, t_script_context script_context,
		                                              t_edit_script_context_info const& context) const;
		virtual std::auto_ptr<t_action_dialog> create(CWnd* parent, t_script_context script_context,
		                                              t_edit_script_context_info const& context,
		                                              t_editor_script_action const& action) const;
	};

	template <t_script_action_type t_type>
	std::auto_ptr<t_action_dialog> t_action_subtype_dialog_factory<t_type>::create(CWnd* parent,
	                                                                               t_script_context script_context,
	                                                                               t_edit_script_context_info const& context) const
	{
		return std::auto_ptr<t_action_dialog>(new t_dialog(parent, script_context, context));
	}

	template <t_script_action_type t_type>
	std::auto_ptr<t_action_dialog> t_action_subtype_dialog_factory<t_type>::create(CWnd* parent,
	                                                                               t_script_context script_context,
	                                                                               t_edit_script_context_info const& context,
	                                                                               t_editor_script_action const& action) const
	{
		return std::auto_ptr<t_action_dialog>(
			new t_dialog(parent, script_context, context, static_cast<t_action const&>(action)));
	}

	// The factories are installed from the last type down to the first.
	template <t_script_action_type t_index>
	class t_action_dialog_factories : public t_action_dialog_factories<static_cast<t_script_action_type>(t_index + 1)>
	{
	public:
		t_action_dialog_factories();
	};

	template <t_script_action_type t_index>
	t_action_dialog_factories<t_index>::t_action_dialog_factories()
	{
		static t_action_subtype_dialog_factory<t_index> const factory;

		(*this)[t_index] = &factory;
	}

	template <>
	class t_action_dialog_factories<k_script_action_type_count>
		: public t_static_vector<t_action_dialog_factory const*, k_script_action_type_count>
	{
	};

	// Evidence: with the first factory as the type of the table the destructors lack one level, and
	// 28 functions copy others.
	class t_action_dialog_table : public t_action_dialog_factories<k_script_build_building>
	{
	};

	inline t_action_dialog_factory const& get_dialog_factory(t_script_action_type type)
	{
		static t_action_dialog_table const factories;

		return *factories[type];
	}

	VA(0x004a1630, 0xcd)
	std::auto_ptr<t_action_dialog> create_action_dialog(CWnd* parent, t_script_context script_context,
	                                                    t_edit_script_context_info const& context, t_script_action_type type)
	{
		return get_dialog_factory(type).create(parent, script_context, context);
	}

	VA(0x004a1780, 0xd9)
	std::auto_ptr<t_action_dialog> create_action_dialog(CWnd* parent, t_script_context script_context,
	                                                    t_edit_script_context_info const& context,
	                                                    t_editor_script_action const& action)
	{
		t_script_action_type type = action.get_type();

		return get_dialog_factory(type).create(parent, script_context, context, action);
	}

	class t_action_pane : public t_script_action_pane
	{
	public:
		class t_create_failure : public std::exception
		{
		public:
			virtual char const* what() const;
		};

		t_action_pane(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		              t_editor_script_action const& action, t_action_set const& allowed);
		t_action_pane(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		              t_script_action_type type, t_action_set const& allowed);

		virtual std::auto_ptr<t_editor_script_action> get_action() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

		afx_msg void on_type_changed();

		DECLARE_MESSAGE_MAP()

	private:
		void create(CWnd* parent);
		void replace_dialog(CWnd* previous, std::auto_ptr<t_action_dialog> dialog);

		t_dialog_template                  m_dialog_template;
		t_script_context                   m_script_context;
		t_edit_script_context_info const&  m_context;
		t_editor_script_action const*      m_action;
		t_script_action_type               m_type;
		t_action_set                       m_allowed;
		t_owned_ptr<t_action_dialog>       m_dialog;
		CComboBox                          m_type_box;
	}; // SIZE(t_action_pane, 0xb8)

	char const* t_action_pane::t_create_failure::what() const
	{
		return "";
	}

	BEGIN_MESSAGE_MAP(t_action_pane, CDialog)
		ON_CBN_SELCHANGE(IDC_ACTION_TYPE, on_type_changed)
	END_MESSAGE_MAP()

	VA(0x004a1870, 0x149)
	t_action_pane::t_action_pane(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
	                             t_editor_script_action const& action, t_action_set const& allowed)
		: m_script_context(script_context), m_context(context), m_action(&action), m_type(action.get_type()), m_allowed(allowed)
	{
		create(parent);
	}

	VA(0x004a1a70, 0x13f)
	t_action_pane::t_action_pane(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
	                             t_script_action_type type, t_action_set const& allowed)
		: m_script_context(script_context), m_context(context), m_action(NULL), m_type(type), m_allowed(allowed)
	{
		create(parent);
	}

	VA(0x004a1bb0, 0x21)
	std::auto_ptr<t_editor_script_action> t_action_pane::get_action() const
	{
		return m_dialog->get_action();
	}

	VA(0x004a1be0, 0x36)
	void t_action_pane::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_ACTION_TYPE, m_type_box);
		if (pDX->m_bSaveAndValidate && !m_dialog->UpdateData())
			pDX->Fail();
	}

	VA(0x004a1c20, 0x1a6)
	BOOL t_action_pane::OnInitDialog()
	{
		BOOL result = CDialog::OnInitDialog();
		std::auto_ptr<t_action_dialog> dialog;

		if (m_action)
			dialog = create_action_dialog(this, m_script_context, m_context, *m_action);
		else
			dialog = create_action_dialog(this, m_script_context, m_context, m_type);

		for (t_script_action_type type = k_script_build_building; type < k_script_action_type_count; enum_incr(type))
			if (m_allowed[type] && available(type, m_script_context))
				insert_item(m_type_box, *k_action_names[type], type);
		select_item(m_type_box, m_type);

		CWnd* place = GetDlgItem(IDC_PANE);

		replace_dialog(place, dialog);
		place->DestroyWindow();
		return result;
	}

	// Evidence: the copy of the exception stands at 0x4a1dd0, behind OnInitDialog and not behind
	// the two constructors that contain its throw. So an ordinary function here has it.
	void t_action_pane::create(CWnd* parent)
	{
		create_dialog_template(IDD_SCRIPT_ACTION_PANE, "script_action_pane", m_dialog_template);
		if (!CreateIndirect(m_dialog_template.get(), parent))
			throw t_create_failure();
	}

	VA(0x004a1df0, 0x91)
	void t_action_pane::on_type_changed()
	{
		t_script_action_type type = static_cast<t_script_action_type>(m_type_box.GetItemData(m_type_box.GetCurSel()));

		if (type != m_type)
		{
			replace_dialog(m_dialog.get(), create_action_dialog(this, m_script_context, m_context, type));
			m_type = type;
		}
	}

	VA(0x004a1e90, 0x9b)
	void t_action_pane::replace_dialog(CWnd* previous, std::auto_ptr<t_action_dialog> dialog)
	{
		CRect rect;

		previous->GetWindowRect(&rect);
		ScreenToClient(&rect);
		dialog->SetWindowPos(previous, rect.left, rect.top, rect.Width(), rect.Height(), 0);
		m_dialog = dialog;
	}

	class t_create_action_dialog : public CDialog
	{
	public:
		t_create_action_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                       t_owned_ptr<t_editor_script_action>& action, t_action_set const& allowed);
		t_create_action_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                       t_owned_ptr<t_editor_script_action>& action, t_script_action_type type, t_action_set const& allowed);

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();

	private:
		t_script_context                     m_script_context;
		t_edit_script_context_info const&    m_context;
		t_owned_ptr<t_editor_script_action>& m_action;
		t_script_action_type                 m_type;
		t_action_set const&                  m_allowed;
		t_owned_ptr<t_action_pane>           m_pane;
		t_dialog_template                    m_dialog_template;
	}; // SIZE(t_create_action_dialog, 0x78)

	VA(0x004a1f30, 0x11f)
	t_create_action_dialog::t_create_action_dialog(CWnd* parent, t_script_context script_context,
	                                               t_edit_script_context_info const& context,
	                                               t_owned_ptr<t_editor_script_action>& action, t_action_set const& allowed)
		: m_script_context(script_context), m_context(context), m_action(action), m_allowed(allowed)
	{
		create_dialog_template(IDD_CREATE_SCRIPT_ACTION, "create_script_action", m_dialog_template);
		InitModalIndirect(m_dialog_template.get(), parent);
	}

	VA(0x004a20d0, 0x126)
	t_create_action_dialog::t_create_action_dialog(CWnd* parent, t_script_context script_context,
	                                               t_edit_script_context_info const& context,
	                                               t_owned_ptr<t_editor_script_action>& action, t_script_action_type type,
	                                               t_action_set const& allowed)
		: m_script_context(script_context), m_context(context), m_action(action), m_type(type), m_allowed(allowed)
	{
		create_dialog_template(IDD_CREATE_SCRIPT_ACTION, "create_script_action", m_dialog_template);
		InitModalIndirect(m_dialog_template.get(), parent);
	}

	void t_create_action_dialog::DoDataExchange(CDataExchange* pDX)
	{
		if (pDX->m_bSaveAndValidate && !m_pane->UpdateData())
			pDX->Fail();
	}

	VA(0x004a2200, 0xf0)
	BOOL t_create_action_dialog::OnInitDialog()
	{
		BOOL result = CDialog::OnInitDialog();

		if (m_action.get())
			m_pane.reset(new t_action_pane(this, m_script_context, m_context, *m_action, m_allowed));
		else
			m_pane.reset(new t_action_pane(this, m_script_context, m_context, m_type, m_allowed));
		replace_dlg_item(*this, IDC_PANE, *m_pane);
		return result;
	}

	VA(0x004a22f0, 0x3f)
	void t_create_action_dialog::OnOK()
	{
		if (UpdateData())
		{
			EndDialog(IDOK);
			m_action = m_pane->get_action();
		}
	}

	VA(0x004a2330, 0x158)
	std::auto_ptr<t_editor_script_action> create_script_action(CWnd* parent, t_script_context script_context,
	                                                          t_edit_script_context_info const& context,
	                                                          t_script_action_type type, t_action_set const& allowed)
	{
		t_owned_ptr<t_editor_script_action> action;
		t_create_action_dialog dialog(parent, script_context, context, action, type, allowed);

		if (dialog.DoModal() != IDOK)
			return std::auto_ptr<t_editor_script_action>();
		return std::auto_ptr<t_editor_script_action>(action.release());
	}

	VA(0x004a2490, 0x16f)
	bool edit_script_action(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
	                        t_owned_ptr<t_editor_script_action>& action, t_action_set const& allowed)
	{
		t_owned_ptr<t_editor_script_action> new_action(action->clone());
		t_create_action_dialog dialog(parent, script_context, context, new_action, allowed);

		if (dialog.DoModal() != IDOK || new_action->equals(*action))
			return false;

		action.swap(new_action);
		return true;
	}
}

VA(0x004a2600, 0xed)
std::auto_ptr<t_script_action_pane> create_script_action_pane(CWnd* parent, t_script_context script_context,
                                                              t_edit_script_context_info const& context,
                                                              t_editor_script_action const& action)
{
	return std::auto_ptr<t_script_action_pane>(new t_action_pane(parent, script_context, context, action, all_actions()));
}
