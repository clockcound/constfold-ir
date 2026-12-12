#pragma once

#include <cstddef>

#include "ir.h"
#include "stats.h"

namespace foldir {

// Rewrites every binary node whose operands are both constants into a Const
// node, repeating until no further node folds. Returns the number of nodes
// rewritten; when `stats` is non-null the rewrites are also tallied there.
// Division by zero and INT64_MIN / -1 are left untouched.
std::size_t fold_constants(Function& fn, FoldStats* stats = nullptr);

}  // namespace foldir
