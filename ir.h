// Minimal SSA IR: values are numbered, every use refers to a value id.
#pragma once

#include <cstddef>
#include <cstdint>
#include <ostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace foldir {

// Sentinel operand for nodes without uses.
inline constexpr unsigned kNone = ~0u;

enum class Op { Arg, Const, Add, Sub, Mul, Div, CmpLt, CmpEq, Ret };

inline bool is_binary(Op op) {
  switch (op) {
    case Op::Add:
    case Op::Sub:
    case Op::Mul:
    case Op::Div:
    case Op::CmpLt:
    case Op::CmpEq:
      return true;
    default:
      return false;
  }
}

inline const char* op_name(Op op) {
  switch (op) {
    case Op::Arg: return "arg";
    case Op::Const: return "const";
    case Op::Add: return "add";
    case Op::Sub: return "sub";
    case Op::Mul: return "mul";
    case Op::Div: return "div";
    case Op::CmpLt: return "cmplt";
    case Op::CmpEq: return "cmpeq";
    case Op::Ret: return "ret";
  }
  return "?";
}

struct Value {
  Op op = Op::Arg;
  std::int64_t imm = 0;  // Op::Const payload
  unsigned lhs = kNone;
  unsigned rhs = kNone;
};

// A single-block function over i64. `params` is the number of leading Arg
// values; `ret` names the value returned by the terminator.
struct Function {
  std::string name;
  unsigned params = 0;
  std::vector<Value> values;
  unsigned ret = kNone;

  unsigned append(Value v) {
    values.push_back(v);
    return static_cast<unsigned>(values.size() - 1);
  }
  unsigned constant(std::int64_t imm) { return append(Value{Op::Const, imm, kNone, kNone}); }
  unsigned arg() {
    unsigned id = static_cast<unsigned>(values.size());
    append(Value{Op::Arg, 0, kNone, kNone});
    return id;
  }
  unsigned binary(Op op, unsigned lhs, unsigned rhs) {
    if (lhs >= values.size() || rhs >= values.size()) {
      throw std::out_of_range("operand out of range in " + name);
    }
    return append(Value{op, 0, lhs, rhs});
  }
  unsigned ret_value(unsigned id) {
    if (id >= values.size()) throw std::out_of_range("ret out of range in " + name);
    ret = id;
    return id;
  }

  bool is_const(unsigned id) const { return values[id].op == Op::Const; }
  const std::int64_t* const_of(unsigned id) const {
    return values[id].op == Op::Const ? &values[id].imm : nullptr;
  }
};

// Renders the function in a form close to the on-disk syntax.
inline void dump(const Function& fn, std::ostream& out) {
  out << "func " << fn.name << ' ' << fn.params << '\n';
  for (unsigned id = 0; id < fn.values.size(); ++id) {
    const Value& v = fn.values[id];
    out << '%' << id << " = ";
    if (v.op == Op::Arg) {
      out << "arg\n";
    } else if (v.op == Op::Const) {
      out << "const " << v.imm << '\n';
    } else {
      out << op_name(v.op) << " %" << v.lhs << " %" << v.rhs << '\n';
    }
  }
  out << "ret %" << fn.ret << '\n';
}

}  // namespace foldir
