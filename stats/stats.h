#pragma once

#include <cstddef>
#include <ostream>

#include "ir.h"

namespace foldir {

// Per-opcode tally of what a folding run rewrote. Passed to fold_constants as
// an optional sink so callers that only need the count do not pay for it.
struct FoldStats {
  static constexpr std::size_t kOpcodes = 9;
  std::size_t by_op[kOpcodes] = {};

  void record(Op op);
  std::size_t total() const;
  // One line per opcode that folded at least once, then the total.
  void report(std::ostream& out) const;
};

}  // namespace foldir
