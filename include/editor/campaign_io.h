// The document format shared by the standalone editor and its round-trip test.
#ifndef CAMPAIGN_IO_H
#define CAMPAIGN_IO_H

#include <iosfwd>
#include <memory>
#include <string>

class t_editor_campaign;

namespace editor
{
	std::unique_ptr<t_editor_campaign> read_campaign(std::streambuf& stream, std::string const& name);
	void write_campaign(std::streambuf& stream, t_editor_campaign& campaign, std::string const& name);
}

#endif
