// Pictures of everything that the editor's tests open. With HOMM4_EDITOR_PICTURES naming a folder, the tests draw each
// dialog and page that comes to the front with the program's own painter, on whatever the test has opened it on:
//
//     HOMM4_EDITOR_PICTURES=/some/folder ctest --preset linux -R editor_
//
//     /some/folder/302-script_display_text.png    a dialog, by its number and name
//                  288-create_script_action-302-script_display_text.png    with the panels that show in it
//                  382-map_properties_general-General.png    a page, by its tab too
//                  main-*.png       the main window, its menus and tools
//                  box-*.png        message boxes and what else has no template
//                  index.tsv        what each picture shows
//                  findings.tsv     captions that are cut, keys without a text, controls in each other's way
//
// Of several times that the same dialog shows, the one with the most in it stays. A run adds to the folder, so the tests
// must run one after another. Without the variable nothing here does anything.
#ifndef EDITOR_PICTURES_H
#define EDITOR_PICTURES_H

#include <memory>
#include <string>
#include <vector>

#include "fixed_ints.h"
#include "dialogs/Script.h"
#include "dialogs/WindowPainter.h"

namespace editor_test
{
	// The scripted player, with a camera that looks at each dialog before the player does the next step, and when a step
	// has turned to another page (Desktop::refresh).
	class t_filmed_script : public dialogs::Script
	{
	public:
		t_filmed_script();
		~t_filmed_script() override;

		std::vector<dialogs::Action> paint(dialogs::Desktop& desktop, bool wait) override;
		i32 textWidth(std::string const& text) override;

	private:
		void look(dialogs::Desktop& desktop);

		std::unique_ptr<dialogs::WindowPainter> m_camera;
	};

	// Types into a dialog with the keys of the system. It needs no folder for pictures.
	void check_keys();
	// The main window with a map, each menu, each tool and what stands beside the map.
	void draw_main_window();
}

#endif
