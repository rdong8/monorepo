#include "src/toy/cli/options.hpp"

#include <llvm/Option/LibraryOptions.h>

#define OPTIONS_STRUCT_DEFS
#include "src/toy/cli/options.hpp.inc"

LLVM_REGISTER_LIBRARY_OPTIONS(toy::ToyOptions)
