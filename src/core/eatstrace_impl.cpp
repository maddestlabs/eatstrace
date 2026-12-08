// Single translation unit that instantiates the bundled standalone header.
// Dogfoods single_include/eatstrace_standalone.hpp across eatstrace-cli and eatstrace GUI
// while keeping rebuilds of CLI/GUI files fast (<1s).
#define EATSTRACE_IMPLEMENTATION
#include "eatstrace_standalone.hpp"
