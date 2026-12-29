#include "stdafx.h"

#include "create_script_expression.h"

#include <algorithm>
#include <ctype.h>
#include <limits.h>

#include "campaign_editor_strings.h"
#include "create_editor_artifact.h"
#include "creature_traits.h"
#include "dialog_template_data.h"
#include "edit_script_context_info.h"
#include "editor_script_expression_traits.h"
#include "editor_script_target_names.h"
#include "enum_operators.h"
#include "external_string.h"
#include "material_names.h"
#include "mfc_control_item_insert_failure.h"
#include "owned_ptr.h"
#include "resource.h"
#include "skill_properties.h"
#include "town_properties.h"

// Evidence: the type information gives the hierarchy, including the factories for
// each expression type. The dialog templates and their control IDs identify the
// fields. The member names are inferred.
namespace
{
	// The dialogs live inside the expression pane. Their controls hold the values until
	// the parent asks for an expression, at which time the dialog makes a new copy.
	class t_expression_dialog_base : public CDialog
	{
	public:
		class t_create_failure : public std::exception
		{
		public:
			virtual char const* what() const;
		};

	protected:
		void create(UINT id, char const* table, CWnd* parent);

	private:
		t_dialog_template m_template;
	}; // SIZE(t_expression_dialog_base, 0x60)

	char const* t_expression_dialog_base::t_create_failure::what() const
	{
		return "";
	}

	VA(0x004b5740, 0x104)
	void t_expression_dialog_base::create(UINT id, char const* table, CWnd* parent)
	{
		create_dialog_template(id, table, m_template);
		if (!CreateIndirect(m_template.get(), parent))
			throw t_create_failure();
	}

	template <class t_expression>
	class t_expression_dialog : public t_expression_dialog_base
	{
	public:
		typedef t_expression t_value_type;

		virtual std::auto_ptr<t_expression> get_expression() const = 0;
	};

	// Evidence: LINK kept the default expressions of this object, 0x004b8ce0 and
	// 0x004b9a50, although create_script_action stands in front and calls the same
	// addresses. So the action dialogs have functions of their own with equal code.
	template <class t_expression>
	struct t_expression_traits;

	t_external_string const* const k_numeric_names[k_script_numeric_expression_type_count] = {
		&k_script_numeric_creatures_in_army_str,
		&k_script_numeric_day_str,
		&k_script_numeric_day_of_week_str,
		&k_script_numeric_divided_by_str,
		&k_script_numeric_hero_experience_level_str,
		&k_script_numeric_hero_skill_mastery_str,
		&k_script_numeric_literal_str,
		&k_script_numeric_material_quantity_str,
		&k_script_numeric_minus_str,
		&k_script_numeric_month_str,
		&k_script_numeric_negate_str,
		&k_script_numeric_player_number_str,
		&k_script_numeric_plus_str,
		&k_script_numeric_random_str,
		&k_script_numeric_remainder_str,
		&k_script_numeric_times_str,
		&k_script_numeric_total_creatures_in_army_str,
		&k_script_numeric_total_heroes_in_army_str,
		&k_script_numeric_variable_str,
		&k_script_numeric_week_str,
		&k_script_numeric_week_of_month_str,
	};

	template <>
	struct t_expression_traits<t_editor_script_numeric_expression>
	{
		typedef t_script_numeric_expression_type t_type;

		enum
		{
			k_pane_id = IDD_NUMERIC_EXPRESSION_PANE,
			k_dialog_id = IDD_CREATE_NUMERIC_EXPRESSION,
			k_count = k_script_numeric_expression_type_count
		};

		static t_type default_type()
		{
			return k_script_numeric_literal;
		}
		static std::auto_ptr<t_editor_script_numeric_expression> default_expression()
		{
			return std::auto_ptr<t_editor_script_numeric_expression>(new t_editor_script_numeric_literal(0));
		}
		static char const* pane_name()
		{
			return "script_numeric_expression_pane";
		}
		static char const* dialog_name()
		{
			return "create_script_numeric_expression";
		}
		static t_external_string const& get_name(t_type type)
		{
			return *k_numeric_names[type];
		}
	};

	t_external_string const* const k_boolean_names[k_script_boolean_expression_type_count] = {
		&k_script_boolean_and_str,
		&k_script_boolean_army_has_alignment_str,
		&k_script_boolean_army_has_hero_str,
		&k_script_boolean_can_give_skill_str,
		&k_script_boolean_equals_str,
		&k_script_boolean_false_str,
		&k_script_boolean_greater_than_str,
		&k_script_boolean_greater_than_or_equals_str,
		&k_script_boolean_has_artifact_str,
		&k_script_boolean_hero_is_dead_str,
		&k_script_boolean_hero_is_imprisoned_str,
		&k_script_boolean_less_than_str,
		&k_script_boolean_less_than_or_equals_str,
		&k_script_boolean_not_str,
		&k_script_boolean_or_str,
		&k_script_boolean_player_is_alignment_str,
		&k_script_boolean_player_is_color_str,
		&k_script_boolean_player_is_computer_str,
		&k_script_boolean_player_is_eliminated_str,
		&k_script_boolean_player_is_human_str,
		&k_script_boolean_player_owns_hero_str,
		&k_script_boolean_player_owns_town_str,
		&k_script_boolean_true_str,
		&k_script_boolean_variable_str,
	};

	template <>
	struct t_expression_traits<t_editor_script_boolean_expression>
	{
		typedef t_script_boolean_expression_type t_type;

		enum
		{
			k_pane_id = IDD_BOOLEAN_EXPRESSION_PANE,
			k_dialog_id = IDD_CREATE_BOOLEAN_EXPRESSION,
			k_count = k_script_boolean_expression_type_count
		};

		static t_type default_type()
		{
			return k_script_boolean_false;
		}
		static std::auto_ptr<t_editor_script_boolean_expression> default_expression()
		{
			return std::auto_ptr<t_editor_script_boolean_expression>(
				new t_editor_script_simple_boolean_expression<k_script_boolean_false>);
		}
		static char const* pane_name()
		{
			return "script_boolean_expression_pane";
		}
		static char const* dialog_name()
		{
			return "create_script_boolean_expression";
		}
		static t_external_string const& get_name(t_type type)
		{
			return *k_boolean_names[type];
		}
	};

	class t_variable_name_edit : public CEdit
	{
	protected:
		afx_msg void OnChar(UINT ch, UINT repeat, UINT flags);

		DECLARE_MESSAGE_MAP()
	};

	BEGIN_MESSAGE_MAP(t_variable_name_edit, CEdit)
		ON_WM_CHAR()
	END_MESSAGE_MAP()

	VA(0x004b5880, 0x39)
	void t_variable_name_edit::OnChar(UINT ch, UINT repeat, UINT flags)
	{
		if (isprint(ch) && !is_variable_name_char(static_cast<char>(ch)))
			MessageBeep(-1);
		else
			CEdit::OnChar(ch, repeat, flags);
	}

	// The literal and random number controls take magnitudes through SHRT_MAX.
	// The literal has a separate checkbox for the sign.
	int const k_script_number_digits = 5;

	class t_numeric_literal_dialog : public t_expression_dialog<t_editor_script_numeric_expression>
	{
	public:
		t_numeric_literal_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_numeric_literal_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                         t_editor_script_numeric_literal const& expression);

		virtual std::auto_ptr<t_editor_script_numeric_expression> get_expression() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

		afx_msg void on_kill_focus_literal();

		DECLARE_MESSAGE_MAP()

