// Where a campaign comes from: a file of the player, or one of the campaigns that
// are resources of the game.
#ifndef CAMPAIGN_FILE_REF_H
#define CAMPAIGN_FILE_REF_H

#include <assert.h>
#include <streambuf>
#include <string>

#include "counted_object.h"
#include "counted_ptr.h"
#include "standard_campaign_id.h"

// Is told which of the two it is.
class t_campaign_file_ref_accessor
{
public:
	virtual void access(std::string const& file_name);
	virtual void access(t_standard_campaign_id id);

protected:
	~t_campaign_file_ref_accessor()
	{
	}
}; // SIZE(t_campaign_file_ref_accessor, 0x4)

class t_campaign_file_ref_body : public t_counted_object
{
public:
	virtual void accept(t_campaign_file_ref_accessor& accessor) const = 0;
}; // SIZE(t_campaign_file_ref_body, 0x8)

class t_campaign_file_ref
{
public:
	t_campaign_file_ref()
	{
	}
	t_campaign_file_ref(std::string const& file_name);
	t_campaign_file_ref(t_standard_campaign_id id);

	void accept(t_campaign_file_ref_accessor& accessor) const
	{
		assert(m_body_ptr.get() != NULL);
		m_body_ptr->accept(accessor);
	}
	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;

private:
	t_counted_ptr<t_campaign_file_ref_body> m_body_ptr;
}; // SIZE(t_campaign_file_ref, 0x4)

#endif
