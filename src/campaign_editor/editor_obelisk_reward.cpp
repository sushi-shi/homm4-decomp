#include "stdafx.h"

#include "editor_obelisk_reward.h"

#include "campaign_editor_strings.h"
#include "format_string.h"
#include "material_names.h"
#include "replace_keywords.h"
#include "streambuf_operators.h"

namespace
{
	unsigned short const k_version = 0;
}

VA(0x0057f410, 0x2c9)
bool t_editor_obelisk_reward::read(std::streambuf& stream)
{
	if (get<unsigned short>(stream) > k_version)
		return false;

	std::string keyword;

	if (!read_string16(stream, keyword))
		return false;
	m_type = get_reward_type_from_keyword(keyword);
	switch (m_type)
	{
		case k_obelisk_reward_artifact:
		{
			t_artifact_ptr const artifact(read_artifact(stream));

			if (artifact.get() == NULL)
				return false;
			m_artifact = artifact;
			break;
		}
		case k_obelisk_reward_material:
			m_material = static_cast<t_material>(get<unsigned char>(stream));
			if (m_material >= k_material_count)
				return false;
			break;
		default:
			return false;
	}
	m_amount = get<unsigned long>(stream);
	return true;
}

VA(0x0057f6e0, 0x128)
bool t_editor_obelisk_reward::write(std::streambuf& stream) const
{
	put(stream, k_version);
	if (!write_string16(stream, k_obelisk_reward_keywords[m_type]))
		return false;
	switch (m_type)
	{
		case k_obelisk_reward_artifact:
			if (!write_artifact(stream, *m_artifact))
				return false;
			break;
		case k_obelisk_reward_material:
			put<unsigned char>(stream, m_material);
			break;
		default:
			return false;
	}
	put(stream, m_amount);
	return true;
}

VA(0x0057f810, 0x35c)
std::string t_editor_obelisk_reward::get_description() const
{
	std::string const amount = format_string("%d", m_amount);
	std::string       reward_name;
	std::string       format;

	switch (m_type)
	{
		case k_obelisk_reward_artifact:
			reward_name = m_artifact->get_name();
			if (m_amount == 1)
				format = k_obelisk_reward_one_artifact_format_str;
			else
				format = k_obelisk_reward_multiple_artifacts_format_str;
			break;
		case k_obelisk_reward_material:
			reward_name = get_material_name(m_material);
			format = k_obelisk_reward_material_format_str;
			break;
		default:
			return "???";
	}
	return replace_keywords(format, "%reward_name", reward_name, "%amount", amount);
}

VA(0x0057fb70, 0x189)
bool operator==(t_editor_obelisk_reward const& left, t_editor_obelisk_reward const& right)
{
	if (left.get_type() != right.get_type())
		return false;
	if (left.get_amount() != right.get_amount())
		return false;
	switch (left.get_type())
	{
		case k_obelisk_reward_artifact:
			if (*left.get_artifact() != *right.get_artifact())
				return false;
			break;
		case k_obelisk_reward_material:
			if (left.get_material() != right.get_material())
				return false;
			break;
	}
	return true;
}
