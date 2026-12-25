// A set of artifacts: those that a map allows, or that nobody has found yet.
#ifndef ARTIFACT_SET_H
#define ARTIFACT_SET_H

#include <bitset>
#include <streambuf>

#include "artifact_type.h"
#include "handler.h"

class t_artifact_set : public std::bitset<k_artifact_type_count>
{
public:
	t_artifact_set()
	{
	}
	t_artifact_set(std::bitset<k_artifact_type_count> const& artifacts)
		: std::bitset<k_artifact_type_count>(artifacts)
	{
	}

	// A file can be older than some artifacts. The first function adds them or not, the second asks
	// the handler, which writes its answer into its second argument.
	bool read(std::streambuf& stream, bool default_value);
	bool read(std::streambuf& stream, t_handler_2<t_artifact_type, bool&> get_default);
	bool write(std::streambuf& stream) const;

private:
	// count: how many artifacts the file knows.
	bool read_impl(std::streambuf& stream, int& count);
}; // SIZE(t_artifact_set, 0x20)

#endif
