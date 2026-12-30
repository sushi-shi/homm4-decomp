#include "precompiled.h"

#include "splash_window.h"

#include "campaign_editor_strings.h"
#include "dialogs/Layout.h"
#include "editor_window.h"

namespace
{
	enum : i32 { k_message = 1 };

	dialogs::ControlTemplate const k_controls[] = {
		{ dialogs::Kind::Text, k_message, {}, dialogs::kCentered | dialogs::kOneLine, "" }
	};
	dialogs::DialogTemplate const k_template = { 0, "Splash", 0, 0, dialogs::kNoClose, editor::k_window_title, k_controls };
}

editor::t_splash_window::t_splash_window(dialogs::Desktop& desktop) : m_window(k_template)
{
	i32 const width = 2 * desktop.painter().textWidth(k_splash_window_message_str);

	m_window.setRect({ 0, 0, width, 2 * dialogs::kCellHeight });
	m_window.control(k_message).setRect({ 0, 0, width, 2 * dialogs::kCellHeight });
	m_window.control(k_message).setText(k_splash_window_message_str);
	m_window.open();
	// The first pictures of a window are not yet as they stay.
	for (i32 i = 0; i < 3; ++i)
		desktop.refresh();
}
