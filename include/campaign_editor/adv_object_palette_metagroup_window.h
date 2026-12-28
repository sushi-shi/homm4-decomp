// The window with the palettes of objects, a bar for each group.
//
// Unfinished: only what the main window needs is declared.
#ifndef ADV_OBJECT_PALETTE_METAGROUP_WINDOW_H
#define ADV_OBJECT_PALETTE_METAGROUP_WINDOW_H

class t_adv_object_palette_metagroup;
class t_editor_adv_object;

class t_adv_object_palette_metagroup_window : public CWnd
{
public:
	t_adv_object_palette_metagroup_window(CWnd* parent, t_adv_object_palette_metagroup& metagroup);
	virtual ~t_adv_object_palette_metagroup_window();

	t_editor_adv_object const* get_selected_object() const; // null for none

private:
	int m_unknown_3c[3];
}; // SIZE(t_adv_object_palette_metagroup_window, 0x48)

#endif
