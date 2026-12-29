// A placeholder: an object of the editor that left nothing in the program. What
// it held is not known.
//
// Evidence: the Rich header counts 316 objects of the editor's own compiler, Visual C++ 6.0 with
// Service Pack 5, and 315 of them left code or data in the program. This one has no start-up
// entry either, so its file did not include <string>. Its name, its place among the others and what
// it defined are not known; every name that it needed is one that LINK met without it.
