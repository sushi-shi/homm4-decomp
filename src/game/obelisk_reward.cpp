// What a player gets for finding all the obelisks of a color: artifacts or a material.
#include "precompiled.h"

#include "obelisk_reward.h"

#include "army.h"
#include "basic_dialog.h"
#include "default_artifacts.h"
#include "obelisk_reward_type.h"
#include "player.h"
#include "streambuf_operators.h"
#include "va.h"

namespace
{
	DATA(0x0098d8d8)
	unsigned short const k_version = 0;

	VA(0x007c6e40, 0x1f3)
	t_counted_ptr<t_obelisk_reward> common_read(std::streambuf& stream, int& version)
	{
		version = get<unsigned short>(stream);
		if (version > k_version)
			return t_counted_ptr<t_obelisk_reward>();

		std::string keyword;

		if (!read_string16(stream, keyword))
			return t_counted_ptr<t_obelisk_reward>();

		t_obelisk_reward_type           type = get_reward_type_from_keyword(keyword);
		t_counted_ptr<t_obelisk_reward> result;

		switch (type)
		{
			case k_obelisk_reward_artifact:
				result = new t_obelisk_reward_artifact;
				break;
			case k_obelisk_reward_material:
				result = new t_obelisk_reward_material;
				break;
			default:
				return t_counted_ptr<t_obelisk_reward>();
		}
		return result;
	}
}

VA(0x007c7040, 0xeb)
t_counted_ptr<t_obelisk_reward> t_obelisk_reward::read(std::streambuf& stream)
{
	int                             version;
	t_counted_ptr<t_obelisk_reward> result = common_read(stream, version);

	if (result.get() != 0 && !result->read_data(stream, version))
		return t_counted_ptr<t_obelisk_reward>();
	return result;
}

void t_obelisk_reward::give_reward(t_army* army)
{
}

void t_obelisk_reward::add_to_basic_dialog(t_basic_dialog& dialog)
{
}

VA(0x007c7130, 0xeb)
t_counted_ptr<t_obelisk_reward> t_obelisk_reward::read_from_map(std::streambuf& stream)
{
	int                             version;
	t_counted_ptr<t_obelisk_reward> result = common_read(stream, version);

	if (result.get() != 0 && !result->read_data_from_map(stream, version))
		return t_counted_ptr<t_obelisk_reward>();
	return result;
}

t_obelisk_reward_artifact::t_obelisk_reward_artifact()
	: m_count(1)
{
}

VA(0x007c7330, 0x5e)
t_obelisk_reward_artifact::t_obelisk_reward_artifact(t_artifact_type type, unsigned long count)
	: m_artifact(get_default_artifact(type)), m_count(count)
{
}

VA(0x007c7390, 0x5c)
bool t_obelisk_reward_artifact::read_data(std::streambuf& stream, int version)
{
	if (!m_artifact.read(stream))
		return false;
	m_count = get<unsigned long>(stream);
	return true;
}

VA(0x007c73f0, 0x60)
bool t_obelisk_reward_artifact::read_data_from_map(std::streambuf& stream, int version)
{
	if (!::read_from_map(stream, m_artifact))
		return false;
	m_count = get<unsigned long>(stream);
	return true;
}

VA(0x007c7450, 0xd5)
bool t_obelisk_reward_artifact::write(std::streambuf& stream) const
{
	put<unsigned short>(stream, k_version);
	if (!write_string16(stream, k_obelisk_reward_keywords[k_obelisk_reward_artifact]))
		return false;
	if (!m_artifact.write(stream))
		return false;
	put<unsigned long>(stream, m_count);
	return true;
}

VA(0x007c7530, 0x30)
void t_obelisk_reward_artifact::give_reward(t_army* army)
{
	for (int i = 0; i < m_count; i++)
		army->add(m_artifact);
}

VA(0x007c7560, 0x16)
void t_obelisk_reward_artifact::add_to_basic_dialog(t_basic_dialog& dialog)
{
	dialog.add_artifact(m_artifact, m_count, false);
}

t_obelisk_reward_material::t_obelisk_reward_material()
	: m_amount(1), m_material(k_gold)
{
}

t_obelisk_reward_material::t_obelisk_reward_material(t_material material, unsigned long amount)
	: m_amount(amount), m_material(material)
{
}

bool t_obelisk_reward_material::read_data(std::streambuf& stream, int version)
{
	m_material = static_cast<t_material>(get<unsigned char>(stream));
	m_amount = get<unsigned long>(stream);
	return true;
}

VA(0x007c7580, 0x7e)
bool t_obelisk_reward_material::read_data_from_map(std::streambuf& stream, int version)
{
	m_material = static_cast<t_material>(get<unsigned char>(stream));
	m_amount = get<unsigned long>(stream);
	return true;
}

VA(0x007c7600, 0xf2)
bool t_obelisk_reward_material::write(std::streambuf& stream) const
{
	put<unsigned short>(stream, k_version);
	if (!write_string16(stream, k_obelisk_reward_keywords[k_obelisk_reward_material]))
		return false;
	put<unsigned char>(stream, m_material);
	put<unsigned long>(stream, m_amount);
	return true;
}

VA(0x007c7700, 0x29)
void t_obelisk_reward_material::give_reward(t_army* army)
{
	t_player* player = army->get_owner();

	player->gain(m_material, m_amount);
}

VA(0x007c7730, 0x18)
void t_obelisk_reward_material::add_to_basic_dialog(t_basic_dialog& dialog)
{
	dialog.add_material(m_material, m_amount, true, false);
}
