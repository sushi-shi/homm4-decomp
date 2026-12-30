// The document format shared by the standalone editor and its round-trip test.
#ifndef CAMPAIGN_IO_H
#define CAMPAIGN_IO_H

#include <exception>
#include <iosfwd>
#include <memory>
#include <string>

#include "fixed_ints.h"

class t_editor_campaign;
class t_editor_single_scenario_campaign;

namespace editor
{
	// Why a file is no campaign for the editor. The words are the original's, and most of them name the file.
	class t_campaign_file_error : public std::exception
	{
	public:
		enum class t_fault : u8 { invalid, version, needs_gathering_storm, needs_winds_of_war, several_scenarios };

		explicit t_campaign_file_error(t_fault fault, i32 version = 0);

		t_fault fault() const { return m_fault; }
		std::string text(std::string const& path) const;
		char const* what() const noexcept override { return m_text.c_str(); }

	private:
		t_fault m_fault;
		i32 m_version;
		std::string m_text;
	};

	// Both throw t_campaign_file_error. The second one takes no campaign of several scenarios, not even one that has a
	// single scenario now.
	std::unique_ptr<t_editor_campaign> read_campaign(std::streambuf& stream, std::string const& name);
	std::unique_ptr<t_editor_single_scenario_campaign> read_scenario(std::streambuf& stream, std::string const& name);
	void write_campaign(std::streambuf& stream, t_editor_campaign& campaign, std::string const& name);
}

#endif
