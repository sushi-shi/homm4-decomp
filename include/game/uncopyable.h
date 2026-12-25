// The base of classes whose objects must not be copied.
//
// Evidence: throw() stands here because the constructors of the debug build that call this one
// behind a base or a parameter with a destructor (t_obelisk_reward, t_campaign_file_header,
// t_owned_ptr from an auto_ptr) have no exception frame.
#ifndef UNCOPYABLE_H
#define UNCOPYABLE_H

class t_uncopyable
{
public:
	t_uncopyable() throw()
	{
	}

private:
	t_uncopyable(t_uncopyable const&);
	t_uncopyable& operator=(t_uncopyable const&);
};

#endif