	private:
		int             m_value;
		CEdit           m_literal;
		CSpinButtonCtrl m_spin;
		CButton         m_negative;
	}; // SIZE(t_numeric_literal_dialog, 0x118)

	BEGIN_MESSAGE_MAP(t_numeric_literal_dialog, CDialog)
		ON_EN_KILLFOCUS(IDC_LITERAL, on_kill_focus_literal)
	END_MESSAGE_MAP()

	t_numeric_literal_dialog::t_numeric_literal_dialog(CWnd* parent, t_script_context script_context,
	                                                   t_edit_script_context_info const& context)
		: m_value(0)
	{
		create(IDD_NUMERIC_LITERAL, "script_numeric_literal", parent);
	}

	t_numeric_literal_dialog::t_numeric_literal_dialog(CWnd* parent, t_script_context script_context,
	                                                   t_edit_script_context_info const& context,
	                                                   t_editor_script_numeric_literal const& expression)
		: m_value(expression.get_value())
	{
		create(IDD_NUMERIC_LITERAL, "script_numeric_literal", parent);
	}

	VA(0x004b5970, 0x3f)
	std::auto_ptr<t_editor_script_numeric_expression> t_numeric_literal_dialog::get_expression() const
	{
		return std::auto_ptr<t_editor_script_numeric_expression>(new t_editor_script_numeric_literal(m_value));
	}

	VA(0x004b59b0, 0x79)
	void t_numeric_literal_dialog::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_LITERAL, m_literal);
		DDX_Control(pDX, IDC_LITERAL_SPIN, m_spin);
		DDX_Control(pDX, IDC_NEGATIVE, m_negative);
		if (pDX->m_bSaveAndValidate)
		{
			bool negative = m_negative.GetCheck() != BST_UNCHECKED;

			m_value = get_window_int(m_literal, 0, SHRT_MAX);
			if (negative)
				m_value = -m_value;
		}
	}

	VA(0x004b5a30, 0x71)
	BOOL t_numeric_literal_dialog::OnInitDialog()
	{
		BOOL result = CDialog::OnInitDialog();
		int  value = m_value < 0 ? -m_value : m_value;

		m_literal.LimitText(k_script_number_digits);
		set_window_int(m_literal, value);
		m_spin.SetRange(0, SHRT_MAX);
		m_negative.SetCheck(m_value < 0 ? BST_CHECKED : BST_UNCHECKED);
		return result;
	}

	VA(0x004b5ab0, 0x10)
	void t_numeric_literal_dialog::on_kill_focus_literal()
	{
		limit_window_int(m_literal, 0, SHRT_MAX);
	}

	template <class t_expression>
	bool edit_expression(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
	                     t_owned_ptr<t_expression>& expression);

	class t_numeric_binary_expression_dialog_base : public t_expression_dialog<t_editor_script_numeric_expression>
	{
	protected:
		afx_msg virtual void on_edit_left() = 0;
		afx_msg virtual void on_edit_right() = 0;

		DECLARE_MESSAGE_MAP()
	};

	BEGIN_MESSAGE_MAP(t_numeric_binary_expression_dialog_base, CDialog)
		ON_BN_CLICKED(IDC_EDIT_LEFT_EXPRESSION, on_edit_left)
		ON_BN_CLICKED(IDC_EDIT_RIGHT_EXPRESSION, on_edit_right)
	END_MESSAGE_MAP()

	class t_numeric_unary_expression_dialog_base : public t_expression_dialog<t_editor_script_numeric_expression>
	{
	protected:
		afx_msg virtual void on_edit_operand() = 0;

		DECLARE_MESSAGE_MAP()
	};

	BEGIN_MESSAGE_MAP(t_numeric_unary_expression_dialog_base, CDialog)
		ON_BN_CLICKED(IDC_EDIT_SUBEXPRESSION, on_edit_operand)
	END_MESSAGE_MAP()

	template <class t_base, class t_operand>
	class t_binary_expression_dialog_base : public t_base
	{
	public:
		t_binary_expression_dialog_base(t_script_context script_context, t_edit_script_context_info const& context);
		t_binary_expression_dialog_base(t_script_context script_context, t_edit_script_context_info const& context,
		                                std::auto_ptr<t_operand> left, std::auto_ptr<t_operand> right);

	protected:
		void create_dialog(CWnd* parent, std::string const& op);

		t_operand const& get_left() const
		{
			return *m_left;
		}
		t_operand const& get_right() const
		{
			return *m_right;
		}

		virtual void DoDataExchange(CDataExchange* pDX);
		virtual void on_edit_left();
		virtual void on_edit_right();

	private:
		void edit_operand(t_owned_ptr<t_operand>& operand, CEdit& text);

		t_script_context                  m_script_context;
		t_edit_script_context_info const& m_context;
		t_owned_ptr<t_operand>            m_left;
		t_owned_ptr<t_operand>            m_right;
		CStatic                           m_operator;
		CEdit                             m_left_text;
		CEdit                             m_right_text;
	}; // SIZE(t_binary_expression_dialog_base, 0x124)

	template <class t_base, class t_operand>
	t_binary_expression_dialog_base<t_base, t_operand>::t_binary_expression_dialog_base(t_script_context script_context,
	                                                                                    t_edit_script_context_info const& context)
		: m_script_context(script_context), m_context(context),
		  m_left(t_expression_traits<t_operand>::default_expression()),
		  m_right(t_expression_traits<t_operand>::default_expression())
	{
	}

	template <class t_base, class t_operand>
	t_binary_expression_dialog_base<t_base, t_operand>::t_binary_expression_dialog_base(t_script_context script_context,
	                                                                                    t_edit_script_context_info const& context,
	                                                                                    std::auto_ptr<t_operand> left,
	                                                                                    std::auto_ptr<t_operand> right)
		: m_script_context(script_context), m_context(context), m_left(left), m_right(right)
	{
	}

	template <class t_base, class t_operand>
	void t_binary_expression_dialog_base<t_base, t_operand>::create_dialog(CWnd* parent, std::string const& op)
	{
		create(IDD_BINARY_EXPRESSION, "binary_expression", parent);
		set_window_text(m_operator, op);
		set_window_text(m_left_text, m_left->get_description());
		set_window_text(m_right_text, m_right->get_description());
	}

	template <class t_base, class t_operand>
	void t_binary_expression_dialog_base<t_base, t_operand>::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_EXPRESSION_OPERATOR, m_operator);
		DDX_Control(pDX, IDC_LEFT_EXPRESSION, m_left_text);
		DDX_Control(pDX, IDC_RIGHT_EXPRESSION, m_right_text);
	}

	template <class t_base, class t_operand>
	void t_binary_expression_dialog_base<t_base, t_operand>::on_edit_left()
	{
		edit_operand(m_left, m_left_text);
	}

	template <class t_base, class t_operand>
	void t_binary_expression_dialog_base<t_base, t_operand>::on_edit_right()
	{
		edit_operand(m_right, m_right_text);
	}

	template <class t_base, class t_operand>
	void t_binary_expression_dialog_base<t_base, t_operand>::edit_operand(t_owned_ptr<t_operand>& operand, CEdit& text)
	{
		if (edit_expression(this, m_script_context, m_context, operand))
			set_window_text(text, operand->get_description());
	}

	template <class t_base, class t_operand>
	class t_unary_expression_dialog_base : public t_base
	{
	public:
		t_unary_expression_dialog_base(t_script_context script_context, t_edit_script_context_info const& context);
		t_unary_expression_dialog_base(t_script_context script_context, t_edit_script_context_info const& context,
		                               std::auto_ptr<t_operand> operand);

	protected:
		void create_dialog(CWnd* parent, std::string const& op);
		t_operand const& get_operand() const
		{
			return *m_operand;
		}

		virtual void DoDataExchange(CDataExchange* pDX);
		virtual void on_edit_operand();

	private:
		t_script_context                  m_script_context;
		t_edit_script_context_info const& m_context;
		t_owned_ptr<t_operand>            m_operand;
		CStatic                           m_operator;
		CEdit                             m_operand_text;
	}; // SIZE(t_unary_expression_dialog_base, 0xe4)

	template <class t_base, class t_operand>
	t_unary_expression_dialog_base<t_base, t_operand>::t_unary_expression_dialog_base(t_script_context script_context,
	                                                                                  t_edit_script_context_info const& context)
		: m_script_context(script_context), m_context(context),
		  m_operand(t_expression_traits<t_operand>::default_expression())
	{
	}

	template <class t_base, class t_operand>
	t_unary_expression_dialog_base<t_base, t_operand>::t_unary_expression_dialog_base(t_script_context script_context,
	                                                                                  t_edit_script_context_info const& context,
	                                                                                  std::auto_ptr<t_operand> operand)
		: m_script_context(script_context), m_context(context), m_operand(operand)
	{
	}

	template <class t_base, class t_operand>
	void t_unary_expression_dialog_base<t_base, t_operand>::create_dialog(CWnd* parent, std::string const& op)
	{
		create(IDD_UNARY_EXPRESSION, "", parent);
		set_window_text(m_operator, op);
		set_window_text(m_operand_text, m_operand->get_description());
	}

	template <class t_base, class t_operand>
	void t_unary_expression_dialog_base<t_base, t_operand>::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_EXPRESSION_OPERATOR, m_operator);
		DDX_Control(pDX, IDC_SUBEXPRESSION, m_operand_text);
	}

	template <class t_base, class t_operand>
	void t_unary_expression_dialog_base<t_base, t_operand>::on_edit_operand()
	{
		if (edit_expression(this, m_script_context, m_context, m_operand))
			set_window_text(m_operand_text, m_operand->get_description());
	}

	template <t_script_numeric_expression_type t_type>
	class t_binary_arithmetic_expression_dialog :
		public t_binary_expression_dialog_base<t_numeric_binary_expression_dialog_base, t_editor_script_numeric_expression>
	{
		typedef t_binary_expression_dialog_base<t_numeric_binary_expression_dialog_base, t_editor_script_numeric_expression> t_base;
		typedef typename t_editor_script_numeric_expression_class<t_type>::t_class t_subtype;

	public:
		t_binary_arithmetic_expression_dialog(CWnd* parent, t_script_context script_context,
		                                      t_edit_script_context_info const& context);
		t_binary_arithmetic_expression_dialog(CWnd* parent, t_script_context script_context,
		                                      t_edit_script_context_info const& context, t_subtype const& expression);

		virtual std::auto_ptr<t_editor_script_numeric_expression> get_expression() const;
	};

	template <t_script_numeric_expression_type t_type>
	t_binary_arithmetic_expression_dialog<t_type>::t_binary_arithmetic_expression_dialog(CWnd* parent,
	                                                                                     t_script_context script_context,
	                                                                                     t_edit_script_context_info const& context)
		: t_base(script_context, context)
	{
		create_dialog(parent, *k_numeric_names[t_type]);
	}

	template <t_script_numeric_expression_type t_type>
	t_binary_arithmetic_expression_dialog<t_type>::t_binary_arithmetic_expression_dialog(CWnd* parent,
	                                                                                     t_script_context script_context,
	                                                                                     t_edit_script_context_info const& context,
	                                                                                     t_subtype const& expression)
		: t_base(script_context, context,
		         expression.get_left_subexpression().clone(),
		         expression.get_right_subexpression().clone())
	{
		create_dialog(parent, *k_numeric_names[t_type]);
	}

	template <t_script_numeric_expression_type t_type>
	std::auto_ptr<t_editor_script_numeric_expression> t_binary_arithmetic_expression_dialog<t_type>::get_expression() const
	{
		return std::auto_ptr<t_editor_script_numeric_expression>(new t_subtype(get_left().clone(), get_right().clone()));
	}

	template <t_script_numeric_expression_type t_type>
	class t_unary_arithmetic_expression_dialog :
		public t_unary_expression_dialog_base<t_numeric_unary_expression_dialog_base, t_editor_script_numeric_expression>
	{
		typedef t_unary_expression_dialog_base<t_numeric_unary_expression_dialog_base, t_editor_script_numeric_expression> t_base;
		typedef t_editor_script_unary_arithmetic_expression<t_type> t_subtype;

	public:
		t_unary_arithmetic_expression_dialog(CWnd* parent, t_script_context script_context,
		                                     t_edit_script_context_info const& context);
		t_unary_arithmetic_expression_dialog(CWnd* parent, t_script_context script_context,
		                                     t_edit_script_context_info const& context, t_subtype const& expression);

		virtual std::auto_ptr<t_editor_script_numeric_expression> get_expression() const;
	};

	template <t_script_numeric_expression_type t_type>
	t_unary_arithmetic_expression_dialog<t_type>::t_unary_arithmetic_expression_dialog(CWnd* parent,
	                                                                                   t_script_context script_context,
	                                                                                   t_edit_script_context_info const& context)
		: t_base(script_context, context)
	{
		create_dialog(parent, *k_numeric_names[t_type]);
	}

	template <t_script_numeric_expression_type t_type>
	t_unary_arithmetic_expression_dialog<t_type>::t_unary_arithmetic_expression_dialog(CWnd* parent,
	                                                                                   t_script_context script_context,
	                                                                                   t_edit_script_context_info const& context,
	                                                                                   t_subtype const& expression)
		: t_base(script_context, context,
		         expression.get_subexpression().clone())
	{
		create_dialog(parent, *k_numeric_names[t_type]);
	}

	template <t_script_numeric_expression_type t_type>
	std::auto_ptr<t_editor_script_numeric_expression> t_unary_arithmetic_expression_dialog<t_type>::get_expression() const
	{
		return std::auto_ptr<t_editor_script_numeric_expression>(new t_subtype(get_operand().clone()));
	}

	class t_random_number_dialog : public t_expression_dialog<t_editor_script_numeric_expression>
	{
	public:
		t_random_number_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_random_number_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                       t_editor_script_random_number const& expression);

		virtual std::auto_ptr<t_editor_script_numeric_expression> get_expression() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

		afx_msg void on_kill_focus_min();
		afx_msg void on_kill_focus_max();

		DECLARE_MESSAGE_MAP()

	private:
		int             m_min;
		int             m_max;
		CEdit           m_min_edit;
		CSpinButtonCtrl m_min_spin;
		CEdit           m_max_edit;
		CSpinButtonCtrl m_max_spin;
	}; // SIZE(t_random_number_dialog, 0x158)

	BEGIN_MESSAGE_MAP(t_random_number_dialog, CDialog)
		ON_EN_KILLFOCUS(IDC_RANDOM_MIN, on_kill_focus_min)
		ON_EN_KILLFOCUS(IDC_RANDOM_MAX, on_kill_focus_max)
	END_MESSAGE_MAP()

	VA(0x004b5af0, 0x16d)
	t_random_number_dialog::t_random_number_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context)
		: m_min(0), m_max(0)
	{
		create(IDD_RANDOM_NUMBER, "script_random_number", parent);
	}

	VA(0x004b5d10, 0x17d)
	t_random_number_dialog::t_random_number_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
	                                               t_editor_script_random_number const& expression)
		: m_min(expression.get_min_value()), m_max(expression.get_max_value())
	{
		create(IDD_RANDOM_NUMBER, "script_random_number", parent);
	}

	VA(0x004b5e90, 0x45)
	std::auto_ptr<t_editor_script_numeric_expression> t_random_number_dialog::get_expression() const
	{
		return std::auto_ptr<t_editor_script_numeric_expression>(new t_editor_script_random_number(m_min, m_max));
	}

	VA(0x004b5ee0, 0x8f)
	void t_random_number_dialog::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_RANDOM_MIN, m_min_edit);
		DDX_Control(pDX, IDC_RANDOM_MIN_SPIN, m_min_spin);
		DDX_Control(pDX, IDC_RANDOM_MAX, m_max_edit);
		DDX_Control(pDX, IDC_RANDOM_MAX_SPIN, m_max_spin);
		if (pDX->m_bSaveAndValidate)
		{
			m_min = get_window_int(m_min_edit, 0, SHRT_MAX);
			m_max = get_window_int(m_max_edit, 0, SHRT_MAX);
			if (m_max < m_min)
				std::swap(m_min, m_max);
		}
	}

	VA(0x004b5f70, 0x7f)
	BOOL t_random_number_dialog::OnInitDialog()
	{
		BOOL result = CDialog::OnInitDialog();

		m_min_edit.LimitText(k_script_number_digits);
		m_min_spin.SetRange(0, SHRT_MAX);
		set_window_int(m_min_edit, m_min);
		m_max_edit.LimitText(k_script_number_digits);
		m_max_spin.SetRange(0, SHRT_MAX);
		set_window_int(m_max_edit, m_max);
		return result;
	}

	VA(0x004b5ff0, 0x10)
	void t_random_number_dialog::on_kill_focus_min()
	{
		limit_window_int(m_min_edit, 0, SHRT_MAX);
	}

	VA(0x004b6000, 0x13)
	void t_random_number_dialog::on_kill_focus_max()
	{
		limit_window_int(m_max_edit, 0, SHRT_MAX);
	}

	// A new expression starts with the first target offered in this context.
	// An existing expression supplies its own target.
	template <class t_expression, class t_target>
	class t_targeted_expression_dialog : public t_expression_dialog<t_expression>
	{
	protected:
		explicit t_targeted_expression_dialog(t_script_context script_context);
		t_targeted_expression_dialog(t_script_context script_context, t_target target);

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
	}; // SIZE(t_targeted_expression_dialog, 0xa4)

	template <class t_expression, class t_target>
	t_targeted_expression_dialog<t_expression, t_target>::t_targeted_expression_dialog(t_script_context script_context)
		: m_script_context(script_context), m_target(static_cast<t_target>(0))
	{
		while (!is_valid(m_script_context, get_target()))
			enum_incr(m_target);
	}

	template <class t_expression, class t_target>
	t_targeted_expression_dialog<t_expression, t_target>::t_targeted_expression_dialog(t_script_context script_context,
	                                                                                   t_target target)
		: m_script_context(script_context), m_target(target)
	{
	}

	template <class t_expression, class t_target>
	void t_targeted_expression_dialog<t_expression, t_target>::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_SCRIPT_TARGET, m_target_box);
		if (pDX->m_bSaveAndValidate)
			m_target = static_cast<t_target>(m_target_box.GetItemData(m_target_box.GetCurSel()));
	}

	template <class t_expression, class t_target>
	BOOL t_targeted_expression_dialog<t_expression, t_target>::OnInitDialog()
	{
		BOOL result = CDialog::OnInitDialog();

		init_target_box();
		return result;
	}

	template <class t_expression, class t_target>
	void t_targeted_expression_dialog<t_expression, t_target>::init_target_box()
	{
		for (t_target target = static_cast<t_target>(0);
		     target < t_script_target_count<t_target>::k_count; enum_incr(target))
			if (is_valid(m_script_context, target))
				insert_item(m_target_box, get_target_name(target), target);
		select_item(m_target_box, m_target);
	}

	class t_creatures_in_army_dialog :
		public t_targeted_expression_dialog<t_editor_script_numeric_expression, t_script_army_target>
	{
		typedef t_targeted_expression_dialog<t_editor_script_numeric_expression, t_script_army_target> t_base;

	public:
		t_creatures_in_army_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_creatures_in_army_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                           t_editor_script_creatures_in_army const& expression);

		virtual std::auto_ptr<t_editor_script_numeric_expression> get_expression() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		void init_creature_box();

		t_creature_type  m_creature_type;
		CComboBox        m_creature_box;
	}; // SIZE(t_creatures_in_army_dialog, 0xe4)

	t_creatures_in_army_dialog::t_creatures_in_army_dialog(CWnd* parent, t_script_context script_context,
	                                                       t_edit_script_context_info const& context)
		: t_base(script_context), m_creature_type(k_creature_air_elemental)
	{
		create(IDD_CREATURES_IN_ARMY, "script_creatures_in_army", parent);
	}

	t_creatures_in_army_dialog::t_creatures_in_army_dialog(CWnd* parent, t_script_context script_context,
	                                                       t_edit_script_context_info const& context,
	                                                       t_editor_script_creatures_in_army const& expression)
		: t_base(script_context, expression.get_target()), m_creature_type(expression.get_creature_type())
	{
		create(IDD_CREATURES_IN_ARMY, "script_creatures_in_army", parent);
	}

	VA(0x004b6130, 0x48)
	std::auto_ptr<t_editor_script_numeric_expression> t_creatures_in_army_dialog::get_expression() const
	{
		return std::auto_ptr<t_editor_script_numeric_expression>(
			new t_editor_script_creatures_in_army(get_target(), m_creature_type));
	}

	VA(0x004b6180, 0x90)
	void t_creatures_in_army_dialog::DoDataExchange(CDataExchange* pDX)
	{
		t_base::DoDataExchange(pDX);
		DDX_Control(pDX, IDC_CREATURE_TYPE, m_creature_box);
		if (pDX->m_bSaveAndValidate)
			m_creature_type = static_cast<t_creature_type>(m_creature_box.GetItemData(m_creature_box.GetCurSel()));
	}

	VA(0x004b6210, 0x1e)
	BOOL t_creatures_in_army_dialog::OnInitDialog()
	{
		BOOL result = t_base::OnInitDialog();

		init_creature_box();
		return result;
	}

	VA(0x004b6230, 0xa8)
	void t_creatures_in_army_dialog::init_creature_box()
	{
		for (t_creature_type type = k_creature_air_elemental; type < k_creature_count; enum_incr(type))
			insert_item(m_creature_box, get_creature_name(type, 1, false, false), type);
		select_item(m_creature_box, m_creature_type);
	}

	class t_hero_skill_mastery_dialog :
		public t_targeted_expression_dialog<t_editor_script_numeric_expression, t_script_hero_target>
	{
		typedef t_targeted_expression_dialog<t_editor_script_numeric_expression, t_script_hero_target> t_base;

	public:
		t_hero_skill_mastery_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_hero_skill_mastery_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                            t_editor_script_hero_skill_mastery const& expression);

		virtual std::auto_ptr<t_editor_script_numeric_expression> get_expression() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		void init_skill_box();

		t_skill_type     m_skill_type;
		CComboBox        m_skill_box;
	}; // SIZE(t_hero_skill_mastery_dialog, 0xe4)

	t_hero_skill_mastery_dialog::t_hero_skill_mastery_dialog(CWnd* parent, t_script_context script_context,
	                                                         t_edit_script_context_info const& context)
		: t_base(script_context), m_skill_type(k_skill_tactics)
	{
		create(IDD_HERO_SKILL_MASTERY, "script_hero_skill_mastery", parent);
	}

	t_hero_skill_mastery_dialog::t_hero_skill_mastery_dialog(CWnd* parent, t_script_context script_context,
	                                                         t_edit_script_context_info const& context,
	                                                         t_editor_script_hero_skill_mastery const& expression)
		: t_base(script_context, expression.get_target()), m_skill_type(expression.get_skill_type())
	{
		create(IDD_HERO_SKILL_MASTERY, "script_hero_skill_mastery", parent);
	}

	VA(0x004b63d0, 0x48)
	std::auto_ptr<t_editor_script_numeric_expression> t_hero_skill_mastery_dialog::get_expression() const
	{
		return std::auto_ptr<t_editor_script_numeric_expression>(
			new t_editor_script_hero_skill_mastery(get_target(), m_skill_type));
	}

	VA(0x004b6420, 0x90)
	void t_hero_skill_mastery_dialog::DoDataExchange(CDataExchange* pDX)
	{
		t_base::DoDataExchange(pDX);
		DDX_Control(pDX, IDC_SCRIPT_SKILL, m_skill_box);
		if (pDX->m_bSaveAndValidate)
			m_skill_type = static_cast<t_skill_type>(m_skill_box.GetItemData(m_skill_box.GetCurSel()));
	}

	VA(0x004b64b0, 0x1e)
	BOOL t_hero_skill_mastery_dialog::OnInitDialog()
	{
		BOOL result = t_base::OnInitDialog();

		init_skill_box();
		return result;
	}

	VA(0x004b64d0, 0xa4)
	void t_hero_skill_mastery_dialog::init_skill_box()
	{
		for (t_skill_type i = k_skill_tactics; i < k_skill_type_count; enum_incr(i))
			insert_item(m_skill_box, get_name(i), i);
		select_item(m_skill_box, m_skill_type);
	}

	class t_material_quantity_dialog :
		public t_targeted_expression_dialog<t_editor_script_numeric_expression, t_script_player_target>
	{
		typedef t_targeted_expression_dialog<t_editor_script_numeric_expression, t_script_player_target> t_base;

	public:
		t_material_quantity_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_material_quantity_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                           t_editor_script_material_quantity const& expression);

		virtual std::auto_ptr<t_editor_script_numeric_expression> get_expression() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		void init_material_box();

		t_material       m_material;
		CComboBox        m_material_box;
	}; // SIZE(t_material_quantity_dialog, 0xe4)

	t_material_quantity_dialog::t_material_quantity_dialog(CWnd* parent, t_script_context script_context,
	                                                       t_edit_script_context_info const& context)
		: t_base(script_context), m_material(k_gold)
	{
		create(IDD_MATERIAL_QUANTITY, "script_material_quantity", parent);
	}

	t_material_quantity_dialog::t_material_quantity_dialog(CWnd* parent, t_script_context script_context,
	                                                       t_edit_script_context_info const& context,
	                                                       t_editor_script_material_quantity const& expression)
		: t_base(script_context, expression.get_target()), m_material(expression.get_material())
	{
		create(IDD_MATERIAL_QUANTITY, "script_material_quantity", parent);
	}

	VA(0x004b6670, 0x48)
	std::auto_ptr<t_editor_script_numeric_expression> t_material_quantity_dialog::get_expression() const
	{
		return std::auto_ptr<t_editor_script_numeric_expression>(
			new t_editor_script_material_quantity(get_target(), m_material));
	}

	VA(0x004b66c0, 0x90)
	void t_material_quantity_dialog::DoDataExchange(CDataExchange* pDX)
	{
		t_base::DoDataExchange(pDX);
		DDX_Control(pDX, IDC_SCRIPT_MATERIAL, m_material_box);
		if (pDX->m_bSaveAndValidate)
			m_material = static_cast<t_material>(m_material_box.GetItemData(m_material_box.GetCurSel()));
	}

	VA(0x004b6750, 0x47)
	BOOL t_material_quantity_dialog::OnInitDialog()
	{
		BOOL result = t_base::OnInitDialog();

		init_material_box();
		return result;
	}

	void t_material_quantity_dialog::init_material_box()
	{
		for (t_material material = k_gold; material < k_material_count; enum_incr(material))
			insert_item(m_material_box, get_material_name(material), material);
		select_item(m_material_box, m_material);
	}

	// An expression without operands has nothing to edit.
	//
	// Evidence: the type information names this class as the base of the seven simple
	// dialogs. They set their own table before the window is created, so a constructor
	// of the base cannot create it. The function is a choice.
	template <class t_expression>
	class t_simple_expression_dialog_base : public t_expression_dialog<t_expression>
	{
	protected:
		void create(CWnd* parent);
	};

	template <class t_expression>
	void t_simple_expression_dialog_base<t_expression>::create(CWnd* parent)
	{
		t_expression_dialog_base::create(IDD_SIMPLE_EXPRESSION, "", parent);
	}

	template <t_script_numeric_expression_type t_type>
	class t_simple_numeric_expression_dialog : public t_simple_expression_dialog_base<t_editor_script_numeric_expression>
	{
		typedef t_editor_script_simple_numeric_expression<t_type> t_subtype;

	public:
		t_simple_numeric_expression_dialog(CWnd* parent, t_script_context script_context,
		                                   t_edit_script_context_info const& context);
		t_simple_numeric_expression_dialog(CWnd* parent, t_script_context script_context,
		                                   t_edit_script_context_info const& context, t_subtype const& expression);

		virtual std::auto_ptr<t_editor_script_numeric_expression> get_expression() const;
	};

	template <t_script_numeric_expression_type t_type>
	t_simple_numeric_expression_dialog<t_type>::t_simple_numeric_expression_dialog(CWnd* parent,
	                                                                               t_script_context script_context,
	                                                                               t_edit_script_context_info const& context)
	{
		create(parent);
	}

	template <t_script_numeric_expression_type t_type>
	t_simple_numeric_expression_dialog<t_type>::t_simple_numeric_expression_dialog(CWnd* parent,
	                                                                               t_script_context script_context,
	                                                                               t_edit_script_context_info const& context,
	                                                                               t_subtype const& expression)
	{
		create(parent);
	}

	template <t_script_numeric_expression_type t_type>
	std::auto_ptr<t_editor_script_numeric_expression> t_simple_numeric_expression_dialog<t_type>::get_expression() const
	{
		return std::auto_ptr<t_editor_script_numeric_expression>(new t_subtype());
	}

	template <t_script_numeric_expression_type t_type, class t_target>
	class t_simple_targeted_numeric_expression_dialog :
		public t_targeted_expression_dialog<t_editor_script_numeric_expression, t_target>
	{
		typedef t_targeted_expression_dialog<t_editor_script_numeric_expression, t_target> t_base;

		typedef t_editor_script_targeted_numeric_expression<t_type, t_target> t_subtype;

	public:
		t_simple_targeted_numeric_expression_dialog(CWnd* parent, t_script_context script_context,
		                                            t_edit_script_context_info const& context);
		t_simple_targeted_numeric_expression_dialog(CWnd* parent, t_script_context script_context,
		                                            t_edit_script_context_info const& context, t_subtype const& expression);

		virtual std::auto_ptr<t_editor_script_numeric_expression> get_expression() const;
	};

	template <t_script_numeric_expression_type t_type, class t_target>
	t_simple_targeted_numeric_expression_dialog<t_type, t_target>::t_simple_targeted_numeric_expression_dialog(CWnd* parent,
	                                                                                                           t_script_context script_context,
	                                                                                                           t_edit_script_context_info const& context)
		: t_base(script_context)
	{
		create(IDD_SIMPLE_TARGETED_EXPRESSION, "script_simple_targeted_expression", parent);
	}

	template <t_script_numeric_expression_type t_type, class t_target>
	t_simple_targeted_numeric_expression_dialog<t_type, t_target>::t_simple_targeted_numeric_expression_dialog(CWnd* parent,
	                                                                                                           t_script_context script_context,
	                                                                                                           t_edit_script_context_info const& context,
	                                                                                                           t_subtype const& expression)
		: t_base(script_context, expression.get_target())
	{
		create(IDD_SIMPLE_TARGETED_EXPRESSION, "script_simple_targeted_expression", parent);
	}

	template <t_script_numeric_expression_type t_type, class t_target>
	std::auto_ptr<t_editor_script_numeric_expression> t_simple_targeted_numeric_expression_dialog<t_type, t_target>::get_expression() const
	{
		return std::auto_ptr<t_editor_script_numeric_expression>(new t_subtype(get_target()));
	}

	// Give a name typed into the combo box to the other dialogs as soon as the
	// map maker moves the focus away, even before the expression is finished.
	template <class t_base, class t_variable>
	class t_variable_dialog : public t_base
	{
		typedef typename t_base::t_value_type t_expression;
		typedef t_editor_script_expression_traits<t_expression> t_traits;

	public:
		t_variable_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_variable_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                  t_variable const& expression);

		virtual std::auto_ptr<t_expression> get_expression() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);
		virtual BOOL OnInitDialog();

	private:
		void add_name(std::string const& name);
		void on_kill_focus_name();

		t_edit_script_context_info const& m_context;
		std::string                       m_name;
		CComboBox                         m_name_box;
		t_variable_name_edit              m_name_edit;
	}; // SIZE(t_variable_dialog, 0xec)

	template <class t_base, class t_variable>
	t_variable_dialog<t_base, t_variable>::t_variable_dialog(CWnd* parent, t_script_context script_context,
	                                                         t_edit_script_context_info const& context)
		: m_context(context)
	{
		create(IDD_SCRIPT_VARIABLE, "script_variable", parent);
	}

	template <class t_base, class t_variable>
	t_variable_dialog<t_base, t_variable>::t_variable_dialog(CWnd* parent, t_script_context script_context,
	                                                         t_edit_script_context_info const& context,
	                                                         t_variable const& expression)
		: m_context(context), m_name(expression.get_name())
	{
		create(IDD_SCRIPT_VARIABLE, "script_variable", parent);
	}

	template <class t_base, class t_variable>
	std::auto_ptr<t_variable_dialog<t_base, t_variable>::t_expression> t_variable_dialog<t_base, t_variable>::get_expression() const
	{
		return std::auto_ptr<t_expression>(new t_variable(m_name));
	}

	template <class t_base, class t_variable>
	void t_variable_dialog<t_base, t_variable>::DoDataExchange(CDataExchange* pDX)
	{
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
		else
			DDX_Control(pDX, IDC_VARIABLE_NAME, m_name_box);
	}

	template <class t_base, class t_variable>
	BOOL t_variable_dialog<t_base, t_variable>::OnCommand(WPARAM wParam, LPARAM lParam)
	{
		if (t_base::OnCommand(wParam, lParam))
			return TRUE;
		if (lParam && LOWORD(wParam) == IDC_VARIABLE_NAME && HIWORD(wParam) == CBN_KILLFOCUS)
		{
			on_kill_focus_name();
			return TRUE;
		}
		return FALSE;
	}

	template <class t_base, class t_variable>
	BOOL t_variable_dialog<t_base, t_variable>::OnInitDialog()
	{
		BOOL result = t_base::OnInitDialog();

		m_name_edit.SubclassWindow(m_name_box.GetWindow(GW_CHILD)->m_hWnd);

		t_editor_name_set const& names = t_traits::get_names(m_context);
		t_editor_name_set::const_iterator end = names.end();

		for (t_editor_name_set::const_iterator i = names.begin(); i != end; ++i)
			insert_item(m_name_box, *i, 0);
		set_window_text(m_name_box, m_name);
		return result;
	}

	template <class t_base, class t_variable>
	void t_variable_dialog<t_base, t_variable>::add_name(std::string const& name)
	{
		t_editor_name_set const& names = t_traits::get_names(m_context);

		if (names.find(name) == names.end())
		{
			t_traits::add_name(m_context, name);
			insert_item(m_name_box, name, 0);
		}
	}

	template <class t_base, class t_variable>
	void t_variable_dialog<t_base, t_variable>::on_kill_focus_name()
	{
		std::string name;

		get_window_text(m_name_box).swap(name);
		if (is_valid_variable_name(name))
			add_name(name);
	}

	// Each factory creates the dialog with its defaults or with an existing expression.
	template <class t_expression>
	class t_expression_dialog_factory
	{
	public:
		virtual std::auto_ptr<t_expression_dialog<t_expression> > create(
			CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context) const = 0;
		virtual std::auto_ptr<t_expression_dialog<t_expression> > create(
			CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
			t_expression const& expression) const = 0;

	protected:
		~t_expression_dialog_factory()
		{
		}
	};

	// Evidence: `create` stands beside the factories' constructors, for each type in turn, and
	// not behind all of them (0x4b88b0 to 0x4c07f0), so its bodies are in the class. And the
	// factories of both kinds for one type stand together, so each kind is one class
	// template, whose arguments come from a table.
	template <class t_expression, class t_subtype, class t_dialog>
	class t_expression_subtype_dialog_factory : public t_expression_dialog_factory<t_expression>
	{
	public:
		virtual std::auto_ptr<t_expression_dialog<t_expression> > create(
			CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context) const
		{
			return std::auto_ptr<t_expression_dialog<t_expression> >(new t_dialog(parent, script_context, context));
		}
		virtual std::auto_ptr<t_expression_dialog<t_expression> > create(
			CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
			t_expression const& expression) const
		{
			return std::auto_ptr<t_expression_dialog<t_expression> >(
				new t_dialog(parent, script_context, context, static_cast<t_subtype const&>(expression)));
		}
	};

	template <t_script_numeric_expression_type t_type>
	struct t_numeric_expression_dialog_class
	{
		typedef t_simple_numeric_expression_dialog<t_type> t_dialog;
	};

	template <>
	struct t_numeric_expression_dialog_class<k_script_numeric_creatures_in_army>
	{
		typedef t_creatures_in_army_dialog t_dialog;
	};

	template <>
	struct t_numeric_expression_dialog_class<k_script_numeric_divided_by>
	{
		typedef t_binary_arithmetic_expression_dialog<k_script_numeric_divided_by> t_dialog;
	};

	template <>
	struct t_numeric_expression_dialog_class<k_script_numeric_hero_experience_level>
	{
		typedef t_simple_targeted_numeric_expression_dialog<k_script_numeric_hero_experience_level, t_script_hero_target> t_dialog;
	};

	template <>
	struct t_numeric_expression_dialog_class<k_script_numeric_hero_skill_mastery>
	{
		typedef t_hero_skill_mastery_dialog t_dialog;
	};

	template <>
	struct t_numeric_expression_dialog_class<k_script_numeric_literal>
	{
		typedef t_numeric_literal_dialog t_dialog;
	};

	template <>
	struct t_numeric_expression_dialog_class<k_script_numeric_material_quantity>
	{
		typedef t_material_quantity_dialog t_dialog;
	};

	template <>
	struct t_numeric_expression_dialog_class<k_script_numeric_minus>
	{
		typedef t_binary_arithmetic_expression_dialog<k_script_numeric_minus> t_dialog;
	};

	template <>
	struct t_numeric_expression_dialog_class<k_script_numeric_negate>
	{
		typedef t_unary_arithmetic_expression_dialog<k_script_numeric_negate> t_dialog;
	};

	template <>
	struct t_numeric_expression_dialog_class<k_script_numeric_player_number>
	{
		typedef t_simple_targeted_numeric_expression_dialog<k_script_numeric_player_number, t_script_player_target> t_dialog;
	};

	template <>
	struct t_numeric_expression_dialog_class<k_script_numeric_plus>
	{
		typedef t_binary_arithmetic_expression_dialog<k_script_numeric_plus> t_dialog;
	};

	template <>
	struct t_numeric_expression_dialog_class<k_script_numeric_random>
	{
		typedef t_random_number_dialog t_dialog;
	};

	template <>
	struct t_numeric_expression_dialog_class<k_script_numeric_remainder>
	{
		typedef t_binary_arithmetic_expression_dialog<k_script_numeric_remainder> t_dialog;
	};

	template <>
	struct t_numeric_expression_dialog_class<k_script_numeric_times>
	{
		typedef t_binary_arithmetic_expression_dialog<k_script_numeric_times> t_dialog;
	};

	template <>
	struct t_numeric_expression_dialog_class<k_script_numeric_total_creatures_in_army>
	{
		typedef t_simple_targeted_numeric_expression_dialog<k_script_numeric_total_creatures_in_army, t_script_army_target> t_dialog;
	};

	template <>
	struct t_numeric_expression_dialog_class<k_script_numeric_total_heroes_in_army>
	{
		typedef t_simple_targeted_numeric_expression_dialog<k_script_numeric_total_heroes_in_army, t_script_army_target> t_dialog;
	};

	template <>
	struct t_numeric_expression_dialog_class<k_script_numeric_variable>
	{
		typedef t_variable_dialog<t_expression_dialog<t_editor_script_numeric_expression>, t_editor_script_numeric_variable> t_dialog;
	};

	template <t_script_numeric_expression_type t_type>
	class t_numeric_expression_subtype_dialog_factory :
		public t_expression_subtype_dialog_factory<t_editor_script_numeric_expression,
			typename t_editor_script_numeric_expression_class<t_type>::t_class,
			typename t_numeric_expression_dialog_class<t_type>::t_dialog>
	{
	};

	typedef t_expression_dialog_factory<t_editor_script_numeric_expression> t_numeric_dialog_factory;

	template <t_script_numeric_expression_type t_type>
	struct t_add_numeric_dialog_factory
	{
		static void add(t_numeric_dialog_factory const** table)
		{
			static t_numeric_expression_subtype_dialog_factory<t_type> const factory;

			table[t_type] = &factory;
			t_add_numeric_dialog_factory<static_cast<t_script_numeric_expression_type>(t_type + 1)>::add(table);
		}
	};

	template <>
	struct t_add_numeric_dialog_factory<k_script_numeric_expression_type_count>
	{
		static void add(t_numeric_dialog_factory const** table)
		{
		}
	};

	inline t_numeric_dialog_factory const* const* get_numeric_dialog_factories()
	{
		static t_numeric_dialog_factory const* table[k_script_numeric_expression_type_count];
		static bool initialized = false;

		if (!initialized)
		{
			t_add_numeric_dialog_factory<k_script_numeric_creatures_in_army>::add(table);
			initialized = true;
		}
		return table;
	}

	inline t_numeric_dialog_factory const& get_dialog_factory(t_script_numeric_expression_type type)
	{
		static t_numeric_dialog_factory const* const* const factories = get_numeric_dialog_factories();

		return *factories[type];
	}

	VA(0x004b67a0, 0x1c3)
	std::auto_ptr<t_expression_dialog<t_editor_script_numeric_expression> > create_expression_dialog(
		CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		t_script_numeric_expression_type type)
	{
		return get_dialog_factory(type).create(parent, script_context, context);
	}

	VA(0x004b6970, 0x1d4)
	std::auto_ptr<t_expression_dialog<t_editor_script_numeric_expression> > create_expression_dialog(
		CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		t_editor_script_numeric_expression const& expression)
	{
		t_script_numeric_expression_type type = expression.get_type();

		return get_dialog_factory(type).create(parent, script_context, context, expression);
	}

	class t_boolean_binary_expression_dialog_base : public t_expression_dialog<t_editor_script_boolean_expression>
	{
	protected:
		afx_msg virtual void on_edit_left() = 0;
		afx_msg virtual void on_edit_right() = 0;

		DECLARE_MESSAGE_MAP()
	};

	BEGIN_MESSAGE_MAP(t_boolean_binary_expression_dialog_base, CDialog)
		ON_BN_CLICKED(IDC_EDIT_LEFT_EXPRESSION, on_edit_left)
		ON_BN_CLICKED(IDC_EDIT_RIGHT_EXPRESSION, on_edit_right)
	END_MESSAGE_MAP()

	class t_boolean_unary_expression_dialog_base : public t_expression_dialog<t_editor_script_boolean_expression>
	{
	protected:
		afx_msg virtual void on_edit_operand() = 0;

		DECLARE_MESSAGE_MAP()
	};

	BEGIN_MESSAGE_MAP(t_boolean_unary_expression_dialog_base, CDialog)
		ON_BN_CLICKED(IDC_EDIT_SUBEXPRESSION, on_edit_operand)
	END_MESSAGE_MAP()

	template <t_script_boolean_expression_type t_type>
	class t_binary_logical_expression_dialog :
		public t_binary_expression_dialog_base<t_boolean_binary_expression_dialog_base, t_editor_script_boolean_expression>
	{
		typedef t_binary_expression_dialog_base<t_boolean_binary_expression_dialog_base, t_editor_script_boolean_expression> t_base;
		typedef t_editor_script_binary_logical_expression<t_type> t_subtype;

	public:
		t_binary_logical_expression_dialog(CWnd* parent, t_script_context script_context,
		                                   t_edit_script_context_info const& context);
		t_binary_logical_expression_dialog(CWnd* parent, t_script_context script_context,
		                                   t_edit_script_context_info const& context, t_subtype const& expression);

		virtual std::auto_ptr<t_editor_script_boolean_expression> get_expression() const;
	};

	template <t_script_boolean_expression_type t_type>
	t_binary_logical_expression_dialog<t_type>::t_binary_logical_expression_dialog(CWnd* parent,
	                                                                               t_script_context script_context,
	                                                                               t_edit_script_context_info const& context)
		: t_base(script_context, context)
	{
		create_dialog(parent, *k_boolean_names[t_type]);
	}

	template <t_script_boolean_expression_type t_type>
	t_binary_logical_expression_dialog<t_type>::t_binary_logical_expression_dialog(CWnd* parent,
	                                                                               t_script_context script_context,
	                                                                               t_edit_script_context_info const& context,
	                                                                               t_subtype const& expression)
		: t_base(script_context, context,
		         expression.get_left_subexpression().clone(),
		         expression.get_right_subexpression().clone())
	{
		create_dialog(parent, *k_boolean_names[t_type]);
	}

	template <t_script_boolean_expression_type t_type>
	std::auto_ptr<t_editor_script_boolean_expression> t_binary_logical_expression_dialog<t_type>::get_expression() const
	{
		return std::auto_ptr<t_editor_script_boolean_expression>(new t_subtype(get_left().clone(), get_right().clone()));
	}

	template <t_script_boolean_expression_type t_type>
	class t_relational_expression_dialog :
		public t_binary_expression_dialog_base<t_boolean_binary_expression_dialog_base, t_editor_script_numeric_expression>
	{
		typedef t_binary_expression_dialog_base<t_boolean_binary_expression_dialog_base, t_editor_script_numeric_expression> t_base;
		typedef t_editor_script_relational_expression<t_type> t_subtype;

	public:
		t_relational_expression_dialog(CWnd* parent, t_script_context script_context,
		                               t_edit_script_context_info const& context);
		t_relational_expression_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                               t_subtype const& expression);

		virtual std::auto_ptr<t_editor_script_boolean_expression> get_expression() const;
	};

	template <t_script_boolean_expression_type t_type>
	t_relational_expression_dialog<t_type>::t_relational_expression_dialog(CWnd* parent, t_script_context script_context,
	                                                                       t_edit_script_context_info const& context)
		: t_base(script_context, context)
	{
		create_dialog(parent, *k_boolean_names[t_type]);
	}

	template <t_script_boolean_expression_type t_type>
	t_relational_expression_dialog<t_type>::t_relational_expression_dialog(CWnd* parent, t_script_context script_context,
	                                                                       t_edit_script_context_info const& context,
	                                                                       t_subtype const& expression)
		: t_base(script_context, context,
		         expression.get_left_subexpression().clone(),
		         expression.get_right_subexpression().clone())
	{
		create_dialog(parent, *k_boolean_names[t_type]);
	}

	template <t_script_boolean_expression_type t_type>
	std::auto_ptr<t_editor_script_boolean_expression> t_relational_expression_dialog<t_type>::get_expression() const
	{
		return std::auto_ptr<t_editor_script_boolean_expression>(new t_subtype(get_left().clone(), get_right().clone()));
	}

	template <t_script_boolean_expression_type t_type>
	class t_unary_logical_expression_dialog :
		public t_unary_expression_dialog_base<t_boolean_unary_expression_dialog_base, t_editor_script_boolean_expression>
	{
		typedef t_unary_expression_dialog_base<t_boolean_unary_expression_dialog_base, t_editor_script_boolean_expression> t_base;
		typedef t_editor_script_unary_logical_expression<t_type> t_subtype;

	public:
		t_unary_logical_expression_dialog(CWnd* parent, t_script_context script_context,
		                                  t_edit_script_context_info const& context);
		t_unary_logical_expression_dialog(CWnd* parent, t_script_context script_context,
		                                  t_edit_script_context_info const& context, t_subtype const& expression);

		virtual std::auto_ptr<t_editor_script_boolean_expression> get_expression() const;
	};

	template <t_script_boolean_expression_type t_type>
	t_unary_logical_expression_dialog<t_type>::t_unary_logical_expression_dialog(CWnd* parent, t_script_context script_context,
	                                                                             t_edit_script_context_info const& context)
		: t_base(script_context, context)
	{
		create_dialog(parent, *k_boolean_names[t_type]);
	}

	template <t_script_boolean_expression_type t_type>
	t_unary_logical_expression_dialog<t_type>::t_unary_logical_expression_dialog(CWnd* parent, t_script_context script_context,
	                                                                             t_edit_script_context_info const& context,
	                                                                             t_subtype const& expression)
		: t_base(script_context, context,
		         expression.get_subexpression().clone())
	{
		create_dialog(parent, *k_boolean_names[t_type]);
	}

	template <t_script_boolean_expression_type t_type>
	std::auto_ptr<t_editor_script_boolean_expression> t_unary_logical_expression_dialog<t_type>::get_expression() const
	{
		return std::auto_ptr<t_editor_script_boolean_expression>(new t_subtype(get_operand().clone()));
	}

	class t_can_give_skill_dialog :
		public t_targeted_expression_dialog<t_editor_script_boolean_expression, t_script_hero_target>
	{
		typedef t_targeted_expression_dialog<t_editor_script_boolean_expression, t_script_hero_target> t_base;

	public:
		t_can_give_skill_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);

		// Chosen for the match, not proven: the body in the class.
		//
		// Evidence: 0x4b9e00 has a copy of this constructor, and the deleting destructor
		// at 0x4b6b70 shows that at least one of the two is an ordinary function. As one,
		// this text costs too much for VC6 to keep a body for copies, as in
		// t_give_skill_dialog of create_script_action. A cheaper text would do as well.
		t_can_give_skill_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                        t_editor_script_can_give_skill const& expression)
			: t_base(script_context, expression.get_target()), m_skill_type(expression.get_skill_type()),
			  m_mastery(expression.get_mastery())
		{
			create(IDD_CAN_GIVE_SKILL, "script_can_give_skill", parent);
		}

		virtual std::auto_ptr<t_editor_script_boolean_expression> get_expression() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		void init_skill_box();

		t_skill_type     m_skill_type;
		t_skill_mastery  m_mastery;
		CComboBox        m_skill_box;
		CButton          m_mastery_buttons[k_skill_mastery_count];
	}; // SIZE(t_can_give_skill_dialog, 0x214)

	t_can_give_skill_dialog::t_can_give_skill_dialog(CWnd* parent, t_script_context script_context,
	                                                 t_edit_script_context_info const& context)
		: t_base(script_context), m_skill_type(k_skill_tactics),
		  m_mastery(k_mastery_basic)
	{
		create(IDD_CAN_GIVE_SKILL, "script_can_give_skill", parent);
	}

	VA(0x004b6c80, 0x51)
	std::auto_ptr<t_editor_script_boolean_expression> t_can_give_skill_dialog::get_expression() const
	{
		return std::auto_ptr<t_editor_script_boolean_expression>(
			new t_editor_script_can_give_skill(get_target(), m_skill_type, m_mastery));
	}

	VA(0x004b6ce0, 0xe2)
	void t_can_give_skill_dialog::DoDataExchange(CDataExchange* pDX)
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

	VA(0x004b6dd0, 0x59)
	BOOL t_can_give_skill_dialog::OnInitDialog()
	{
		BOOL result = t_base::OnInitDialog();

		init_skill_box();
		for (t_skill_mastery i = k_mastery_basic; i < k_skill_mastery_count; enum_incr(i))
			m_mastery_buttons[i].SetCheck(i == m_mastery ? BST_CHECKED : BST_UNCHECKED);
		return result;
	}

	VA(0x004b6e30, 0xa4)
	void t_can_give_skill_dialog::init_skill_box()
	{
		for (t_skill_type i = k_skill_tactics; i < k_skill_type_count; enum_incr(i))
			insert_item(m_skill_box, get_name(i), i);
		select_item(m_skill_box, m_skill_type);
	}

	class t_player_is_color_dialog :
		public t_targeted_expression_dialog<t_editor_script_boolean_expression, t_script_player_target>
	{
		typedef t_targeted_expression_dialog<t_editor_script_boolean_expression, t_script_player_target> t_base;

	public:
		t_player_is_color_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_player_is_color_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                         t_editor_script_player_is_color const& expression);

		virtual std::auto_ptr<t_editor_script_boolean_expression> get_expression() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		void init_color_box();

		t_player_color   m_color;
		CComboBox        m_color_box;
	}; // SIZE(t_player_is_color_dialog, 0xe4)

	t_player_is_color_dialog::t_player_is_color_dialog(CWnd* parent, t_script_context script_context,
	                                                   t_edit_script_context_info const& context)
		: t_base(script_context), m_color(k_player_red)
	{
		create(IDD_SCRIPT_PLAYER_IS_COLOR, "script_player_is_color", parent);
	}

	t_player_is_color_dialog::t_player_is_color_dialog(CWnd* parent, t_script_context script_context,
	                                                   t_edit_script_context_info const& context,
	                                                   t_editor_script_player_is_color const& expression)
		: t_base(script_context, expression.get_target()), m_color(expression.get_color())
	{
		create(IDD_SCRIPT_PLAYER_IS_COLOR, "script_player_is_color", parent);
	}

	VA(0x004b6fd0, 0x48)
	std::auto_ptr<t_editor_script_boolean_expression> t_player_is_color_dialog::get_expression() const
	{
		return std::auto_ptr<t_editor_script_boolean_expression>(
			new t_editor_script_player_is_color(get_target(), m_color));
	}

	VA(0x004b7020, 0x90)
	void t_player_is_color_dialog::DoDataExchange(CDataExchange* pDX)
	{
		t_base::DoDataExchange(pDX);
		DDX_Control(pDX, IDC_SCRIPT_PLAYER_COLOR, m_color_box);
		if (pDX->m_bSaveAndValidate)
			m_color = static_cast<t_player_color>(m_color_box.GetItemData(m_color_box.GetCurSel()));
	}

	VA(0x004b70b0, 0x1e)
	BOOL t_player_is_color_dialog::OnInitDialog()
	{
		BOOL result = t_base::OnInitDialog();

		init_color_box();
		return result;
	}

	VA(0x004b70d0, 0xa4)
	void t_player_is_color_dialog::init_color_box()
	{
		for (t_player_color color = k_player_red; color < k_player_color_count; enum_incr(color))
			insert_item(m_color_box, get_player_color_name(color), color);
		select_item(m_color_box, m_color);
	}

	template <t_script_boolean_expression_type t_type>
	class t_simple_boolean_expression_dialog : public t_simple_expression_dialog_base<t_editor_script_boolean_expression>
	{
		typedef t_editor_script_simple_boolean_expression<t_type> t_subtype;

	public:
		t_simple_boolean_expression_dialog(CWnd* parent, t_script_context script_context,
		                                   t_edit_script_context_info const& context);
		t_simple_boolean_expression_dialog(CWnd* parent, t_script_context script_context,
		                                   t_edit_script_context_info const& context, t_subtype const& expression);

		virtual std::auto_ptr<t_editor_script_boolean_expression> get_expression() const;
	};

	template <t_script_boolean_expression_type t_type>
	t_simple_boolean_expression_dialog<t_type>::t_simple_boolean_expression_dialog(CWnd* parent,
	                                                                               t_script_context script_context,
	                                                                               t_edit_script_context_info const& context)
	{
		create(parent);
	}

	template <t_script_boolean_expression_type t_type>
	t_simple_boolean_expression_dialog<t_type>::t_simple_boolean_expression_dialog(CWnd* parent,
	                                                                               t_script_context script_context,
	                                                                               t_edit_script_context_info const& context,
	                                                                               t_subtype const& expression)
	{
		create(parent);
	}

	template <t_script_boolean_expression_type t_type>
	std::auto_ptr<t_editor_script_boolean_expression> t_simple_boolean_expression_dialog<t_type>::get_expression() const
	{
		return std::auto_ptr<t_editor_script_boolean_expression>(new t_subtype());
	}

	template <t_script_boolean_expression_type t_type>
	class t_simple_player_boolean_expression_dialog :
		public t_targeted_expression_dialog<t_editor_script_boolean_expression, t_script_player_target>
	{
		typedef t_targeted_expression_dialog<t_editor_script_boolean_expression, t_script_player_target> t_base;

		typedef t_editor_script_simple_player_boolean_expression<t_type> t_subtype;

	public:
		t_simple_player_boolean_expression_dialog(CWnd* parent, t_script_context script_context,
		                                          t_edit_script_context_info const& context);
		t_simple_player_boolean_expression_dialog(CWnd* parent, t_script_context script_context,
		                                          t_edit_script_context_info const& context, t_subtype const& expression);

		virtual std::auto_ptr<t_editor_script_boolean_expression> get_expression() const;
	};

	template <t_script_boolean_expression_type t_type>
	t_simple_player_boolean_expression_dialog<t_type>::t_simple_player_boolean_expression_dialog(CWnd* parent,
	                                                                                             t_script_context script_context,
	                                                                                             t_edit_script_context_info const& context)
		: t_base(script_context)
	{
		create(IDD_SIMPLE_TARGETED_EXPRESSION, "script_simple_targeted_expression", parent);
	}

	template <t_script_boolean_expression_type t_type>
	t_simple_player_boolean_expression_dialog<t_type>::t_simple_player_boolean_expression_dialog(CWnd* parent,
	                                                                                             t_script_context script_context,
	                                                                                             t_edit_script_context_info const& context,
	                                                                                             t_subtype const& expression)
		: t_base(script_context, expression.get_target())
	{
		create(IDD_SIMPLE_TARGETED_EXPRESSION, "script_simple_targeted_expression", parent);
	}

	template <t_script_boolean_expression_type t_type>
	std::auto_ptr<t_editor_script_boolean_expression> t_simple_player_boolean_expression_dialog<t_type>::get_expression() const
	{
		return std::auto_ptr<t_editor_script_boolean_expression>(new t_subtype(get_target()));
	}

	class t_player_owns_town_dialog :
		public t_targeted_expression_dialog<t_editor_script_boolean_expression, t_script_player_target>
	{
		typedef t_targeted_expression_dialog<t_editor_script_boolean_expression, t_script_player_target> t_base;
		typedef t_editor_script_player_owns_town t_subtype;

	public:
		t_player_owns_town_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_player_owns_town_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                          t_subtype const& expression);

		virtual std::auto_ptr<t_editor_script_boolean_expression> get_expression() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		std::string read_name(CDataExchange* pDX);

		t_edit_script_context_info const& m_context;
		std::string                       m_name;
		CComboBox                         m_name_box;
	}; // SIZE(t_player_owns_town_dialog, 0xf4)

	t_player_owns_town_dialog::t_player_owns_town_dialog(CWnd* parent, t_script_context script_context,
	                                                     t_edit_script_context_info const& context)
		: t_base(script_context), m_context(context)
	{
		create(IDD_PLAYER_OWNS_TOWN, "script_player_owns_town", parent);
	}

	t_player_owns_town_dialog::t_player_owns_town_dialog(CWnd* parent, t_script_context script_context,
	                                                     t_edit_script_context_info const& context, t_subtype const& expression)
		: t_base(script_context, expression.get_target()), m_context(context), m_name(expression.get_town_name())
	{
		create(IDD_PLAYER_OWNS_TOWN, "script_player_owns_town", parent);
	}

	VA(0x004b7250, 0x9a)
	std::auto_ptr<t_editor_script_boolean_expression> t_player_owns_town_dialog::get_expression() const
	{
		return std::auto_ptr<t_editor_script_boolean_expression>(
			new t_editor_script_player_owns_town(get_target(), m_name));
	}

	VA(0x004b72f0, 0x105)
	void t_player_owns_town_dialog::DoDataExchange(CDataExchange* pDX)
	{
		t_base::DoDataExchange(pDX);
		DDX_Control(pDX, IDC_SCRIPT_TOWN_NAME, m_name_box);
		if (pDX->m_bSaveAndValidate)
			read_name(pDX).swap(m_name);
	}

	VA(0x004b7400, 0x94)
	BOOL t_player_owns_town_dialog::OnInitDialog()
	{
		BOOL result = t_base::OnInitDialog();
		t_editor_name_set const& names = m_context.get_town_names();
		t_editor_name_set::const_iterator end = names.end();

		for (t_editor_name_set::const_iterator i = names.begin(); i != end; ++i)
			insert_item(m_name_box, *i, 0);
		set_window_text(m_name_box, m_name);
		return result;
	}

	VA(0x004b74a0, 0x128)
	std::string t_player_owns_town_dialog::read_name(CDataExchange* pDX)
	{
		pDX->PrepareCtrl(IDC_SCRIPT_TOWN_NAME);

		std::string name;

		get_window_text(m_name_box).swap(name);
		if (name.empty())
		{
			AfxMessageBox(k_invalid_script_town_name_str.c_str(), MB_ICONEXCLAMATION);
			pDX->Fail();
		}
		return name;
	}

	class t_specific_hero_boolean_expression_dialog_base : public t_expression_dialog<t_editor_script_boolean_expression>
	{
	protected:
		t_specific_hero_boolean_expression_dialog_base(t_edit_script_context_info const& context, std::string const& name);

		std::string const& get_hero_name() const
		{
			return m_name;
		}

		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		std::string read_name(CDataExchange* pDX);

		t_edit_script_context_info const& m_context;
		std::string                       m_name;
		CComboBox                         m_name_box;
	}; // SIZE(t_specific_hero_boolean_expression_dialog_base, 0xb0)

	t_specific_hero_boolean_expression_dialog_base::t_specific_hero_boolean_expression_dialog_base(t_edit_script_context_info const& context,
	                                                                                               std::string const& name)
		: m_context(context), m_name(name)
	{
	}

	VA(0x004b7690, 0xae)
	void t_specific_hero_boolean_expression_dialog_base::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_HERO_NAME, m_name_box);
		if (pDX->m_bSaveAndValidate)
			read_name(pDX).swap(m_name);
	}

	VA(0x004b7740, 0x81)
	BOOL t_specific_hero_boolean_expression_dialog_base::OnInitDialog()
	{
		BOOL result = CDialog::OnInitDialog();
		t_editor_name_set const& names = m_context.get_hero_names();
		t_editor_name_set::const_iterator end = names.end();

		for (t_editor_name_set::const_iterator i = names.begin(); i != end; ++i)
			insert_item(m_name_box, *i, 0);
		set_window_text(m_name_box, m_name);
		return result;
	}

	VA(0x004b77d0, 0x125)
	std::string t_specific_hero_boolean_expression_dialog_base::read_name(CDataExchange* pDX)
	{
		pDX->PrepareCtrl(IDC_HERO_NAME);

		std::string name;

		get_window_text(m_name_box).swap(name);
		if (name.empty())
		{
			AfxMessageBox(k_invalid_script_hero_name_str.c_str(), MB_ICONEXCLAMATION);
			pDX->Fail();
		}
		return name;
	}

	template <t_script_boolean_expression_type t_type>
	class t_specific_hero_boolean_expression_dialog : public t_specific_hero_boolean_expression_dialog_base
	{
		typedef t_editor_script_specific_hero_boolean_expression<t_type> t_subtype;

	public:
		t_specific_hero_boolean_expression_dialog(CWnd* parent, t_script_context script_context,
		                                          t_edit_script_context_info const& context);
		t_specific_hero_boolean_expression_dialog(CWnd* parent, t_script_context script_context,
		                                          t_edit_script_context_info const& context, t_subtype const& expression);

		virtual std::auto_ptr<t_editor_script_boolean_expression> get_expression() const;
	};

	template <t_script_boolean_expression_type t_type>
	t_specific_hero_boolean_expression_dialog<t_type>::t_specific_hero_boolean_expression_dialog(CWnd* parent,
	                                                                                             t_script_context script_context,
	                                                                                             t_edit_script_context_info const& context)
		: t_specific_hero_boolean_expression_dialog_base(context, std::string())
	{
		create(IDD_SPECIFIC_HERO_EXPRESSION, "script_specific_hero_boolean_expression", parent);
	}

	template <t_script_boolean_expression_type t_type>
	t_specific_hero_boolean_expression_dialog<t_type>::t_specific_hero_boolean_expression_dialog(CWnd* parent,
	                                                                                             t_script_context script_context,
	                                                                                             t_edit_script_context_info const& context,
	                                                                                             t_subtype const& expression)
		: t_specific_hero_boolean_expression_dialog_base(context, expression.get_hero_name())
	{
		create(IDD_SPECIFIC_HERO_EXPRESSION, "script_specific_hero_boolean_expression", parent);
	}

	template <t_script_boolean_expression_type t_type>
	std::auto_ptr<t_editor_script_boolean_expression> t_specific_hero_boolean_expression_dialog<t_type>::get_expression() const
	{
		return std::auto_ptr<t_editor_script_boolean_expression>(new t_subtype(get_hero_name()));
	}

	template <t_script_boolean_expression_type t_type, class t_target>
	class t_targeted_specific_hero_boolean_expression_dialog :
		public t_targeted_expression_dialog<t_editor_script_boolean_expression, t_target>
	{
		typedef t_targeted_expression_dialog<t_editor_script_boolean_expression, t_target> t_base;
		typedef t_editor_script_targeted_specific_hero_boolean_expression<t_type, t_target> t_subtype;

	public:
		t_targeted_specific_hero_boolean_expression_dialog(CWnd* parent, t_script_context script_context,
		                                                   t_edit_script_context_info const& context);
		t_targeted_specific_hero_boolean_expression_dialog(CWnd* parent, t_script_context script_context,
		                                                   t_edit_script_context_info const& context,
		                                                   t_subtype const& expression);

		virtual std::auto_ptr<t_editor_script_boolean_expression> get_expression() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		std::string read_name(CDataExchange* pDX);

		t_edit_script_context_info const& m_context;
		std::string                       m_name;
		CComboBox                         m_name_box;
	}; // SIZE(t_targeted_specific_hero_boolean_expression_dialog, 0xf4)

	template <t_script_boolean_expression_type t_type, class t_target>
	t_targeted_specific_hero_boolean_expression_dialog<t_type, t_target>::t_targeted_specific_hero_boolean_expression_dialog(CWnd* parent,
	                                                                                                                         t_script_context script_context,
	                                                                                                                         t_edit_script_context_info const& context)
		: t_base(script_context), m_context(context)
	{
		create(IDD_TARGETED_HERO_EXPRESSION, "script_targeted_specific_hero_boolean_expression", parent);
	}

	template <t_script_boolean_expression_type t_type, class t_target>
	t_targeted_specific_hero_boolean_expression_dialog<t_type, t_target>::t_targeted_specific_hero_boolean_expression_dialog(CWnd* parent,
	                                                                                                                         t_script_context script_context,
	                                                                                                                         t_edit_script_context_info const& context,
	                                                                                                                         t_subtype const& expression)
		: t_base(script_context, expression.get_target()), m_context(context), m_name(expression.get_hero_name())
	{
		create(IDD_TARGETED_HERO_EXPRESSION, "script_targeted_specific_hero_boolean_expression", parent);
	}

	template <t_script_boolean_expression_type t_type, class t_target>
	std::auto_ptr<t_editor_script_boolean_expression> t_targeted_specific_hero_boolean_expression_dialog<t_type, t_target>::get_expression() const
	{
		return std::auto_ptr<t_editor_script_boolean_expression>(new t_subtype(get_target(), m_name));
	}

	template <t_script_boolean_expression_type t_type, class t_target>
	void t_targeted_specific_hero_boolean_expression_dialog<t_type, t_target>::DoDataExchange(CDataExchange* pDX)
	{
		t_base::DoDataExchange(pDX);
		DDX_Control(pDX, IDC_HERO_NAME, m_name_box);
		if (pDX->m_bSaveAndValidate)
			read_name(pDX).swap(m_name);
	}

	template <t_script_boolean_expression_type t_type, class t_target>
	BOOL t_targeted_specific_hero_boolean_expression_dialog<t_type, t_target>::OnInitDialog()
	{
		BOOL result = t_base::OnInitDialog();
		t_editor_name_set const& names = m_context.get_hero_names();
		t_editor_name_set::const_iterator end = names.end();

		for (t_editor_name_set::const_iterator i = names.begin(); i != end; ++i)
			insert_item(m_name_box, *i, 0);
		set_window_text(m_name_box, m_name);
		return result;
	}

	template <t_script_boolean_expression_type t_type, class t_target>
	std::string t_targeted_specific_hero_boolean_expression_dialog<t_type, t_target>::read_name(CDataExchange* pDX)
	{
		pDX->PrepareCtrl(IDC_HERO_NAME);

		std::string name;

		get_window_text(m_name_box).swap(name);
		if (name.empty())
		{
			AfxMessageBox(k_invalid_script_hero_name_str.c_str(), MB_ICONEXCLAMATION);
			pDX->Fail();
		}
		return name;
	}

	template <t_script_boolean_expression_type t_type, class t_target>
	class t_targeted_alignment_boolean_expression_dialog :
		public t_targeted_expression_dialog<t_editor_script_boolean_expression, t_target>
	{
		typedef t_targeted_expression_dialog<t_editor_script_boolean_expression, t_target> t_base;
		typedef t_editor_script_targeted_alignment_boolean_expression<t_type, t_target> t_subtype;

	public:
		t_targeted_alignment_boolean_expression_dialog(CWnd* parent, t_script_context script_context,
		                                               t_edit_script_context_info const& context);
		t_targeted_alignment_boolean_expression_dialog(CWnd* parent, t_script_context script_context,
		                                               t_edit_script_context_info const& context, t_subtype const& expression);

		virtual std::auto_ptr<t_editor_script_boolean_expression> get_expression() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

	private:
		void init_alignment_box();

		t_town_type m_alignment;
		CComboBox   m_alignment_box;
	}; // SIZE(t_targeted_alignment_boolean_expression_dialog, 0xe4)

	template <t_script_boolean_expression_type t_type, class t_target>
	t_targeted_alignment_boolean_expression_dialog<t_type, t_target>::t_targeted_alignment_boolean_expression_dialog(CWnd* parent,
	                                                                                                                 t_script_context script_context,
	                                                                                                                 t_edit_script_context_info const& context)
		: t_base(script_context), m_alignment(k_town_life)
	{
		create(IDD_TARGETED_ALIGNMENT_EXPRESSION, "script_targeted_alignment_boolean_expression", parent);
	}

	template <t_script_boolean_expression_type t_type, class t_target>
	t_targeted_alignment_boolean_expression_dialog<t_type, t_target>::t_targeted_alignment_boolean_expression_dialog(CWnd* parent,
	                                                                                                                 t_script_context script_context,
	                                                                                                                 t_edit_script_context_info const& context,
	                                                                                                                 t_subtype const& expression)
		: t_base(script_context, expression.get_target()), m_alignment(expression.get_alignment())
	{
		create(IDD_TARGETED_ALIGNMENT_EXPRESSION, "script_targeted_alignment_boolean_expression", parent);
	}

	template <t_script_boolean_expression_type t_type, class t_target>
	std::auto_ptr<t_editor_script_boolean_expression> t_targeted_alignment_boolean_expression_dialog<t_type, t_target>::get_expression() const
	{
		return std::auto_ptr<t_editor_script_boolean_expression>(new t_subtype(get_target(), m_alignment));
	}

	template <t_script_boolean_expression_type t_type, class t_target>
	void t_targeted_alignment_boolean_expression_dialog<t_type, t_target>::DoDataExchange(CDataExchange* pDX)
	{
		t_base::DoDataExchange(pDX);
		DDX_Control(pDX, IDC_SCRIPT_ALIGNMENT, m_alignment_box);
		if (pDX->m_bSaveAndValidate)
			m_alignment = static_cast<t_town_type>(m_alignment_box.GetItemData(m_alignment_box.GetCurSel()));
	}

	template <t_script_boolean_expression_type t_type, class t_target>
	BOOL t_targeted_alignment_boolean_expression_dialog<t_type, t_target>::OnInitDialog()
	{
		BOOL result = t_base::OnInitDialog();

		init_alignment_box();
		return result;
	}

	template <t_script_boolean_expression_type t_type, class t_target>
	void t_targeted_alignment_boolean_expression_dialog<t_type, t_target>::init_alignment_box()
	{
		for (t_town_type type = k_town_life; type < k_town_type_count; enum_incr(type))
			insert_item(m_alignment_box, get_town_type_name(type), type);
		select_item(m_alignment_box, m_alignment);
	}

	class t_has_artifact_dialog : public t_expression_dialog<t_editor_script_boolean_expression>
	{
	public:
		t_has_artifact_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_has_artifact_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                      t_editor_script_has_artifact const& expression);

		virtual std::auto_ptr<t_editor_script_boolean_expression> get_expression() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();

		afx_msg void on_change_clicked();

		DECLARE_MESSAGE_MAP()

	private:
		void show_artifact();
		void init_target_box();

		// The target box stores this tag in the high word of its item data.
		enum { k_stack_target, k_player_target };

		union t_target
		{
			t_script_player_target player;
			t_script_stack_target  stack;
		};

		t_script_context               m_script_context;
		bool                           m_is_player_target;
		t_target                       m_target;
		t_owned_ptr<t_editor_artifact> m_artifact;
		CComboBox                      m_target_box;
		CStatic                        m_artifact_text;
	}; // SIZE(t_has_artifact_dialog, 0xe8)

	BEGIN_MESSAGE_MAP(t_has_artifact_dialog, CDialog)
		ON_BN_CLICKED(IDC_CHANGE_SCRIPT_ARTIFACT, on_change_clicked)
	END_MESSAGE_MAP()

	VA(0x004b7910, 0x1c7)
	t_has_artifact_dialog::t_has_artifact_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context)
		: m_script_context(script_context), m_is_player_target(false),
		  m_artifact(create_artifact(k_artifact_adamantine_armor))
	{
		for (m_target.stack = k_script_stack_target_this; m_target.stack < k_script_stack_target_count;
		     enum_incr(m_target.stack))
			if (is_valid(m_script_context, m_target.stack))
				break;
		if (m_target.stack >= k_script_stack_target_count)
		{
			m_is_player_target = true;
			m_target.player = k_script_player_target_owner;
			while (!is_valid(m_script_context, m_target.player))
				enum_incr(m_target.player);
		}
		create(IDD_HAS_ARTIFACT, "script_has_artifact", parent);
	}

	VA(0x004b7b80, 0x198)
	t_has_artifact_dialog::t_has_artifact_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
	                                             t_editor_script_has_artifact const& expression)
		: m_script_context(script_context), m_is_player_target(expression.is_player_target()),
		  m_artifact(expression.get_artifact().clone())
	{
		if (m_is_player_target)
			m_target.player = expression.get_player_target();
		else
			m_target.stack = expression.get_stack_target();
		create(IDD_HAS_ARTIFACT, "script_has_artifact", parent);
	}

	VA(0x004b7d30, 0xd2)
	std::auto_ptr<t_editor_script_boolean_expression> t_has_artifact_dialog::get_expression() const
	{
		if (m_is_player_target)
			return std::auto_ptr<t_editor_script_boolean_expression>(
				new t_editor_script_has_artifact(m_target.player, m_artifact->clone()));
		return std::auto_ptr<t_editor_script_boolean_expression>(
			new t_editor_script_has_artifact(m_target.stack, m_artifact->clone()));
	}

	VA(0x004b7f80, 0x6f)
	void t_has_artifact_dialog::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_SCRIPT_TARGET, m_target_box);
		DDX_Control(pDX, IDC_SCRIPT_ARTIFACT, m_artifact_text);
		if (pDX->m_bSaveAndValidate)
		{
			DWORD data = m_target_box.GetItemData(m_target_box.GetCurSel());

			m_is_player_target = HIWORD(data) != k_stack_target;
			if (m_is_player_target)
				m_target.player = static_cast<t_script_player_target>(LOWORD(data));
			else
				m_target.stack = static_cast<t_script_stack_target>(LOWORD(data));
		}
	}

	VA(0x004b7ff0, 0x1e)
	BOOL t_has_artifact_dialog::OnInitDialog()
	{
		BOOL result = CDialog::OnInitDialog();

		init_target_box();
		show_artifact();
		return result;
	}

	VA(0x004b8010, 0xe6)
	void t_has_artifact_dialog::on_change_clicked()
	{
		t_owned_ptr<t_editor_artifact> artifact(create_editor_artifact(this, k_artifact_slot_none, m_artifact->get_type()));

		if (artifact.get() && *m_artifact != *artifact)
		{
			m_artifact.swap(artifact);
			show_artifact();
		}
	}

	VA(0x004b8100, 0x7f)
	void t_has_artifact_dialog::show_artifact()
	{
		set_window_text(m_artifact_text, m_artifact->get_name());
	}

	VA(0x004b8180, 0x13e)
	void t_has_artifact_dialog::init_target_box()
	{
		for (t_script_stack_target stack = k_script_stack_target_this;
		     stack < k_script_stack_target_count; enum_incr(stack))
			if (is_valid(m_script_context, stack))
				insert_item(m_target_box, get_target_name(stack), MAKELONG(stack, k_stack_target));
		for (t_script_player_target player = k_script_player_target_owner;
		     player < k_script_player_target_count; enum_incr(player))
			if (is_valid(m_script_context, player))
				insert_item(m_target_box, get_target_name(player), MAKELONG(player, k_player_target));
		select_item(m_target_box, m_is_player_target ? MAKELONG(m_target.player, k_player_target)
		                                             : MAKELONG(m_target.stack, k_stack_target));
	}

	// Chosen for the match, not proven: `t_target_type`, by which four entries complete the
	// class of their expression, and the order of the entries, which is that of the
	// descriptions in editor_script_expression_subtypes.cpp.
	//
	// Evidence: these four classes are complete in front of their dialogs, as `DoDataExchange`
	// stands behind the members of the expression (0x4c2220, 0x4c26e0). The exceptions that
	// two of them throw stand in front of the panes, that of k_script_boolean_player_owns_hero
	// first (0x4c5490, 0x4c5770). Those of the two expressions about a hero alone do not.
	template <t_script_boolean_expression_type t_type>
	struct t_boolean_expression_dialog_class
	{
		typedef t_simple_boolean_expression_dialog<t_type> t_dialog;
	};

	template <>
	struct t_boolean_expression_dialog_class<k_script_boolean_variable>
	{
		typedef t_variable_dialog<t_expression_dialog<t_editor_script_boolean_expression>, t_editor_script_boolean_variable> t_dialog;
	};

	template <>
	struct t_boolean_expression_dialog_class<k_script_boolean_and>
	{
		typedef t_binary_logical_expression_dialog<k_script_boolean_and> t_dialog;
	};

	template <>
	struct t_boolean_expression_dialog_class<k_script_boolean_or>
	{
		typedef t_binary_logical_expression_dialog<k_script_boolean_or> t_dialog;
	};

	template <>
	struct t_boolean_expression_dialog_class<k_script_boolean_not>
	{
		typedef t_unary_logical_expression_dialog<k_script_boolean_not> t_dialog;
	};

	template <>
	struct t_boolean_expression_dialog_class<k_script_boolean_equals>
	{
		typedef t_relational_expression_dialog<k_script_boolean_equals> t_dialog;
	};

	template <>
	struct t_boolean_expression_dialog_class<k_script_boolean_less_than>
	{
		typedef t_relational_expression_dialog<k_script_boolean_less_than> t_dialog;
	};

	template <>
	struct t_boolean_expression_dialog_class<k_script_boolean_greater_than>
	{
		typedef t_relational_expression_dialog<k_script_boolean_greater_than> t_dialog;
	};

	template <>
	struct t_boolean_expression_dialog_class<k_script_boolean_less_than_or_equals>
	{
		typedef t_relational_expression_dialog<k_script_boolean_less_than_or_equals> t_dialog;
	};

	template <>
	struct t_boolean_expression_dialog_class<k_script_boolean_greater_than_or_equals>
	{
		typedef t_relational_expression_dialog<k_script_boolean_greater_than_or_equals> t_dialog;
	};

	template <>
	struct t_boolean_expression_dialog_class<k_script_boolean_can_give_skill>
	{
		typedef t_can_give_skill_dialog t_dialog;
	};

	template <>
	struct t_boolean_expression_dialog_class<k_script_boolean_player_is_computer>
	{
		typedef t_simple_player_boolean_expression_dialog<k_script_boolean_player_is_computer> t_dialog;
	};

	template <>
	struct t_boolean_expression_dialog_class<k_script_boolean_player_is_human>
	{
		typedef t_simple_player_boolean_expression_dialog<k_script_boolean_player_is_human> t_dialog;
	};

	template <>
	struct t_boolean_expression_dialog_class<k_script_boolean_player_is_eliminated>
	{
		typedef t_simple_player_boolean_expression_dialog<k_script_boolean_player_is_eliminated> t_dialog;
	};

	template <>
	struct t_boolean_expression_dialog_class<k_script_boolean_player_is_alignment>
	{
		typedef t_editor_script_boolean_expression_class<k_script_boolean_player_is_alignment>::t_class t_subtype;
		typedef t_targeted_alignment_boolean_expression_dialog<k_script_boolean_player_is_alignment, t_subtype::t_target_type> t_dialog;
	};

	template <>
	struct t_boolean_expression_dialog_class<k_script_boolean_player_is_color>
	{
		typedef t_player_is_color_dialog t_dialog;
	};

	template <>
	struct t_boolean_expression_dialog_class<k_script_boolean_player_owns_hero>
	{
		typedef t_editor_script_boolean_expression_class<k_script_boolean_player_owns_hero>::t_class t_subtype;
		typedef t_targeted_specific_hero_boolean_expression_dialog<k_script_boolean_player_owns_hero, t_subtype::t_target_type> t_dialog;
	};

	template <>
	struct t_boolean_expression_dialog_class<k_script_boolean_player_owns_town>
	{
		typedef t_player_owns_town_dialog t_dialog;
	};

	template <>
	struct t_boolean_expression_dialog_class<k_script_boolean_hero_is_dead>
	{
		typedef t_specific_hero_boolean_expression_dialog<k_script_boolean_hero_is_dead> t_dialog;
	};

	template <>
	struct t_boolean_expression_dialog_class<k_script_boolean_hero_is_imprisoned>
	{
		typedef t_specific_hero_boolean_expression_dialog<k_script_boolean_hero_is_imprisoned> t_dialog;
	};

	template <>
	struct t_boolean_expression_dialog_class<k_script_boolean_has_artifact>
	{
		typedef t_has_artifact_dialog t_dialog;
	};

	template <>
	struct t_boolean_expression_dialog_class<k_script_boolean_army_has_alignment>
	{
		typedef t_editor_script_boolean_expression_class<k_script_boolean_army_has_alignment>::t_class t_subtype;
		typedef t_targeted_alignment_boolean_expression_dialog<k_script_boolean_army_has_alignment, t_subtype::t_target_type> t_dialog;
	};

	template <>
	struct t_boolean_expression_dialog_class<k_script_boolean_army_has_hero>
	{
		typedef t_editor_script_boolean_expression_class<k_script_boolean_army_has_hero>::t_class t_subtype;
		typedef t_targeted_specific_hero_boolean_expression_dialog<k_script_boolean_army_has_hero, t_subtype::t_target_type> t_dialog;
	};

	template <t_script_boolean_expression_type t_type>
	class t_boolean_expression_subtype_dialog_factory :
		public t_expression_subtype_dialog_factory<t_editor_script_boolean_expression,
			typename t_editor_script_boolean_expression_class<t_type>::t_class,
			typename t_boolean_expression_dialog_class<t_type>::t_dialog>
	{
	};

	typedef t_expression_dialog_factory<t_editor_script_boolean_expression> t_boolean_dialog_factory;

	template <t_script_boolean_expression_type t_type>
	struct t_add_boolean_dialog_factory
	{
		static void add(t_boolean_dialog_factory const** table)
		{
			static t_boolean_expression_subtype_dialog_factory<t_type> const factory;

			table[t_type] = &factory;
			t_add_boolean_dialog_factory<static_cast<t_script_boolean_expression_type>(t_type + 1)>::add(table);
		}
	};

	template <>
	struct t_add_boolean_dialog_factory<k_script_boolean_expression_type_count>
	{
		static void add(t_boolean_dialog_factory const** table)
		{
		}
	};

	inline t_boolean_dialog_factory const* const* get_boolean_dialog_factories()
	{
		static t_boolean_dialog_factory const* table[k_script_boolean_expression_type_count];
		static bool initialized = false;

		if (!initialized)
		{
			t_add_boolean_dialog_factory<k_script_boolean_and>::add(table);
			initialized = true;
		}
		return table;
	}

	inline t_boolean_dialog_factory const& get_dialog_factory(t_script_boolean_expression_type type)
	{
		static t_boolean_dialog_factory const* const* const factories = get_boolean_dialog_factories();

		return *factories[type];
	}

	VA(0x004b82c0, 0x1c3)
	std::auto_ptr<t_expression_dialog<t_editor_script_boolean_expression> > create_expression_dialog(
		CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		t_script_boolean_expression_type type)
	{
		return get_dialog_factory(type).create(parent, script_context, context);
	}

	VA(0x004b8490, 0x1d4)
	std::auto_ptr<t_expression_dialog<t_editor_script_boolean_expression> > create_expression_dialog(
		CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		t_editor_script_boolean_expression const& expression)
	{
		t_script_boolean_expression_type type = expression.get_type();

		return get_dialog_factory(type).create(parent, script_context, context, expression);
	}

	class t_expression_pane_create_failure : public std::exception
	{
	public:
		virtual char const* what() const;
	};

	char const* t_expression_pane_create_failure::what() const
	{
		return "";
	}

	template <class t_expression>
	class t_expression_pane : public t_script_expression_pane<t_expression>
	{
		typedef t_expression_traits<t_expression> t_traits;
		typedef typename t_traits::t_type t_type;
		typedef t_expression_dialog<t_expression> t_dialog;

	public:
		t_expression_pane(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context);
		t_expression_pane(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                  t_expression const& expression);

		virtual std::auto_ptr<t_expression> get_expression() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);
		virtual BOOL OnInitDialog();

	private:
		void create(CWnd* parent);
		void on_type_changed();
		void replace_dialog(CWnd* previous, std::auto_ptr<t_dialog> dialog);

		t_script_context                  m_script_context;
		t_edit_script_context_info const& m_context;
		t_expression const*               m_expression;
		t_type                            m_type;
		t_owned_ptr<t_dialog>             m_dialog;
		CComboBox                         m_type_box;
		t_dialog_template                 m_template;
	}; // SIZE(t_expression_pane, 0xb0)

	template <class t_expression>
	t_expression_pane<t_expression>::t_expression_pane(CWnd* parent, t_script_context script_context,
	                                                   t_edit_script_context_info const& context)
		: m_script_context(script_context), m_context(context), m_expression(NULL), m_type(t_traits::default_type())
	{
		create(parent);
	}

	template <class t_expression>
	t_expression_pane<t_expression>::t_expression_pane(CWnd* parent, t_script_context script_context,
	                                                   t_edit_script_context_info const& context,
	                                                   t_expression const& expression)
		: m_script_context(script_context), m_context(context), m_expression(&expression), m_type(expression.get_type())
	{
		create(parent);
	}

	template <class t_expression>
	std::auto_ptr<t_expression> t_expression_pane<t_expression>::get_expression() const
	{
		return m_dialog->get_expression();
	}

	template <class t_expression>
	void t_expression_pane<t_expression>::DoDataExchange(CDataExchange* pDX)
	{
		DDX_Control(pDX, IDC_EXPRESSION_TYPE, m_type_box);
		if (pDX->m_bSaveAndValidate && !m_dialog->UpdateData())
			pDX->Fail();
	}

	template <class t_expression>
	BOOL t_expression_pane<t_expression>::OnCommand(WPARAM wParam, LPARAM lParam)
	{
		if (lParam && LOWORD(wParam) == IDC_EXPRESSION_TYPE && HIWORD(wParam) == CBN_SELCHANGE)
		{
			on_type_changed();
			return TRUE;
		}
		return CDialog::OnCommand(wParam, lParam);
	}

	template <class t_expression>
	BOOL t_expression_pane<t_expression>::OnInitDialog()
	{
		BOOL result = CDialog::OnInitDialog();
		std::auto_ptr<t_dialog> dialog;

		if (m_expression)
			dialog = create_expression_dialog(this, m_script_context, m_context, *m_expression);
		else
			dialog = create_expression_dialog(this, m_script_context, m_context, m_type);

		for (t_type type = static_cast<t_type>(0); type < t_traits::k_count; enum_incr(type))
			if (available(type, m_script_context))
				insert_item(m_type_box, t_traits::get_name(type), type);
		select_item(m_type_box, m_type);

		CWnd* place = GetDlgItem(IDC_PANE);

		replace_dialog(place, dialog);
		place->DestroyWindow();
		return result;
	}

	template <class t_expression>
	void t_expression_pane<t_expression>::create(CWnd* parent)
	{
		create_dialog_template(t_traits::k_pane_id, t_traits::pane_name(), m_template);
		if (!CreateIndirect(m_template.get(), parent))
			throw t_expression_pane_create_failure();
	}

	template <class t_expression>
	void t_expression_pane<t_expression>::on_type_changed()
	{
		t_type type = static_cast<t_type>(m_type_box.GetItemData(m_type_box.GetCurSel()));

		if (type != m_type)
		{
			replace_dialog(m_dialog.get(), create_expression_dialog(this, m_script_context, m_context, type));
			m_type = type;
		}
	}

	template <class t_expression>
	void t_expression_pane<t_expression>::replace_dialog(CWnd* previous, std::auto_ptr<t_dialog> dialog)
	{
		CRect rect;

		previous->GetWindowRect(&rect);
		ScreenToClient(&rect);
		dialog->SetWindowPos(previous, rect.left, rect.top, rect.Width(), rect.Height(), 0);
		m_dialog = dialog;
	}

	template <class t_expression>
	class t_create_expression_dialog : public CDialog
	{
		typedef t_expression_pane<t_expression> t_pane;

	public:
		t_create_expression_dialog(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
		                           t_owned_ptr<t_expression>& expression);

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();

	private:
		t_script_context                  m_script_context;
		t_edit_script_context_info const& m_context;
		t_owned_ptr<t_expression>&        m_expression;
		t_owned_ptr<t_pane>               m_pane;
		t_dialog_template                 m_template;
	}; // SIZE(t_create_expression_dialog, 0x70)

	template <class t_expression>
	t_create_expression_dialog<t_expression>::t_create_expression_dialog(CWnd* parent, t_script_context script_context,
	                                                                     t_edit_script_context_info const& context,
	                                                                     t_owned_ptr<t_expression>& expression)
		: m_script_context(script_context), m_context(context), m_expression(expression)
	{
		create_dialog_template(t_expression_traits<t_expression>::k_dialog_id, t_expression_traits<t_expression>::dialog_name(), m_template);
		InitModalIndirect(m_template.get(), parent);
	}

	template <class t_expression>
	void t_create_expression_dialog<t_expression>::DoDataExchange(CDataExchange* pDX)
	{
		if (pDX->m_bSaveAndValidate && !m_pane->UpdateData())
			pDX->Fail();
	}

	template <class t_expression>
	BOOL t_create_expression_dialog<t_expression>::OnInitDialog()
	{
		BOOL result = CDialog::OnInitDialog();

		if (m_expression.get())
			m_pane.reset(new t_pane(this, m_script_context, m_context, *m_expression));
		else
			m_pane.reset(new t_pane(this, m_script_context, m_context));
		replace_dlg_item(*this, IDC_PANE, *m_pane);
		return result;
	}

	template <class t_expression>
	void t_create_expression_dialog<t_expression>::OnOK()
	{
		if (UpdateData())
		{
			EndDialog(IDOK);
			m_expression = m_pane->get_expression();
		}
	}

	template <class t_expression>
	bool edit_expression(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
	                     t_owned_ptr<t_expression>& expression)
	{
		t_owned_ptr<t_expression> new_expression(expression->clone());
		t_create_expression_dialog<t_expression> dialog(parent, script_context, context, new_expression);

		if (dialog.DoModal() != IDOK || *new_expression == *expression)
			return false;

		expression.swap(new_expression);
		return true;
	}
}

