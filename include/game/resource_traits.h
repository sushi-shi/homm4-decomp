// Where the resources of a type stand: each type of resource defines both strings.
#ifndef RESOURCE_TRAITS_H
#define RESOURCE_TRAITS_H

template <class t_type>
class t_resource_traits
{
public:
	static char const prefix[];    // the folder, for example "layers"
	static char const extension[]; // of a single file outside of the archives
};

#endif
