// The page of the dialog for the tool bars on which the user changes the palettes of objects.
//
// Unfinished: only what the main window needs is declared.
#ifndef ADV_OBJECT_PALETTE_METAGROUP_PAGE_H
#define ADV_OBJECT_PALETTE_METAGROUP_PAGE_H

#include "handler.h"

class t_adv_object_palette_metagroup;

class t_adv_object_palette_metagroup_page : public CPropertyPage
{
public:
	t_adv_object_palette_metagroup_page(t_adv_object_palette_metagroup& metagroup, t_handler reset_handler);
	virtual ~t_adv_object_palette_metagroup_page();

private:
	int m_unknown_8c[8];
}; // SIZE(t_adv_object_palette_metagroup_page, 0xac)

#endif
