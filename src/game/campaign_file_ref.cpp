#include "precompiled.h"

// Chosen for the match, not proven: the place of this line among the others.
#include "streambuf_operators.h"
#include "campaign_file_ref.h"

namespace
{
	class t_file_name_body : public t_campaign_file_ref_body
	{
	public:
		t_file_name_body(std::string const& file_name);

		virtual void accept(t_campaign_file_ref_accessor& accessor) const;

	private:
		std::string m_file_name;
	}; // SIZE(t_file_name_body, 0x18)

	t_file_name_body::t_file_name_body(std::string const& file_name)
		: m_file_name(file_name)
	{
	}

	VA(0x005acff0, 0x12)
	void t_file_name_body::accept(t_campaign_file_ref_accessor& accessor) const
	{
		accessor.access(m_file_name);
	}

	class t_standard_campaign_id_body : public t_campaign_file_ref_body
	{
	public:
		t_standard_campaign_id_body(t_standard_campaign_id id);

		virtual void accept(t_campaign_file_ref_accessor& accessor) const;

	private:
		t_standard_campaign_id m_id;
	}; // SIZE(t_standard_campaign_id_body, 0xc)

	t_standard_campaign_id_body::t_standard_campaign_id_body(t_standard_campaign_id id)
		: m_id(id)
	{
		assert(id >= 0 && id < k_standard_campaign_count);
	}

	VA(0x005ad010, 0x11)
	void t_standard_campaign_id_body::accept(t_campaign_file_ref_accessor& accessor) const
	{
		accessor.access(m_id);
	}

	class t_write_helper : private t_campaign_file_ref_accessor
	{
	public:
		t_write_helper(std::streambuf& stream);

		bool operator()(t_campaign_file_ref_body const& body);

	private:
		virtual void access(std::string const& file_name);
		virtual void access(t_standard_campaign_id id);

		std::streambuf& m_stream;
		bool            m_succeeded;
	};

	t_write_helper::t_write_helper(std::streambuf& stream)
		: m_stream(stream)
	{
	}

	bool t_write_helper::operator()(t_campaign_file_ref_body const& body)
	{
		m_succeeded = false;
		body.accept(*this);
		return m_succeeded;
	}

	VA(0x005ad030, 0x93)
	void t_write_helper::access(std::string const& file_name)
	{
		put<bool>(m_stream, false);
		if (!write_string16(m_stream, file_name))
			return;
		m_succeeded = true;
	}

	VA(0x005ad0d0, 0x9e)
	void t_write_helper::access(t_standard_campaign_id id)
	{
		put<bool>(m_stream, true);
		if (!write_string16(m_stream, get_keyword(id)))
			return;
		m_succeeded = true;
	}
}

void t_campaign_file_ref_accessor::access(std::string const&)
{
}

void t_campaign_file_ref_accessor::access(t_standard_campaign_id)
{
}

VA(0x005ad170, 0x8f)
t_campaign_file_ref::t_campaign_file_ref(std::string const& file_name)
	: m_body_ptr(new t_file_name_body(file_name))
{
}

VA(0x005ad200, 0x38)
t_campaign_file_ref::t_campaign_file_ref(t_standard_campaign_id id)
	: m_body_ptr(new t_standard_campaign_id_body(id))
{
}

VA(0x005ad240, 0x24e)
bool t_campaign_file_ref::read(std::streambuf& stream)
{
	bool is_standard = get<unsigned char>(stream) != 0;

	if (is_standard)
	{
		std::string keyword;

		if (!read_string16(stream, keyword))
			return false;

		t_standard_campaign_id id = get_standard_campaign_id(keyword);

		if (id < 0 || id >= k_standard_campaign_count)
			return false;
		m_body_ptr = new t_standard_campaign_id_body(id);
	}
	else
	{
		std::string file_name;

		if (!read_string16(stream, file_name))
			return false;
		m_body_ptr = new t_file_name_body(file_name);
	}
	return true;
}

// The first byte says which of the two follows: 1 for the keyword of a campaign,
// 0 for the name of a file.
VA(0x005ad490, 0x53)
bool t_campaign_file_ref::write(std::streambuf& stream) const
{
	assert(m_body_ptr.get() != 0);

	t_write_helper helper(stream);

	return helper(*m_body_ptr);
}
