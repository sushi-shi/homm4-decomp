#include "precompiled.h"

#include <iostream>
#include <memory>

#include "campaign_editor_strings.h"
#include "dialogs/Layout.h"
#include "dialogs/WindowPainter.h"
#include "editor_layout.h"
#include "editor_resources.h"
#include "editor_window.h"
#include "platform/window.h"
#include "resource_directory.h"
#include "settings.h"

namespace
{
	// Says that the editor is being loaded.
	class t_splash_window
	{
	public:
		explicit t_splash_window(dialogs::Desktop& desktop) : m_window(k_template)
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

	private:
		enum : i32 { k_message = 1 };

		static dialogs::ControlTemplate const k_controls[];
		static dialogs::DialogTemplate const k_template;

		dialogs::Dialog m_window;
	};

	dialogs::ControlTemplate const t_splash_window::k_controls[] = {
		{ dialogs::Kind::Text, k_message, {}, dialogs::kCentered | dialogs::kOneLine, "" }
	};
	dialogs::DialogTemplate const t_splash_window::k_template = { 0, "Splash", 0, 0, dialogs::kNoClose, editor::k_window_title,
		                                                          k_controls };
}

i32 game_main(char const* path)
{
	try
	{
		editor::read_settings();
		auto painter = dialogs::openWindow(editor::k_window_title, editor::get_settings().window,
		                                   dialogs::roomForDialogs(editor::layout));
		dialogs::Desktop desktop(*painter, editor::layout);

		try
		{
			editor::load_resources();
			auto splash_window = std::make_unique<t_splash_window>(desktop);
			editor::t_editor_window window;

			splash_window.reset();
			// Without a file the original begins with the question for a new one. A page of a browser gets its files after
			// the start, and the question would keep them away.
			if (*path)
				window.onFileDropped(path);
			else if (!painter->isInPage())
			{
				// The window finds its size first, or it would be empty behind the question.
				for (i32 i = 0; i < 2; ++i)
					desktop.frame();
				window.command(ID_FILE_NEW);
			}
			window.run();
		}
		catch (std::exception const& error)
		{
			dialogs::messageBox(error.what(), editor::k_window_title, dialogs::Buttons::OK, dialogs::Sign::Error);
			throw;
		}
		close_resource_directory();
		return 0;
	}
	catch (std::exception const& error)
	{
		std::cerr << editor::k_window_title << ": " << error.what() << '\n';
		close_resource_directory();
		return 1;
	}
}
