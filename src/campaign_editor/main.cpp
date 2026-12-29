#include "precompiled.h"

#include <iostream>

#include "dialogs/Layout.h"
#include "dialogs/WindowPainter.h"
#include "editor_layout.h"
#include "editor_resources.h"
#include "editor_window.h"
#include "platform/window.h"
#include "resource_directory.h"

i32 game_main(char const* path)
{
	try
	{
		auto painter = dialogs::openWindow(editor::k_window_title, { 1240, 820 }, dialogs::roomForDialogs(editor::layout));
		dialogs::Desktop desktop(*painter, editor::layout);

		try
		{
			editor::load_resources();
			editor::t_editor_window window;

			if (*path)
				window.onFileDropped(path);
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