VA(0x004b8670, 0x15a)
std::auto_ptr<t_script_boolean_expression_pane> create_script_expression_pane(CWnd* parent, t_script_context script_context,
                                                                              t_edit_script_context_info const& context,
                                                                              t_editor_script_boolean_expression const& expression)
{
	return std::auto_ptr<t_script_boolean_expression_pane>(
		new t_expression_pane<t_editor_script_boolean_expression>(parent, script_context, context, expression));
}

VA(0x004b87d0, 0x12)
bool edit_script_expression(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
                            t_owned_ptr<t_editor_script_boolean_expression>& expression)
{
	return edit_expression(parent, script_context, context, expression);
}

// Evidence: nobody calls it and LINK dropped it. But the numeric pane's functions stand in the
// first round of templates, behind the Boolean pane's (0x4c1ac0, 0x4c5960). There only an
// ordinary function can ask for them, and it stands between the two that open a dialog.
std::auto_ptr<t_script_numeric_expression_pane> create_script_expression_pane(CWnd* parent, t_script_context script_context,
                                                                              t_edit_script_context_info const& context,
                                                                              t_editor_script_numeric_expression const& expression)
{
	return std::auto_ptr<t_script_numeric_expression_pane>(
		new t_expression_pane<t_editor_script_numeric_expression>(parent, script_context, context, expression));
}

VA(0x004b87f0, 0x12)
bool edit_script_expression(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
                            t_owned_ptr<t_editor_script_numeric_expression>& expression)
{
	return edit_expression(parent, script_context, context, expression);
}
