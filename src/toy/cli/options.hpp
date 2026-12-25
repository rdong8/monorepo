/// @file
/// TableGen option definitions header.
///
/// Ideally we'd make this part of the toy:cli module, but that's not feasible because
/// guarded behind `OPTIONS_STRUCT_DECL` in options.hpp.inc, there are both includes
/// of std/llvm headers (which have to go in the global module fragment) and the
/// definitions of the Toy options (which have to be in the toy:cli module purview).
/// Including options.hpp.inc in the global module fragment would fail to attach the
/// Toy options to the module, whereas including it in the module purview would cause
/// the std/llvm names to be attached to the toy module.

#pragma once

namespace toy
{

enum class Action
{
    None,
    DumpAST,
};

} // namespace toy

#define OPTIONS_STRUCT_DECL
#include "src/toy/cli/options.hpp.inc"
