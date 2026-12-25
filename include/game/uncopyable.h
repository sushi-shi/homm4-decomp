// The base of classes whose objects must not be copied.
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
