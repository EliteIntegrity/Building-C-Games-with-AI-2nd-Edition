// A file that includes base's guard against fast math, base/exact.h, and
// nothing more, which CMake builds once with each setting that takes
// shortcuts with fractions, to show that the guard fails each build, and
// once with the strictest exact setting, to show that it lets that build.
//
// CTest builds each, as the checks exact-finds-... and exact-allows-...,
// and the game never does.
#include "base/exact.h"
