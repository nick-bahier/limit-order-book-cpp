#include "matching_engine.hpp"

// MatchingEngine is a class template, so its full implementation must stay
// in the header (otherwise you get linker errors unless you explicitly instantiate).
//
// I’m keeping this file so the project has a clean src/ layout and to make it
// obvious what’s intentionally header-only vs not.