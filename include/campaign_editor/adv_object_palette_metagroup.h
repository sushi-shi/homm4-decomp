// The palettes with the objects that the user can place on the map, in groups of groups.
//
// Unfinished: only what the main window needs is declared.
#ifndef ADV_OBJECT_PALETTE_METAGROUP_H
#define ADV_OBJECT_PALETTE_METAGROUP_H

#include <iosfwd>

class t_adv_object_palette_metagroup
{
public:
	t_adv_object_palette_metagroup();
	~t_adv_object_palette_metagroup();

	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;

private:
	int m_unknown_0[9];
}; // SIZE(t_adv_object_palette_metagroup, 0x24)

#endif
