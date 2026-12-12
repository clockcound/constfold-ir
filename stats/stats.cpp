#include "stats.h"

namespace foldir {
namespace {
std::size_t slot(Op op) { return static_cast<std::size_t>(op); }
}  // namespace

void FoldStats::record(Op op) {
  std::size_t index = slot(op);
  if (index < kOpcodes) ++by_op[index];
}

std::size_t FoldStats::total() const {
  std::size_t sum = 0;
  for (std::size_t count : by_op) sum += count;
  return sum;
}

void FoldStats::report(std::ostream& out) const {
  for (std::size_t index = 0; index < kOpcodes; ++index) {
    if (by_op[index] == 0) continue;
    out << "  " << op_name(static_cast<Op>(index)) << ": " << by_op[index] << '\n';
  }
  out << "  total: " << total() << '\n';
}

}  // namespace foldir
