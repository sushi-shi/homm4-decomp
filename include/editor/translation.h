// Text for translators. The original tags tie each line to a field of this campaign.
#ifndef EDITOR_TRANSLATION_H
#define EDITOR_TRANSLATION_H

#include <iosfwd>

class t_editor_campaign;

namespace editor
{
	void write_translation(std::ostream& out, t_editor_campaign const& campaign);
	void read_translation(std::istream& in, t_editor_campaign& copy);
}

#endif
