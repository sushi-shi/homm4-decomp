// A class template that names one of its static members in a type of this kind gets that member
// made together with the class.
//
// The script classes enter their factories in a table with a static member of a class template.
// Standard C++ makes such a member only where something uses it. Visual C++ 6.0 read every virtual
// function of a class it saw, and one of them names the member, so there each class of a script
// that a header declared was in the table. For Clang the type below names it.
#ifndef NAMES_STATIC_MEMBER_H
#define NAMES_STATIC_MEMBER_H

#ifdef __clang__
template <auto const&>
struct t_names_static_member
{
};
#endif

#endif
