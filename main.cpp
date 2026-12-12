#include <fstream>
#include <initializer_list>
#include <iostream>
#include <istream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "fold.h"
#include "stats.h"

namespace {

constexpr foldir::Op kOps[] = {foldir::Op::Add, foldir::Op::Sub, foldir::Op::Mul,
                              foldir::Op::Div, foldir::Op::CmpLt, foldir::Op::CmpEq};

unsigned ref_id(const std::string& text) {
  if (text.empty() || text[0] != '%') throw std::runtime_error("expected %<id>, got " + text);
  return static_cast<unsigned>(std::stoul(text.substr(1)));
}

// Parses the textual form produced by foldir::dump.
foldir::Function parse(std::istream& in) {
  foldir::Function fn;
  std::string line;
  while (std::getline(in, line)) {
    if (line.empty() || line[0] == '#') continue;
    std::istringstream ls(line);
    std::string first;
    ls >> first;
    if (first == "func") {
      unsigned params = 0;
      ls >> fn.name >> params;
      for (unsigned i = 0; i < params; ++i) fn.arg();
      fn.params = params;
      continue;
    }
    if (first == "ret") {
      std::string ref;
      ls >> ref;
      fn.ret_value(ref_id(ref));
      continue;
    }
    // Otherwise: "%<id> = <op> ...".
    if (ref_id(first) != fn.values.size()) throw std::runtime_error("values must be numbered consecutively");
    std::string equals;
    ls >> equals;
    if (equals != "=") throw std::runtime_error("expected '=' after " + first);
    std::string op;
    ls >> op;
    if (op == "arg") {
      fn.arg();
      continue;
    }
    if (op == "const") {
      long long imm = 0;
      ls >> imm;
      fn.constant(imm);
      continue;
    }
    foldir::Op found;
    bool known = false;
    for (foldir::Op candidate : kOps) {
      if (op == foldir::op_name(candidate)) {
        found = candidate;
        known = true;
        break;
      }
    }
    if (!known) throw std::runtime_error("unknown op: " + op);
    std::string lhs, rhs;
    ls >> lhs >> rhs;
    fn.binary(found, ref_id(lhs), ref_id(rhs));
  }
  if (fn.ret == foldir::kNone) throw std::runtime_error("missing ret");
  return fn;
}

// (2 + 3) * 4 - 7 folds to 13; the parameter survives.
foldir::Function demo() {
  foldir::Function fn{"demo", 1, {}, foldir::kNone};
  fn.arg();
  unsigned five = fn.binary(foldir::Op::Add, fn.constant(2), fn.constant(3));
  unsigned twenty = fn.binary(foldir::Op::Mul, five, fn.constant(4));
  fn.ret_value(fn.binary(foldir::Op::Sub, twenty, fn.constant(7)));
  return fn;
}

}  // namespace

int main(int argc, char** argv) {
  try {
    bool want_stats = false;
    const char* input = nullptr;
    for (int i = 1; i < argc; ++i) {
      std::string flag = argv[i];
      if (flag == "--stats") {
        want_stats = true;
      } else if (input == nullptr) {
        input = argv[i];
      } else {
        throw std::runtime_error("unexpected argument: " + flag);
      }
    }

    foldir::Function fn;
    if (input != nullptr) {
      std::ifstream file(input);
      if (!file) throw std::runtime_error(std::string("cannot open ") + input);
      fn = parse(file);
    } else {
      fn = demo();
    }

    std::cout << "before:\n";
    foldir::dump(fn, std::cout);
    foldir::FoldStats stats;
    std::size_t folded = foldir::fold_constants(fn, want_stats ? &stats : nullptr);
    std::cout << "after:\n";
    foldir::dump(fn, std::cout);
    std::cout << "folded " << folded << " node(s)\n";
    if (want_stats) {
      std::cerr << "folded by opcode:\n";
      stats.report(std::cerr);
    }
    return 0;
  } catch (const std::exception& e) {
    std::cerr << "error: " << e.what() << '\n';
    return 1;
  }
}
