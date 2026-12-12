#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <string>

#include "fold.h"
#include "stats.h"

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
  if (!ok) {
    ++failures;
    std::cerr << "FAIL " << what << '\n';
  }
}

// %0 %1 params; %2 = 2, %3 = 3, %4 = add -> 5, %5 = 4, %6 = mul -> 20,
// %7 = 7, %8 = sub -> 13.
foldir::Function chain() {
  foldir::Function fn{"chain", 2, {}, foldir::kNone};
  fn.arg();
  fn.arg();
  unsigned five = fn.binary(foldir::Op::Add, fn.constant(2), fn.constant(3));
  unsigned twenty = fn.binary(foldir::Op::Mul, five, fn.constant(4));
  fn.ret_value(fn.binary(foldir::Op::Sub, twenty, fn.constant(7)));
  return fn;
}

}  // namespace

int main() {
  {
    foldir::Function fn = chain();
    foldir::FoldStats stats;
    std::size_t folded = foldir::fold_constants(fn, &stats);
    check(folded == 3, "every binary in the chain folds once");
    check(*fn.const_of(fn.ret) == 13, "ret folds to 13");
    check(stats.total() == 3, "stats total matches the return value");
    check(stats.by_op[static_cast<std::size_t>(foldir::Op::Mul)] == 1, "mul counted once");
    check(foldir::fold_constants(fn) == 0, "second run is a no-op");
  }
  {
    foldir::Function fn{"mixed", 1, {}, foldir::kNone};
    unsigned p = fn.arg();
    unsigned sum = fn.binary(foldir::Op::Add, p, fn.constant(0));
    fn.ret_value(sum);
    check(foldir::fold_constants(fn) == 0, "parameter op is not folded");
    check(fn.values[sum].op == foldir::Op::Add, "live add keeps its opcode");
  }
  {
    foldir::Function fn{"divzero", 0, {}, foldir::kNone};
    unsigned div = fn.binary(foldir::Op::Div, fn.constant(6), fn.constant(0));
    fn.ret_value(div);
    check(foldir::fold_constants(fn) == 0, "division by zero is left alone");
    check(fn.values[div].op == foldir::Op::Div, "guarded div keeps its opcode");
  }
  {
    foldir::Function fn{"overflow", 0, {}, foldir::kNone};
    unsigned div = fn.binary(foldir::Op::Div, fn.constant(std::numeric_limits<std::int64_t>::min()),
                             fn.constant(-1));
    fn.ret_value(div);
    check(foldir::fold_constants(fn) == 0, "INT64_MIN / -1 is left alone");
  }
  {
    foldir::Function fn{"pred", 2, {}, foldir::kNone};
    fn.arg();
    fn.arg();
    unsigned lt = fn.binary(foldir::Op::CmpLt, fn.constant(1), fn.constant(2));
    unsigned eq = fn.binary(foldir::Op::CmpEq, fn.constant(2), fn.constant(2));
    fn.ret_value(fn.binary(foldir::Op::Add, lt, eq));
    check(foldir::fold_constants(fn) == 3, "comparisons fold too");
    check(*fn.const_of(fn.ret) == 2, "true + true folds to 2");
  }

  if (failures != 0) {
    std::cerr << failures << " check(s) failed\n";
    return 1;
  }
  std::cout << "all fold checks passed\n";
  return 0;
}
