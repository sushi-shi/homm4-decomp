// How many elements a table has.
//
// Evidence: the asserts of t_circle_calculator have the name of the macro in their texts. Where the
// original defined it is not known.
#ifndef ELEMENTS_OF_H
#define ELEMENTS_OF_H

#define ELEMENTS_OF(array) (sizeof(array) / sizeof((array)[0]))

#endif
