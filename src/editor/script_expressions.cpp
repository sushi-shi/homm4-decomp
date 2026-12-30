// The conditions and the numbers of the scripts. Their dialogs are still to be ported: the panel shows a condition, and keeps it.
#include "precompiled.h"

#include "scripts.h"

#include "dialogs/Dialog.h"
#include "editor_layout.h"

namespace
{
	using namespace dialogs;

	enum : i32 { k_condition = 1 };

	ControlTemplate const controls[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 20 }, 0, "Editing conditions is not ported yet. The condition stays as it is:" },
		{ Kind::Edit, k_condition, { 0, 24, 216, 107 }, kLines | kReadOnly, "" },
	};
	DialogTemplate const shape = { IDD_BOOLEAN_EXPRESSION_PANE, "script_boolean_expression_pane", 216, 131, kInside, "", controls };

	class t_shown_condition : public editor::t_condition_pane
	{
	public:
		explicit t_shown_condition(t_editor_script_boolean_expression const& condition)
			: t_script_pane(shape), m_condition(condition.clone())
		{
			control(k_condition).setText(condition.get_description());
		}

		bool apply() override { return true; }
		std::unique_ptr<t_editor_script_boolean_expression> value() const override { return m_condition->clone(); }

	private:
		std::unique_ptr<t_editor_script_boolean_expression> m_condition;
	};

	bool refuse(std::string const& name)
	{
		messageBox("Editing conditions and numbers is not ported yet.", editor::translate_caption("%title", name));
		return false;
	}
}

std::unique_ptr<editor::t_condition_pane> editor::condition_pane(t_editor_script_boolean_expression const& condition,
                                                                t_script_context, t_edit_script_context_info const&)
{
	return std::make_unique<t_shown_condition>(condition);
}

bool editor::edit_expression(std::unique_ptr<t_editor_script_boolean_expression>&, t_script_context,
                             t_edit_script_context_info const&)
{
	return refuse("create_script_boolean_expression");
}

bool editor::edit_expression(std::unique_ptr<t_editor_script_numeric_expression>&, t_script_context,
                             t_edit_script_context_info const&)
{
	return refuse("create_script_numeric_expression");
}
