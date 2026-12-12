#include "fold.h"

#include <cstdint>
#include <limits>

namespace foldir {
namespace {

// Evaluates one binary op over two literals. Returns false when the result is
// representable-but-unspecified and the fold should be skipped.
bool evaluate(Op op, std::int64_t lhs, std::int64_t rhs, std::int64_t& result) {
  switch (op) {
    case Op::Add:
      result = lhs + rhs;
      return true;
    case Op::Sub:
      result = lhs - rhs;
      return true;
    case Op::Mul:
      result = lhs * rhs;
      return true;
    case Op::Div:
      if (rhs == 0) return false;
      if (lhs == std::numeric_limits<std::int64_t>::min() && rhs == -1) return false;
      result = lhs / rhs;
      return true;
    case Op::CmpLt:
      result = lhs < rhs ? 1 : 0;
      return true;
    case Op::CmpEq:
      result = lhs == rhs ? 1 : 0;
      return true;
    default:
      return false;
  }
}

}  // namespace

std::size_t fold_constants(Function& fn, FoldStats* stats) {
  std::size_t folded = 0;
  bool progress = true;
  while (progress) {
    progress = false;
    for (Value& v : fn.values) {
      if (!is_binary(v.op)) continue;
      const std::int64_t* lhs = fn.const_of(v.lhs);
      const std::int64_t* rhs = fn.const_of(v.rhs);
      if (lhs == nullptr || rhs == nullptr) continue;
      std::int64_t result = 0;
      if (!evaluate(v.op, *lhs, *rhs, result)) continue;
      if (stats != nullptr) stats->record(v.op);
      v.op = Op::Const;
      v.imm = result;
      v.lhs = kNone;
      v.rhs = kNone;
      ++folded;
      progress = true;
    }
  }
  return folded;
}

}  // namespace foldir
