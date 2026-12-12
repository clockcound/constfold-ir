# constfold-ir

A constant folding pass over a throwaway SSA IR, plus the tests that keep it
honest. The interesting part is not the rewrite itself: it is the boundary
conditions that make a fold *illegal*.

Emitted IR carries more literal arithmetic than it should — a template argument
chain, an unrolled loop over a fixed count, the offsets from an array-of-structs
layout. Folding those early shrinks what later passes have to look at. This
repository isolates that one rewrite so its rules can be read and tested
without a whole compiler around it.

## The IR

`i64`-typed, single basic block, values are numbered. Binary nodes name two
operand values; `op::Const` carries a literal; `ret` names the result.

Before:

```
func demo 1
%0 = arg
%1 = const 3
%2 = const 2
%3 = add %2 %1
%4 = const 4
%5 = mul %3 %4
%6 = const 7
%7 = sub %5 %6
ret %7
```

After `fold_constants`:

```
func demo 1
%0 = arg
%1 = const 3
%2 = const 2
%3 = const 5
%4 = const 4
%5 = const 20
%6 = const 7
%7 = const 13
ret %7
```

Nodes are rewritten in place to `const`, and the sweep repeats to a fixpoint so
chains like `(2 + 3) * 4 - 7` collapse fully instead of one level per run. Dead
constants are still listed; a DCE pass is deliberately out of scope.

## Folding rules

| Op | Folded | Skipped |
| --- | --- | --- |
| `add`, `sub`, `mul` | always over two literals | — |
| `div` | both operands literal | divisor `0`; `INT64_MIN / -1` |
| `cmplt`, `cmpeq` | always, result `0` or `1` | — |

`INT64_MIN / -1` is skipped because the true quotient does not fit in `i64`.
Both skips keep the node intact so a later pass can decide.

## Build

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Or directly: `g++ -std=c++17 -O2 -o constfold main.cpp fold.cpp`.

## Usage

No argument runs a built-in demo. With a path, the tool parses the textual IR,
prints it before and after the pass, and reports how many nodes folded:

```
./constfold examples/scaled.ir
# folded 1 node(s)
```

The driver prints the IR to stdout and exits non-zero on malformed input, which
makes it usable straight from a script.

`--stats` additionally tallies what folded, per opcode, on stderr:

```
./constfold --stats examples/scaled.ir
# folded 1 node(s)
# folded by opcode:
#   mul: 1
#   total: 1
```

## Tests

```
ctest --test-dir build --output-on-failure
```

`test_fold.cpp` covers the foldable chain, an untouched parameter, division by
zero, the `INT64_MIN / -1` guard, comparison folding, and a second run that must
fold nothing.

## Layout

- `ir.h` — value/op definitions, builders, textual dump
- `fold.h`, `fold.cpp` — the pass
- `main.cpp` — IR parser, demo, driver
- `test_fold.cpp` — checks
- `examples/` — sample input

Known gap: constants folded to a literal leave their operands dead, and nothing
removes them yet.

## License

MIT, see `LICENSE`.
