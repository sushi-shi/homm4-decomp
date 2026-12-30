// The actions of the scripts. Their dialogs are still to be ported: the panel shows what the script does, and keeps it.
#include "precompiled.h"

#include "scripts.h"

#include "dialogs/Dialog.h"
#include "editor_layout.h"

namespace
{
	using namespace dialogs;

	enum : i32 { k_action = 1 };

	ControlTemplate const controls[] = {
		{ Kind::Text, IDC_STATIC, { 0, 0, 216, 20 }, 0, "Editing scripts is not ported yet. The script stays as it is:" },
		{ Kind::Edit, k_action, { 0, 24, 216, 161 }, kLines | kReadOnly, "" },
	};
	DialogTemplate const shape = { IDD_SCRIPT_ACTION_PANE, "script_action_pane", 216, 185, kInside, "", controls };

	class t_shown_action : public editor::t_action_pane
	{
	public:
		t_shown_action(t_editor_script_action const& action, t_edit_script_context_info const& context)
			: t_script_pane(shape), m_action(action.clone())
		{
			control(k_action).setText(action.get_description(context));
		}

		bool apply() override { return true; }
		std::unique_ptr<t_editor_script_action> value() const override { return m_action->clone(); }

	private:
		std::unique_ptr<t_editor_script_action> m_action;
	};
}

std::unique_ptr<editor::t_action_pane> editor::action_pane(t_editor_script_action const& action, t_script_context,
                                                          t_edit_script_context_info const& context)
{
	return std::make_unique<t_shown_action>(action, context);
}

bool editor::edit_action(std::unique_ptr<t_editor_script_action>&, t_script_context, t_edit_script_context_info const&)
{
	messageBox("Editing scripts is not ported yet.", translate_caption("%title", "create_script_action"));
	return false;
}
