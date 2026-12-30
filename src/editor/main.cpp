#include "precompiled.h"

#include <iostream>
#include <memory>

#include "dialogs/Layout.h"
#include "dialogs/WindowPainter.h"
#include "editor_layout.h"
#include "editor_resources.h"
#include "editor_window.h"
#include "platform/window.h"
#include "resource_directory.h"
#include "settings.h"
#include "splash_window.h"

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
			auto splash_window = std::make_unique<editor::t_splash_window>(desktop);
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
