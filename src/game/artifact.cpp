#include "precompiled.h"

#include "artifact.h"

#include "artifact_properties.h"
#include "streambuf_operators.h"
#include "va.h"

namespace
{
	// A number that no artifact has. The first version added the name with its article,
	// the second m_is_combined.
	int const k_version_article = 10000;
	int const k_version = 10001;
}

VA(0x005477e0, 0x60)
t_artifact::t_artifact()
	: m_is_combined(false), m_icon(k_artifact_none)
{
}

VA(0x00547840, 0x35d)
bool t_artifact::read(std::streambuf& stream)
{
	int version = get<short>(stream);

	if (version < k_version_article)
	{
		m_icon = t_artifact_type(version);
		version = 0;
	}
	else
	{
		if (version > k_version)
			return false;
		m_icon = t_artifact_type(get<short>(stream));
	}
	if (m_icon == k_artifact_none)
		return true;
	if (m_icon >= k_artifact_type_count)
		return false;
	m_level = t_artifact_level(get<unsigned char>(stream));

	int count = get<unsigned short>(stream);

	m_effects.clear();
	m_effects.reserve(count);
	for (int i = 0; i < count; i++)
	{
		t_artifact_effect_type           type = t_artifact_effect_type(get<unsigned char>(stream));
		t_counted_ptr<t_artifact_effect> effect = create_effect(type);

		if (!effect->read(stream))
			return false;
		m_effects.push_back(effect);
	}
	read_string16(stream, m_help_text);
	read_string16(stream, m_name);
	if (version >= k_version_article)
		read_string16(stream, m_name_with_article);
	else
		m_name_with_article = m_name;
	read_string16(stream, m_pickup_text);
	m_is_combined = version >= k_version ? get<unsigned char>(stream) != 0 : false;
	return true;
}

VA(0x00547ba0, 0x27d)
bool t_artifact::write(std::streambuf& stream) const
{
	put<short>(stream, k_version);
	put<short>(stream, m_icon);
	if (m_icon == k_artifact_none)
		return true;
	put<unsigned char>(stream, m_level);
	put<unsigned short>(stream, m_effects.size());
	for (int i = 0; i < m_effects.size(); i++)
	{
		put<unsigned char>(stream, m_effects[i]->get_effect());
		if (!m_effects[i]->write(stream))
			return false;
	}
	write_string16(stream, m_help_text);
	write_string16(stream, m_name);
	write_string16(stream, m_name_with_article);
	write_string16(stream, m_pickup_text);
	put<unsigned char>(stream, m_is_combined != 0);
	return true;
}

VA(0x00547e20, 0x3f)
bool t_artifact::has_effect(t_artifact_effect_type type) const
{
	for (int i = 0; i < m_effects.size(); i++)
	{
		if (m_effects[i]->get_effect() == type)
			return true;
	}
	return false;
}

VA(0x00547e60, 0x15)
t_artifact_slot t_artifact::get_slot() const
{
	if (m_icon == k_artifact_none)
		return k_artifact_slot_none;
	return ::get_slot(m_icon);
}

VA(0x00547e80, 0x29)
bool t_artifact::is_potion() const
{
	return get_slot() == k_artifact_slot_potion;
}

VA(0x00547eb0, 0x143)
void t_artifact::set_effects(t_artifact_effect_list const& effects)
{
	m_effects = effects;
	m_is_combined = has_effect(k_artifact_effect_combined);
}
